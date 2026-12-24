// SPDX-License-Identifier: GPL-2.0
/*
 * ALSA SoC machine driver for ES8390 codec on CV186x/CV84X6 DW IIS (IIS0).
 *
 * Independent machine driver (separate from cv1835-dummy-card) so the ES8390
 * sound card can be built as a module: on boards without ES8390 (e.g. X2 evb)
 * simply don't load this module and the card never probes, avoiding i2c
 * reprobe storms. On boards with ES8390 (e.g. X2 se13) insmod this +
 * snd-soc-es8389 to bring up the headphone card. One shared DTS, no #if 0.
 *
 * Derived from cv186x_adau1372.c (codec link changed to es8389).
 */
#include <linux/module.h>
#include <linux/device.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>
#include <linux/io.h>

u16 tdm_slot_no = 2;

static const struct snd_soc_dapm_widget cv84x6_es8390_dapm_widgets[] = {
	SND_SOC_DAPM_HP("Earpiece", NULL),
};

static const struct snd_soc_dapm_route cv84x6_es8390_dapm_routes[] = {
	{ "Earpiece", NULL, "HPOL" },
	{ "Earpiece", NULL, "HPOR" },
};

static int cv84x6_es8390_codec_init(struct snd_soc_pcm_runtime *rtd)
{
	return 0;
}

static int cv84x6_es8390_hw_params(struct snd_pcm_substream *substream,
				   struct snd_pcm_hw_params *params)
{
	return 0;
}

static struct snd_soc_ops cv84x6_es8390_ops = {
	.hw_params = cv84x6_es8390_hw_params,
};

static struct snd_soc_dai_link_component cv84x6_es8390_cpus = {
	.name = "29178000.i2s",
	.dai_name = "29178000.i2s",
};

static struct snd_soc_dai_link_component cv84x6_es8390_codecs = {
	.name = "es8389.1-0010",
	.dai_name = "ES8389 HiFi",
};

static struct snd_soc_dai_link_component cv84x6_es8390_platform = {
	.name = "29178000.i2s",
	.dai_name = "29178000.i2s",
};

static struct snd_soc_dai_link cv84x6_es8390_dai = {
	.name = "cv186x-dwi2s-es8390",
	.cpus = &cv84x6_es8390_cpus,
	.num_cpus = 1,
	.codecs = &cv84x6_es8390_codecs,
	.num_codecs = 1,
	.platforms = &cv84x6_es8390_platform,
	.num_platforms = 1,
	.ops = &cv84x6_es8390_ops,
	.init = cv84x6_es8390_codec_init,
};

static struct snd_soc_card cv84x6_es8390 = {
	.owner = THIS_MODULE,
	.dai_link = &cv84x6_es8390_dai,
	.num_links = 1,
	.dapm_widgets		= cv84x6_es8390_dapm_widgets,
	.num_dapm_widgets	= ARRAY_SIZE(cv84x6_es8390_dapm_widgets),
	.dapm_routes		= cv84x6_es8390_dapm_routes,
	.num_dapm_routes	= ARRAY_SIZE(cv84x6_es8390_dapm_routes),
};

static int cv84x6_es8390_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card;
	struct device_node *np = pdev->dev.of_node, *dai;
	const char *mode;
	const char *fmt;
	const char *role;
	const char *codec_name;
	const char *codec_dai_name;
	const char *cpu_dai_name;
	const char *platform_name;
	u8 idx = 0;
	u32 slot_no;

	dev_info(&pdev->dev, "%s, dev name=%s\n", __func__, dev_name(&pdev->dev));

	card = &cv84x6_es8390;
	if (np) {
		of_property_read_string(np, "cvi,card_name", &card->name);
		of_property_read_u32(np, "cvi,slot_no", &slot_no);
		of_property_read_string(np, "cvi,mode", &mode);
		of_property_read_string(np, "cvi,fmt", &fmt);

		for_each_child_of_node(np, dai) {
			of_property_read_string(dai, "cvi,stream_name",
						&card->dai_link[idx].stream_name);
			card->dev = &pdev->dev;

			of_property_read_string(dai, "cvi,role", &role);

			/* 用设备树属性覆盖硬编码的 codec/cpu/platform 名称，
			 * 避免硬编码的 I2C 总线号与实际设备树不符导致声卡注册失败。
			 */
			if (!of_property_read_string(dai, "cvi,codec_name",
						     &codec_name))
				card->dai_link[idx].codecs->name = codec_name;
			if (!of_property_read_string(dai, "cvi,codec_dai_name",
						     &codec_dai_name))
				card->dai_link[idx].codecs->dai_name = codec_dai_name;
			if (!of_property_read_string(dai, "cvi,cpu_dai_name",
						     &cpu_dai_name)) {
				card->dai_link[idx].cpus->name = cpu_dai_name;
				card->dai_link[idx].cpus->dai_name = cpu_dai_name;
			}
			if (!of_property_read_string(dai, "cvi,platform_name",
						     &platform_name)) {
				card->dai_link[idx].platforms->name = platform_name;
				card->dai_link[idx].platforms->dai_name = platform_name;
			}

			if (!strcmp(mode, "I2S"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_I2S;
			else if (!strcmp(mode, "LEFT_J"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_LEFT_J;
			else if (!strcmp(mode, "RIGHT_J"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_RIGHT_J;
			else if (!strcmp(mode, "DSP_A"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_DSP_A;
			else if (!strcmp(mode, "DSP_B"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_DSP_B;
			else if (!strcmp(mode, "PDM"))
				card->dai_link[idx].dai_fmt = SND_SOC_DAIFMT_PDM;
			else
				dev_err(&pdev->dev, "%s, not support this mode\n", __func__);

			if ((!strcmp(mode, "I2S")) || (!strcmp(mode, "LEFT_J")) || (!strcmp(mode, "RIGHT_J"))) {
				if (!strcmp(fmt, "IBNF"))
					card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_IB_NF;
				else if (!strcmp(fmt, "IBIF"))
					card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_IB_IF;
				else if (!strcmp(fmt, "NBNF"))
					card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_NB_NF;
				else if (!strcmp(fmt, "NBIF"))
					card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_NB_IF;
				else
					dev_err(&pdev->dev, "%s, not support this sample format\n", __func__);
			} else {
				card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_NB_IF;
			}

			if (!strcmp(role, "master"))
				card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_CBS_CFS;
			else if (!strcmp(role, "slave"))
				card->dai_link[idx].dai_fmt |= SND_SOC_DAIFMT_CBM_CFM;
			else
				dev_err(&pdev->dev, "%s, not support this role\n", __func__);

			if (!strcmp(mode, "PDM"))
				tdm_slot_no = slot_no;
			else if (slot_no != 2)
				dev_err(&pdev->dev, "Wrong slot number setting in %s mode\n", mode);

			dev_info(&pdev->dev, "%s, set DAI fmt to 0x%08x\n", __func__, card->dai_link[idx].dai_fmt);
			idx++;
		}

		platform_set_drvdata(pdev, card);
		return devm_snd_soc_register_card(&pdev->dev, card);
	}
	return 0;
}

static const struct of_device_id cvi_186x_es8390_match_ids[] = {
	{ .compatible = "cvitek,cv186x-es8390", },
	{ }
};
MODULE_DEVICE_TABLE(of, cvi_186x_es8390_match_ids);

static struct platform_driver cv84x6_es8390_driver = {
	.driver = {
		.name = "cv84x6-es8390",
		.pm = &snd_soc_pm_ops,
		.of_match_table = cvi_186x_es8390_match_ids,
	},
	.probe = cv84x6_es8390_probe,
};

module_platform_driver(cv84x6_es8390_driver);

MODULE_AUTHOR("heying.huang");
MODULE_DESCRIPTION("ALSA SoC cv186x ES8390 headphone driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:cv84x6-es8390");
