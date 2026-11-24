#include <assert.h>
#include <errno.h>

#include <common/debug.h>
#include <common/tbbr/tbbr_img_def.h>
#include <common/desc_image_load.h>
#include <lib/mmio.h>
#include <lib/optee_utils.h>
#include <platform_def.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <sima_common.h>
#include <sima_io.h>
#include <drivers/delay_timer.h>
#include <drivers/generic_delay_timer.h>

unsigned int plat_get_syscnt_freq2(void)
{
    return PLATFORM_SYS_COUNTER_FREQ_IN_HZ;
}

void bl2_early_platform_setup2(u_register_t arg0, u_register_t arg1,
                               u_register_t arg2, u_register_t arg3)
{
    sima_console_boot_init();
    generic_delay_timer_init();
}

/*
 * Every flavour carries the same FIP, BL32 included. Only a secure boot runs
 * OP-TEE: on a non-secure one BL32 is marked skipped (so its header, pager and
 * pageable parts are never read) and BL31 is handed straight to BL33. BL31's
 * opteed then finds no BL32 entry point and leaves the secure world empty.
 *
 * Runs from bl2_platform_setup(), which bl2_load_images() calls at the BL31
 * descriptor (IMAGE_ATTRIB_PLAT_SETUP) before any image is loaded, and before
 * plat_get_next_bl_params() builds BL31's hand-off list.
 */
static void modalix_bl2_select_bl32(void)
{
    bl_mem_params_node_t *bl31_mem_params;
    bl_mem_params_node_t *bl32_mem_params;

    if (get_secure_boot_status() != 0U)
        return;

    bl31_mem_params = get_bl_mem_params_node(BL31_IMAGE_ID);
    bl32_mem_params = get_bl_mem_params_node(BL32_IMAGE_ID);
    assert(bl31_mem_params != NULL);
    assert(bl32_mem_params != NULL);

    bl32_mem_params->image_info.h.attr |= IMAGE_ATTRIB_SKIP_LOADING;
    bl31_mem_params->next_handoff_image_id = BL33_IMAGE_ID;
    NOTICE("BL2: Non-secure boot, skipping BL32\n");
}

void bl2_platform_setup(void)
{
    /* FIP is already staged in DRAM by BL1 (tRoot); just register the io_fip/
     * io_memmap devices so BL2 loads+verifies BL31/BL32/BL33 from it. */
    sima_fip_io_setup(0);
    modalix_bl2_select_bl32();
}

void bl2_plat_arch_setup(void)
{
    /* Enable the MMU before loading BL31/BL32/BL33 from the FIP, so the io_fip/
     * memcpy path runs against Normal cached DRAM. DDR is already up (BL1).
     * BL2 runs at S-EL1 (RESET_TO_BL2=0, BL2_AT_EL3=0). */
    sima_map_load_regions();
    enable_mmu_el1(0);
}

int bl2_plat_handle_post_image_load(unsigned int image_id)
{
    int err = 0;
    bl_mem_params_node_t *bl_mem_params = get_bl_mem_params_node(image_id);

    assert(bl_mem_params != NULL);

    /* bl2_load_images() calls this for skipped images too. A skipped BL32
     * must not have its header parsed: BL32_BASE then holds whatever was
     * there - after a warm reset from a secure boot, a valid header that would
     * un-skip the pager and load OP-TEE anyway. */
    if ((bl_mem_params->image_info.h.attr & IMAGE_ATTRIB_SKIP_LOADING) != 0U)
        return 0;

    switch (image_id) {
    case BL32_IMAGE_ID: {
        /* OP-TEE v2 3-part image: combine the just-loaded header with the
         * pager (EXTRA1) and pageable (EXTRA2) descriptors. parse_optee_header
         * fills their load bases from the header and clears IMAGE_ATTRIB_SKIP_
         * LOADING so the loader pulls the pager (the real OP-TEE code) in.
         * Without this only the 28-byte header loads and BL31 faults entering
         * BL32. */
        bl_mem_params_node_t *pager_mem_params =
            get_bl_mem_params_node(BL32_EXTRA1_IMAGE_ID);
        bl_mem_params_node_t *paged_mem_params =
            get_bl_mem_params_node(BL32_EXTRA2_IMAGE_ID);
        assert(pager_mem_params != NULL);
        assert(paged_mem_params != NULL);
        err = parse_optee_header(&bl_mem_params->ep_info,
                                 &pager_mem_params->image_info,
                                 &paged_mem_params->image_info);
        if (err != 0) {
            ERROR("OPTEE header parse error.\n");
        }
        break;
    }
    default:
        break;
    }

    return err;
}
