#include <assert.h>
#include <errno.h>
#include <arch_helpers.h>
#include <common/debug.h>
#include <common/tbbr/tbbr_img_def.h>
#include <common/uuid.h>
#include <drivers/fwu/fwu_metadata.h>
#include <drivers/io/io_driver.h>
#include <drivers/io/io_fip.h>
#include <drivers/io/io_memmap.h>
#include <drivers/io/io_storage.h>
#include <drivers/partition/partition.h>
#include <common/desc_image_load.h>
#include <lib/utils.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <tools_share/firmware_image_package.h>

#include <platform_def.h>
#include <sima_common.h>
#include <sima_io.h>

static bl_mem_params_node_t bl2_mem_params_descs[] = {
    /* Fill BL31 related information */
    {
        .image_id = BL31_IMAGE_ID,

        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t,
                              SECURE | EXECUTABLE | EP_FIRST_EXE),
        .ep_info.pc = BL31_BASE,
        .ep_info.spsr = SPSR_64(MODE_EL3, MODE_SP_ELX,
                                DISABLE_ALL_EXCEPTIONS),

        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, IMAGE_ATTRIB_PLAT_SETUP),
        .image_info.image_base = BL31_BASE,
        .image_info.image_max_size = BL31_LIMIT - BL31_BASE,
        .next_handoff_image_id = BL32_IMAGE_ID,
    },
    {
        .image_id = BL32_IMAGE_ID,

        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t, SECURE | EXECUTABLE),
        .ep_info.pc = BL32_BASE,

        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, 0),
        .image_info.image_base = BL32_BASE,
        .image_info.image_max_size = BL32_LIMIT - BL32_BASE,
        .next_handoff_image_id = BL33_IMAGE_ID,
    },
    /* OP-TEE is delivered as the v2 3-part image: BL32 (above) is the 28-byte
     * tee-header, BL32_EXTRA1 is the pager (the actual ~672 KB of OP-TEE code),
     * BL32_EXTRA2 is the pageable part (empty for the non-paged sima build).
     * Both start SKIP_LOADING; parse_optee_header() in bl2_plat_handle_post_
     * image_load() reads the header, fills these load bases from it and clears
     * the skip attr so the loader pulls them in. The deployed header's pager
     * load_addr is BL32_BASE, so OP-TEE lands exactly where BL31 enters it.
     * These are data for BL32, not handoff images - next_handoff is INVALID and
     * the BL31->BL32->BL33 chain is unchanged. On a non-secure boot
     * bl2_platform_setup() skips BL32 as well and hands BL31 straight to BL33,
     * so none of the three load. */
    {
        .image_id = BL32_EXTRA1_IMAGE_ID,
        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t,
                              SECURE | NON_EXECUTABLE),
        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, IMAGE_ATTRIB_SKIP_LOADING),
        .image_info.image_base = BL32_BASE,
        .image_info.image_max_size = BL32_LIMIT - BL32_BASE,
        .next_handoff_image_id = INVALID_IMAGE_ID,
    },
    {
        .image_id = BL32_EXTRA2_IMAGE_ID,
        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t,
                              SECURE | NON_EXECUTABLE),
        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, IMAGE_ATTRIB_SKIP_LOADING),
        .image_info.image_base = BL32_BASE,
        .image_info.image_max_size = BL32_LIMIT - BL32_BASE,
        .next_handoff_image_id = INVALID_IMAGE_ID,
    },
    {
        .image_id = BL33_IMAGE_ID,
        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t, NON_SECURE | EXECUTABLE),
        .ep_info.pc = BL33_BASE,
        /* U-Boot is built without CONFIG_ARMV8_SWITCH_TO_EL1, so it must be
         * entered at EL2 (the standard BL33 exception level) and drops the
         * kernel to EL1 itself. Entering it at EL1 wedges it in board_init_f.
         * BL31 hands this entry point on as-is. */
        .ep_info.spsr = SPSR_64(MODE_EL2, MODE_SP_ELX,
                                DISABLE_ALL_EXCEPTIONS),

        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, 0),
        .image_info.image_base = BL33_BASE,
        .image_info.image_max_size = BL33_LIMIT - BL33_BASE,

        .next_handoff_image_id = INVALID_IMAGE_ID,
    }};
REGISTER_BL_IMAGE_DESCS(bl2_mem_params_descs)

uintptr_t sima_mbox_get_dev_info();
extern void plat_secondary_cold_boot_ddr_setup(void);
extern void plat_secondary_cold_boot_setup(void);
void plat_secondary_cpus_bl31_entry(void);

// volatile shmem_ocm_s *shmem_ocm_addr = (volatile shmem_ocm_s *)(SHMEM_OCM_ADDR);

#if IMAGE_BL31
void shmem_ocm_set_secodary_cores_loop()
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->secondary_cores_ddr_address = 0x0;
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->secondary_cores_address = (uint64_t)plat_secondary_cold_boot_ddr_setup;
}
#endif

board_id_t shmem_ocm_get_hwid(void)
{
   // printf("hwid get in shmem ocm 0x%x\n", ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->hwid);
   return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->hwid;
}

/* Written by tRoot on every boot before the A65 is released: 1 from a secure
 * (ENABLE_SECURE) tRoot, 0 from a non-secure one. It is the one switch for the
 * whole chain - BL1/BL2 anchor the FIP to the ROTPK and BL2 loads BL32 only
 * when it is set - so treat anything other than 0 as secure. */
uint16_t get_secure_boot_status(void)
{
    inv_dcache_range(SHMEM_OCM_ADDR, 1024);
    return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->secure_boot;
}

void shmem_ocm_set_atf_run_status(uint32_t state)
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_run_status = state;
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_load_in_progress = 1;
}

/* tRoot ATF run-status: the boot no longer needs tRoot. MUST match troot
 * boot0/src/atf.h LOAD_DONE. */
#define ATF_LOAD_DONE   (7)

/* Release tRoot from process_atf_requests(). It serves FIP loads there until it
 * sees LOAD_DONE, and only then maps its run-time DDR view, re-arms WDT0 and
 * enters the HPI/console loop (TROOT:>). Once BL31 runs, BL1/BL2 have made their
 * last request. tRoot reads OCM directly, so push the write out of the D-cache. */
void shmem_ocm_set_atf_load_done(void)
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_run_status = ATF_LOAD_DONE;
   flush_dcache_range(SHMEM_OCM_ADDR, sizeof(shmem_ocm_s));
}

uint32_t shmem_ocm_get_atf_load_in_progress()
{
   return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_load_in_progress;
}

void shmem_ocm_set_ddr_init_done()
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_init_done = 1;
}

uint32_t shmem_ddr_tuning_available(void)
{
    inv_dcache_range(SHMEM_OCM_ADDR, 1024);
    return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_tuning_available;
}

uint32_t shmem_ddr_tuning_addr(void)
{
    inv_dcache_range(SHMEM_OCM_ADDR, 1024);
    return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_tuning_address;
}

void shmem_ddr_tuning_clear(void)
{
    ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_tuning_available = 0;
    ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_tuning_address = 0;
    clean_dcache_range(SHMEM_OCM_ADDR, 1024);
}

#if defined(IMAGE_BL1) || defined(IMAGE_BL2)
/*
 * A65-owned secure image loading.
 *
 * TF-A loads every image itself; the per-image tRoot mailbox (sima_mbox_io.c) is
 * no longer used. tRoot only stages the TBBR FIP from SPI into DRAM once
 * (ATF_LOAD_FIP) and publishes its address in OCM. BL1/BL2 then read and verify
 * BL2/BL31/BL32/BL33 and the certificate chain from that in-memory FIP, via
 * io_fip layered over io_memmap. Modelled on plat/qemu/common/qemu_io_storage.c.
 */

/* tRoot ATF run-status request: stage the TBBR FIP from SPI into DRAM.
 * MUST match troot boot0/src/atf.h ATF_LOAD_FIP. */
#define ATF_LOAD_FIP    (8)

static const io_dev_connector_t *fip_dev_con;
static uintptr_t fip_dev_handle;
static const io_dev_connector_t *memmap_dev_con;
static uintptr_t memmap_dev_handle;

/* FIP location in DRAM; filled at runtime from the tRoot OCM hand-off. */
static io_block_spec_t fip_block_spec;

static const io_uuid_spec_t bl2_uuid_spec = { .uuid = UUID_TRUSTED_BOOT_FIRMWARE_BL2 };
static const io_uuid_spec_t bl31_uuid_spec = { .uuid = UUID_EL3_RUNTIME_FIRMWARE_BL31 };
static const io_uuid_spec_t bl32_uuid_spec = { .uuid = UUID_SECURE_PAYLOAD_BL32 };
static const io_uuid_spec_t bl32_extra1_uuid_spec = { .uuid = UUID_SECURE_PAYLOAD_BL32_EXTRA1 };
static const io_uuid_spec_t bl32_extra2_uuid_spec = { .uuid = UUID_SECURE_PAYLOAD_BL32_EXTRA2 };
static const io_uuid_spec_t bl33_uuid_spec = { .uuid = UUID_NON_TRUSTED_FIRMWARE_BL33 };
#if TRUSTED_BOARD_BOOT
static const io_uuid_spec_t tb_fw_cert_uuid_spec = { .uuid = UUID_TRUSTED_BOOT_FW_CERT };
static const io_uuid_spec_t trusted_key_cert_uuid_spec = { .uuid = UUID_TRUSTED_KEY_CERT };
static const io_uuid_spec_t soc_fw_key_cert_uuid_spec = { .uuid = UUID_SOC_FW_KEY_CERT };
static const io_uuid_spec_t tos_fw_key_cert_uuid_spec = { .uuid = UUID_TRUSTED_OS_FW_KEY_CERT };
static const io_uuid_spec_t nt_fw_key_cert_uuid_spec = { .uuid = UUID_NON_TRUSTED_FW_KEY_CERT };
static const io_uuid_spec_t soc_fw_cert_uuid_spec = { .uuid = UUID_SOC_FW_CONTENT_CERT };
static const io_uuid_spec_t tos_fw_cert_uuid_spec = { .uuid = UUID_TRUSTED_OS_FW_CONTENT_CERT };
static const io_uuid_spec_t nt_fw_cert_uuid_spec = { .uuid = UUID_NON_TRUSTED_FW_CONTENT_CERT };
#endif /* TRUSTED_BOARD_BOOT */

static int open_fip(const uintptr_t spec);
static int open_memmap(const uintptr_t spec);

struct plat_io_policy {
   uintptr_t *dev_handle;
   uintptr_t image_spec;
   int (*check)(const uintptr_t spec);
};

static const struct plat_io_policy policies[] = {
   [FIP_IMAGE_ID] = { &memmap_dev_handle, (uintptr_t)&fip_block_spec, open_memmap },
   [BL2_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl2_uuid_spec, open_fip },
   [BL31_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl31_uuid_spec, open_fip },
   [BL32_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl32_uuid_spec, open_fip },
   [BL32_EXTRA1_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl32_extra1_uuid_spec, open_fip },
   [BL32_EXTRA2_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl32_extra2_uuid_spec, open_fip },
   [BL33_IMAGE_ID] = { &fip_dev_handle, (uintptr_t)&bl33_uuid_spec, open_fip },
#if TRUSTED_BOARD_BOOT
   [TRUSTED_BOOT_FW_CERT_ID] = { &fip_dev_handle, (uintptr_t)&tb_fw_cert_uuid_spec, open_fip },
   [TRUSTED_KEY_CERT_ID] = { &fip_dev_handle, (uintptr_t)&trusted_key_cert_uuid_spec, open_fip },
   [SOC_FW_KEY_CERT_ID] = { &fip_dev_handle, (uintptr_t)&soc_fw_key_cert_uuid_spec, open_fip },
   [TRUSTED_OS_FW_KEY_CERT_ID] = { &fip_dev_handle, (uintptr_t)&tos_fw_key_cert_uuid_spec, open_fip },
   [NON_TRUSTED_FW_KEY_CERT_ID] = { &fip_dev_handle, (uintptr_t)&nt_fw_key_cert_uuid_spec, open_fip },
   [SOC_FW_CONTENT_CERT_ID] = { &fip_dev_handle, (uintptr_t)&soc_fw_cert_uuid_spec, open_fip },
   [TRUSTED_OS_FW_CONTENT_CERT_ID] = { &fip_dev_handle, (uintptr_t)&tos_fw_cert_uuid_spec, open_fip },
   [NON_TRUSTED_FW_CONTENT_CERT_ID] = { &fip_dev_handle, (uintptr_t)&nt_fw_cert_uuid_spec, open_fip },
#endif /* TRUSTED_BOARD_BOOT */
};

static int open_fip(const uintptr_t spec)
{
   int result;
   uintptr_t local_image_handle;

   /* See if a Firmware Image Package is available */
   result = io_dev_init(fip_dev_handle, (uintptr_t)FIP_IMAGE_ID);
   if (result == 0 && spec != (uintptr_t)NULL) {
      result = io_open(fip_dev_handle, spec, &local_image_handle);
      if (result == 0) {
         io_close(local_image_handle);
      }
   }
   return result;
}

static int open_memmap(const uintptr_t spec)
{
   int result;
   uintptr_t local_image_handle;

   result = io_dev_init(memmap_dev_handle, (uintptr_t)NULL);
   if (result == 0) {
      result = io_open(memmap_dev_handle, spec, &local_image_handle);
      if (result == 0) {
         io_close(local_image_handle);
      }
   }
   return result;
}

/*
 * Map the regions BL1/BL2 touch while loading images, then build the page
 * tables. The caller enables the MMU at its own exception level afterwards.
 *
 * Everything is mapped as 2 MB blocks (all bases are 2 MB-aligned) to keep the
 * translation-table count small. Without the MMU, DRAM is Device memory and the
 * io_fip/memcpy load path would take alignment faults - hence we run the load
 * path with the MMU on and DRAM mapped as Normal cached memory.
 */
void sima_map_load_regions(void)
{
   /* BL1 code + data + stack (the low 2 MB). Map the whole window RW first... */
   mmap_add_region(0x0ULL, 0x0ULL, 0x200000ULL, MT_MEMORY | MT_RW | MT_SECURE);
   /* ...then overlay this image's code as read-only + executable. enable_mmu_el3()
    * sets SCTLR.WXN, so any writable page is execute-never; without this overlay
    * the first instruction fetch after the MMU comes on aborts on our own .text.
    * BL1's __RO_END__ is only 0x10-aligned, so page-align the window (the RW data
    * sits far above at 0x80000 - the rounded tail lands in an unused gap). */
   unsigned long long code_base = BL_CODE_BASE & ~((unsigned long long)PAGE_SIZE - 1U);
   unsigned long long code_end  = (BL_CODE_END + (PAGE_SIZE - 1U)) &
                                  ~((unsigned long long)PAGE_SIZE - 1U);
   mmap_add_region(code_base, code_base, code_end - code_base, MT_CODE | MT_SECURE);
   /* BL2's load area. BL2_BASE moved from 0x100000 to 0x200000 when BL1_RW grew
    * to 1 MB, which pushed it out of the low-2 MB window above; without this
    * region BL1 takes a translation fault the moment it writes the BL2 image
    * out of the FIP. OCM bank OCP1 (0x200000-0x3FFFFF), one 2 MB block. */
   mmap_add_region(BL2_BASE, BL2_BASE, 0x200000ULL, MT_MEMORY | MT_RW | MT_SECURE);
   /* tRoot <-> A65 OCM shared memory (run-status, ROTPK hash, fip_addr). */
   mmap_add_region(0x400000ULL, 0x400000ULL, 0x200000ULL, MT_DEVICE | MT_RW | MT_SECURE);
   /* OCM bank OCP3 (0x600000-0x7FFFFF), holding the DDR QuickBoot tuning blob at
    * DDR_TUNING_OCM_ADDR (0x700000). sima_ddr_init() captures it with the MMU
    * still off, but every reader after enable_mmu_el3() needs a translation. */
   mmap_add_region(0x600000ULL, 0x600000ULL, 0x200000ULL, MT_MEMORY | MT_RW | MT_SECURE);
   /* SoC peripheral window holding the UART console. */
   mmap_add_region(0x4000000ULL, 0x4000000ULL, 0x200000ULL, MT_DEVICE | MT_RW | MT_SECURE);
   /* TBBR FIP staged in DRAM by tRoot, read via io_fip/io_memmap. Round the
    * mapped size up to a 2 MB multiple so it uses whole 2 MB blocks (which share
    * the existing L2 table for this 1 GB range) instead of a 2 MB block plus a
    * sub-2 MB tail that would force an extra L3 table - BL2's .xlat_table only
    * holds MAX_XLAT_TABLES (8) and overflows otherwise. The extra mapped DRAM is
    * unused/harmless. */
   mmap_add_region(SIMAAI_FIP_DDR_BASE, SIMAAI_FIP_DDR_BASE,
                   (SIMAAI_FIP_DDR_SIZE + 0x1FFFFFULL) & ~0x1FFFFFULL,
                   MT_MEMORY | MT_RW | MT_SECURE);
#if defined(IMAGE_BL2)
   /* BL2's downstream load targets in DRAM. BL31 (0x1160000000) and BL32
    * (0x1160100000) share one 2 MB block; BL33 is a separate 2 MB block. */
   mmap_add_region(BL33_BASE, BL33_BASE, 0x200000ULL, MT_MEMORY | MT_RW | MT_SECURE);
   mmap_add_region(BL31_BASE, BL31_BASE, 0x200000ULL, MT_MEMORY | MT_RW | MT_SECURE);
#endif

   init_xlat_tables();
}

/*
 * Bring up the FIP staged in DRAM and the io_fip/io_memmap devices over it.
 *
 * trigger_troot: BL1 passes 1 to ask tRoot (over the OCM mailbox) to stage the
 * FIP from SPI into DRAM first; BL2 passes 0 because the FIP is already resident
 * (tRoot published its address during BL1) and only the io devices need
 * registering in BL2's context.
 */
void sima_fip_io_setup(int trigger_troot)
{
   int io_result;

   if (trigger_troot != 0) {
      /* Ask tRoot to stage the TBBR FIP into DRAM, then wait for completion.
       * shmem_ocm_set_atf_run_status() raises atf_load_in_progress; tRoot
       * clears it once load_atf_fip() has run (same handshake the old per-BL
       * mailbox used). */
      shmem_ocm_set_atf_run_status(ATF_LOAD_FIP);
      while (shmem_ocm_get_atf_load_in_progress() != 0) {
      }
   }

   /* tRoot published where it placed the FIP (A65 physical address + size). */
   fip_block_spec.offset = (size_t)simaai_get_fip_base();
   fip_block_spec.length = (size_t)simaai_get_fip_size();
   /* Provenance for the secure boot chain, and the one value that is worthless
    * to guess at: it comes from a packed struct shared with troot, so a field
    * added on one side and not the other silently shifts it (see the
    * emmc_boot_slot note in sima_io.h). */
   NOTICE("BL1: FIP at 0x%llx, %llu bytes\n",
          (unsigned long long)fip_block_spec.offset,
          (unsigned long long)fip_block_spec.length);
   assert(fip_block_spec.length != 0U);

   /* tRoot writes the FIP to DRAM uncached, but this region is mapped Normal
    * cacheable and the MMU has been on since before tRoot was asked to load it,
    * so the A65 may hold speculatively-filled lines over it that predate the
    * data. Nothing here has written the region, so dropping those lines is
    * safe - and required, or io_fip parses a stale ToC. */
   inv_dcache_range((uintptr_t)fip_block_spec.offset,
                    (size_t)fip_block_spec.length);

   io_result = register_io_dev_fip(&fip_dev_con);
   assert(io_result == 0);

   io_result = register_io_dev_memmap(&memmap_dev_con);
   assert(io_result == 0);

   io_result = io_dev_open(fip_dev_con, (uintptr_t)NULL, &fip_dev_handle);
   assert(io_result == 0);

   io_result = io_dev_open(memmap_dev_con, (uintptr_t)NULL, &memmap_dev_handle);
   assert(io_result == 0);
   (void)io_result;
}

/* Return an IO device handle and specification which can be used to access
 * an image. Use this to enforce platform load policy. */
int plat_get_image_source(unsigned int image_id, uintptr_t *dev_handle,
                          uintptr_t *image_spec)
{
   int result;
   const struct plat_io_policy *policy;

   assert(image_id < ARRAY_SIZE(policies));

   policy = &policies[image_id];
   if (policy->check == NULL) {
      return -EINVAL;
   }

   result = policy->check(policy->image_spec);
   if (result == 0) {
      *image_spec = policy->image_spec;
      *dev_handle = *(policy->dev_handle);
   }
   return result;
}
#endif /* IMAGE_BL1 || IMAGE_BL2 */

void plat_flush_next_bl_params(void)
{
   /* BL2 runs with the D-cache on and writes BL31's arg0 (the bl_params
    * pointer) at run time; BL1 reads the ep_info, and BL31 the hand-off
    * list, from memory. Clean them out or BL31 sees arg0 = 0. */
   flush_bl_params_desc();
}

bl_load_info_t *plat_get_bl_image_load_info(void)
{
#if IMAGE_BL1
   return NULL;
#elif IMAGE_BL2
   return get_bl_load_info_from_mem_params_desc();
#else
   return NULL;
#endif
}

bl_params_t *plat_get_next_bl_params(void)
{
#if IMAGE_BL1
   return NULL;
#elif IMAGE_BL2
   bl_params_t *next_bl_params;

   next_bl_params = get_next_bl_params_from_mem_params_desc();
   assert(next_bl_params != NULL);

   populate_next_bl_params_config(next_bl_params);

   return next_bl_params;
#else
   return NULL;
#endif
}
