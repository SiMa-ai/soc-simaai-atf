

#include <assert.h>
#include <common/debug.h>
#include <drivers/ti/uart/uart_16550.h>
#include <drivers/console.h>
#include <platform_def.h>
#include <sima_common.h>

static console_t boot_console;
static console_t runtime_console;

void __init sima_console_boot_init(void)
{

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
