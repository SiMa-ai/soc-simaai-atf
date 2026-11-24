#include <assert.h>
#include <errno.h>

#include <common/tbbr/tbbr_img_def.h>
#include <lib/mmio.h>
#include <platform_def.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <sima_common.h>
#include <sima_io.h>
#include <ddr.h>
#include <drivers/delay_timer.h>
#include <drivers/generic_delay_timer.h>

unsigned int plat_get_syscnt_freq2(void)
{
    return 1200000;
}

void bl2_early_platform_setup2(u_register_t arg0, u_register_t arg1,
                               u_register_t arg2, u_register_t arg3)
{

    sima_console_boot_init();
    generic_delay_timer_init();
}

void bl2_platform_setup(void)
{
}

void bl2_plat_arch_setup(void)
{
}

int bl2_plat_handle_post_image_load(unsigned int image_id)
{
    return 0;
}