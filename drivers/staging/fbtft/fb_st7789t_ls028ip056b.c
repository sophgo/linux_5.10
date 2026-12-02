// SPDX-License-Identifier: GPL-2.0+
/*
 * FB driver for the ST7789T + LS028IP056B SPI LCD panel
 *
 * Initialization sequence ported from the panel vendor's
 * 2.8-initial.txt bringup sequence (240x320, RGB565).
 */

#include <linux/delay.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "fbtft.h"

#define DRVNAME "fb_st7789t_ls028ip056b"

/*
 * init_display() - send the panel init sequence
 *
 * HW reset -> sleep out -> register setup -> display on -> window.
 */
static int init_display(struct fbtft_par *par)
{
	par->fbtftops.reset(par); /* HW_Reset */
	msleep(120);

	write_reg(par, 0x11); /* sleep out */
	msleep(120);

	write_reg(par, 0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33); /* porch */
	write_reg(par, 0x35, 0x00); /* TE */
	write_reg(par, 0x36, 0x00); /* MADCTL */
	write_reg(par, 0x3A, 0x05); /* pixel format RGB565 */
	write_reg(par, 0xB7, 0x55); /* gate ctrl */
	write_reg(par, 0xBB, 0x1A); /* VCOM */
	write_reg(par, 0xC0, 0x2C);
	write_reg(par, 0xC2, 0x01);
	write_reg(par, 0xC3, 0x19);
	write_reg(par, 0xC6, 0x0F);
	write_reg(par, 0xD0, 0xA7);
	write_reg(par, 0xD0, 0xA4, 0xA1);
	write_reg(par, 0xD6, 0xA1);

	write_reg(par, 0xE0, 0xF0, 0x03, 0x09, 0x0B, 0x0A, 0x16, 0x2B,
		  0x33, 0x41, 0x38, 0x14, 0x14, 0x29, 0x2F); /* +gamma */
	write_reg(par, 0xE1, 0xF0, 0x04, 0x06, 0x09, 0x08, 0x04, 0x2B,
		  0x32, 0x41, 0x36, 0x12, 0x12, 0x2A, 0x30); /* -gamma */

	write_reg(par, 0x21); /* invert */
	write_reg(par, 0x29); /* display on */

	write_reg(par, 0x2A, 0x00, 0x00, 0x00, 0xEF); /* column 0..239 */
	write_reg(par, 0x2B, 0x00, 0x00, 0x01, 0x3F); /* row 0..319 */
	write_reg(par, 0x2C); /* memory write */

	return 0;
}

static int blank(struct fbtft_par *par, bool on)
{
	if (on)
		write_reg(par, 0x10); /* sleep in */
	else
		write_reg(par, 0x11); /* sleep out */
	return 0;
}

static struct fbtft_display display = {
	.regwidth = 8,
	.width = 240,
	.height = 320,
	.fbtftops = {
		.init_display = init_display,
		.blank = blank,
	},
};

FBTFT_REGISTER_DRIVER(DRVNAME, "sitronix,st7789t-ls028ip056b", &display);

MODULE_ALIAS("spi:" DRVNAME);
MODULE_ALIAS("platform:" DRVNAME);
MODULE_ALIAS("spi:st7789t-ls028ip056b");
MODULE_ALIAS("platform:st7789t-ls028ip056b");

MODULE_DESCRIPTION("FB driver for the ST7789T + LS028IP056B LCD panel");
MODULE_AUTHOR("song.yu");
MODULE_LICENSE("GPL");
