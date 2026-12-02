#include <linux/cost_time.h>
#include <linux/clk.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#ifdef CONFIG_ARM
#include <asm/arch_timer.h>
#endif

uint64_t read_count_tick(void)
{
#if defined(CONFIG_ARM) || defined(__arm__) || defined(__aarch64__)
	u64 c = __arch_counter_get_cntpct();
	u64 f = arch_timer_get_cntfrq();

	do_div(f, 1000000);

	do_div(c, f);
	return c;
#else
	return read_csr(time) / SYS_COUNTER_FREQ_IN_US;
#endif
}

uint64_t read_time_us(void)
{
	return read_count_tick();
}
EXPORT_SYMBOL(read_time_us);

uint64_t read_time_ms(void)
{
	u64 us = read_count_tick();
	u64 ms = us;

	do_div(ms, 1000);
	return ms;
}
EXPORT_SYMBOL(read_time_ms);
/**
 * @brief print cost time
 *
 * @param t  last time get
 * @param func  func name
 */
void print_cost_time(unsigned int rettime, const char *func)
{
	unsigned int duration;

	duration = read_time_ms() - rettime;
	printk(KERN_DEBUG "[%s]: cost %u msecs\n", func, duration);
}

/*
 * The time_records struct written by fsbl/u-boot lives in TPU memory
 * (AXI_SRAM_BASE + 0x1C on cv184x) which is clocked by clk_tpu. clk_tpu is
 * not CRITICAL anymore, so it can be gated when the TPU is idle; a devmem or
 * ioremap read of a gated block stalls the bus. Expose the records through
 * /proc/time_records and briefly enable clk_tpu around the read.
 */
static const struct {
	const char *name;
	size_t offset;
} time_records_fields[] = {
	{ "fsbl_start",              offsetof(struct _time_records, fsbl_start) },
	{ "ddr_init_start",          offsetof(struct _time_records, ddr_init_start) },
	{ "ddr_init_end",            offsetof(struct _time_records, ddr_init_end) },
	{ "release_blcp_2nd",        offsetof(struct _time_records, release_blcp_2nd) },
	{ "load_loader_2nd_end",     offsetof(struct _time_records, load_loader_2nd_end) },
	{ "fsbl_decomp_start",       offsetof(struct _time_records, fsbl_decomp_start) },
	{ "fsbl_decomp_end",         offsetof(struct _time_records, fsbl_decomp_end) },
	{ "fsbl_exit",               offsetof(struct _time_records, fsbl_exit) },
	{ "uboot_start",             offsetof(struct _time_records, uboot_start) },
	{ "bootcmd_start",           offsetof(struct _time_records, bootcmd_start) },
	{ "decompress_kernel_start", offsetof(struct _time_records, decompress_kernel_start) },
	{ "kernel_start",            offsetof(struct _time_records, kernel_start) },
	{ "kernel_run_init_start",   offsetof(struct _time_records, kernel_run_init_start) },
};

static struct clk *time_records_clk_get(const char *name)
{
	struct clk *clk = clk_get_sys(NULL, name);

	if (IS_ERR(clk))
		clk = clk_get(NULL, name);
	return clk;
}

static int time_records_proc_show(struct seq_file *m, void *v)
{
	struct clk *tpu_clk, *tpu_sys_clk;
	void __iomem *base;
	int i;

	/*
	 * The region is reachable only while the TPU subsystem bus clock
	 * (clk_tpu_sys) and the engine clock (clk_tpu) are running; both are
	 * gated while the TPU is idle.
	 */
	tpu_clk = time_records_clk_get("clk_tpu");
	tpu_sys_clk = time_records_clk_get("clk_tpu_sys");
	pr_info("time_records: read requested (tpu_clk=%s tpu_sys_clk=%s)\n",
		IS_ERR(tpu_clk) ? "missing" : "ok",
		IS_ERR(tpu_sys_clk) ? "missing" : "ok");
	if (IS_ERR(tpu_clk) || IS_ERR(tpu_sys_clk)) {
		seq_puts(m, "time_records: tpu clocks not available, skip\n");
		goto out_put;
	}

	clk_prepare_enable(tpu_sys_clk);
	clk_prepare_enable(tpu_clk);

	base = ioremap(TIME_RECORDS_ADDR, sizeof(struct _time_records));
	if (!base) {
		seq_printf(m, "time_records: ioremap(0x%x) failed\n",
			   TIME_RECORDS_ADDR);
		goto out_clk;
	}

	for (i = 0; i < ARRAY_SIZE(time_records_fields); i++)
		seq_printf(m, "  %-26s = %6u ms\n",
			   time_records_fields[i].name,
			   ioread16(base + time_records_fields[i].offset));

	iounmap(base);
out_clk:
	clk_disable_unprepare(tpu_clk);
	clk_disable_unprepare(tpu_sys_clk);
out_put:
	if (!IS_ERR(tpu_clk))
		clk_put(tpu_clk);
	if (!IS_ERR(tpu_sys_clk))
		clk_put(tpu_sys_clk);
	return 0;
}

static int __init time_records_proc_init(void)
{
	proc_create_single("time_records", 0, NULL, time_records_proc_show);
	return 0;
}
late_initcall(time_records_proc_init);
