#ifndef SIMA_SIMA_IO_H
#define SIMA_SIMA_IO_H

#include <stdio.h>

enum board_id
{
    DAVINCI_DVT_COMBO_BOARD = 0x00000011,
    DAVINCI_DVT_933MHZ_BOARD = 0x00001011,
    DAVINCI_CHAR_BOARD = 0x00000021,
    DAVINCI_8L_DUAL_M2_BOARD = 0x00000031,
    DAVINCI_10L_DUAL_M2_BOARD = 0x00001031,
    DAVINCI_HHHL = 0x00000041,
};

#define SHMEM_OCM_ADDR 0x2F0000
#define MAILBOX_OCM_ADDR 0xc0000
#define SHMEM_OCM_SZ 4096 // 4K

typedef struct __attribute__((packed))
{
    uint8_t factory_mac[6]; // 6 bytes - 0x68, 0xE1, 0x54, 0xXX, 0xXX, 0xXX
    uint32_t hwid;
    uint32_t altboot;
    uint32_t uboot_run_status;
    uint32_t pcie_enabled;
    uint32_t atf_run_status;
    uint32_t atf_load_in_progress;
    uint16_t ddr_init_done;
    uint64_t secondary_cores_address;
    uint64_t secondary_cores_ddr_address;
} shmem_ocm_s;

int32_t shmem_ocm_get_hwid();
uint32_t shmem_ocm_get_atf_load_in_progress(void);
void shmem_ocm_set_atf_run_status(uint32_t state);
void shmem_ocm_set_secodary_cores_loop(void);
void shmem_ocm_set_secodary_cores_loop_uboot(void);
void shmem_ocm_set_ddr_init_done(void);

#endif // SIMA_SIMA_IO_H