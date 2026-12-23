/* SPDX-License-Identifier: GPL-2.0 */
/* Between the BCM477x SPI transport and its sensor hub channel */
#ifndef _BCM477X_HUB_H
#define _BCM477X_HUB_H

#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/types.h>

/* The longest message the chip sends, and the same with every byte escaped */
#define BCM477X_FRAME_MSG	2112
#define BCM477X_FRAME_RAW	(2 * BCM477X_FRAME_MSG + 4)

enum bcm477x_frame_state {
	FRAME_OUTSIDE,
	FRAME_START,		/* escape seen outside a frame */
	FRAME_INSIDE,
	FRAME_ESCAPE,		/* escape seen inside a frame */
};

struct bcm477x_deframer {
	enum bcm477x_frame_state state;
	size_t raw_len;		/* bytes of the current frame as received */
	size_t msg_len;		/* the same without framing and escapes */
	u8 raw[BCM477X_FRAME_RAW];
	u8 msg[BCM477X_FRAME_MSG];
};

typedef void (*bcm477x_forward_t)(void *ctx, const u8 *data, size_t len);

void bcm477x_hub_rx(struct bcm477x_deframer *d, const u8 *data, size_t len,
		    bcm477x_forward_t forward, void *ctx);

void bcm477x_hub_attach(void *ctx, void (*send_control)(void *ctx, const char *msg),
			void (*reset)(void *ctx));
void bcm477x_hub_control(const char *msg);
ssize_t bcm477x_hub_read(char __user *buf, size_t count);
__poll_t bcm477x_hub_poll(struct file *file, poll_table *wait);

#endif
