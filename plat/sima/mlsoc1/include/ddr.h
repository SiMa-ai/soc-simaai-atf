#ifndef ATF_NEW_DDR_H_H
#define ATF_NEW_DDR_H_H

#include <platform_def.h>
#include <sima_io.h>

#define PHY_DDR_MAX_CONTROLLERS 4

enum phy_init_sequnence
{
    PHY_INIT_DDR_PRERESET,
    PHY_INIT_DDR_POSTRESET,
    PHY_INIT_DDR_1D_TRAINING,
    PHY_INIT_DDR_2D_TRAINING,
    PHY_INIT_DDR_NO_TRAINING,
    PHY_INIT_DDR_DIAGNOSTIC,
    PHY_INIT_DDR_STORE,
    PHY_INIT_DDR_FINAL,
    PHY_INIT_DDR_PREPARE_MAILBOX,
    PHY_INIT_ETH_PREVRRESET,
    PHY_INIT_ETH_POSTVRRESET,
    PHY_INIT_NUM,
};

enum phy_ddr_firmware
{
    PHY_DDR_FIRMWARE_1D_CODE,
    PHY_DDR_FIRMWARE_1D_DATA,
    PHY_DDR_FIRMWARE_2D_CODE,
    PHY_DDR_FIRMWARE_2D_DATA,
#if ((DIAGNOSTIC_TEST == 4) || (DIAGNOSTIC_TEST == 5) || (DIAGNOSTIC_TEST == 6))
    PHY_DDR_FIRMWARE_DIAG_CODE,
    PHY_DDR_FIRMWARE_DIAG_DATA,
#endif
    PHY_DDR_FIRMWARE_NUM,
};

enum init_type
{
    PHY_INIT_TYPE_WRITE,
    PHY_INIT_TYPE_READ,
    PHY_INIT_TYPE_POLL,
    PHY_INIT_TYPE_PHY,
    PHY_INIT_TYPE_FIRMWARE,
    PHY_INIT_TYPE_RUN,
    PHY_INIT_TYPE_DEBUG,
    PHY_INIT_TYPE_DUMPEYE,
    PHY_INIT_TYPE_PHYPOLL,
    PHY_INIT_TYPE_DDRCSETTINGS,
    PHY_INIT_TYPE_PHYSETTINGS,
    PHY_INIT_TYPE_NUM
};

struct init_element
{
    enum init_type type;
    uint32_t addr;
    uint32_t value;
};

typedef uint16_t firmware_value_t;

struct init_sequence
{
    struct init_element *elements;
    uint32_t size;
};

struct firmware
{
    firmware_value_t *values;
    uint32_t addr;
    uint32_t size;
};

enum ddr_tximp
{
    PHY_DDR_TXIMP_480_OHM = 0x041,
    PHY_DDR_TXIMP_240_OHM = 0x082,
    PHY_DDR_TXIMP_160_OHM = 0x0C3,
    PHY_DDR_TXIMP_120_OHM = 0x208,
    PHY_DDR_TXIMP_96_OHM = 0x249,
    PHY_DDR_TXIMP_80_OHM = 0x28A,
    PHY_DDR_TXIMP_69_OHM = 0x2CB,
    PHY_DDR_TXIMP_60_OHM = 0x618,
    PHY_DDR_TXIMP_53_OHM = 0x659,
    PHY_DDR_TXIMP_48_OHM = 0x69A,
    PHY_DDR_TXIMP_44_OHM = 0x6DB,
    PHY_DDR_TXIMP_40_OHM = 0xE38,
    PHY_DDR_TXIMP_37_OHM = 0xE79,
    PHY_DDR_TXIMP_34_OHM = 0xEBA,
    PHY_DDR_TXIMP_32_OHM = 0xEFB,
    PHY_DDR_TXIMP_30_OHM = 0xFBE,
    PHY_DDR_TXIMP_28_OHM = 0xFFF,
};

enum ddr_atximp
{
    PHY_DDR_ATXIMP_120_OHM = 0x000,
    PHY_DDR_ATXIMP_60_OHM = 0x021,
    PHY_DDR_ATXIMP_40_OHM = 0x063,
    PHY_DDR_ATXIMP_30_OHM = 0x0E7,
    PHY_DDR_ATXIMP_24_OHM = 0x1EF,
    PHY_DDR_ATXIMP_20_OHM = 0x3FF,
};

enum ddr_txodt
{
    PHY_DDR_TXODT_480_OHM = 0x040,
    PHY_DDR_TXODT_240_OHM = 0x080,
    PHY_DDR_TXODT_160_OHM = 0x0C0,
    PHY_DDR_TXODT_120_OHM = 0x200,
    PHY_DDR_TXODT_96_OHM = 0x240,
    PHY_DDR_TXODT_80_OHM = 0x280,
    PHY_DDR_TXODT_69_OHM = 0x2C0,
    PHY_DDR_TXODT_60_OHM = 0x600,
    PHY_DDR_TXODT_53_OHM = 0x640,
    PHY_DDR_TXODT_48_OHM = 0x680,
    PHY_DDR_TXODT_44_OHM = 0x6C0,
    PHY_DDR_TXODT_40_OHM = 0xE00,
    PHY_DDR_TXODT_37_OHM = 0xE40,
    PHY_DDR_TXODT_34_OHM = 0xE80,
    PHY_DDR_TXODT_32_OHM = 0xEC0,
    PHY_DDR_TXODT_30_OHM = 0xF80,
    PHY_DDR_TXODT_28_OHM = 0xFC0,
};

enum ddr_memimp
{
    PHY_DDR_MEMIMP_240_OHM = 0x1,
    PHY_DDR_MEMIMP_120_OHM = 0x2,
    PHY_DDR_MEMIMP_80_OHM = 0x3,
    PHY_DDR_MEMIMP_60_OHM = 0x4,
    PHY_DDR_MEMIMP_48_OHM = 0x5,
    PHY_DDR_MEMIMP_40_OHM = 0x6,
};

enum ddr_freq
{
    PHY_DDR_FREQ_533MHz,
    PHY_DDR_FREQ_800MHz,
    PHY_DDR_FREQ_933MHz,
    PHY_DDR_FREQ_ZEBU,
    PHY_DDR_FREQ_NUM,
};

struct chip_settings
{
    enum ddr_tximp tximp;
    enum ddr_atximp atximp;
    enum ddr_txodt txodt;
    enum ddr_memimp mempdds;
    enum ddr_memimp memcaodt;
    enum ddr_memimp memdqodt;
    int8_t memcavref;
    int8_t memdqvref;
    uint32_t phyvref;
};

struct ddrc_settings
{
    struct chip_settings chip_settings[PHY_DDR_MAX_CONTROLLERS];
    uint32_t ddrc_mask;
    enum ddr_freq freq;
};

struct ddrc_addrs
{
    uint32_t ddrc_base;
    uint32_t phy_base;
    uint32_t rst_addr;
    uint32_t pwr_reg1_addr;
    uint32_t pwr_reg1_mask;
};

struct ddrc
{
    struct ddrc_settings *settings;
    struct init_sequence *sequences;
    struct firmware *firmwares;
    struct ddrc_addrs addrs[PHY_DDR_MAX_CONTROLLERS];
};

struct ddr_id_settings
{
    enum board_id id;
    struct ddrc_settings *ddr;
};

// Funcs..
int32_t
get_firmware_firmware_ddr(struct firmware **firmwares);

int32_t get_sequence_init_ddr_533MHz(struct init_sequence **sequences);
int32_t get_sequence_init_ddr_800MHz(struct init_sequence **sequences);
int32_t get_sequence_init_ddr_933MHz(struct init_sequence **sequences);
int32_t get_sequence_init_ddr_zebu(struct init_sequence **sequences);

int32_t run_sequence(uint64_t cbase, uint64_t phybase, struct init_sequence s, struct firmware *f, int32_t fs, struct chip_settings *sets);

void sima_ddr_init(void);
#endif // ATF_NEW_DDR_H_H