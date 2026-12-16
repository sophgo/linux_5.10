// SPDX-License-Identifier: GPL-2.0
/*
 * CVITEK cv186x thermal driver
 *
 * Copyright 2023 CVITEK Inc.
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/thermal.h>
#include <linux/types.h>

#define tempsen_top_tempsen_version                       0x0
#define tempsen_top_tempsen_ctrl                          0x4
#define tempsen_top_tempsen_status                        0x8
#define tempsen_top_tempsen_set                           0xc
#define tempsen_top_tempsen_intr_en                       0x10
#define tempsen_top_tempsen_intr_clr                      0x14
#define tempsen_top_tempsen_intr_sta                      0x18
#define tempsen_top_tempsen_intr_raw                      0x1c
#define tempsen_top_tempsen_ch0_result                    0x20
#define tempsen_top_tempsen_ch1_result                    0x24
#define tempsen_top_tempsen_ch2_result                    0x28
#define tempsen_top_tempsen_ch3_result                    0x2c
#define tempsen_top_tempsen_ddr_temp_ctrl                 0x30
#define tempsen_top_tempsen_ddr_temp_th                   0x34
#define tempsen_top_tempsen_ch0_temp_th                   0x40
#define tempsen_top_tempsen_ch1_temp_th                   0x44
#define tempsen_top_tempsen_ch2_temp_th                   0x48
#define tempsen_top_tempsen_ch3_temp_th                   0x4c
#define tempsen_top_Overheat_th                           0x60
#define tempsen_top_tempsen_auto_cycle                    0x64
#define tempsen_top_tempsen_auto_prediv                   0x64
#define tempsen_top_tempsen_overheat_ctrl                 0x68
#define tempsen_top_tempsen_overheat_countdown            0x6c
#define tempsen_top_tempsen_ch0_temp_th_cnt               0x70
#define tempsen_top_tempsen_ch1_temp_th_cnt               0x74
#define tempsen_top_tempsen_ch2_temp_th_cnt               0x78
#define tempsen_top_tempsen_ch3_temp_th_cnt               0x7c
#define tempsen_top_tempsen_test_force                    0x80
#define tempsen_top_reg_ip_version                        0x0
#define tempsen_top_reg_ip_version_OFFSET                 0
#define tempsen_top_reg_ip_version_MASK                   0xffffffff
#define tempsen_top_reg_tempsen_en                        0x4
#define tempsen_top_reg_tempsen_en_OFFSET                 0
#define tempsen_top_reg_tempsen_en_MASK                   0x1
#define tempsen_top_reg_tempsen_sel                       0x4
#define tempsen_top_reg_tempsen_sel_OFFSET                4
#define tempsen_top_reg_tempsen_sel_MASK                  0xf0
#define tempsen_top_reg_tempsen_ovhl_cnt_to_irq           0x4
#define tempsen_top_reg_tempsen_ovhl_cnt_to_irq_OFFSET    16
#define tempsen_top_reg_tempsen_ovhl_cnt_to_irq_MASK      0xff0000
#define tempsen_top_reg_tempsen_udll_cnt_to_irq           0x4
#define tempsen_top_reg_tempsen_udll_cnt_to_irq_OFFSET    24
#define tempsen_top_reg_tempsen_udll_cnt_to_irq_MASK      0xff000000
#define tempsen_top_sta_tempsen_busy                      0x8
#define tempsen_top_sta_tempsen_busy_OFFSET               0
#define tempsen_top_sta_tempsen_busy_MASK                 0x1
#define tempsen_top_reg_tempsen_bgen                      0xc
#define tempsen_top_reg_tempsen_bgen_OFFSET               0
#define tempsen_top_reg_tempsen_bgen_MASK                 0x1
#define tempsen_top_reg_tempsen_chopen                    0xc
#define tempsen_top_reg_tempsen_chopen_OFFSET             1
#define tempsen_top_reg_tempsen_chopen_MASK               0x2
#define tempsen_top_reg_tempsen_choppol                   0xc
#define tempsen_top_reg_tempsen_choppol_OFFSET            2
#define tempsen_top_reg_tempsen_choppol_MASK              0x4
#define tempsen_top_reg_tempsen_clkpol                    0xc
#define tempsen_top_reg_tempsen_clkpol_OFFSET             3
#define tempsen_top_reg_tempsen_clkpol_MASK               0x8
#define tempsen_top_reg_tempsen_chopsel                   0xc
#define tempsen_top_reg_tempsen_chopsel_OFFSET            4
#define tempsen_top_reg_tempsen_chopsel_MASK              0x30
#define tempsen_top_reg_tempsen_accsel                    0xc
#define tempsen_top_reg_tempsen_accsel_OFFSET             6
#define tempsen_top_reg_tempsen_accsel_MASK               0xc0
#define tempsen_top_reg_tempsen_cyc_clkdiv                0xc
#define tempsen_top_reg_tempsen_cyc_clkdiv_OFFSET         8
#define tempsen_top_reg_tempsen_cyc_clkdiv_MASK           0xff00
#define tempsen_top_reg_tempsen_tsel                      0xc
#define tempsen_top_reg_tempsen_tsel_OFFSET               16
#define tempsen_top_reg_tempsen_tsel_MASK                 0x30000
#define tempsen_top_sta_tempsen_intr_en                   0x10
#define tempsen_top_sta_tempsen_intr_en_OFFSET            0
#define tempsen_top_sta_tempsen_intr_en_MASK              0xffffffff
#define tempsen_top_sta_tempsen_intr_clr                  0x14
#define tempsen_top_sta_tempsen_intr_clr_OFFSET           0
#define tempsen_top_sta_tempsen_intr_clr_MASK             0xffffffff
#define tempsen_top_sta_tempsen_intr_sta                  0x18
#define tempsen_top_sta_tempsen_intr_sta_OFFSET           0
#define tempsen_top_sta_tempsen_intr_sta_MASK             0xffffffff
#define tempsen_top_sta_tempsen_intr_raw                  0x1c
#define tempsen_top_sta_tempsen_intr_raw_OFFSET           0
#define tempsen_top_sta_tempsen_intr_raw_MASK             0xffffffff
#define tempsen_top_sta_tempsen_ch0_result                0x20
#define tempsen_top_sta_tempsen_ch0_result_OFFSET         0
#define tempsen_top_sta_tempsen_ch0_result_MASK           0x1fff
#define tempsen_top_sta_tempsen_ch0_max_result            0x20
#define tempsen_top_sta_tempsen_ch0_max_result_OFFSET     16
#define tempsen_top_sta_tempsen_ch0_max_result_MASK       0x1fff0000
#define tempsen_top_clr_tempsen_ch0_max_result            0x20
#define tempsen_top_clr_tempsen_ch0_max_result_OFFSET     31
#define tempsen_top_clr_tempsen_ch0_max_result_MASK       0x80000000
#define tempsen_top_sta_tempsen_ch1_result                0x24
#define tempsen_top_sta_tempsen_ch1_result_OFFSET         0
#define tempsen_top_sta_tempsen_ch1_result_MASK           0x1fff
#define tempsen_top_sta_tempsen_ch1_max_result            0x24
#define tempsen_top_sta_tempsen_ch1_max_result_OFFSET     16
#define tempsen_top_sta_tempsen_ch1_max_result_MASK       0x1fff0000
#define tempsen_top_clr_tempsen_ch1_max_result            0x24
#define tempsen_top_clr_tempsen_ch1_max_result_OFFSET     31
#define tempsen_top_clr_tempsen_ch1_max_result_MASK       0x80000000
#define tempsen_top_sta_tempsen_ch2_result                0x28
#define tempsen_top_sta_tempsen_ch2_result_OFFSET         0
#define tempsen_top_sta_tempsen_ch2_result_MASK           0x1fff
#define tempsen_top_sta_tempsen_ch2_max_result            0x28
#define tempsen_top_sta_tempsen_ch2_max_result_OFFSET     16
#define tempsen_top_sta_tempsen_ch2_max_result_MASK       0x1fff0000
#define tempsen_top_clr_tempsen_ch2_max_result            0x28
#define tempsen_top_clr_tempsen_ch2_max_result_OFFSET     31
#define tempsen_top_clr_tempsen_ch2_max_result_MASK       0x80000000
#define tempsen_top_sta_tempsen_ch3_result                0x2c
#define tempsen_top_sta_tempsen_ch3_result_OFFSET         0
#define tempsen_top_sta_tempsen_ch3_result_MASK           0x1fff
#define tempsen_top_sta_tempsen_ch3_max_result            0x2c
#define tempsen_top_sta_tempsen_ch3_max_result_OFFSET     16
#define tempsen_top_sta_tempsen_ch3_max_result_MASK       0x1fff0000
#define tempsen_top_clr_tempsen_ch3_max_result            0x2c
#define tempsen_top_clr_tempsen_ch3_max_result_OFFSET     31
#define tempsen_top_clr_tempsen_ch3_max_result_MASK       0x80000000
#define tempsen_top_reg_tempsen_ddr_out_en                0x30
#define tempsen_top_reg_tempsen_ddr_out_en_OFFSET         0
#define tempsen_top_reg_tempsen_ddr_out_en_MASK           0x1
#define tempsen_top_reg_tempsen_ddr_ow_en                 0x30
#define tempsen_top_reg_tempsen_ddr_ow_en_OFFSET          1
#define tempsen_top_reg_tempsen_ddr_ow_en_MASK            0x2
#define tempsen_top_reg_tempsen_ddr_ow_val                0x30
#define tempsen_top_reg_tempsen_ddr_ow_val_OFFSET         2
#define tempsen_top_reg_tempsen_ddr_ow_val_MASK           0x4
#define tempsen_top_sta_tempsen_ddr_high_temp_raw         0x30
#define tempsen_top_sta_tempsen_ddr_high_temp_raw_OFFSET  8
#define tempsen_top_sta_tempsen_ddr_high_temp_raw_MASK    0xf00
#define tempsen_top_sta_tempsen_ddr_high_temp_o           0x30
#define tempsen_top_sta_tempsen_ddr_high_temp_o_OFFSET    12
#define tempsen_top_sta_tempsen_ddr_high_temp_o_MASK      0xf000
#define tempsen_top_reg_tempsen_ddr_hi_th                 0x34
#define tempsen_top_reg_tempsen_ddr_hi_th_OFFSET          0
#define tempsen_top_reg_tempsen_ddr_hi_th_MASK            0x1fff
#define tempsen_top_reg_tempsen_ddr_lo_th                 0x34
#define tempsen_top_reg_tempsen_ddr_lo_th_OFFSET          16
#define tempsen_top_reg_tempsen_ddr_lo_th_MASK            0x1fff0000
#define tempsen_top_reg_tempsen_ch0_hi_th                 0x40
#define tempsen_top_reg_tempsen_ch0_hi_th_OFFSET          0
#define tempsen_top_reg_tempsen_ch0_hi_th_MASK            0x1fff
#define tempsen_top_reg_tempsen_ch0_lo_th                 0x40
#define tempsen_top_reg_tempsen_ch0_lo_th_OFFSET          16
#define tempsen_top_reg_tempsen_ch0_lo_th_MASK            0x1fff0000
#define tempsen_top_reg_tempsen_ch1_hi_th                 0x44
#define tempsen_top_reg_tempsen_ch1_hi_th_OFFSET          0
#define tempsen_top_reg_tempsen_ch1_hi_th_MASK            0x1fff
#define tempsen_top_reg_tempsen_ch1_lo_th                 0x44
#define tempsen_top_reg_tempsen_ch1_lo_th_OFFSET          16
#define tempsen_top_reg_tempsen_ch1_lo_th_MASK            0x1fff0000
#define tempsen_top_reg_tempsen_ch2_hi_th                 0x48
#define tempsen_top_reg_tempsen_ch2_hi_th_OFFSET          0
#define tempsen_top_reg_tempsen_ch2_hi_th_MASK            0x1fff
#define tempsen_top_reg_tempsen_ch2_lo_th                 0x48
#define tempsen_top_reg_tempsen_ch2_lo_th_OFFSET          16
#define tempsen_top_reg_tempsen_ch2_lo_th_MASK            0x1fff0000
#define tempsen_top_reg_tempsen_ch3_hi_th                 0x4c
#define tempsen_top_reg_tempsen_ch3_hi_th_OFFSET          0
#define tempsen_top_reg_tempsen_ch3_hi_th_MASK            0x1fff
#define tempsen_top_reg_tempsen_ch3_lo_th                 0x4c
#define tempsen_top_reg_tempsen_ch3_lo_th_OFFSET          16
#define tempsen_top_reg_tempsen_ch3_lo_th_MASK            0x1fff0000
#define tempsen_top_reg_tempsen_overheat_th               0x60
#define tempsen_top_reg_tempsen_overheat_th_OFFSET        0
#define tempsen_top_reg_tempsen_overheat_th_MASK          0x1fff
#define tempsen_top_reg_tempsen_auto_cycle                0x64
#define tempsen_top_reg_tempsen_auto_cycle_OFFSET         0
#define tempsen_top_reg_tempsen_auto_cycle_MASK           0xffffff
#define tempsen_top_reg_tempsen_auto_prediv               0x64
#define tempsen_top_reg_tempsen_auto_prediv_OFFSET        24
#define tempsen_top_reg_tempsen_auto_prediv_MASK          0xff000000
#define tempsen_top_reg_tempsen_overheat_cycle            0x68
#define tempsen_top_reg_tempsen_overheat_cycle_OFFSET     0
#define tempsen_top_reg_tempsen_overheat_cycle_MASK       0x3fffffff
#define tempsen_top_reg_overheat_reset_clr                0x68
#define tempsen_top_reg_overheat_reset_clr_OFFSET         30
#define tempsen_top_reg_overheat_reset_clr_MASK           0x40000000
#define tempsen_top_reg_overheat_reset_en                 0x68
#define tempsen_top_reg_overheat_reset_en_OFFSET          31
#define tempsen_top_reg_overheat_reset_en_MASK            0x80000000
#define tempsen_top_sta_tempsen_overheat_countdown        0x6c
#define tempsen_top_sta_tempsen_overheat_countdown_OFFSET 0
#define tempsen_top_sta_tempsen_overheat_countdown_MASK   0x3fffffff
#define tempsen_top_sta_overheat_reset                    0x6c
#define tempsen_top_sta_overheat_reset_OFFSET             31
#define tempsen_top_sta_overheat_reset_MASK               0x80000000
#define tempsen_top_sta_ch0_over_hi_temp_th_cnt           0x70
#define tempsen_top_sta_ch0_over_hi_temp_th_cnt_OFFSET    0
#define tempsen_top_sta_ch0_over_hi_temp_th_cnt_MASK      0xff
#define tempsen_top_sta_ch0_under_lo_temp_th_cnt          0x70
#define tempsen_top_sta_ch0_under_lo_temp_th_cnt_OFFSET   8
#define tempsen_top_sta_ch0_under_lo_temp_th_cnt_MASK     0xff00
#define tempsen_top_reg_ch0_temp_th_cnt_clr               0x70
#define tempsen_top_reg_ch0_temp_th_cnt_clr_OFFSET        16
#define tempsen_top_reg_ch0_temp_th_cnt_clr_MASK          0x10000
#define tempsen_top_sta_ch1_over_hi_temp_th_cnt           0x74
#define tempsen_top_sta_ch1_over_hi_temp_th_cnt_OFFSET    0
#define tempsen_top_sta_ch1_over_hi_temp_th_cnt_MASK      0xff
#define tempsen_top_sta_ch1_under_lo_temp_th_cnt          0x74
#define tempsen_top_sta_ch1_under_lo_temp_th_cnt_OFFSET   8
#define tempsen_top_sta_ch1_under_lo_temp_th_cnt_MASK     0xff00
#define tempsen_top_reg_ch1_temp_th_cnt_clr               0x74
#define tempsen_top_reg_ch1_temp_th_cnt_clr_OFFSET        16
#define tempsen_top_reg_ch1_temp_th_cnt_clr_MASK          0x10000
#define tempsen_top_sta_ch2_over_hi_temp_th_cnt           0x78
#define tempsen_top_sta_ch2_over_hi_temp_th_cnt_OFFSET    0
#define tempsen_top_sta_ch2_over_hi_temp_th_cnt_MASK      0xff
#define tempsen_top_sta_ch2_under_lo_temp_th_cnt          0x78
#define tempsen_top_sta_ch2_under_lo_temp_th_cnt_OFFSET   8
#define tempsen_top_sta_ch2_under_lo_temp_th_cnt_MASK     0xff00
#define tempsen_top_reg_ch2_temp_th_cnt_clr               0x78
#define tempsen_top_reg_ch2_temp_th_cnt_clr_OFFSET        16
#define tempsen_top_reg_ch2_temp_th_cnt_clr_MASK          0x10000
#define tempsen_top_sta_ch3_over_hi_temp_th_cnt           0x7c
#define tempsen_top_sta_ch3_over_hi_temp_th_cnt_OFFSET    0
#define tempsen_top_sta_ch3_over_hi_temp_th_cnt_MASK      0xff
#define tempsen_top_sta_ch3_under_lo_temp_th_cnt          0x7c
#define tempsen_top_sta_ch3_under_lo_temp_th_cnt_OFFSET   8
#define tempsen_top_sta_ch3_under_lo_temp_th_cnt_MASK     0xff00
#define tempsen_top_reg_ch3_temp_th_cnt_clr               0x7c
#define tempsen_top_reg_ch3_temp_th_cnt_clr_OFFSET        16
#define tempsen_top_reg_ch3_temp_th_cnt_clr_MASK          0x10000
#define tempsen_top_reg_tempsen_force_result              0x80
#define tempsen_top_reg_tempsen_force_result_OFFSET       0
#define tempsen_top_reg_tempsen_force_result_MASK         0x1fff
#define tempsen_top_reg_tempsen_force_valid               0x80
#define tempsen_top_reg_tempsen_force_valid_OFFSET        13
#define tempsen_top_reg_tempsen_force_valid_MASK          0x2000
#define tempsen_top_reg_tempsen_force_busy                0x80
#define tempsen_top_reg_tempsen_force_busy_OFFSET         14
#define tempsen_top_reg_tempsen_force_busy_MASK           0x4000
#define tempsen_top_reg_tempsen_force_en                  0x80
#define tempsen_top_reg_tempsen_force_en_OFFSET           15
#define tempsen_top_reg_tempsen_force_en_MASK             0x8000

#define RTC_EN_THM_SHDN 0x050260c4
#define HW_THM_SHDN_EN 0x05025008

#define TEMPSENSER_NUM 1
#define TEMPSEN_MASK(REG_NAME)   tempsen_top_##REG_NAME##_MASK
#define TEMPSEN_OFFSET(REG_NAME) tempsen_top_##REG_NAME##_OFFSET
#define TEMPSEN_SET(BASE_ADDR, REG_NAME, VAL)                             \
    clrsetbits(BASE_ADDR + tempsen_top_##REG_NAME,                        \
               TEMPSEN_MASK(REG_NAME), (VAL) << TEMPSEN_OFFSET(REG_NAME))
#define TEMPSEN_GET(BASE_ADDR, REG_NAME)                                  \
    ((readl(BASE_ADDR + tempsen_top_##REG_NAME) &                         \
      TEMPSEN_MASK(REG_NAME)) >>                                          \
     TEMPSEN_OFFSET(REG_NAME))

#define MAX(a, b, c) (a > b ? (a > c ? a : c) : (b > c ? b : c))

static void __maybe_unused clrsetbits(void __iomem *reg, u32 clrval,
                                      u32 setval)
{
    u32 regval;

    regval = readl(reg);
    regval &= ~(clrval);
    regval |= setval;
    writel(regval, reg);
}

struct cv186x_thermal_zone {
	unsigned int ch;
	void __iomem *base;
	struct cv186x_thermal *ct;
	struct thermal_zone_device *tz;
};

struct cv186x_thermal {
	struct device *dev;
	void __iomem *base;
	struct clk *clk_tempsen;
	int calib_f[3];	/* signed F correction value */
	int calib_s[3];	/* signed S correction value */
	bool calib_valid;	/* true if calib reg data is usable */
	int manual_off[2][3];	/* [mode][ch] manual calib in degC, >0 = reads high */
	bool manual_valid;	/* true if 0x27100088 holds a programmed table */
};

static void __iomem *rtc_en_thm; 
static void __iomem *hw_thm;

/* shadow reg for 0x27100080 */
#define TS_CALIB_BASE_ADDR	0x27100080

/* manual calibration shadow reg: OTP2 segment1 addr 2 */
#define TS_MANUAL_CALIB_ADDR	0x27100088

/* OTP config: power-down standby (PDSTB) control for shadow reg access */
#define OTP_CFG_BASE_ADDR	0x27101280
#define OTP_CFG_BUSY_OFF	0x20
#define OTP_CFG_PDSTB_OFF	0x24
#define OTP_CFG_BUSY_ACTIVE	BIT(0)
#define OTP_CFG_BUSY_SLEEP	(BIT(2) | BIT(3))
#define OTP_CFG_PDSTB_ACTIVE	BIT(0)

/* manual calib 0x27100088: 6 x 5bit sign-magnitude, normal then high-power, bit31 valid */
#define TS_MANUAL_SIGN		BIT(4)
#define TS_MANUAL_MAGN_MASK	0xf
#define TS_MANUAL_VALID		BIT(31)

static const int manual_k[3] = { 3757, 3563, 3729 };
static const int manual_b[3] = { 2787900, 2593700, 2781100 };

static int calib_mode;
module_param(calib_mode, int, 0644);
MODULE_PARM_DESC(calib_mode,
		 "junction temp calibration table: 0=normal (default), 1=high-power");

/* calibration: k = 60.5 / k_base,  b_base in millidegrees */
/*   TS1: k_base=161 b_base=-278.72   TS2: k_base=168 b_base=-263.56
 *   TS3: k_base=164 b_base=-273.9
 *   For each TS: compute 5 temperatures (x, xF, xS), sort 15, take median(#7)
 */
static const int calib_k_base[3] = { 161, 168, 164 };
static const int calib_b_base[3] = { -278720, -263560, -273900 };

/* sign_ext() - extract 7-bit signed value from byte, bit7 is sign */
static int sign_ext(u8 val)
{
	return (val & BIT(7)) ? -(val & 0x7f) : (val & 0x7f);
}

/* manual_field() - extract one 5-bit sign-magnitude field */
static int manual_field(u32 reg, int idx)
{
	u32 f = (reg >> (5 * idx)) & 0x1f;

	return (f & TS_MANUAL_SIGN) ? -(int)(f & TS_MANUAL_MAGN_MASK)
				    : (int)(f & TS_MANUAL_MAGN_MASK);
}

/* OTP power-down standby ctrl: PDSTB=1 active, PDSTB=0 power saving */
static int cv186x_otp_power_switch(void __iomem *cfg, int on)
{
	unsigned long timeout;
	u32 busy_mask;

	if (on) {
		/* already active */
		if (readl(cfg + OTP_CFG_PDSTB_OFF) & OTP_CFG_PDSTB_ACTIVE)
			return 0;
		writel(OTP_CFG_PDSTB_ACTIVE, cfg + OTP_CFG_PDSTB_OFF);
		busy_mask = OTP_CFG_BUSY_ACTIVE;
	} else {
		writel(0, cfg + OTP_CFG_PDSTB_OFF);
		busy_mask = OTP_CFG_BUSY_SLEEP;
	}

	timeout = jiffies + HZ;
	while (readl(cfg + OTP_CFG_BUSY_OFF) & busy_mask) {
		if (time_after(jiffies, timeout))
			return -ETIMEDOUT;
	}

	return 0;
}

static int cv186x_calc_calib(struct cv186x_thermal *ct)
{
	void __iomem *calib_base;
	void __iomem *otp_cfg;
	u32 f_reg, s_reg, m_reg = 0;
	int f_val[3], s_val[3];
	int i;

	calib_base = ioremap(TS_CALIB_BASE_ADDR, 0xc);
	if (!calib_base) {
		dev_warn(ct->dev, "cannot map calib regs, calibration disabled\n");
		for (i = 0; i < 3; i++)
			ct->calib_f[i] = ct->calib_s[i] = 0;
		return 0;
	}

	otp_cfg = ioremap(OTP_CFG_BASE_ADDR, 0x28);
	if (!otp_cfg) {
		dev_warn(ct->dev, "cannot map otp cfg regs, calibration disabled\n");
		iounmap(calib_base);
		for (i = 0; i < 3; i++)
			ct->calib_f[i] = ct->calib_s[i] = 0;
		return 0;
	}

	/* OTP shadow reg read requires OTP to be out of power-saving mode */
	if (cv186x_otp_power_switch(otp_cfg, 1)) {
		dev_warn(ct->dev, "failed to exit otp power saving, calibration disabled\n");
		iounmap(otp_cfg);
		iounmap(calib_base);
		for (i = 0; i < 3; i++)
			ct->calib_f[i] = ct->calib_s[i] = 0;
		return 0;
	}

	f_reg = readl(calib_base);
	s_reg = readl(calib_base + 4);
	m_reg = readl(calib_base + 8);

	/* back to power-saving mode */
	cv186x_otp_power_switch(otp_cfg, 0);

	iounmap(otp_cfg);
	iounmap(calib_base);

	for (i = 0; i < 3; i++) {
		f_val[i] = sign_ext((f_reg >> (8 * i)) & 0xff);
		s_val[i] = sign_ext((s_reg >> (8 * i)) & 0xff);
	}

	ct->calib_valid = false;
	for (i = 0; i < 3; i++) {
		ct->calib_f[i] = f_val[i];
		ct->calib_s[i] = s_val[i];
		if (f_val[i] != 0 || s_val[i] != 0)
			ct->calib_valid = true;
		dev_dbg(ct->dev,
			"ts%d: F=%d S=%d k=%d.%03d(degC/cnt) b_base=%d(mdegC)\n",
			i + 1, f_val[i], s_val[i],
			60500 / calib_k_base[i] / 1000, 60500 / calib_k_base[i] % 1000,
			calib_b_base[i]);
	}

	ct->manual_valid = !!(m_reg & TS_MANUAL_VALID);
	if (m_reg == 0xffffffff) {
		/* all bits set: OTP did not answer */
		dev_warn(ct->dev, "manual calib reads 0xffffffff, disabled\n");
		ct->manual_valid = false;
	}
	for (i = 0; i < 3; i++) {
		ct->manual_off[0][i] = manual_field(m_reg, i);
		ct->manual_off[1][i] = manual_field(m_reg, 3 + i);
	}

	if (ct->manual_valid)
		dev_info(ct->dev,
			 "manual calib 0x%08x: normal=%d/%d/%d high=%d/%d/%d\n",
			 m_reg, ct->manual_off[0][0], ct->manual_off[0][1],
			 ct->manual_off[0][2], ct->manual_off[1][0],
			 ct->manual_off[1][1], ct->manual_off[1][2]);
	else
		dev_info(ct->dev,
			 "manual calib not programmed (0x%08x), disabled\n", m_reg);

	if (ct->manual_valid && ct->calib_valid)
		dev_info(ct->dev,
			 "both manual and FT calibration present, manual takes precedence, FT F/S ignored\n");

	return 0;
}

static void cv186x_thermal_init(struct cv186x_thermal *ct)
{
    void __iomem *base = ct->base;
    u32 regval;
    /* u32 force_val = 0x30; */

    /* clear all interrupt status */
    regval = TEMPSEN_GET(base, sta_tempsen_intr_raw);
    TEMPSEN_SET(base, sta_tempsen_intr_clr, regval);

    /* clear max result */
    TEMPSEN_SET(base, clr_tempsen_ch0_max_result, 1);
    TEMPSEN_SET(base, clr_tempsen_ch1_max_result, 1);

    /* set chop period to 3:1024T */
    TEMPSEN_SET(base, reg_tempsen_chopsel, 0x3);

    /* set acc period to 2:2048T*/
    TEMPSEN_SET(base, reg_tempsen_accsel, 0x2);

    /* set tempsen clock divider to 25M/(0x31+1)= 0.5M ,T=2us */
    TEMPSEN_SET(base, reg_tempsen_cyc_clkdiv, 0x31);

    /* set reg_tempsen_auto_cycle */
    TEMPSEN_SET(base, reg_tempsen_auto_cycle, 500000); // 1s

    /* set ddr hi/lo threshold */
    // TEMPSEN_SET(base, reg_tempsen_ddr_hi_th, 0x400); // 85 C
    // TEMPSEN_SET(base, reg_tempsen_ddr_lo_th, 0x3E4); // 75 C

    /* enable ddr auto refresh rate ctrl signal output */
    // TEMPSEN_SET(base, reg_tempsen_ddr_out_en, 1);

    /* set/enable force value*/
    // TEMPSEN_SET(base, reg_tempsen_force_result, force_val);
    // TEMPSEN_SET(base, reg_tempsen_force_en, 1);

    /* set rtc hw poweroff, 127 C */
    TEMPSEN_SET(base, reg_tempsen_overheat_th, 0x423);
    TEMPSEN_SET(base, reg_tempsen_overheat_cycle, 3000000); // 6s
    TEMPSEN_SET(base, reg_overheat_reset_clr, 0x1);
    TEMPSEN_SET(base, reg_overheat_reset_en, 0x1);
    writel(0x1, rtc_en_thm);
    writel(readl(hw_thm) | 0xffff0004, hw_thm);

    /* enable tempsen channel */
    TEMPSEN_SET(base, reg_tempsen_sel, 0x7);
    TEMPSEN_SET(base, reg_tempsen_en, 1);
}

static void cv186x_thermal_uninit(struct cv186x_thermal *ct)
{
    void __iomem *base = ct->base;
    u32 regval;

    /* disable all tempsen channel */
    TEMPSEN_SET(base, reg_tempsen_sel, 0);
    TEMPSEN_SET(base, reg_tempsen_en, 0);

    /* clear all interrupt status */
    regval = TEMPSEN_GET(base, sta_tempsen_intr_raw);
    TEMPSEN_SET(base, sta_tempsen_intr_clr, regval);
}

static void array_sort(int *arr, size_t num)
{
	size_t i, j;
	int temp;

	for (i = 0; i < num - 1; i++) {
		for (j = 0; j < num - i - 1; j++) {
			if (arr[j] > arr[j + 1]) {
				temp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = temp;
			}
		}
	}
}

/* manual path: own base curve, subtract per-channel offset, independent of F/S */
static int calc_temp_manual(struct cv186x_thermal *ct, const int *raw)
{
	int mode = (calib_mode == 1) ? 1 : 0;
	int temps[3];
	int i;

	for (i = 0; i < 3; i++) {
		int t = (raw[i] * manual_k[i] - manual_b[i]) / 10;

		temps[i] = t - ct->manual_off[mode][i] * 1000;
		pr_debug("  ts%d: raw=%d t=%d off=%d -> %d\n",
			 i + 1, raw[i], t, ct->manual_off[mode][i], temps[i]);
	}

	/* TS2 (ch1) is not used; report the lower of TS1 and TS3 */
	pr_debug("calc temp: manual mode=%d min(ts1,ts3)=%d\n", mode,
		 temps[0] < temps[2] ? temps[0] : temps[2]);

	return temps[0] < temps[2] ? temps[0] : temps[2];
}

static int calc_temp(struct cv186x_thermal *ct, int ts1, int ts2, int ts3)
{
	static const int fallback_k[3] = { 3758, 3601, 3689 };
	static const int fallback_b[3] = { 2787200, 2635600, 2739000 };
	int raw[3] = { ts1, ts2, ts3 };
	int temps[15];
	int idx = 0;
	int i;

	/* manual calibration takes precedence */
	if (ct->manual_valid)
		return calc_temp_manual(ct, raw);

	pr_debug("calc temp: raw=(%d,%d,%d) calib_f=(%d,%d,%d) calib_s=(%d,%d,%d)\n",
		 ts1, ts2, ts3,
		 ct->calib_f[0], ct->calib_f[1], ct->calib_f[2],
		 ct->calib_s[0], ct->calib_s[1], ct->calib_s[2]);

	/* no calibration: fallback constants, report the lower of TS1 and TS3 */
	if (!ct->calib_valid) {
		for (i = 0; i < 3; i++) {
			temps[idx++] = (raw[i] * fallback_k[i] - fallback_b[i]) / 10;
			pr_debug("  ts%d: raw=%d k=%d.%03d b=%d -> t=%d\n",
				 i + 1, raw[i],
				 fallback_k[i] / 10, fallback_k[i] % 10,
				 fallback_b[i] / 10, temps[i]);
		}
		pr_debug("calc temp: fallback min(ts1,ts3)=%d\n",
			 temps[0] < temps[2] ? temps[0] : temps[2]);
		return temps[0] < temps[2] ? temps[0] : temps[2];
	}

	for (i = 0; i < 3; i++) {
		int base = calib_k_base[i];
		int boff = calib_b_base[i];
		int fi = ct->calib_f[i];
		int si = ct->calib_s[i];
		int k_raw = 60500;

		/* 5 variants: raw, raw+F, raw-F, raw+S, raw-S */
		temps[idx++] = (k_raw * raw[i]) / base + boff;
		temps[idx++] = (k_raw * (raw[i] + fi)) / base + boff;
		temps[idx++] = (k_raw * (raw[i] - fi)) / base + boff;
		temps[idx++] = (k_raw * (raw[i] + si)) / base + boff;
		temps[idx++] = (k_raw * (raw[i] - si)) / base + boff;

		pr_debug("  ts%d: raw=%d k=%d.%03d b=%d F=%d S=%d -> t={%d,%d,%d,%d,%d}\n",
			 i + 1, raw[i],
			 60500 / base / 1000, 60500 / base % 1000, boff, fi, si,
			 temps[idx - 5], temps[idx - 4], temps[idx - 3],
			 temps[idx - 2], temps[idx - 1]);
	}

	array_sort(temps, 15);
	pr_debug("calc temp: sorted={%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d} median=#7:%d\n",
		 temps[0], temps[1], temps[2], temps[3], temps[4], temps[5], temps[6],
		 temps[7], temps[8], temps[9], temps[10], temps[11], temps[12], temps[13],
		 temps[14], temps[7]);
	return temps[7];
}

static int calc_average(int array[])
{
	int sum, buffer_array[20];

	memcpy(buffer_array, array, 20 * sizeof(int));

	array_sort(buffer_array, 20);
	sum = buffer_array[8] + buffer_array[9] + buffer_array[10] + buffer_array[11];
	// pr_debug("%d %d %d %d", buffer_array[8], buffer_array[9], buffer_array[10], buffer_array[11]);
	return sum / 4;
}

static int cv186x_read_temp(void *data, int *temperature)
{
	struct cv186x_thermal_zone *ctz = data;
	struct cv186x_thermal *ct = ctz->ct;
	void __iomem *base = ctz->base;
	unsigned int ch = ctz->ch;
	static int index, read_cnt, r1[20], r2[20], r3[20];
	int average_r1, average_r2, average_r3;

	/* read temperature */
	switch (ch) {
	case 0:
		r1[index] = TEMPSEN_GET(base, sta_tempsen_ch0_result);
		r2[index] = TEMPSEN_GET(base, sta_tempsen_ch1_result);
		r3[index] = TEMPSEN_GET(base, sta_tempsen_ch2_result);
		if (likely(read_cnt == 19)) {
			average_r1 = calc_average(r1);
			average_r2 = calc_average(r2);
			average_r3 = calc_average(r3);
		} else {
			average_r1 = r1[index];
			average_r2 = r2[index];
			average_r3 = r3[index];
			read_cnt++;
		}
		index = (index + 1) % 20;
		break;
	case 1:
		r2[index] = TEMPSEN_GET(base, sta_tempsen_ch1_result);
		average_r2 = r2[index];
		index = (index + 1) % 20;
		break;
	case 2:
		r3[index] = TEMPSEN_GET(base, sta_tempsen_ch2_result);
		average_r3 = r3[index];
		index = (index + 1) % 20;
		break;
	default:
		average_r1 = average_r2 = average_r3 = 0;
	}

	// pr_debug("ts1: %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
	//	r1[0], r1[1], r1[2], r1[3], r1[4], r1[5], r1[6], r1[7], r1[8], r1[9],
	//	r1[10], r1[11], r1[12], r1[13], r1[14], r1[15], r1[16], r1[17], r1[18], r1[19]);
	// pr_debug("ts2: %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
	//	r2[0], r2[1], r2[2], r2[3], r2[4], r2[5], r2[6], r2[7], r2[8], r2[9],
	//	r2[10], r2[11], r2[12], r2[13], r2[14], r2[15], r2[16], r2[17], r2[18], r2[19]);
	// pr_debug("ts3: %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
	//	r3[0], r3[1], r3[2], r3[3], r3[4], r3[5], r3[6], r3[7], r3[8], r3[9],
	//	r3[10], r3[11], r3[12], r3[13], r3[14], r3[15], r3[16], r3[17], r3[18], r3[19]);
	// pr_debug("avg: (ts1, ts2, ts3) = (%d, %d, %d)\n", average_r1, average_r2, average_r3);
	*temperature = calc_temp(ct, average_r1, average_r2, average_r3);
	pr_debug("ch%d temp = %d mC\n", ch, *temperature);

	return 0;
}

static int cv186x_thermctl_get_trend(void *data, int trip,
				    enum thermal_trend *trend)
{
	struct cv186x_thermal_zone *zone = data;
	struct thermal_zone_device *tz = zone->tz;
	int trip_temp, temp, last_temp, hyst = 0, ret;

	if (!tz)
		return -EINVAL;

	ret = tz->ops->get_trip_temp(zone->tz, trip, &trip_temp);
	if (ret)
		return ret;

	if (tz->ops->get_trip_hyst)
		tz->ops->get_trip_hyst(tz, trip, &hyst);

	temp = READ_ONCE(tz->temperature);
	last_temp = READ_ONCE(tz->last_temperature);

	if (temp > trip_temp) {
		if (temp >= last_temp)
			*trend = THERMAL_TREND_RAISING;
		else
			*trend = THERMAL_TREND_STABLE;
	} else if (temp < (trip_temp - hyst)) {
		*trend = THERMAL_TREND_DROPPING;
	} else {
		*trend = THERMAL_TREND_STABLE;
	}

	return 0;
}

static const struct thermal_zone_of_device_ops cv186x_thermal_ops = {
	.get_temp = cv186x_read_temp,
	.get_trend = cv186x_thermctl_get_trend,
};

static const struct of_device_id cv186x_thermal_of_match[] = {
    {
        .compatible = "cvitek,cv186x-thermal",
    },
    {},
};
MODULE_DEVICE_TABLE(of, cv186x_thermal_of_match);

static int cv186x_thermal_probe(struct platform_device *pdev)
{
    struct cv186x_thermal *ct;
    struct cv186x_thermal_zone *ctz;
    struct resource *res;
    struct thermal_zone_device *tz;
    int i;

    rtc_en_thm = devm_ioremap(&pdev->dev, RTC_EN_THM_SHDN, 4);
    if (!rtc_en_thm) {
        dev_err(&pdev->dev, "failed to remap rtc_en_thm addr\n");
        return -EACCES;
    }

    hw_thm = devm_ioremap(&pdev->dev, HW_THM_SHDN_EN, 4);
    if (!hw_thm) {
        dev_err(&pdev->dev, "failed to remap hw_thm addr\n");
        return -EACCES;
    }

    ct = devm_kzalloc(&pdev->dev, sizeof(*ct), GFP_KERNEL);
    if (!ct)
        return -ENOMEM;

    ct->clk_tempsen = devm_clk_get(&pdev->dev, "clk_tempsen");
    if (IS_ERR(ct->clk_tempsen)) {
        dev_err(&pdev->dev, "failed to get clk_tempsen\n");
        return PTR_ERR(ct->clk_tempsen);
    }

    /* enable clk_tempsen */
    clk_prepare_enable(ct->clk_tempsen);

    res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    ct->base = devm_ioremap_resource(&pdev->dev, res);
    if (IS_ERR(ct->base)) {
        dev_err(&pdev->dev, "failed to map tempsen registers\n");
        return PTR_ERR(ct->base);
    }

    ct->dev = &pdev->dev;

    cv186x_thermal_init(ct);

	cv186x_calc_calib(ct);

    platform_set_drvdata(pdev, ct);

    for (i = 0; i < TEMPSENSER_NUM; i++) {
        ctz = devm_kzalloc(&pdev->dev, sizeof(*ctz), GFP_KERNEL);
        if (!ctz)
            return -ENOMEM;

        ctz->base = ct->base;
        ctz->ct = ct;
        ctz->ch = i;
        tz = devm_thermal_zone_of_sensor_register(&pdev->dev, i, ctz,
                                                  &cv186x_thermal_ops);
        if (IS_ERR(tz)) {
            dev_err(&pdev->dev, "failed to register thermal zone %d\n", i);
            return PTR_ERR(tz);
        }

	ctz->tz = tz;
    }

    return 0;
}

static int cv186x_thermal_remove(struct platform_device *pdev)
{
    struct cv186x_thermal *ct = platform_get_drvdata(pdev);

    cv186x_thermal_uninit(ct);

    clk_disable_unprepare(ct->clk_tempsen);

    return 0;
}

#ifdef CONFIG_PM_SLEEP
static int cv186x_thermal_suspend(struct device *dev)
{
    struct cv186x_thermal *ct = dev_get_drvdata(dev);

    cv186x_thermal_uninit(ct);

    clk_disable_unprepare(ct->clk_tempsen);

    return 0;
}

static int cv186x_thermal_resume(struct device *dev)
{
    struct cv186x_thermal *ct = dev_get_drvdata(dev);

    /* enable clk_tempsen */
    clk_prepare_enable(ct->clk_tempsen);

    cv186x_thermal_init(ct);

    return 0;
}
#endif /* CONFIG_PM_SLEEP */

static SIMPLE_DEV_PM_OPS(cv186x_thermal_pm_ops, cv186x_thermal_suspend,
                         cv186x_thermal_resume);

static struct platform_driver cv186x_thermal_driver = {
    .probe = cv186x_thermal_probe,
    .remove = cv186x_thermal_remove,
    .driver =
        {
            .name = "cv186x-thermal",
            .pm = &cv186x_thermal_pm_ops,
            .of_match_table = cv186x_thermal_of_match,
        },
};

module_platform_driver(cv186x_thermal_driver);
MODULE_DESCRIPTION("cv186x thermal driver");
MODULE_LICENSE("GPL");
