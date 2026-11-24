#include <assert.h>
#include <errno.h>

#include <common/bl_common.h>
#include <common/desc_image_load.h>
#include <common/tbbr/tbbr_img_def.h>
#include <lib/mmio.h>
#include <platform_def.h>
#include <plat/common/platform.h>
#include <lib/xlat_tables/xlat_tables_compat.h>
#include <sima_common.h>
#include <sima_io.h>
#include <drivers/delay_timer.h>
#include <drivers/generic_delay_timer.h>
#include <drivers/arm/gicv3.h>

static entry_point_info_t bl33_image_ep_info;
static entry_point_info_t bl32_image_ep_info;

static uintptr_t rdistif_base_addrs[PLATFORM_CORE_COUNT];
//#define CPU_MAILBOX_BASE 0x1400000000UL
#define CPU_MAILBOX_BASE 0x710000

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
    case 0x400:
    case 8:
        return 8;
    case 0x401:
    case 9:
        return 9;
    case 0x500:
    case 10:
        return 10;
    case 0x501:
    case 11:
        return 11;
    case 0x600:
    case 12:
        return 12;
    case 0x601:
    case 13:
        return 13;
    case 0x700:
    case 14:
        return 14;
    case 0x701:
    case 15:
        return 15;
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
    return PLATFORM_SYS_COUNTER_FREQ_IN_HZ;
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
	/* BL2 decides what runs next: BL32 is in its hand-off list only on a
	 * secure boot, and carries the entry point and arguments it parsed from
	 * the OP-TEE header. Copy both out now, while BL2's memory is intact. */
	bl31_params_parse_helper(arg0, &bl32_image_ep_info, &bl33_image_ep_info);
	// setup secondary cores loop addresses to 0
	volatile    uint64_t *mailbox_address = (uint64_t *)CPU_MAILBOX_BASE;
	for (int i = 0; i < PLATFORM_CORE_COUNT; i++)
	{
		mailbox_address[i] = 0x0;
	}
	//  printf("\nMoving Secondary Cores out of OCM\n");
	//  Move Secondary cores out of OCM
	shmem_ocm_set_secodary_cores_loop();
	// BL1/BL2 are done with tRoot: let it leave its ATF request loop
	shmem_ocm_set_atf_load_done();
	// Disable sending of Cache Clean Evict
	uint32_t val = read_clusterctrl();
	val |= 1 << 3;
	write_clusterctrl(val);
	//printf("allow counter access from EL1\n");
	enable_system_counter_el3();
	// configure_counter_access_control_el3();
}

void bl31_plat_arch_setup(void)
{
    /*
     * Run BL31 with the MMU and D-cache on, as HW_ASSISTED_COHERENCY and the
     * exclusive-access spinlocks need. The BL31 image is Normal memory;
     * everything else it touches stays Device, as in BL1: tRoot shmem, the
     * DDR-init mailbox, and 0x700000 up (CPU mailboxes the MMU-off
     * secondaries poll, GIC, UART, DDR).
     */
    mmap_add_region(BL31_BASE, BL31_BASE, BL31_LIMIT - BL31_BASE,
                    MT_MEMORY | MT_RW | MT_SECURE);
    mmap_add_region(BL_CODE_BASE, BL_CODE_BASE, BL_CODE_END - BL_CODE_BASE,
                    MT_CODE | MT_SECURE);
    mmap_add_region(SHMEM_OCM_ADDR, SHMEM_OCM_ADDR, SHMEM_OCM_SZ,
                    MT_DEVICE | MT_RW | MT_SECURE);
    mmap_add_region(MAILBOX_OCM_ADDR, MAILBOX_OCM_ADDR, SHMEM_OCM_SZ,
                    MT_DEVICE | MT_RW | MT_SECURE);
    mmap_add_region(PLATFORM_DEVICE_BASE, PLATFORM_DEVICE_BASE,
                    PLATFORM_DEVICE_SIZE, MT_DEVICE | MT_RW | MT_SECURE);
    init_xlat_tables();
    enable_mmu_el3(0);
}

/* Entry points as BL2 handed them over (bl31_early_platform_setup2). BL33's
 * EL2 entry is set in its BL2 descriptor (sima_io.c). A pc of 0 means BL2 did
 * not pass that image - BL32 on a non-secure boot - and opteed is then told
 * there is no OP-TEE. */
entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
    entry_point_info_t *next_image_info;

    assert(sec_state_is_valid(type));
    next_image_info = (type == NON_SECURE) ? &bl33_image_ep_info
                                           : &bl32_image_ep_info;

    return (next_image_info->pc != 0U) ? next_image_info : NULL;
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
    16, // Number of CPUs per cluster
};

const unsigned char *plat_get_power_domain_tree_desc(void)
{
    return power_domain_tree_desc;
}

int plat_core_pos_by_mpidr(u_register_t mpidr)
{
    unsigned int cpu_id;

    cpu_id = plat_mpidr_to_core_pos(mpidr);

 // printf("plat_core_pos_by_mpidr, mpidr:0x%lx, cpu_id:%d \n", mpidr,cpu_id);
    return cpu_id;
}

static uintptr_t sec_ep;

static inline uintptr_t get_mailbox_address(u_register_t mpidr)
{
	unsigned int pos = plat_mpidr_to_core_pos(mpidr);
	unsigned int offset = 0;
	//	printf("get_mailbox_address, mpidr:0x%lx, pos:%d \n", mpidr,pos);
	return (CPU_MAILBOX_BASE + ( pos * 0x8));
}

static int plat_pwr_domain_on(u_register_t mpidr)
{

	// if (mpidr != 1)
	//{
	//     return PSCI_E_INTERN_FAIL;
	// }
	printf("Moving Secondary Core %x out of ATF\n", mpidr);
	volatile uintptr_t mailbox_address = get_mailbox_address(mpidr);
	//  printf("Mailbox Address: %llx sec_ep:%llx\n", mailbox_address, sec_ep);
	volatile  uintptr_t entry_point_address = sec_ep;
	*((long unsigned int *)mailbox_address) = entry_point_address;
	flush_dcache_range(mailbox_address, 0x1000);
	dsbsy();
	inv_dcache_range(mailbox_address, 0x1000);
	sev();

	return PSCI_E_SUCCESS;
}

static void plat_pwr_domain_on_finish(const psci_power_state_t *target_state)
{
    unsigned int pos = plat_my_core_pos();
    //printf("Enabling GIC CPU Interface for core %d\n", pos);
    uint32_t val = read_clusterctrl();
    val |= 1 << 3;
    write_clusterctrl(val);
    enable_system_counter_el3();

     gicv3_rdistif_init(pos);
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
