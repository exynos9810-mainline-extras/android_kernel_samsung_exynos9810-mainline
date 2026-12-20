// SPDX-License-Identifier: GPL-2.0
/*
 * Secure RPMB proxy for the Exynos 9810 (ported from Samsung's 4.9
 * scsi_srpmb.c).
 *
 * The secure world (Trustonic Kinibi TEE, LDFW) keeps its anti-rollback
 * and key state in the UFS RPMB partition but has no storage stack of its
 * own. It places a request into a shared "WSM" buffer and raises an SPI;
 * this driver executes the SECURITY PROTOCOL IN/OUT commands against the
 * UFS RPMB well-known LU and flags the result in the same buffer.
 *
 * Without this proxy the TEE cannot read its RPMB state and refuses to
 * load trustlets (MC_MCP_RET_ERR_DOWNGRADE_NOT_AUTHORIZED).
 */

#include <linux/arm-smccc.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/suspend.h>
#include <linux/unaligned.h>
#include <linux/workqueue.h>

#include <scsi/scsi.h>
#include <scsi/scsi_cmnd.h>
#include <scsi/scsi_device.h>
#include <scsi/scsi_host.h>
#include <scsi/scsi_proto.h>
#include <scsi/scsi_eh.h>
#include <ufs/ufshcd.h>

#define SMC_SRPMB_WSM			0x82003811

#define SECU_PROT_UFS			0xEC
#define SECU_PROT_SPEC_CERT_DATA	0x0001

#define GET_WRITE_COUNTER		1
#define WRITE_DATA			2
#define READ_DATA			3

#define RESULT_READ_REQ			0x0005

#define RPMB_PACKET_SIZE		512
#define RPMB_BUF_MAX_SIZE		(32 * 1024)
#define MAX_BUFFLEN			(32 * 512)

#define WRITE_COUTNER_DATA_LEN_ERROR		0x601
#define WRITE_COUTNER_SECURITY_OUT_ERROR	0x602
#define WRITE_COUTNER_SECURITY_IN_ERROR		0x603
#define WRITE_DATA_LEN_ERROR			0x604
#define WRITE_DATA_SECURITY_OUT_ERROR		0x605
#define WRITE_DATA_RESULT_SECURITY_OUT_ERROR	0x606
#define WRITE_DATA_SECURITY_IN_ERROR		0x607
#define READ_LEN_ERROR				0x608
#define READ_DATA_SECURITY_OUT_ERROR		0x609
#define READ_DATA_SECURITY_IN_ERROR		0x60A
#define RPMB_FAIL_SUSPEND_STATUS		0x60C

#define RPMB_IN_PROGRESS		0xDCDC
#define RPMB_PASSED			0xBABA

#define SRPMB_CMD_IN			7
#define SRPMB_CMD_OUT			8

/* Layout shared with the secure world. */
struct srpmb_req {
	u32 cmd;
	volatile u32 status_flag;
	u32 type;
	u32 data_len;
	u32 inlen;
	u32 outlen;
	u8 rpmb_data[];
};

/* RPMB frame (JESD220): result at 508, request/response type at 510, BE. */
#define RPMB_FRAME_RESULT_OFF	508
#define RPMB_FRAME_REQRESP_OFF	510

struct srpmb_ctx {
	struct device *dev;
	int irq;
	struct srpmb_req *req;
	dma_addr_t phys;
	struct work_struct work;
	struct delayed_work attach_work;
	struct workqueue_struct *wq;
	struct notifier_block pm_nb;
	struct wakeup_source *ws;
	spinlock_t lock;
	struct scsi_device *sdev;
	unsigned long hwirq;
	int attach_tries;
};

static void srpmb_set_status(struct srpmb_ctx *ctx, int status)
{
	unsigned long flags;

	spin_lock_irqsave(&ctx->lock, flags);
	ctx->req->status_flag = status;
	spin_unlock_irqrestore(&ctx->lock, flags);
}

/* Send one SECURITY PROTOCOL IN/OUT to the RPMB well-known LU. */
static int srpmb_scsi_xfer(struct srpmb_ctx *ctx, bool out, unsigned int len)
{
	struct srpmb_req *req = ctx->req;
	u8 cdb[12] = {};
	struct scsi_sense_hdr sshdr = {};
	/* The RPMB LU reports a pending power-on/reset UA once; retry past it. */
	struct scsi_failure ua_failure[] = {
		{
			.sense_key = UNIT_ATTENTION,
			.asc = SCMD_FAILURE_ASC_ANY,
			.ascq = SCMD_FAILURE_ASCQ_ANY,
			.allowed = 3,
			.result = SAM_STAT_CHECK_CONDITION,
		},
		{}
	};
	struct scsi_failures failures = {
		.failure_definitions = ua_failure,
	};
	struct scsi_exec_args args = { .sshdr = &sshdr, .failures = &failures };
	void *buf;
	int ret;

	if (!len || len > MAX_BUFFLEN)
		return -EINVAL;

	buf = kzalloc(len, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	cdb[0] = out ? SECURITY_PROTOCOL_OUT : SECURITY_PROTOCOL_IN;
	cdb[1] = SECU_PROT_UFS;
	put_unaligned_be16(SECU_PROT_SPEC_CERT_DATA, &cdb[2]);
	put_unaligned_be32(len, &cdb[6]);

	if (out)
		memcpy(buf, req->rpmb_data, len);

	ret = scsi_execute_cmd(ctx->sdev, cdb,
			       out ? REQ_OP_DRV_OUT : REQ_OP_DRV_IN,
			       buf, len, 30 * HZ, 5, &args);

	if (ret)
		dev_err(ctx->dev,
			"SECURITY PROTOCOL %s len %u -> %d sense %x/%x/%x\n",
			out ? "OUT" : "IN", len, ret, sshdr.sense_key,
			sshdr.asc, sshdr.ascq);
	else if (!out)
		memcpy(req->rpmb_data, buf, len);

	kfree(buf);
	return ret;
}

static void srpmb_worker(struct work_struct *work)
{
	struct srpmb_ctx *ctx = container_of(work, struct srpmb_ctx, work);
	struct srpmb_req *req = ctx->req;
	u16 result;
	int ret;

	__pm_stay_awake(ctx->ws);
	dev_info(ctx->dev, "request type %u len %u\n", req->type, req->data_len);

	switch (req->type) {
	case GET_WRITE_COUNTER:
		if (req->data_len != RPMB_PACKET_SIZE) {
			srpmb_set_status(ctx, WRITE_COUTNER_DATA_LEN_ERROR);
			break;
		}
		ret = srpmb_scsi_xfer(ctx, true, RPMB_PACKET_SIZE);
		if (ret) {
			dev_err(ctx->dev, "write counter OUT failed: %d\n", ret);
			srpmb_set_status(ctx, WRITE_COUTNER_SECURITY_OUT_ERROR);
			break;
		}
		memset(req->rpmb_data, 0, req->data_len);
		ret = srpmb_scsi_xfer(ctx, false, req->data_len);
		if (ret) {
			dev_err(ctx->dev, "write counter IN failed: %d\n", ret);
			srpmb_set_status(ctx, WRITE_COUTNER_SECURITY_IN_ERROR);
			break;
		}
		srpmb_set_status(ctx, RPMB_PASSED);
		break;

	case WRITE_DATA:
		if (req->data_len < RPMB_PACKET_SIZE ||
		    req->data_len > RPMB_PACKET_SIZE * 64) {
			srpmb_set_status(ctx, WRITE_DATA_LEN_ERROR);
			break;
		}
		ret = srpmb_scsi_xfer(ctx, true, req->data_len);
		if (ret) {
			dev_err(ctx->dev, "write OUT failed: %d\n", ret);
			srpmb_set_status(ctx, WRITE_DATA_SECURITY_OUT_ERROR);
			break;
		}
		/* Ask for the result of the write. */
		memset(req->rpmb_data, 0, req->data_len);
		put_unaligned_be16(RESULT_READ_REQ,
				   &req->rpmb_data[RPMB_FRAME_REQRESP_OFF]);
		ret = srpmb_scsi_xfer(ctx, true, RPMB_PACKET_SIZE);
		if (ret) {
			dev_err(ctx->dev, "write result OUT failed: %d\n", ret);
			srpmb_set_status(ctx, WRITE_DATA_RESULT_SECURITY_OUT_ERROR);
			break;
		}
		memset(req->rpmb_data, 0, req->data_len);
		ret = srpmb_scsi_xfer(ctx, false, RPMB_PACKET_SIZE);
		if (ret) {
			dev_err(ctx->dev, "write result IN failed: %d\n", ret);
			srpmb_set_status(ctx, WRITE_DATA_SECURITY_IN_ERROR);
			break;
		}
		result = get_unaligned_be16(&req->rpmb_data[RPMB_FRAME_RESULT_OFF]);
		if (!result) {
			srpmb_set_status(ctx, RPMB_PASSED);
		} else {
			srpmb_set_status(ctx, result);
			dev_err(ctx->dev, "write result 0x%x\n", result);
		}
		break;

	case READ_DATA:
		if (req->data_len < RPMB_PACKET_SIZE ||
		    req->data_len > RPMB_PACKET_SIZE * 64) {
			srpmb_set_status(ctx, READ_LEN_ERROR);
			break;
		}
		ret = srpmb_scsi_xfer(ctx, true, RPMB_PACKET_SIZE);
		if (ret) {
			dev_err(ctx->dev, "read OUT failed: %d\n", ret);
			srpmb_set_status(ctx, READ_DATA_SECURITY_OUT_ERROR);
			break;
		}
		memset(req->rpmb_data, 0, req->data_len);
		ret = srpmb_scsi_xfer(ctx, false, req->data_len);
		if (ret) {
			dev_err(ctx->dev, "read IN failed: %d\n", ret);
			srpmb_set_status(ctx, READ_DATA_SECURITY_IN_ERROR);
			break;
		}
		srpmb_set_status(ctx, RPMB_PASSED);
		break;

	default:
		dev_err(ctx->dev, "invalid request type %u\n", req->type);
	}

	dev_info(ctx->dev, "request type %u done, status 0x%x\n", req->type,
		 req->status_flag);
	__pm_relax(ctx->ws);
}

static irqreturn_t srpmb_irq(int irq, void *arg)
{
	struct srpmb_ctx *ctx = arg;

	srpmb_set_status(ctx, RPMB_IN_PROGRESS);
	queue_work(ctx->wq, &ctx->work);
	return IRQ_HANDLED;
}

static int srpmb_pm_notify(struct notifier_block *nb, unsigned long event,
			   void *unused)
{
	struct srpmb_ctx *ctx = container_of(nb, struct srpmb_ctx, pm_nb);

	switch (event) {
	case PM_HIBERNATION_PREPARE:
	case PM_SUSPEND_PREPARE:
	case PM_RESTORE_PREPARE:
		flush_workqueue(ctx->wq);
		srpmb_set_status(ctx, RPMB_FAIL_SUSPEND_STATUS);
		break;
	case PM_POST_SUSPEND:
	case PM_POST_HIBERNATION:
	case PM_POST_RESTORE:
		srpmb_set_status(ctx, 0);
		break;
	}
	return 0;
}

/*
 * The UFS host is probed independently; wait until its RPMB well-known LU
 * exists, then hand the shared buffer to the secure world.
 */
static void srpmb_attach(struct work_struct *work)
{
	struct srpmb_ctx *ctx = container_of(to_delayed_work(work),
					     struct srpmb_ctx, attach_work);
	struct arm_smccc_res res;
	struct Scsi_Host *shost;
	struct ufs_hba *hba;

	shost = scsi_host_lookup(0);
	if (shost) {
		hba = shost_priv(shost);
		if (hba->ufs_rpmb_wlun &&
		    scsi_device_get(hba->ufs_rpmb_wlun) == 0) {
			ctx->sdev = hba->ufs_rpmb_wlun;
			scsi_host_put(shost);
			goto attach;
		}
		scsi_host_put(shost);
	}

	if (++ctx->attach_tries > 600) {
		dev_err(ctx->dev, "UFS RPMB LU never appeared\n");
		return;
	}
	schedule_delayed_work(&ctx->attach_work, msecs_to_jiffies(100));
	return;

attach:
	arm_smccc_smc(SMC_SRPMB_WSM, ctx->phys, ctx->hwirq, 0, 0, 0, 0, 0, &res);
	if (res.a0)
		dev_err(ctx->dev, "WSM registration SMC failed: %lx\n", res.a0);
	else
		dev_info(ctx->dev, "attached to UFS RPMB LU after %d ms\n",
			 ctx->attach_tries * 100);
}

static int srpmb_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct irq_data *irqd;
	struct srpmb_ctx *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;
	ctx->dev = dev;
	spin_lock_init(&ctx->lock);
	INIT_WORK(&ctx->work, srpmb_worker);
	INIT_DELAYED_WORK(&ctx->attach_work, srpmb_attach);

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (ret)
		return ret;

	ctx->req = dmam_alloc_coherent(dev, sizeof(*ctx->req) + RPMB_BUF_MAX_SIZE,
				       &ctx->phys, GFP_KERNEL);
	if (!ctx->req)
		return -ENOMEM;

	ctx->irq = platform_get_irq(pdev, 0);
	if (ctx->irq < 0)
		return ctx->irq;
	irqd = irq_get_irq_data(ctx->irq);
	if (!irqd)
		return -EINVAL;
	ctx->hwirq = irqd_to_hwirq(irqd);

	ctx->ws = wakeup_source_register(dev, "srpmb");
	if (!ctx->ws)
		return -ENOMEM;

	ctx->wq = alloc_workqueue("srpmb_wq",
				  WQ_MEM_RECLAIM | WQ_UNBOUND | WQ_HIGHPRI, 1);
	if (!ctx->wq)
		return -ENOMEM;

	ret = devm_request_irq(dev, ctx->irq, srpmb_irq, IRQF_TRIGGER_RISING,
			       dev_name(dev), ctx);
	if (ret) {
		dev_err(dev, "request_irq failed: %d\n", ret);
		return ret;
	}

	ctx->pm_nb.notifier_call = srpmb_pm_notify;
	register_pm_notifier(&ctx->pm_nb);

	dev_info(dev, "WSM at %pad, hwirq %lu\n", &ctx->phys, ctx->hwirq);
	schedule_delayed_work(&ctx->attach_work, 0);
	return 0;
}

static const struct of_device_id srpmb_of_match[] = {
	{ .compatible = "samsung,ufs-srpmb" },
	{ }
};

static struct platform_driver srpmb_driver = {
	.probe = srpmb_probe,
	.driver = {
		.name = "exynos-ufs-srpmb",
		.of_match_table = srpmb_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(srpmb_driver);
