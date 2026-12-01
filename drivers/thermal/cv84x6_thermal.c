// SPDX-License-Identifier: GPL-2.0
/*
 * CVITEK cv84x6 thermal driver
 *
 * Copyright 2023 CVITEK Inc.
 */

 #include <linux/clk.h>
 #include <linux/delay.h>
 #include <linux/interrupt.h>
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
 
 #define TEMPSENSER_NUM 3
#define TEMP_SAMPLE_NUM 10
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
 
 struct cv84x6_thermal_zone {
     unsigned int ch;
     void __iomem *base;
     struct cv84x6_thermal *ct;
     struct thermal_zone_device *tz;
 };
 
 struct cv84x6_thermal {
     struct device *dev;
     void __iomem *base;
     struct clk *clk_tempsen;
 };
 
 static void __iomem *rtc_en_thm; 
 static void __iomem *hw_thm;
 
 static void cv84x6_thermal_init(struct cv84x6_thermal *ct)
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
 
 static void cv84x6_thermal_uninit(struct cv84x6_thermal *ct)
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
 
 static int calc_temp(unsigned int ch, int ts)
 {
     int temp;

     switch (ch) {
     case 0:
         // TS1: y=0.3958x-274.70
         temp = (ts * 3958 - 2747000) / 10;
         break;
     case 1:
         // TS2: y=0.3865x-266.15
         temp = (ts * 3865 - 2661500) / 10;
         break;
     case 2:
         // TS3: y=0.3905x-269.65
         temp = (ts * 3905 - 2696500) / 10;
         break;
     default:
         temp = 0;
         break;
     }

     pr_debug("ch%d temp = %d mC (raw = %d)\n", ch, temp, ts);
     return temp;
 }
 
 static void array_sort(int *arr, size_t num)
 {
     size_t i, j;
     int temp;
 
     if (!arr || num <= 1)
         return;
 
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
 
 static int calc_average(int array[])
 {
     int sum, buffer_array[20];
 
     memcpy(buffer_array, array, 20 * sizeof(int));
 
     array_sort(buffer_array, 20);
     sum = buffer_array[8] + buffer_array[9] + buffer_array[10] + buffer_array[11];
     // pr_debug("%d %d %d %d", buffer_array[8], buffer_array[9], buffer_array[10], buffer_array[11]);
     return sum / 4;
 }
 
static int cv84x6_read_ch_raw(void __iomem *base, unsigned int ch)
{
	switch (ch) {
	case 0:
		return TEMPSEN_GET(base, sta_tempsen_ch0_result);
	case 1:
		return TEMPSEN_GET(base, sta_tempsen_ch1_result);
	case 2:
		return TEMPSEN_GET(base, sta_tempsen_ch2_result);
	default:
		return 0;
	}
}

 static int cv84x6_read_temp(void *data, int *temperature)
 {
     struct cv84x6_thermal_zone *ctz = data;
     void __iomem *base = ctz->base;
     unsigned int ch = ctz->ch;
     static int index[TEMPSENSER_NUM];
     static int read_cnt[TEMPSENSER_NUM];
     static int raw[TEMPSENSER_NUM][20];
	static int agg_raw[TEMPSENSER_NUM][TEMP_SAMPLE_NUM];
	static int agg_idx[TEMPSENSER_NUM];
	static int agg_cnt[TEMPSENSER_NUM];
     int average;

     if (ch >= TEMPSENSER_NUM) {
         *temperature = 0;
         return 0;
     }

	/* zone 0: max of 3 sensors, 10-sample average */
	if (ch == 0) {
		int i, max = 0;

		for (i = 0; i < TEMPSENSER_NUM; i++) {
			int sum = 0, j, t;

			agg_raw[i][agg_idx[i]] = cv84x6_read_ch_raw(base, i);
			agg_idx[i] = (agg_idx[i] + 1) % TEMP_SAMPLE_NUM;
			if (agg_cnt[i] < TEMP_SAMPLE_NUM)
				agg_cnt[i]++;
			for (j = 0; j < agg_cnt[i]; j++)
				sum += agg_raw[i][j];

			t = calc_temp(i, sum / agg_cnt[i]);
			if (i == 0 || t > max)
				max = t;
		}

		*temperature = max;
		return 0;
	}

     /* read this channel's raw ADC result */
     switch (ch) {
     case 0:
         raw[ch][index[ch]] = TEMPSEN_GET(base, sta_tempsen_ch0_result);
         break;
     case 1:
         raw[ch][index[ch]] = TEMPSEN_GET(base, sta_tempsen_ch1_result);
         break;
     case 2:
         raw[ch][index[ch]] = TEMPSEN_GET(base, sta_tempsen_ch2_result);
         break;
     }

     /* average over the sample window once it is filled, otherwise use latest */
     if (likely(read_cnt[ch] == 19)) {
         average = calc_average(raw[ch]);
     } else {
         average = raw[ch][index[ch]];
         read_cnt[ch]++;
     }
     index[ch] = (index[ch] + 1) % 20;

     *temperature = calc_temp(ch, average);
     pr_debug("ch%d temp = %d mC\n", ch, *temperature);

     return 0;
 }
 
 static int cv84x6_thermctl_get_trend(void *data, int trip,
                     enum thermal_trend *trend)
 {
     struct cv84x6_thermal_zone *zone = data;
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
 
 static const struct thermal_zone_of_device_ops cv84x6_thermal_ops = {
     .get_temp = cv84x6_read_temp,
     .get_trend = cv84x6_thermctl_get_trend,
 };
 
 static const struct of_device_id cv84x6_thermal_of_match[] = {
     {
         .compatible = "cvitek,cv84x6-thermal",
     },
     {},
 };
 MODULE_DEVICE_TABLE(of, cv84x6_thermal_of_match);
 
 static int cv84x6_thermal_probe(struct platform_device *pdev)
 {
     struct cv84x6_thermal *ct;
     struct cv84x6_thermal_zone *ctz;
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
 
     cv84x6_thermal_init(ct);
 
     platform_set_drvdata(pdev, ct);
 
     for (i = 0; i < TEMPSENSER_NUM; i++) {
         ctz = devm_kzalloc(&pdev->dev, sizeof(*ctz), GFP_KERNEL);
         if (!ctz)
             return -ENOMEM;
 
         ctz->base = ct->base;
         ctz->ct = ct;
         ctz->ch = i;
         tz = devm_thermal_zone_of_sensor_register(&pdev->dev, i, ctz,
                                                   &cv84x6_thermal_ops);
         if (IS_ERR(tz)) {
             dev_err(&pdev->dev, "failed to register thermal zone %d\n", i);
             return PTR_ERR(tz);
         }
 
     ctz->tz = tz;
     }
 
     return 0;
 }
 
 static int cv84x6_thermal_remove(struct platform_device *pdev)
 {
     struct cv84x6_thermal *ct = platform_get_drvdata(pdev);
 
     cv84x6_thermal_uninit(ct);
 
     clk_disable_unprepare(ct->clk_tempsen);
 
     return 0;
 }
 
 #ifdef CONFIG_PM_SLEEP
 static int cv84x6_thermal_suspend(struct device *dev)
 {
     struct cv84x6_thermal *ct = dev_get_drvdata(dev);
 
     cv84x6_thermal_uninit(ct);
 
     clk_disable_unprepare(ct->clk_tempsen);
 
     return 0;
 }
 
 static int cv84x6_thermal_resume(struct device *dev)
 {
     struct cv84x6_thermal *ct = dev_get_drvdata(dev);
 
     /* enable clk_tempsen */
     clk_prepare_enable(ct->clk_tempsen);
 
     cv84x6_thermal_init(ct);
 
     return 0;
 }
 #endif /* CONFIG_PM_SLEEP */
 
 static SIMPLE_DEV_PM_OPS(cv84x6_thermal_pm_ops, cv84x6_thermal_suspend,
                          cv84x6_thermal_resume);
 
 static struct platform_driver cv84x6_thermal_driver = {
     .probe = cv84x6_thermal_probe,
     .remove = cv84x6_thermal_remove,
     .driver =
         {
             .name = "cv84x6-thermal",
             .pm = &cv84x6_thermal_pm_ops,
             .of_match_table = cv84x6_thermal_of_match,
         },
 };
 
 module_platform_driver(cv84x6_thermal_driver);
 MODULE_DESCRIPTION("cv84x6 thermal driver");
 MODULE_LICENSE("GPL");
 
