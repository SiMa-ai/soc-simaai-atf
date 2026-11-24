// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2024 SiMa ai
 */

#include <simaai_ddr_utils.h>
#include <sima_io.h>
#include <phy_init.h>

extern const boardinfo_t boardinfo_modalix_dvt;
extern const boardinfo_t boardinfo_modalix_hhhl;
extern const boardinfo_t boardinfo_modalix_som;
extern const boardinfo_t boardinfo_modalix_som_v2;
extern const boardinfo_t boardinfo_modalix_som_micronFlash;
extern const boardinfo_t boardinfo_modalix_som_8g;
extern const boardinfo_t boardinfo_modalix_som_8g_hdmi;
extern const boardinfo_t boardinfo_modalix_som_8g_x64;
extern const boardinfo_t boardinfo_modalix_som_8g_hdmi_nouart1;
extern const boardinfo_t boardinfo_modalix_som_8g_x64_nouart1;
extern const boardinfo_t boardinfo_modalix_som_16g;
extern const boardinfo_t boardinfo_modalix_som_16g_nohdmi;
extern const boardinfo_t boardinfo_modalix_som_16g_nohdmi_nouart1;
extern const boardinfo_t boardinfo_modalix_som_16g_nouart1;
extern const boardinfo_t boardinfo_modalix_vdk;
extern const boardinfo_t boardinfo_modalix_hhhl_x16;
extern const boardinfo_t boardinfo_modalix_hhhl_v2;
extern const boardinfo_t boardinfo_modalix_hhhl_v2_1r;
extern const boardinfo_t boardinfo_modalix_hhhl_v2_1r_wnb;
extern const boardinfo_t boardinfo_modalix_zebu;
extern const boardinfo_t boardinfo_modalix_zebu_basic;
extern const boardinfo_t boardinfo_modalix_zebu_pcie;
extern const boardinfo_t boardinfo_modalix_zebu_eth;
extern const boardinfo_t boardinfo_modalix_zebu_mipi;
extern const boardinfo_t boardinfo_modalix_kontron;
extern const boardinfo_t boardinfo_modalix_kontron_16g;

static const boardinfo_t* boards[] = {
	&boardinfo_modalix_dvt,
	&boardinfo_modalix_hhhl,
	&boardinfo_modalix_som,
	&boardinfo_modalix_som_v2,
	&boardinfo_modalix_som_micronFlash,
	&boardinfo_modalix_som_8g,
	&boardinfo_modalix_som_8g_hdmi,
	&boardinfo_modalix_som_8g_x64,
    	&boardinfo_modalix_som_8g_hdmi_nouart1,
    	&boardinfo_modalix_som_8g_x64_nouart1,
	&boardinfo_modalix_som_16g,
	&boardinfo_modalix_som_16g_nohdmi,
	&boardinfo_modalix_som_16g_nohdmi_nouart1,
    	&boardinfo_modalix_som_16g_nouart1,
	&boardinfo_modalix_vdk,
	&boardinfo_modalix_hhhl_x16,
	&boardinfo_modalix_hhhl_v2,
	&boardinfo_modalix_hhhl_v2_1r,
	&boardinfo_modalix_hhhl_v2_1r_wnb,
	&boardinfo_modalix_zebu,
	&boardinfo_modalix_zebu_basic,
	&boardinfo_modalix_zebu_pcie,
	&boardinfo_modalix_zebu_eth,
	&boardinfo_modalix_zebu_mipi,
	&boardinfo_modalix_kontron,
	&boardinfo_modalix_kontron_16g,
};

static boardinfo_t * get_board_info(void)
{
    int i;
    board_id_t id = get_board_id();
	printf("Board ID:0x%x \n", id);
    for (i = 0; i < ARRAY_SIZE(boards); i++)
        if(id == boards[i]->id)
            return boards[i];

    return boards[0];
}

ddrc_settings_t * get_ddrc_settings(void)
{
    boardinfo_t *info = get_board_info();

    return info->ddr;
}

