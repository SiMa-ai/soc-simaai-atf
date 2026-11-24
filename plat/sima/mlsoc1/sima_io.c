#include <assert.h>
#include <common/debug.h>
#include <drivers/fwu/fwu_metadata.h>
#include <drivers/io/io_driver.h>
#include <drivers/io/io_fip.h>
#include <drivers/io/io_memmap.h>
#include <drivers/io/io_storage.h>
#include <drivers/partition/partition.h>
#include <common/desc_image_load.h>
#include <lib/utils.h>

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
        .ep_info.pc = 0xF1000000,

        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, 0),
        .image_info.image_base = 0xF1000000,
        .image_info.image_max_size = 0x100000,
        .next_handoff_image_id = BL33_IMAGE_ID,
    },
    {
        .image_id = BL33_IMAGE_ID,
        SET_STATIC_PARAM_HEAD(ep_info, PARAM_EP,
                              VERSION_2, entry_point_info_t, SECURE | EXECUTABLE),
        .ep_info.pc = 0x80000000,
        .ep_info.spsr = SPSR_64(MODE_EL3, MODE_SP_ELX,
                                DISABLE_ALL_EXCEPTIONS),

        SET_STATIC_PARAM_HEAD(image_info, PARAM_EP,
                              VERSION_2, image_info_t, 0),
        .image_info.image_base = 0x80000000,
        .image_info.image_max_size = 0x200000,

        .next_handoff_image_id = INVALID_IMAGE_ID,
    }};
REGISTER_BL_IMAGE_DESCS(bl2_mem_params_descs)

uintptr_t sima_mbox_get_dev_info();
extern void plat_secondary_cold_boot_ddr_setup(void);
void plat_secondary_cpus_bl31_entry(void);

// volatile shmem_ocm_s *shmem_ocm_addr = (volatile shmem_ocm_s *)(SHMEM_OCM_ADDR);

#if IMAGE_BL31
void shmem_ocm_set_secodary_cores_loop()
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->secondary_cores_ddr_address = 0x0;
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->secondary_cores_address = (uint64_t)plat_secondary_cold_boot_ddr_setup;
}
#endif

int32_t shmem_ocm_get_hwid()
{
   // printf("hwid get in shmem ocm 0x%x\n", ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->hwid);
   return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->hwid;
}

void shmem_ocm_set_atf_run_status(uint32_t state)
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_run_status = state;
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_load_in_progress = 1;
}

uint32_t shmem_ocm_get_atf_load_in_progress()
{
   return ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->atf_load_in_progress;
}

void shmem_ocm_set_ddr_init_done()
{
   ((volatile shmem_ocm_s *)(SHMEM_OCM_ADDR))->ddr_init_done = 1;
}

int plat_get_image_source(unsigned int image_id, uintptr_t *dev_handle,
                          uintptr_t *image_spec)
{
   *dev_handle = sima_mbox_get_dev_info();
   *image_spec = image_id;
   return 0;
}

void plat_flush_next_bl_params(void)
{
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
