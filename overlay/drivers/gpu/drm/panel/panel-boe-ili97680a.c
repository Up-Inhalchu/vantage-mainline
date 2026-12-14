// SPDX-License-Identifier: GPL-2.0-only
/*
 * BOE ILI97680A 6.67" 1264x2780 command-mode MIPI-DSI panel
 *
 * Used on the Motorola Signature (vantage, SM8845 / Molokai).
 * The initialization sequence and timings come from the vendor device tree.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <drm/display/drm_dsc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <video/mipi_display.h>

struct boe_ili97680a {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct gpio_desc *reset_gpio;
	struct drm_dsc_config dsc;
};

static inline struct boe_ili97680a *to_boe_ili97680a(struct drm_panel *panel)
{
	return container_of(panel, struct boe_ili97680a, panel);
}

static void boe_ili97680a_reset(struct boe_ili97680a *boe)
{
	gpiod_set_value_cansleep(boe->reset_gpio, 1);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(boe->reset_gpio, 0);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(boe->reset_gpio, 1);
	usleep_range(10000, 11000);
}

/* Vendor "on" sequence (214 commands) */
static void boe_ili97680a_init_sequence(struct boe_ili97680a *boe)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = boe->dsi };

		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x4d, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x4f);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa1, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa2, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa3, 0xa4);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa4, 0x0a);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa5, 0x48);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x71);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x00, 0x80, 0x0a, 0xf3, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86, 0x00, 0x66, 0x09, 0x8f, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x87, 0x00, 0x60, 0x09, 0x36, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x88, 0x00, 0x53, 0x08, 0x84, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x89, 0x00, 0x46, 0x07, 0xd2, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a, 0x00, 0x80, 0x18, 0xb3, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b, 0x00, 0x66, 0x17, 0xc2, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8c, 0x00, 0x60, 0x17, 0x86, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8d, 0x00, 0x53, 0x17, 0x0e, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8e, 0x00, 0x46, 0x16, 0x95, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8f, 0x00, 0x80, 0x26, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x90, 0x00, 0x66, 0x25, 0x99, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x91, 0x00, 0x60, 0x25, 0x80, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x92, 0x00, 0x53, 0x25, 0x4c, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x93, 0x00, 0x46, 0x25, 0x19, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x94, 0x00, 0x80, 0x04, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x95, 0x00, 0x66, 0x04, 0x00, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x96, 0x00, 0x60, 0x04, 0x00, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x97, 0x00, 0x53, 0x04, 0x00, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x98, 0x00, 0x46, 0x04, 0x00, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x99, 0x0c, 0x19, 0x00, 0x80, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9a, 0x0a, 0x7b, 0x00, 0x66, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9b, 0x0a, 0x13, 0x00, 0x60, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9c, 0x09, 0x43, 0x00, 0x53, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9d, 0x08, 0x74, 0x00, 0x46, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9e, 0x04, 0x00, 0x0a, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa3, 0x04, 0x00, 0x16, 0x80, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa4, 0x04, 0x00, 0x16, 0x00, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb2, 0x19, 0xec, 0x00, 0x80, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb3, 0x18, 0xbd, 0x00, 0x66, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb4, 0x18, 0x71, 0x00, 0x60, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb5, 0x17, 0xda, 0x00, 0x53, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xb6, 0x17, 0x42, 0x00, 0x46, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcb, 0x25, 0xb9, 0x00, 0x80, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcc, 0x25, 0x61, 0x00, 0x66, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcd, 0x25, 0x4b, 0x00, 0x60, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xce, 0x25, 0x1f, 0x00, 0x53, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcf, 0x24, 0xf2, 0x00, 0x46, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe4, 0x04, 0x00, 0x00, 0x80, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe5, 0x04, 0x00, 0x00, 0x66, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe6, 0x04, 0x00, 0x00, 0x60, 0x14, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe7, 0x04, 0x00, 0x00, 0x53, 0x24, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe8, 0x04, 0x00, 0x00, 0x46, 0x04, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x49);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe0, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x5b);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc8, 0x03, 0x06, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc9, 0x04, 0x07, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xca, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcb, 0x06, 0x07, 0x03);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcc, 0x01, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcd, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xce, 0x09, 0x09, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcf, 0x03, 0x02, 0x02);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd0, 0x02, 0x01, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd1, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd2, 0x16, 0x12, 0x13);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd3, 0x09, 0x07, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd4, 0x07, 0x06, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd5, 0x03, 0x03, 0x02);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd6, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd7, 0x19, 0x15, 0x16);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd8, 0x0b, 0x08, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd9, 0x09, 0x07, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xda, 0x04, 0x04, 0x03);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xdb, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xdc, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xdd, 0x24, 0x21, 0x1f);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xde, 0x13, 0x10, 0x0d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xdf, 0x10, 0x0e, 0x0c);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe0, 0x09, 0x09, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe1, 0x01, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe2, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe3, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe4, 0x2e, 0x2b, 0x26);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe5, 0x1b, 0x17, 0x12);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe6, 0x18, 0x15, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe7, 0x0e, 0x0f, 0x09);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe8, 0x04, 0x04, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe9, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xea, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xeb, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x5c);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x80, 0x02, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81, 0x02, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x82, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83, 0x04, 0x04, 0x02);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x84, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86, 0x08, 0x07, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x87, 0x02, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x88, 0x01, 0x01, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x89, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a, 0x13, 0x11, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b, 0x07, 0x07, 0x05);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8c, 0x06, 0x06, 0x04);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8d, 0x01, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8e, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8f, 0x16, 0x14, 0x12);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x90, 0x09, 0x08, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x91, 0x07, 0x07, 0x04);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x92, 0x02, 0x02, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x93, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x94, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x95, 0x30, 0x2c, 0x18);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x96, 0x0e, 0x0d, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x97, 0x0b, 0x0b, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x98, 0x05, 0x05, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x99, 0x01, 0x01, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9a, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9b, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9c, 0x45, 0x33, 0x1d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9d, 0x12, 0x11, 0x09);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9e, 0x0f, 0x0f, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x9f, 0x07, 0x08, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa0, 0x01, 0x01, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa1, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa2, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa3, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xce, 0x10, 0x18, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcf, 0x10, 0x18, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc6, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd2, 0x05);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xed, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x45, 0xff);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xee, 0xff, 0xfd, 0xff, 0xfd, 0xf9, 0xfa, 0xbe, 0x76);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x03);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x90, 0x01, 0x80, 0x23);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe0, 0x22);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x09);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa1, 0x03);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x1e);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc1, 0x70);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x05);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x84, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x1c);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xe1, 0x10, 0x80, 0x9a, 0x65, 0x59, 0x54, 0x69, 0x95, 0x56, 0x6a, 0x55, 0x99, 0x9a, 0x55, 0x55, 0x25, 0x58, 0x55, 0x66, 0xa2);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x20);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd5, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbc, 0x06);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x02);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xab, 0xaf, 0x86);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x4b);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xee, 0x10);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x03);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbd, 0xd1);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xbb, 0x29);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x1c);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xd3, 0x43);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xc8, 0x62);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x21);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa4, 0x38);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x23);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x15);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xfb, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x5e, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x60, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x61, 0x08);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x35);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x53, 0x20);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x51, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x24);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x85, 0x31);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x89, 0x31);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x2d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xce, 0x55);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x53, 0x20);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x60, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x24);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x2d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x98, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xcd, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xf2, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x53);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86, 0x3d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x07);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8a, 0x01);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x8b, 0x21, 0xe0);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0xab, 0x30, 0x80, 0x0a, 0xdc, 0x04, 0xf0, 0x00, 0x14, 0x02, 0x78, 0x02, 0x78, 0x02, 0x00, 0x02, 0x57, 0x00, 0x20, 0x01, 0xf8, 0x00, 0x08, 0x00, 0x0d, 0x05, 0x7a, 0x04, 0x4f, 0x18, 0x00, 0x10, 0xe0, 0x07, 0x10, 0x20, 0x00, 0x06, 0x0f, 0x0f, 0x33, 0x0e, 0x1c, 0x2a, 0x38, 0x46, 0x54, 0x62, 0x69, 0x70, 0x77, 0x79, 0x7b, 0x7d, 0x7e, 0x02, 0x02, 0x22, 0x00, 0x2a, 0x40, 0x2a, 0xbe, 0x3a, 0xfc, 0x3a, 0xfa, 0x3a, 0xf8, 0x3b, 0x38, 0x3b, 0x78, 0x3b, 0xb6, 0x4b, 0xb6, 0x4b, 0xf4, 0x4b, 0xf4, 0x6c, 0x34, 0x84, 0x74, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x11);
		mipi_dsi_msleep(&dsi_ctx, 120);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x53);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x86, 0x3d);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x51);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa1, 0xac, 0xac, 0xac, 0xac, 0x22, 0x22);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa2, 0xac, 0xa5, 0xa5, 0xa5, 0x22, 0x22);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xa3, 0xa5, 0x98, 0x98, 0x98, 0x22, 0x22);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x52);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x81, 0xe2, 0x94, 0x77, 0x77, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x82, 0x77, 0x76, 0x76, 0x76, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x83, 0x76, 0x6e, 0x6e, 0x6e, 0x00, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x29);
		mipi_dsi_msleep(&dsi_ctx, 20);
}

static void boe_ili97680a_off_sequence(struct boe_ili97680a *boe)
{
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = boe->dsi };

		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0xff, 0x5a, 0xa5, 0x00);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x28);
		mipi_dsi_msleep(&dsi_ctx, 20);
		mipi_dsi_dcs_write_seq_multi(&dsi_ctx, 0x10);
		mipi_dsi_msleep(&dsi_ctx, 190);
}

static int boe_ili97680a_prepare(struct drm_panel *panel)
{
	struct boe_ili97680a *boe = to_boe_ili97680a(panel);
	int ret;

	if (boe->reset_gpio)
		boe_ili97680a_reset(boe);

	ret = mipi_dsi_dcs_exit_sleep_mode(boe->dsi);
	if (ret < 0)
		return ret;

	msleep(120);
	boe_ili97680a_init_sequence(boe);
	msleep(20);

	return 0;
}

static int boe_ili97680a_enable(struct drm_panel *panel)
{
	struct boe_ili97680a *boe = to_boe_ili97680a(panel);

	/* The vendor init sequence already ends with display on (0x29). */
	backlight_enable(boe->panel.backlight);

	return 0;
}

static int boe_ili97680a_disable(struct drm_panel *panel)
{
	struct boe_ili97680a *boe = to_boe_ili97680a(panel);

	backlight_disable(boe->panel.backlight);
	boe_ili97680a_off_sequence(boe);

	return 0;
}

static int boe_ili97680a_unprepare(struct drm_panel *panel)
{
	struct boe_ili97680a *boe = to_boe_ili97680a(panel);

	gpiod_set_value_cansleep(boe->reset_gpio, 0);

	return 0;
}

static const struct drm_display_mode boe_ili97680a_modes[] = {
	{ /* 60 Hz, preferred */
		.clock = 232231,
		.hdisplay = 1264, .hsync_start = 1264 + 31,
		.hsync_end = 1264 + 31 + 16, .htotal = 1264 + 31 + 16 + 32,
		.vdisplay = 2780, .vsync_start = 2780 + 58,
		.vsync_end = 2780 + 58 + 2, .vtotal = 2780 + 58 + 2 + 42,
		.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
	},
	{ /* 120 Hz */
		.clock = 464463,
		.hdisplay = 1264, .hsync_start = 1264 + 31,
		.hsync_end = 1264 + 31 + 16, .htotal = 1264 + 31 + 16 + 32,
		.vdisplay = 2780, .vsync_start = 2780 + 58,
		.vsync_end = 2780 + 58 + 2, .vtotal = 2780 + 58 + 2 + 42,
		.type = DRM_MODE_TYPE_DRIVER,
	},
	{ /* 90 Hz */
		.clock = 348347,
		.hdisplay = 1264, .hsync_start = 1264 + 31,
		.hsync_end = 1264 + 31 + 16, .htotal = 1264 + 31 + 16 + 32,
		.vdisplay = 2780, .vsync_start = 2780 + 58,
		.vsync_end = 2780 + 58 + 2, .vtotal = 2780 + 58 + 2 + 42,
		.type = DRM_MODE_TYPE_DRIVER,
	},
	{ /* 30 Hz */
		.clock = 116116,
		.hdisplay = 1264, .hsync_start = 1264 + 31,
		.hsync_end = 1264 + 31 + 16, .htotal = 1264 + 31 + 16 + 32,
		.vdisplay = 2780, .vsync_start = 2780 + 58,
		.vsync_end = 2780 + 58 + 2, .vtotal = 2780 + 58 + 2 + 42,
		.type = DRM_MODE_TYPE_DRIVER,
	},
	{ /* 24 Hz */
		.clock = 92893,
		.hdisplay = 1264, .hsync_start = 1264 + 31,
		.hsync_end = 1264 + 31 + 16, .htotal = 1264 + 31 + 16 + 32,
		.vdisplay = 2780, .vsync_start = 2780 + 58,
		.vsync_end = 2780 + 58 + 2, .vtotal = 2780 + 58 + 2 + 42,
		.type = DRM_MODE_TYPE_DRIVER,
	},
};

static int boe_ili97680a_get_modes(struct drm_panel *panel,
				   struct drm_connector *connector)
{
	struct boe_ili97680a *boe = to_boe_ili97680a(panel);
	struct device *dev = &boe->dsi->dev;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(boe_ili97680a_modes); i++) {
		const struct drm_display_mode *m = &boe_ili97680a_modes[i];
		struct drm_display_mode *mode;

		mode = drm_mode_duplicate(connector->dev, m);
		if (!mode) {
			dev_err(dev, "failed to add mode %ux%u@%u\n",
				m->hdisplay, m->vdisplay,
				drm_mode_vrefresh(m));
			return -ENOMEM;
		}
		drm_mode_probed_add(connector, mode);
	}

	connector->display_info.width_mm = 70;
	connector->display_info.height_mm = 155;

	return ARRAY_SIZE(boe_ili97680a_modes);
}

static const struct drm_panel_funcs boe_ili97680a_panel_funcs = {
	.prepare = boe_ili97680a_prepare,
	.enable = boe_ili97680a_enable,
	.disable = boe_ili97680a_disable,
	.unprepare = boe_ili97680a_unprepare,
	.get_modes = boe_ili97680a_get_modes,
};

static int boe_ili97680a_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);

	return mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
}

static const struct backlight_ops boe_ili97680a_bl_ops = {
	.update_status = boe_ili97680a_bl_update_status,
};

static struct backlight_device *
boe_ili97680a_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = 2047,
		.max_brightness = 4095,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &boe_ili97680a_bl_ops, &props);
}

static int boe_ili97680a_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct boe_ili97680a *boe;
	int ret;

	boe = devm_drm_panel_alloc(dev, struct boe_ili97680a, panel,
				   &boe_ili97680a_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(boe))
		return PTR_ERR(boe);

	boe->dsc.dsc_version_major = 1;
	boe->dsc.dsc_version_minor = 2;
	boe->dsc.slice_height = 20;
	boe->dsc.slice_width = 632;
	boe->dsc.slice_count = 2;
	/* The vendor DSC config is 10 bits per component, 8 bits per pixel. */
	boe->dsc.bits_per_component = 10;
	boe->dsc.bits_per_pixel = 8 << 4;
	boe->dsc.block_pred_enable = true;
	boe->dsc.pic_width = 1264;
	boe->dsc.pic_height = 2780;
	boe->dsc.rc_buf_thresh[0] = 14;
	boe->dsc.rc_buf_thresh[1] = 28;
	boe->dsc.rc_buf_thresh[2] = 42;
	boe->dsc.rc_buf_thresh[3] = 56;
	boe->dsc.rc_buf_thresh[4] = 70;
	boe->dsc.rc_buf_thresh[5] = 84;
	boe->dsc.rc_buf_thresh[6] = 98;
	boe->dsc.rc_buf_thresh[7] = 105;
	boe->dsc.rc_buf_thresh[8] = 112;
	boe->dsc.rc_buf_thresh[9] = 119;
	boe->dsc.rc_buf_thresh[10] = 121;
	boe->dsc.rc_buf_thresh[11] = 123;
	boe->dsc.rc_buf_thresh[12] = 125;
	boe->dsc.rc_buf_thresh[13] = 126;
	boe->dsc.rc_model_size = DSC_RC_MODEL_SIZE_CONST;
	boe->dsc.rc_edge_factor = DSC_RC_EDGE_FACTOR_CONST;
	boe->dsc.rc_tgt_offset_high = DSC_RC_TGT_OFFSET_HI_CONST;
	boe->dsc.rc_tgt_offset_low = DSC_RC_TGT_OFFSET_LO_CONST;
	boe->dsc.mux_word_size = DSC_MUX_WORD_SIZE_8_10_BPC;
	boe->dsc.line_buf_depth = 9;
	boe->dsc.first_line_bpg_offset = 12;
	boe->dsc.initial_xmit_delay = 512;
	boe->dsc.initial_offset = 6144;
	boe->dsc.rc_quant_incr_limit0 = 15;
	boe->dsc.rc_quant_incr_limit1 = 15;
	boe->dsc.slice_chunk_size = 632;
	boe->dsc.initial_dec_delay = 526;
	boe->dsc.final_offset = 4336;
	boe->dsc.scale_increment_interval = 18;
	boe->dsc.scale_decrement_interval = 7;
	boe->dsc.initial_scale_value = 32;
	boe->dsc.nfl_bpg_offset = 352;
	boe->dsc.slice_bpg_offset = 4;
	boe->dsc.second_line_bpg_offset = 12;
	boe->dsc.nsl_bpg_offset = 3755;
	boe->dsc.second_line_offset_adj = 0;

	boe->reset_gpio = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_LOW);
	boe->dsi = dsi;
	boe->panel.prepare_prev_first = true;

	ret = drm_panel_of_backlight(&boe->panel);
	if (ret)
		return ret;

	if (!boe->panel.backlight) {
		struct backlight_device *bl = boe_ili97680a_create_backlight(dsi);

		if (IS_ERR(bl))
			return PTR_ERR(bl);
		boe->panel.backlight = bl;
	}

	ret = devm_drm_panel_add(dev, &boe->panel);
	if (ret)
		return ret;

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_CLOCK_NON_CONTINUOUS;

	dsi->dsc = &boe->dsc;

	mipi_dsi_set_drvdata(dsi, boe);

	return devm_mipi_dsi_attach(dev, dsi);
}

static const struct of_device_id boe_ili97680a_of_match[] = {
	{ .compatible = "motorola,vantage-ili97680a" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, boe_ili97680a_of_match);

static struct mipi_dsi_driver boe_ili97680a_driver = {
	.probe = boe_ili97680a_probe,
	.driver = {
		.name = "panel-boe-ili97680a",
		.of_match_table = boe_ili97680a_of_match,
	},
};
module_mipi_dsi_driver(boe_ili97680a_driver);

MODULE_DESCRIPTION("BOE ILI97680A MIPI-DSI panel");
MODULE_LICENSE("GPL");
