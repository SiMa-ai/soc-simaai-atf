#include <stdio.h>
#include <ddr.h>
#include <sima_io.h>
#include <prc_addr_map.h>
#include <drivers/delay_timer.h>

#define RUN_DDR_SEQUENCE(d, dc)                                                                                     \
    res = run_sequence(dc->addrs[j].ddrc_base, dc->addrs[j].phy_base,                                               \
                       ddrc->sequences[d], ddrc->firmwares, PHY_DDR_FIRMWARE_NUM, &dc->settings->chip_settings[j]); \
    if (res)                                                                                                        \
    continue
#define RUN_DDR_SEQUENCE_BREAK(d, dc)                                                                               \
    res = run_sequence(dc->addrs[j].ddrc_base, dc->addrs[j].phy_base,                                               \
                       ddrc->sequences[d], ddrc->firmwares, PHY_DDR_FIRMWARE_NUM, &dc->settings->chip_settings[j]); \
    if (res)                                                                                                        \
    break

/*
volatile shmem_ocm_s *shmem_ocm_addr = (volatile shmem_ocm_s *)(0x0000000 + SHMEM_OCM_ADDR);

int32_t shmem_ocm_get_hwid()
{
    printf("hwid get in shmem ocm 0x%x\n", shmem_ocm_addr->hwid);
    return shmem_ocm_addr->hwid;
}
*/

static struct init_element seq_prepare_mailbox[] = {
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0031, .value = 0x1},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xc0033, .value = 0x1},
};

// #define debug printf
#define debug(...)

static struct ddrc_settings ddrc_settings_simaai_dvt_800mhz = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_800MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x0f,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x0d,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x11,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x18,
        },
    },
};

static struct ddrc_settings ddrc_settings_simaai_dvt_933mhz = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_933MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_60_OHM,
            .mempdds = PHY_DDR_MEMIMP_48_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x40,
            .memdqvref = 0x1c,
            .phyvref = 0x14,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_37_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x1d,
            .memdqvref = 0x1c,
            .phyvref = 0x10,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_30_OHM,
            .txodt = PHY_DDR_TXODT_53_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x18,
            .memdqvref = 0x41,
            .phyvref = 0x14,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_160_OHM,
            .mempdds = PHY_DDR_MEMIMP_48_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x44,
            .memdqvref = 0x1A,
            .phyvref = 0x18,
        },
    },
};

static struct ddrc_settings ddrc_settings_simaai_charboard = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_800MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x0f,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x0d,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x11,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_40_OHM,
            .atximp = PHY_DDR_ATXIMP_20_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_40_OHM,
            .memdqodt = PHY_DDR_MEMIMP_80_OHM,
            .memcavref = 0x6f,
            .memdqvref = 0x4f,
            .phyvref = 0x18,
        },
    },
};

static struct ddrc_settings ddrc_settings_simaai_dual_m2_8l = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_933MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_80_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x42,
            .memdqvref = 0x4a,
            .phyvref = 0x18,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_24_OHM,
            .txodt = PHY_DDR_TXODT_53_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x10,
            .memdqvref = 0x51,
            .phyvref = 0x10,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_30_OHM,
            .txodt = PHY_DDR_TXODT_53_OHM,
            .mempdds = PHY_DDR_MEMIMP_80_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x40,
            .memdqvref = 0x51,
            .phyvref = 0x12,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_53_OHM,
            .mempdds = PHY_DDR_MEMIMP_48_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x44,
            .memdqvref = 0x4e,
            .phyvref = 0x12,
        },
    },
};

static struct ddrc_settings ddrc_settings_simaai_dual_m2_10l = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_933MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_69_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x42,
            .memdqvref = 0x40,
            .phyvref = 0x19,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_69_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x17,
            .memdqvref = 0x1c,
            .phyvref = 0x19,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_60_OHM,
            .mempdds = PHY_DDR_MEMIMP_120_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x44,
            .memdqvref = 0x40,
            .phyvref = 0x16,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_40_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x1d,
            .memdqvref = 0x1d,
            .phyvref = 0x10,
        },
    },
};

static struct ddrc_settings ddrc_settings_simaai_hhhl = {
    .ddrc_mask = 0xf,
    .freq = PHY_DDR_FREQ_933MHz,
    .chip_settings = {
        [0] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_48_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x40,
            .memdqvref = 0x1d,
            .phyvref = 0x14,
        },
        [1] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_44_OHM,
            .mempdds = PHY_DDR_MEMIMP_40_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x1c,
            .memdqvref = 0x41,
            .phyvref = 0x13,
        },
        [2] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_60_OHM,
            .mempdds = PHY_DDR_MEMIMP_80_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x46,
            .memdqvref = 0x1b,
            .phyvref = 0x16,
        },
        [3] = {
            .tximp = PHY_DDR_TXIMP_28_OHM,
            .atximp = PHY_DDR_ATXIMP_40_OHM,
            .txodt = PHY_DDR_TXODT_48_OHM,
            .mempdds = PHY_DDR_MEMIMP_60_OHM,
            .memcaodt = PHY_DDR_MEMIMP_240_OHM,
            .memdqodt = PHY_DDR_MEMIMP_40_OHM,
            .memcavref = 0x41,
            .memdqvref = 0x40,
            .phyvref = 0x15,
        },
    },
};

static struct ddr_id_settings id_settings[] = {
    [0] = {
        .id = DAVINCI_DVT_COMBO_BOARD,
        .ddr = &ddrc_settings_simaai_dvt_800mhz,
    },
    [1] = {
        .id = DAVINCI_DVT_933MHZ_BOARD,
        .ddr = &ddrc_settings_simaai_dvt_933mhz,
    },
    [2] = {
        .id = DAVINCI_CHAR_BOARD,
        .ddr = &ddrc_settings_simaai_charboard,
    },
    [3] = {
        .id = DAVINCI_8L_DUAL_M2_BOARD,
        .ddr = &ddrc_settings_simaai_dual_m2_8l,
    },
    [4] = {
        .id = DAVINCI_10L_DUAL_M2_BOARD,
        .ddr = &ddrc_settings_simaai_dual_m2_10l,
    },
    [5] = {
        .id = DAVINCI_HHHL,
        .ddr = &ddrc_settings_simaai_hhhl,
    },
};

typedef int32_t (*get_sequence_t)(struct init_sequence **sequences);

static get_sequence_t sequences[PHY_DDR_FREQ_NUM] = {
    [PHY_DDR_FREQ_533MHz] = get_sequence_init_ddr_533MHz,
    [PHY_DDR_FREQ_800MHz] = get_sequence_init_ddr_800MHz,
    [PHY_DDR_FREQ_933MHz] = get_sequence_init_ddr_933MHz,
    [PHY_DDR_FREQ_ZEBU] = get_sequence_init_ddr_zebu,
};

static uint32_t freqs[PHY_DDR_FREQ_NUM] = {
    [PHY_DDR_FREQ_533MHz] = 533,
    [PHY_DDR_FREQ_800MHz] = 800,
    [PHY_DDR_FREQ_933MHz] = 933,
    [PHY_DDR_FREQ_ZEBU] = 933,
};

static struct ddrc ddrc_g = {
    .sequences = NULL,
    .firmwares = NULL,
    .addrs = {
        {
            .ddrc_base = 0x05800000,
            .phy_base = 0x03800000,
            .rst_addr = PRC_BASE + PRC_REG__CKG_RST_REG__DMS0_CK_RST_ADDR,
            .pwr_reg1_addr = PRC_BASE + PRC_REG__POR_STAT_REG__TRT_HPI_STAT_ADDR,
            .pwr_reg1_mask = (0x3 << 0),
        },
        {
            .ddrc_base = 0x05810000,
            .phy_base = 0x04000000,
            .rst_addr = PRC_BASE + PRC_REG__CKG_RST_REG__DMS1_CK_RST_ADDR,
            .pwr_reg1_addr = PRC_BASE + PRC_REG__POR_STAT_REG__TRT_HPI_STAT_ADDR,
            .pwr_reg1_mask = (0x3 << 6),
        },
        {
            .ddrc_base = 0x05820000,
            .phy_base = 0x04800000,
            .rst_addr = PRC_BASE + PRC_REG__CKG_RST_REG__DMS2_CK_RST_ADDR,
            .pwr_reg1_addr = PRC_BASE + PRC_REG__POR_STAT_REG__TRT_HPI_STAT_ADDR,
            .pwr_reg1_mask = (0x3 << 12),
        },
        {
            .ddrc_base = 0x05830000,
            .phy_base = 0x05000000,
            .rst_addr = PRC_BASE + PRC_REG__CKG_RST_REG__DMS3_CK_RST_ADDR,
            .pwr_reg1_addr = PRC_BASE + PRC_REG__POR_STAT_REG__TRT_HPI_STAT_ADDR,
            .pwr_reg1_mask = (0x3 << 18),
        },
    },
    .settings = NULL,
};

struct ddrc_settings *get_ddrc_settings(void)
{
    int i;
    enum board_id id = shmem_ocm_get_hwid();

    for (i = 0; i < ARRAY_SIZE(id_settings); i++)
        if (id == id_settings[i].id)
            return id_settings[i].ddr;

    return id_settings[0].ddr;
}

struct ddrc *get_ddrc(void)
{
    int32_t res = 0;

    res = get_firmware_firmware_ddr(&ddrc_g.firmwares);
    if (res != PHY_DDR_FIRMWARE_NUM)
    {
        printf("DDR INIT: Error. Wrong number of firmwares\n");
        return NULL;
    }
    ddrc_g.settings = get_ddrc_settings();
    res = sequences[ddrc_g.settings->freq](&ddrc_g.sequences);
    if (res < 0)
    {
        printf("DDR INIT: Error. Wrong number of sequences\n");
        return NULL;
    }

    return &ddrc_g;
}

uint32_t freq_to_uint(enum ddr_freq freq)
{
    return freqs[freq];
}

#if (DIAGNOSTIC_TEST == 4)
static init_element_t seq5_diag_ddr[] = {
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x50000, .value = 0x4},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x54200, .value = 0x5},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54200, .value = 0x0004},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54201, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54202, .value = 0xfe00},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54203, .value = 0x00fe},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54206, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54207, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x00032, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0009},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0000},
    {.type = PHY_INIT_TYPE_RUN, .addr = 0x5420b, .value = 0x2},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x5420b, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x5420c, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x5420d, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x5420e, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x5420f, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54210, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54211, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54212, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54213, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54214, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54215, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0x54216, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
};
#elif (DIAGNOSTIC_TEST == 5)
static init_element_t seq5_diag_ddr[] = {
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x50000, .value = 0x4},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x54200, .value = 0x5},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54200, .value = 0x0005},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54201, .value = 0x0002},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54202, .value = 0xfe00},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54203, .value = 0x01fe},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54204, .value = 0x0101},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54205, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54206, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54207, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54208, .value = 0xaaaa},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54209, .value = 0xaaaa},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x00032, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0009},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0000},
    {.type = PHY_INIT_TYPE_RUN, .addr = 0x0, .value = 0x0},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DUMPEYE, .addr = 0x5420b, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
};
#elif (DIAGNOSTIC_TEST == 6)
static init_element_t seq5_diag_ddr[] = {
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_DEBUG, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x50000, .value = 0x4},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0},
    {.type = PHY_INIT_TYPE_FIRMWARE, .addr = 0x54200, .value = 0x6},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54200, .value = 0x0005},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54201, .value = 0x0002},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54202, .value = 0xfe00},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54203, .value = 0x01fe},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54204, .value = 0x0101},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54205, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54206, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54207, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54208, .value = 0xaaaa},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x54209, .value = 0xaaaa},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0x00032, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0009},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0000},
    {.type = PHY_INIT_TYPE_RUN, .addr = 0x0, .value = 0x0},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0099, .value = 0x0001},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x0000},
    {.type = PHY_INIT_TYPE_DUMPEYE, .addr = 0x5420b, .value = 0x0000},
    {.type = PHY_INIT_TYPE_PHY, .addr = 0xd0000, .value = 0x1},
};
#endif

static inline void prc_write(uint64_t addr, uint32_t data)
{
    *((volatile uint32_t *)(addr)) = data;
}

static inline uint32_t prc_read(uint64_t addr)
{
    return *((volatile uint32_t *)(addr));
}

static void dms_out_of_reset(int blk, int flag, uint64_t addr)
{
    uint32_t val = prc_read(addr);

    if (flag == 0)
    { // pre reset
        /* Enable clocks and pull APB interface out of reset */
        val = (val & ~0x3ff) | (0x31f & 0x3ff);
        prc_write(addr, val);

        val = prc_read(addr);
        udelay(10);

        val = (val & ~0x3ff) | (0x13f & 0x3ff);
        prc_write(addr, val);
    }
    else if (flag == 1)
    { // post reset
        /* Pull DDRC and Phy outof reset */
        val = (val & ~0x4c0) | (0x4c0 & 0x4c0);
        prc_write(addr, val);
    }
}

void sima_ddr_init(void)
{
    int32_t res = 0, j; //, k = 0, test_count;
    uint32_t summary[4] = {0};
    // uint32_t errors = 0, base;
    struct ddrc *ddrc = get_ddrc();

    if (ddrc == NULL)
        return;

    ddrc->sequences[PHY_INIT_DDR_PREPARE_MAILBOX].elements = (void *)&seq_prepare_mailbox;
    ddrc->sequences[PHY_INIT_DDR_PREPARE_MAILBOX].size = ARRAY_SIZE(seq_prepare_mailbox);
#if ((DIAGNOSTIC_TEST == 4) || (DIAGNOSTIC_TEST == 5) || (DIAGNOSTIC_TEST == 6))
    ddrc->sequences[PHY_INIT_DDR_DIAGNOSTIC].elements = &seq5_diag_ddr;
    ddrc->sequences[PHY_INIT_DDR_DIAGNOSTIC].size = ARRAY_SIZE(seq5_diag_ddr);
#endif

    printf("\nDDR INIT: Target DDR controller frequency: %dMHz\n", freq_to_uint(ddrc->settings->freq));
    for (j = 0; j < PHY_DDR_MAX_CONTROLLERS; j++)
    {
        if (!(ddrc->settings->ddrc_mask & (1 << j)))
            continue;
        res = 0;
        debug("DDR INIT: Bringing controller %d from reset (0)\n", j);
        dms_out_of_reset(j, 0, ddrc->addrs[j].rst_addr);
        debug("DDR INIT: Brought controller %d from reset (0), starting prereset\n", j);
        RUN_DDR_SEQUENCE(PHY_INIT_DDR_PRERESET, ddrc);
        debug("DDR INIT: Prereset completed for controller %d, bringing controller from reset (1)\n", j);
        dms_out_of_reset(j, 1, ddrc->addrs[j].rst_addr);
        prc_write(ddrc->addrs[j].pwr_reg1_addr,
                  prc_read(ddrc->addrs[j].pwr_reg1_addr) | ddrc->addrs[j].pwr_reg1_mask);
        debug("DDR INIT: Brought controller %d from reset (1), starting postreset\n", j);
        RUN_DDR_SEQUENCE(PHY_INIT_DDR_POSTRESET, ddrc);
        debug("DDR INIT: Postreset completed for controller %d, preparing mailbox\n", j);
        RUN_DDR_SEQUENCE(PHY_INIT_DDR_PREPARE_MAILBOX, ddrc);
        debug("DDR INIT: Preparing mailboxes completed for controller %d, running 2D training\n", j);
        RUN_DDR_SEQUENCE(PHY_INIT_DDR_2D_TRAINING, ddrc);
#if ((DIAGNOSTIC_TEST == 4) || (DIAGNOSTIC_TEST == 5) || (DIAGNOSTIC_TEST == 6))
        test_count = 1;
        while ((res == 0) && (test_count > 0))
        {
            debug("DDR INIT: Going to run diagnostic of controller %d, runs left: %d\n", j, test_count);
            test_count--;
            RUN_DDR_SEQUENCE_BREAK(PHY_INIT_DDR_DIAGNOSTIC, ddrc);
            k++;
            if (k < 6)
            {
                seq5_diag_ddr[11].value = 0;
                seq5_diag_ddr[12].value = 0;
            }
            else if (k < 16)
            {
                seq5_diag_ddr[11].value = 1 << k;
                seq5_diag_ddr[12].value = 0;
            }
            else if (k < 32)
            {
                seq5_diag_ddr[11].value = 0;
                seq5_diag_ddr[12].value = 1 << (k - 16);
            }
            else
                k = 0;
        }
#endif
        if (res == 0)
            summary[j] = 1;
        debug("DDR INIT: Training completed for controller %d, running final sequence\n", j);
        RUN_DDR_SEQUENCE(PHY_INIT_DDR_FINAL, ddrc);
        debug("DDR INIT: Initialization of controller %d completed!\n", j);
    }

    if (res == 0)
    {
        printf("DDR INIT: DDR initialization successful for all controllers\n");
    }
    else
    {
        printf("DDR INIT: Error. Some initialization sequences failed\n");
        while (1)
            ;
    }

    printf("DDR INITIALIZATION SUMMARY\n");
    for (j = 0; j < 4; j++)
        printf("DDR %d: %s\n", j, summary[j] ? "PASSED" : "FAILED");
}
