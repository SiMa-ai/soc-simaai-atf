#include <stdio.h>
#include <assert.h>
#include <common/debug.h>
#include <drivers/ti/uart/uart_16550.h>
#include <drivers/console.h>
#include <platform_def.h>
#include <lib/mmio.h>
#include <sima_common.h>
#include <sio_addr_map.h>
#include <mlsoc_addr_map_defines.h>
#include <gpio_addr_map.h>
#include <shmem.h>

#define modalix_writel(A, T, V) *(( volatile T *)(A)) = (V)
#define UART2_DIV_INDEX         8
#define UART2_DIV_VALUE         1
#define SIMAAI_SIODIV_EN        BIT(31)
static console_t boot_console;
static console_t runtime_console;
#if 0
void sima_sio_uart_config()
{
	uint32_t ie, oe, mux,i;

	/* Configure Input/Output enable */
	oe = mmio_read_32(SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_OE_ADDR);
	ie = mmio_read_32(SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_IE_ADDR);
	for (i = 0; i < SIMAAI_SIO_UART_NUM_PINS; i++) {
		oe &= ~(1 << ((SIMAAI_SIO_UART_PORT_NUM * SIMAAI_SIO_UART_NUM_PINS) + i));
		ie &= ~(1 << ((SIMAAI_SIO_UART_PORT_NUM * SIMAAI_SIO_UART_NUM_PINS) + i));
	}
	oe |= (0x2 << (SIMAAI_SIO_UART_PORT_NUM * SIMAAI_SIO_UART_NUM_PINS));
	ie |= (0x3 << (SIMAAI_SIO_UART_PORT_NUM * SIMAAI_SIO_UART_NUM_PINS));
	mmio_write_32(oe, SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_OE_ADDR);
	mmio_write_32(ie, SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_IE_ADDR);

	/* Write MUX1 and MUX2 */
	mux = mmio_read_32(SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_MX1_ADDR);
	//mux &= ~(1 << 8);
	mux |= (1 << 8);
	mmio_write_32(mux, SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_MX1_ADDR);
	mux = mmio_read_32(SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_MX2_ADDR);
	mux &= ~(3 << 16);
	mux |= 1 << 16;
	mmio_write_32(mux, SIMAAI_SIO_UART_BASE + SIMMAAI_SIO_MX2_ADDR);

}
#endif

void init_uart12_clk_div(void)
{
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTSET_ADDR) , uint32_t, (1 << UART2_DIV_INDEX));
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (UART2_DIV_INDEX << 2)) , uint32_t, UART2_DIV_VALUE);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (UART2_DIV_INDEX << 2)) , uint32_t, UART2_DIV_VALUE | SIMAAI_SIODIV_EN);
	for (int i=0; i<10000; i++);//timer is not yet initialized at this stage, so can't use udelay()
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTCLR_ADDR) , uint32_t, (1 << UART2_DIV_INDEX));
}

static int init_sio(void){
        board_id_t id = get_board_id();
        volatile uint32_t val = 0;

        if (IS_ZEBU(id)) {
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR) , uint32_t, 0xaa );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_RT_ADDR) , uint32_t, 0xff );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR) , uint32_t, 0x55 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_PDN_ADDR) , uint32_t, 0xaa );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_PUP_ADDR) , uint32_t, 0x00 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_STR_ADDR) , uint32_t, 0x10101010 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_RSTSET_ADDR) , uint32_t, (1 << 6) | (1 << 7) | (1 << 8) | (1 << 9) );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (6 << 2)) , uint32_t, 0x1 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (6 << 2)) , uint32_t, 0x80000001 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (7 << 2)) , uint32_t, 0x1 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (7 << 2)) , uint32_t, 0x80000001 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x1 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x80000001 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (9 << 2)) , uint32_t, 0x1 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (9 << 2)) , uint32_t, 0x80000001 );
		for (int i=0; i<10000; i++);//timer is not yet initialized at this stage, so can't use udelay()
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_RSTCLR_ADDR) , uint32_t, (1 << 6) | (1 << 7) | (1 << 8) | (1 << 9) );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR) , uint32_t, 0x0101 );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR) , uint32_t, 0x01010101 );
                modalix_writel( (SIO0_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_CTL_ADDR), uint32_t, 0xff );
                modalix_writel( (SIO0_AHB_START_ADDR + SIO_REG__SIO_SIRQ_ADDR), uint32_t, 0xba98 );
                return 0;
        }

        /* Every SoM variant, as in U-Boot board.c init_sio(): the generic path
         * below writes SIO1 OE/MX absolutely and drops tRoot's PERST# drive
         * on SIO1[3], resetting the PCIe endpoints behind the RC ports. */
        if ((id == MODALIX_SOM) || (id == MODALIX_SOM_MICRONFLASH) || (id == MODALIX_SOM_V2) || (id == MODALIX_SOM_8G) || (id == MODALIX_SOM_16G)
             || (id == MODALIX_SOM_16G_NOHDMI) || (id == MODALIX_SOM_8G_X64) || (id == MODALIX_SOM_8G_HDMI)
             || (id == MODALIX_SOM_16G_NOHDMI_NOUART1) || (id == MODALIX_SOM_8G_HDMI_NOUART1)
             || (id == MODALIX_SOM_8G_X64_NOUART1) || (id == MODALIX_SOM_16G_NOUART1)) {
                init_uart12_clk_div();
		for (int i=0; i<100; i++);
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR) , uint32_t, 0x24 | val);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RT_ADDR) , uint32_t, 0x30);
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR) , uint32_t, 0x14 | val);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_PDN_ADDR) , uint32_t, 0x20);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_PUP_ADDR) , uint32_t, 0x00);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_STR_ADDR) , uint32_t, 0x10f0000);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTSET_ADDR) , uint32_t, (1 << 8));
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x1);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x80000001);
		for (int i=0; i<10000; i++);//timer is not yet initialized at this stage, so can't use udelay()
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTCLR_ADDR) , uint32_t, (1 << 8));
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR) , uint32_t, 0x0101 | val);
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR) , uint32_t, 0x01010200 | val);
                modalix_writel( (SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_CTL_ADDR), uint32_t, 0xf0);
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_DR_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_DR_ADDR), uint32_t, 0x4 | val);
                val = *((volatile uint32_t *)(SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_DDR_ADDR));
                modalix_writel( (SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_DDR_ADDR), uint32_t, 0x4 | val);
                modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_SIRQ_ADDR), uint32_t, 0xba00);

                modalix_writel( (SIO6_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR) , uint32_t, 0xff);
                modalix_writel( (SIO6_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR) , uint32_t, 0xff);
                modalix_writel( (SIO6_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR) , uint32_t, 0x0101);
                modalix_writel( (SIO6_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR) , uint32_t, 0x02020202);
                modalix_writel( (SIO6_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_DDR_ADDR), uint32_t, 0x1);

                return 0;
        }

	/* SIO[1] UART2 - APU console 115200 */
        /* SIO[1] UART3 - CVU console 115200 */
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR) , uint32_t, 0xa0);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RT_ADDR) , uint32_t, 0xf0);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR) , uint32_t, 0x50);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_PDN_ADDR) , uint32_t, 0xa0);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_PUP_ADDR) , uint32_t, 0x00);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_STR_ADDR) , uint32_t, 0x1010000);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTSET_ADDR) , uint32_t, (1 << 8) | (1 << 9));
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x1);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x80000001);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (9 << 2)) , uint32_t, 0x1);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (9 << 2)) , uint32_t, 0x80000001);
	for (int i=0; i<10000; i++);//timer is not yet initialized at this stage, so can't use udelay()
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_RSTCLR_ADDR) , uint32_t, (1 << 8) | (1 << 9));
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR) , uint32_t, 0x0100);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR) , uint32_t, 0x01010000);
        modalix_writel( (SIO1_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_CTL_ADDR), uint32_t, 0xf0);
        modalix_writel( (SIO1_AHB_START_ADDR + SIO_REG__SIO_SIRQ_ADDR), uint32_t, 0xba00);

        if (id == MODALIX_HHHL || id == MODALIX_HHHL_X16)
                return 0;

        /* SIO[2] UART2 - M4  console 115200 */
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_OE_ADDR) , uint32_t, 0x20);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_RT_ADDR) , uint32_t, 0x30);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_IE_ADDR) , uint32_t, 0x10);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_PDN_ADDR) , uint32_t, 0x20);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_PUP_ADDR) , uint32_t, 0x00);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_STR_ADDR) , uint32_t, 0x0010000);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_RSTSET_ADDR) , uint32_t, (1 << 8));
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x87);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_DIV__REGISTER_ARRAY_ADDR + (8 << 2)) , uint32_t, 0x80000087);
	for (int i=0; i<10000; i++);//timer is not yet initialized at this stage, so can't use udelay()
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_RSTCLR_ADDR) , uint32_t, (1 << 8));
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_MX1_ADDR) , uint32_t, 0x0100);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_MX2_ADDR) , uint32_t, 0x00010000);
        modalix_writel( (SIO2_AHB_START_ADDR + 0x1000 + GPIO_REG__GPIO_SWPORTA_CTL_ADDR), uint32_t, 0x30);
        modalix_writel( (SIO2_AHB_START_ADDR + SIO_REG__SIO_SIRQ_ADDR), uint32_t, 0x0a00);

        return 0;
}

void __init sima_console_boot_init(void)
{
#if IMAGE_BL1
	init_sio();
#endif
	/*
	 * The no-uart1 SoM repurposes the APU console UART as a device
	 * UART: register no console so no boot stage transmits on it.
	 */
	if (IS_NOUART1_SOM(get_board_id()))
		return;

	int ret = console_16550_register(PLATFORM_UART_BASE, PLATFORM_UART_CLK_IN_HZ,
									 PLATFORM_UART_CONSOLE_BAURDRATE, &boot_console);
	if (ret == 0)
	{
		panic();
	}

	console_set_scope(&boot_console, CONSOLE_FLAG_BOOT | CONSOLE_FLAG_RUNTIME);
}

void sima_console_boot_end(void)
{
	console_flush();
	(void)console_unregister(&boot_console);
}

/* Initialize the runtime console */
void sima_console_runtime_init(void)
{

#if IMAGE_BL1
	init_sio();
#endif
	/* No console on the no-uart1 SoM (see sima_console_boot_init) */
	if (IS_NOUART1_SOM(get_board_id()))
		return;

	int ret = console_16550_register(PLATFORM_UART_BASE, PLATFORM_UART_CLK_IN_HZ,
									 PLATFORM_UART_CONSOLE_BAURDRATE, &runtime_console);
	if (ret == 0)
		panic();

	console_set_scope(&runtime_console, CONSOLE_FLAG_RUNTIME);
}

void sima_console_runtime_end(void)
{
	console_flush();
	(void)console_unregister(&runtime_console);
}
