
#include <plat/common/common_def.h>

#ifndef ATF_NEW_PLATFORM_DEF_H
#define ATF_NEW_PLATFORM_DEF_H

#define PLATFORM_CLUSTER_COUNT 1
#define PLATFORM_SYSTEM_COUNT 1
#define PLATFORM_CPUS_PER_CLUSTER 8
#define PLATFORM_MAX_PE_PER_CPU 2

#define PLATFORM_PRIMARY_CPU 0x0

#define PLATFORM_CORE_COUNT 16 //(U(PLATFORM_CLUSTER_COUNT) * U(PLATFORM_CPUS_PER_CLUSTER) * U(PLATFORM_MAX_PE_PER_CPU))

#define PLATFORM_LINKER_FORMAT "elf64-littleaarch64"
#define PLATFORM_LINKER_ARCH aarch64
#define PLATFORM_STACK_SIZE U(0x1000)
#define CACHE_WRITEBACK_GRANULE 64

#define PLAT_NUM_PWR_DOMAINS 18 //(U(PLATFORM_CLUSTER_COUNT) + PLATFORM_CORE_COUNT + U(1))

#define PLAT_MAX_PWR_LVL U(2)
#define PLAT_MAX_OFF_STATE U(3)
#define PLAT_MAX_RET_STATE U(2)

/*
 * Rate the system counter actually ticks at. This is what gets written to
 * CNTFRQ_EL0, which every lower exception level can only read, so BL33 and the
 * kernel scale all their delays by it. Getting it wrong does not make anything
 * fail visibly - it just makes every timeout wrong by the same ratio.
 */
#define PLATFORM_SYS_COUNTER_FREQ_IN_HZ U(25000000)

// UART for Secure world
#define PLATFORM_UART_BASE 0x401a000 //sio1_uart2
#define PLATFORM_UART_BASE1 0x401c000
#define PLATFORM_UART_CLK_IN_HZ U(250000000)
#define PLATFORM_UART_CONSOLE_BAURDRATE 115200

#define PLATFORM_CRASH_UART_BASE PLATFORM_UART_BASE
#define PLATFORM_CRASH_UART_CLK_IN_HZ PLATFORM_UART_CLK_IN_HZ

/* ====================================================================
 * BL1 Memory Map (Adjusted for heavy DDR PHY drivers + MbedTLS)
 * ==================================================================== */

/* 1. BL1 ROM (1 MB) */
#define BL1_RO_BASE                 0x00000000
#define BL1_RO_SIZE                 0x00100000              /* 1024 KB (1 MB) */
#define BL1_RO_LIMIT                (BL1_RO_BASE + BL1_RO_SIZE) /* 0x00100000 */

/* 2. BL1 RAM (Expanded from 256KB to 1024KB to fit large DDR tables & stacks) */
#define BL1_RW_BASE                 0x00100000              /* Starts at 1 MB boundary */
#define BL1_RW_SIZE                 0x00100000              /* 1024 KB (1 MB) */
#define BL1_RW_LIMIT                (BL1_RW_BASE + BL1_RW_SIZE) /* 0x00200000 */


/* 3. BL2 Memory Layout (Moved to 2 MB boundary past BL1_RW_LIMIT) */
#define BL2_BASE                    0x00200000              /* Starts at 2 MB boundary */
#define BL2_MAX_SIZE                0x00080000              /* 512 KB */
#define BL2_LIMIT                   (BL2_BASE + BL2_MAX_SIZE) /* 0x00280000 */

/* 4. Secure-RAM scratch handed to BL2 (bl1_plat_sec_mem_layout). BL1's default
 * bl1_plat_handle_post_image_load() writes BL2's meminfo_t at total_base, so
 * this must NOT alias BL1_RW_BASE - doing so lands the struct on the first
 * bytes of BL1's own .data. Sits just past BL2, as it did before BL1_RW grew. */
#define PLATFORM_BL_RAM_BASE        BL2_LIMIT               /* 0x00280000 */
#define PLATFORM_BL_RAM_SIZE        0x00008000              /* 32 KB */

#define BL31_BASE 0x1160000000
/* 256 KB: room for BL31's own translation tables (BL32 starts at +1 MB). */
#define BL31_MAX_SIZE 0x40000
#define BL31_LIMIT (BL31_BASE + BL31_MAX_SIZE)

#define BL32_BASE 0x1160100000
#define BL32_MAX_SIZE 0x100000
#define BL32_LIMIT (BL32_BASE + BL32_MAX_SIZE)

#define BL33_BASE 0x1000000000
#define BL33_MAX_SIZE 0x200000
#define BL33_LIMIT (BL33_BASE + BL33_MAX_SIZE)

#define PLAT_PHY_ADDR_SPACE_SIZE (1ULL << 41)
#define PLAT_VIRT_ADDR_SPACE_SIZE (1ULL << 48)

/* Where tRoot stages the TBBR FIP, as the A65 sees it. tRoot copies to its s/w
 * address 0xB0200000, which the ENABLE_SECURE STU map (ddr_at_4GB) aliases to
 * A65 PA 0x1160200000 (tRoot 0xB0000000 window <-> A65 0x1160000000). tRoot
 * publishes this A65 PA in OCM fip_addr; this must equal troot loader.h
 * FIP_DDR_BASE_A65. BL1/BL2 map it so io_fip/io_memmap can read the FIP as
 * Normal cached memory once the MMU is enabled. */
#define SIMAAI_FIP_DDR_BASE 0x1160200000ULL
/* 3 MB: must match troot loader.h FIP_IMG_SPI_SZ. The FIP holds BL33 (~1.6 MB) +
 * the OP-TEE pager (~688 KB) + certs (~2.3 MB) and overflowed the old 2 MB
 * window. Staged at 0x1160200000 (right after BL32_LIMIT), runs to 0x1160500000
 * - no overlap with BL31/BL32 load areas. */
#define SIMAAI_FIP_DDR_SIZE 0x300000ULL

#define PLATFORM_DEVICE_BASE 0x700000
#define PLATFORM_DEVICE_SIZE 0x1F00000000

//#define CPU_MAILBOX_BASE 0x1400000000UL
#define CPU_MAILBOX_BASE 0x710000
#define SECONDARY_CORE_BOOT_POLL_BASE 0x5F0000  //SHMEM_OCM_ADDR

#define GIC_BASE 0x5400000
#define GICR_OFFSET 0xC0000
#define GICD_OFFSET 0x0
#define GICD_BASE (GIC_BASE + GICD_OFFSET)
#define GICR_BASE (GIC_BASE + GICR_OFFSET)
#define GICR_SIZE 0x400000

// this is only for BL1
/* Enough translation tables for the BL1/BL2 load-time map: low BL region, OCM,
 * UART window, the FIP, and (BL2) the BL31/BL32/BL33 load blocks - all mapped
 * as 2 MB blocks. */
#ifdef IMAGE_BL31
#define MAX_XLAT_TABLES 16
#else
#define MAX_XLAT_TABLES 8
#endif
#define MAX_MMAP_REGIONS (9 + 7)

#define MAX_IO_DEVICES 3
#define MAX_IO_HANDLES 4
#endif // ATF_NEW_PLATFORM_DEF_H
