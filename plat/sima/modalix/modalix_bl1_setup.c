
#include <arch_helpers.h>
#include <assert.h>
#include <errno.h>

#include <bl1/bl1.h>
#include <common/tbbr/tbbr_img_def.h>
#include <lib/mmio.h>
#include <platform_def.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <sima_common.h>
#include <sima_io.h>
#include <firmware_ddr_modalix.h>
#include <simaai_ddr_utils.h>
#include <drivers/delay_timer.h>
#include <drivers/generic_delay_timer.h>

static meminfo_t bl1_tzram_layout;

struct meminfo *bl1_plat_sec_mem_layout(void)
{
    bl1_tzram_layout.total_base = PLATFORM_BL_RAM_BASE;
    bl1_tzram_layout.total_size = PLATFORM_BL_RAM_SIZE;
    return &bl1_tzram_layout;
}

unsigned int plat_get_syscnt_freq2(void)
{
    return PLATFORM_SYS_COUNTER_FREQ_IN_HZ;
}

void bl1_early_platform_setup(void)
{
    sima_console_boot_init();
    generic_delay_timer_init();
    /* Nothing writes CNTFRQ_EL0 until BL31 brings up PSCI, so anything in BL1
     * that reads it back to scale cntvct_el0 deltas (the DDR init timing
     * prints) divides by zero-turned-one and reports raw ticks. */
    write_cntfrq_el0(plat_get_syscnt_freq2());
}

void bl1_platform_setup(void)
{
    /* DDR-PHY bring-up pokes device registers and runs with the MMU off. */
    sima_ddr_init();

    shmem_ocm_set_ddr_init_done();

    /* DDR is up and the PHY pokes are done: enable the MMU so the image-load
     * path reads the FIP and writes BL2 as Normal cached memory (with the MMU
     * off, DRAM is Device memory and io_fip/memcpy would take alignment
     * faults). BL1 runs at EL3. */
    sima_map_load_regions();
    enable_mmu_el3(0);

    /* Have tRoot stage the TBBR FIP into DRAM, then bring up io_fip/io_memmap
     * so BL1 loads+verifies BL2 from the FIP itself (no per-image mailbox). */
    sima_fip_io_setup(1);
}

void bl1_plat_arch_setup(void)
{
#if 0
    volatile shmem_ocm_s *shmem_ocm_addr = (volatile shmem_ocm_s *)(SHMEM_OCM_ADDR);
    
    printf(" Add RW OCM  \n");
    mmap_add_region(BL1_RW_BASE, BL1_RW_BASE,
                    0x40000,
                    MT_MEMORY | MT_RW | MT_SECURE);

    printf("Code region\n");
    mmap_add_region(BL1_RO_BASE, BL1_RO_BASE,
                    0x20000,
                    MT_CODE | MT_SECURE);
    mmap_add_region(BL2_BASE, BL2_BASE,
                    0x6000,
                    MT_CODE | MT_SECURE);
    /*mmap_add_region(BL31_BASE, BL31_BASE,
                    0xF000,
                    MT_CODE | MT_SECURE);
*/
    /*
        printf("Read Only Data Region\n");
        mmap_add_region(BL_RO_DATA_BASE, BL_RO_DATA_BASE,
                        BL_RO_DATA_END,
                        MT_RO_DATA | MT_SECURE);
    */
    printf("Map TROOT SHMEM\n");
    mmap_add_region(SHMEM_OCM_ADDR, SHMEM_OCM_ADDR,
                    SHMEM_OCM_SZ,
                    MT_DEVICE | MT_RW | MT_SECURE);

    printf("Map DDR init MailBox");
    mmap_add_region(MAILBOX_OCM_ADDR, MAILBOX_OCM_ADDR,
                    SHMEM_OCM_SZ,
                    MT_MEMORY | MT_RW | MT_SECURE);

    mmap_add_region(PLATFORM_BL_RAM_BASE, PLATFORM_BL_RAM_BASE,
                    PLATFORM_BL_RAM_SIZE,
                    MT_MEMORY | MT_RW | MT_SECURE);
    printf("Remap Devices");
    mmap_add_region(PLATFORM_DEVICE_BASE, PLATFORM_DEVICE_BASE,
                    PLATFORM_DEVICE_SIZE,
                    MT_DEVICE | MT_RW | MT_SECURE);

    /* Create the page tables to reflect the above mappings */
    init_xlat_tables();

    enable_mmu_el3(0);
#endif
}
