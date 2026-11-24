#ifndef SIMA_SIMA_IO_H
#define SIMA_SIMA_IO_H

#include <stddef.h>
#include <stdio.h>
#include <shmem.h>
#include <lib/cassert.h>

#define SHMEM_OCM_ADDR 0x5F0000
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
	uint64_t src_addr;
	uint64_t len;
	uint16_t secure_boot;
	uint32_t mla_freq;
	uint8_t  u_boot_src;
	/* Present in troot boot0/src/ocm.c between u_boot_src and the TBBR
	 * hand-off block; must be mirrored here or every field below is 8 bytes
	 * misaligned vs what tRoot writes (fip_addr/fip_len/rotpk_* would be
	 * read from the wrong offset). */
	uint32_t ddr_tuning_available;
	uint32_t ddr_tuning_address;
	uint32_t active_slot;       /* A/B: boot0 slot BBR booted (0=A, 1=B) */
	/* Written by tRoot for U-Boot, not read here, but they sit in front of
	 * the TBBR block and so decide where it starts. Mirrored so the
	 * hand-off below is read from where tRoot wrote it. */
	uint32_t emmc_boot_slot;    /* A/B: slot u-boot.bin/fip.bin came from */
	uint32_t boot_retry_count;  /* watchdog boot-attempt count           */
	/* --- A65 TBBR hand-off (tRoot -> A65) -------------------------------
	 * Byte-identical to troot boot0/src/ocm.c. tRoot injects the Root-of-
	 * Trust anchor + FIP location here before releasing the A65; the A65
	 * TF-A reads them (plat_get_rotpk_info / io_memmap FIP). rotpk_valid
	 * must equal ROTPK_HANDOFF_MAGIC before rotpk_hash is trusted.
	 *
	 * This block is the tail of the structure, and upstream adds its own
	 * U-Boot-facing fields in front of it -- so every such addition moves
	 * the block. SHMEM_TBBR_HANDOFF_OFFSET below pins where tRoot puts it:
	 * a mismatch fails this build instead of BL1 reading fip_addr from the
	 * wrong bytes and resetting the SoC with nothing on the console. */
	uint32_t rotpk_valid;       /* ROTPK_HANDOFF_MAGIC when populated  */
	uint8_t  rotpk_hash[32];    /* SHA-256 of the ROT public key       */
	uint64_t fip_addr;          /* where tRoot loaded fip.bin (A65 PA) */
	uint64_t fip_len;           /* size of the loaded FIP              */
} shmem_ocm_s;

/* Byte offset of rotpk_valid in shmem_ocm_s. Must equal the value asserted in
 * troot boot0/src/ocm.c; bump both together when a field is added above. */
#define SHMEM_TBBR_HANDOFF_OFFSET 91U
CASSERT(offsetof(shmem_ocm_s, rotpk_valid) == SHMEM_TBBR_HANDOFF_OFFSET,
	assert_shmem_tbbr_handoff_offset_matches_troot);

uint32_t shmem_ocm_get_atf_load_in_progress(void);
void shmem_ocm_set_atf_run_status(uint32_t state);
void shmem_ocm_set_atf_load_done(void);
void shmem_ocm_set_secodary_cores_loop(void);
void shmem_ocm_set_secodary_cores_loop_uboot(void);
void shmem_ocm_set_ddr_init_done(void);

/* Secure-boot FIP hand-off (modalix_rotpk.c): tRoot publishes where it staged
 * the TBBR FIP in DRAM; the A65 reads images + certs from there. */
uint64_t simaai_get_fip_base(void);
uint64_t simaai_get_fip_size(void);

/* Bring up the io_fip/io_memmap devices over the tRoot-staged FIP. BL1 passes
 * trigger_troot=1 to first ask tRoot to load the FIP into DRAM (ATF_LOAD_FIP);
 * BL2 passes 0 because the FIP is already resident. */
void sima_fip_io_setup(int trigger_troot);

/* Map the BL1/BL2 load-time regions and build the page tables. The caller
 * enables the MMU at its own EL afterwards (BL1: EL3, BL2: EL1). */
void sima_map_load_regions(void);

#endif // SIMA_SIMA_IO_H
