#include <assert.h>
#include <string.h>

#include <platform_def.h>
#include <sima_io.h>

#include <common/debug.h>
#include <drivers/io/io_driver.h>
#include <drivers/io/io_memmap.h>
#include <drivers/io/io_storage.h>
#include <lib/utils.h>

#define ATF_LOAD_BL1 (1)
#define ATF_LOAD_BL2 (2)
#define ATF_LOAD_BL31 (3)
#define ATF_LOAD_OPTEE (4)
#define ATF_LOAD_UBOOT (5)
#define VERIFY_IMAGE (6)
#define ATF_LOAD_DONE (7)
#define ATF_SECBOOT_ERROR (10)

static io_type_t device_type_memmap(void)
{
    return IO_TYPE_MEMMAP;
}

/* MBox device functions */
static int mbox_block_open(io_dev_info_t *dev_info, const uintptr_t spec,
                           io_entity_t *entity);
static int mbox_block_seek(io_entity_t *entity, int mode,
                           signed long long offset);
static int mbox_block_len(io_entity_t *entity, size_t *length);
static int mbox_block_read(io_entity_t *entity, uintptr_t buffer,
                           size_t length, size_t *length_read);
static int mbox_block_write(io_entity_t *entity, const uintptr_t buffer,
                            size_t length, size_t *length_written);
static int mbox_block_close(io_entity_t *entity);
static int mbox_dev_close(io_dev_info_t *dev_info);

static const io_dev_funcs_t mbox_dev_funcs = {
    .type = device_type_memmap,
    .open = mbox_block_open,
    .seek = mbox_block_seek,
    .size = mbox_block_len,
    .read = mbox_block_read,
    .write = mbox_block_write,
    .close = mbox_block_close,
    .dev_init = NULL,
    .dev_close = mbox_dev_close,
};

/* No state associated with this device so structure can be const */
io_dev_info_t mbox_dev_info = {
    .funcs = &mbox_dev_funcs,
    .info = (uintptr_t)NULL};

static int mbox_dev_close(io_dev_info_t *dev_info)
{
    return 0;
}

static int mbox_block_open(io_dev_info_t *dev_info, const uintptr_t spec,
                           io_entity_t *entity)
{
    int result = 0;
    entity->info = spec;
    return result;
}

static int mbox_block_seek(io_entity_t *entity, int mode,
                           signed long long offset)
{
    int result = -ENOENT;
    return result;
}

static int mbox_block_len(io_entity_t *entity, size_t *length)
{
    int len = 0;
    switch (entity->info)
    {
    case BL2_IMAGE_ID:
        len = BL2_MAX_SIZE;
        break;
    case BL31_IMAGE_ID:
        len = BL31_MAX_SIZE;
        break;
    case BL32_IMAGE_ID:
        len = BL32_MAX_SIZE;
        break;
    case BL33_IMAGE_ID:
        len = BL33_MAX_SIZE;
        break;
    default:
        len = 0;
    }
    *length = len;
    return 0;
}

static int mbox_block_read(io_entity_t *entity, uintptr_t buffer,
                           size_t length, size_t *length_read)
{
    int ret = 0;
    volatile uint32_t load_state = 0;

    if (entity->info == BL2_IMAGE_ID)
    {
        shmem_ocm_set_atf_run_status(ATF_LOAD_BL2);
        printf("\nWaiting for Bl2 Load to finish..\n");
        while (1)
        {
            load_state = shmem_ocm_get_atf_load_in_progress();
            if (load_state == 0)
            {
                break;
            }
        }
        printf("\nBl2 Load finished..\n");

        *length_read = length;
    }
    else if (entity->info == BL31_IMAGE_ID)
    {
        shmem_ocm_set_atf_run_status(ATF_LOAD_BL31);
        printf("\nWaiting for Bl31 Load to finish..\n");
        while (1)
        {
            load_state = shmem_ocm_get_atf_load_in_progress();
            if (load_state == 0)
            {
                break;
            }
        }
        printf("\nBL31 Load finished..\n");
        *length_read = length;
    }
    else if (entity->info == BL32_IMAGE_ID)
    {
        shmem_ocm_set_atf_run_status(ATF_LOAD_OPTEE);
        printf("\nWaiting for OPTEE Load to finish..\n");
        while (1)
        {
            load_state = shmem_ocm_get_atf_load_in_progress();
            // printf("Load_state:%d\n", load_state);
            if (load_state == 0)
            {
                break;
            }
        }
        printf("\nOPTEE Load finished..\n");
        *length_read = length;
    }
    else if (entity->info == BL33_IMAGE_ID)
    {
        *length_read = length;
    }
    else
    {
        assert(0);
    }

    return ret;
}

static int mbox_block_write(io_entity_t *entity, const uintptr_t buffer,
                            size_t length, size_t *length_written)
{
    return 0;
}

static int mbox_block_close(io_entity_t *entity)
{
    return 0;
}

uintptr_t sima_mbox_get_dev_info()
{
    return (uintptr_t)&mbox_dev_info;
}
