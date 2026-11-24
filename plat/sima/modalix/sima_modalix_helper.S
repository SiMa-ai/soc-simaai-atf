#include <arch.h>
#include <asm_macros.S>
#include <platform_def.h>
#include <el3_common_macros.S>

	.globl	plat_secondary_cold_boot_setup
	.globl	plat_get_my_entrypoint
	.globl	plat_is_my_cpu_primary
	.globl	plat_arm_calc_core_pos
    .globl	plat_crash_console_init
    .globl	plat_crash_console_putc
    .globl	plat_crash_console_flush
	.globl	plat_my_core_pos
    .globl	platform_mem_init
	.globl	plat_secondary_cold_boot_ddr_setup
	.globl	plat_sima_flush

func plat_secondary_cold_boot_setup
//    mov	x0, 0x5f0000
    ldr	x0, =SECONDARY_CORE_BOOT_POLL_BASE
	dsb ish
poll_mailbox:
    ldr	x1, [x0, 32]
	cbz	x1, 1f
	br	x1
    ret
1:
	b	poll_mailbox
endfunc plat_secondary_cold_boot_setup

func plat_secondary_cold_boot_ddr_setup
    bl      plat_my_core_pos
    lsl     x0, x0, #3
    /* Add CPU_MAILBOX_BASE to get the final mailbox address */
    //mov     x1, 0x710000
    ldr     x1, =CPU_MAILBOX_BASE
    add     x0, x1, x0
    dsb     ish
poll_mailbox_ddr:
    dsb sy
    isb
    ldr     x1, [x0, #0x0]
    cbz     x1, poll_mailbox_ddr
    br      x1
    ret
endfunc plat_secondary_cold_boot_ddr_setup

func plat_get_my_entrypoint
	//Everything is cold boot
    /* Cold reset */
	mov	x0, #0
	ret

_panic_handler:
	no_ret	plat_panic_handler
endfunc plat_get_my_entrypoint

func plat_is_my_cpu_primary
    mrs     x0, mpidr_el1
    mov_imm x1, MPIDR_AFFINITY_MASK
    and     x0, x0, x1
    cmp     x0, #PLATFORM_PRIMARY_CPU
    cset    w0, eq
    ret
 endfunc plat_is_my_cpu_primary

func plat_crash_console_init
    mov_imm	x0, PLATFORM_CRASH_UART_BASE
    mov_imm	x1, PLATFORM_CRASH_UART_CLK_IN_HZ
    mov_imm	x2, PLATFORM_UART_CONSOLE_BAURDRATE
    b	console_16550_core_init
endfunc plat_crash_console_init

func plat_crash_console_putc
    mov_imm	x1, PLATFORM_CRASH_UART_BASE
    b	console_16550_core_putc
endfunc plat_crash_console_putc

func plat_crash_console_flush
	mov_imm	x0, PLATFORM_CRASH_UART_BASE
	b	console_16550_core_flush
	ret
endfunc plat_crash_console_flush

func platform_mem_init
    ret
endfunc platform_mem_init

/* unsigned int plat_my_core_pos(void); */
func plat_my_core_pos
    mrs     x0, mpidr_el1        // Get MPIDR
    and     x1, x0, #0xFF        // x1 = Aff0 (thread ID)
    ubfx    x0, x0, #8, #8       // x0 = Aff1 (core ID)
    lsl     x0, x0, #1           // x0 = core ID * 2
    add     x0, x0, x1           // x0 = (core ID * 2) + thread ID
    ret
endfunc plat_my_core_pos
