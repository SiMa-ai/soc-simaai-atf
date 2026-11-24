#include <assert.h>
#include <errno.h>

#include <common/tbbr/tbbr_img_def.h>
#include <lib/mmio.h>
#include <platform_def.h>
#include <plat/common/platform.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <sima_common.h>
#include <sima_io.h>
#include <ddr.h>
#include <drivers/delay_timer.h>
#include <drivers/generic_delay_timer.h>
#include <drivers/arm/gicv3.h>

static entry_point_info_t bl33_image_ep_info;
static entry_point_info_t bl32_image_ep_info;

static uintptr_t rdistif_base_addrs[PLATFORM_CORE_COUNT];
#define CPU_MAILBOX_BASE 0xf0700000

unsigned int plat_mpidr_to_core_pos(u_register_t mpidr)
{
    switch (mpidr)
    {
    case 0x0:
        return 0;
    case 0x1:
        return 1;
    case 0x100:
    case 2:
        return 2;
    case 0x101:
    case 3:
        return 3;
    case 0x200:
    case 4:
        return 4;
    case 0x201:
    case 5:
        return 5;
    case 0x300:
    case 6:
        return 6;
    case 0x301:
    case 7:
        return 7;
    default:
        while (1)
        {
            printf("Invalid mpidr: %x\n", mpidr);
        }
        return -1;
    }
}

static const gicv3_driver_data_t plat_gic_data = {
    .gicd_base = GICD_BASE,
    .gicr_base = GICR_BASE,
    .rdistif_num = PLATFORM_CORE_COUNT,
    .rdistif_base_addrs = rdistif_base_addrs,
};

//.mpidr_to_core_pos = plat_mpidr_to_core_pos,
unsigned int plat_get_syscnt_freq2(void)
{
    return 1200000;
}

static inline unsigned int read_clusterctrl(void)
{
    unsigned int val;

    asm volatile("mrs %0, S3_0_C15_C3_4" : "=r"(val) : : "cc");
    return val;
}

static inline void write_clusterctrl(unsigned int val)
{
    asm volatile("msr S3_0_C15_C3_4, %0" : : "r"(val) : "cc");
    isb();
}

void enable_system_counter_el3()
{
    unsigned long value;

    // Configure CNTKCTL_EL1 to enable EL0 access
    asm volatile("mrs %0, CNTKCTL_EL1" : "=r"(value));
    value |= (1 << 0); // Set the EL0PCTEN bit to enable EL0 physical counter access
    asm volatile("msr CNTKCTL_EL1, %0" : : "r"(value));

    // Set CNTHCTL_EL2.ECV to 1
    asm volatile("mrs %0, cnthctl_el2" : "=r"(value));
    value |= (1 << 10); // Set ECV bit to 1
    asm volatile("msr cnthctl_el2, %0" : : "r"(value));

    // Ensure HCR_EL2.{E2H, TGE} is not {1, 1}
    asm volatile("mrs %0, hcr_el2" : "=r"(value));
    value &= ~((1 << 34) | (1 << 27)); // Clear E2H (bit 34) and TGE (bit 27)
    asm volatile("msr hcr_el2, %0" : : "r"(value));
}

void bl31_early_platform_setup2(u_register_t arg0, u_register_t arg1,
                                u_register_t arg2, u_register_t arg3)
{
    sima_console_boot_init();
    generic_delay_timer_init();
    // setup secondary cores loop addresses to 0
    uintptr_t mailbox_address = CPU_MAILBOX_BASE;
    for (int i = 0; i < 128; i++)
    {
        *((long unsigned int *)mailbox_address) = 0;
        mailbox_address += 8;
    }
    printf("\nMoving Secondary Cores out of OCM\n");
    //  Move Secondary cores out of OCM
    shmem_ocm_set_secodary_cores_loop();
    // Disable sending of Cache Clean Evict
    uint32_t val = read_clusterctrl();
    val |= 1 << 3;
    write_clusterctrl(val);
    printf("allow counter access from EL1\n");
    enable_system_counter_el3();
    // configure_counter_access_control_el3();
}

void bl31_plat_arch_setup(void)
{
    uint32_t *ocm = (uint32_t *)(0x0000000);
    uint32_t *ddr = (uint32_t *)(0x80000000);
    volatile uint32_t load_state = 0;
    printf("Loading U-Boot image\n");
    flush_dcache_range(0x00000000, 0x200000);
    shmem_ocm_set_atf_run_status(0x5);
    printf("\nWaiting for UBOOT Load to finish..\n");
    while (1)
    {
        load_state = shmem_ocm_get_atf_load_in_progress();
        if (load_state == 0)
        {
            break;
        }
    }
    printf("\nUBOOT Load finished..\n");
    inv_dcache_range(0x0, 0x200000);
    memcpy(ddr, ocm, 0x100000);

    flush_dcache_range(0x80000000, 0x100000);
}

entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
    if (type == NON_SECURE)
    {

        SET_PARAM_HEAD(&bl33_image_ep_info, PARAM_EP, VERSION_1, 0);
        bl33_image_ep_info.pc = (uintptr_t)0x80000000;
        bl33_image_ep_info.spsr = (uint32_t)SPSR_64(MODE_EL1, MODE_SP_ELX,
                                                    DISABLE_ALL_EXCEPTIONS);
        SET_SECURITY_STATE(bl33_image_ep_info.h.attr, NON_SECURE);
        return &bl33_image_ep_info;
    }
    else
    {

        SET_PARAM_HEAD(&bl32_image_ep_info, PARAM_EP, VERSION_1, 0);
        SET_SECURITY_STATE(bl32_image_ep_info.h.attr, SECURE);
        bl32_image_ep_info.pc = (uintptr_t)0xF1000000;
        bl32_image_ep_info.spsr = (uint32_t)SPSR_64(MODE_EL1, MODE_SP_ELX,
                                                    DISABLE_ALL_EXCEPTIONS);
        ;
        return &bl32_image_ep_info;
    }
}

void bl31_platform_setup(void)
{
    gicv3_driver_init(&plat_gic_data);
    gicv3_distif_init();

    for (int i = 0; i < PLATFORM_CORE_COUNT; i++)
    {
        gicv3_rdistif_init(i);
    }

    gicv3_cpuif_enable(plat_my_core_pos());
}

/* Define parent-child relationships in power domains */
static const unsigned char power_domain_tree_desc[] = {
    1, // Number of root nodes
    1, // Number of clusters
    8, // Number of CPUs per cluster
};

const unsigned char *plat_get_power_domain_tree_desc(void)
{
    return power_domain_tree_desc;
}

int plat_core_pos_by_mpidr(u_register_t mpidr)
{
    unsigned int cpu_id;

    cpu_id = plat_mpidr_to_core_pos(mpidr);

    return cpu_id;
}

static uintptr_t sec_ep;

static inline uintptr_t get_mailbox_address(u_register_t mpidr)
{
    unsigned int pos = plat_mpidr_to_core_pos(mpidr);
    unsigned int offset = 0;
    switch (pos)
    {
    case 1:
        offset = 0x8;
        break;
    case 2:
        offset = 0x10;
        break;
    case 3:
        offset = 0x18;
        break;
    case 4:
        offset = 0x20;
        break;
    case 5:
        offset = 0x28;
        break;
    case 6:
        offset = 0x30;
        break;
    case 7:
        offset = 0x38;
        break;
    default:
        break;
    }
    return CPU_MAILBOX_BASE + offset;
}

static int plat_pwr_domain_on(u_register_t mpidr)
{

    // if (mpidr != 1)
    //{
    //     return PSCI_E_INTERN_FAIL;
    // }

    printf("Moving Secondary Core %x out of ATF\n", mpidr);
    uintptr_t mailbox_address = get_mailbox_address(mpidr);
    printf("Mailbox Address: %x sec_ep:%x\n", mailbox_address, sec_ep);
    uintptr_t entry_point_address = sec_ep;
    *((long unsigned int *)mailbox_address) = entry_point_address;
    dsbsy();
    sev();
    return PSCI_E_SUCCESS;
}

static void plat_pwr_domain_on_finish(const psci_power_state_t *target_state)
{
    unsigned int pos = plat_my_core_pos();
    printf("Enabling GIC CPU Interface for core %d\n", pos);
    uint32_t val = read_clusterctrl();
    val |= 1 << 3;
    write_clusterctrl(val);
    enable_system_counter_el3();

    // gicv3_rdistif_init(pos);
    gicv3_cpuif_enable(pos);
}

static const plat_psci_ops_t plat_psci_ops = {
    .pwr_domain_on = plat_pwr_domain_on,
    .pwr_domain_on_finish = plat_pwr_domain_on_finish,
};

int plat_setup_psci_ops(uintptr_t sec_entrypoint,
                        const plat_psci_ops_t **psci_ops)
{
    sec_ep = sec_entrypoint;
    *psci_ops = &plat_psci_ops;
    return 0;
}
