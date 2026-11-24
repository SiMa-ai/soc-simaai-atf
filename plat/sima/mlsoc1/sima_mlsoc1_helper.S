#include <arch.h>
#include <asm_macros.S>
#include <drivers/arm/gicv2.h>
#include <drivers/arm/gicv3.h>
#include <drivers/arm/fvp/fvp_pwrc.h>
#include <platform_def.h>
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

func plat_secondary_cold_boot_setup
    mov	x0, 0x2f0000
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
    mov     x1, 0xf0700000
    add     x0, x1, x0
    dsb     ish
poll_mailbox_ddr:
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
/*
func plat_my_core_pos
    // Get the MPIDR value
    mrs     x0, mpidr_el1
    mov     x2, #0x8
    and     x1, x0, #MPIDR_CPU_MASK
    and     x0, x0, #MPIDR_CLUSTER_MASK
    madd    x0, x0, x2, x1

    ret
endfunc plat_my_core_pos */

func plat_my_core_pos
    // Get the MPIDR value
    mrs     x0, mpidr_el1            // Read the MPIDR_EL1 register into x0
    and     x1, x0, #0xFF            // Extract the CPU ID (lowest 8 bits)
    ubfx    x0, x0, #8, #8           // Extract the cluster ID (next 8 bits)
    lsl     x0, x0, #3               // Shift the cluster ID left by 3 bits (multiplies by 8)
    orr     x0, x0, x1               // Combine the cluster ID and CPU ID

   
    mov x1, x0

    // Extract the necessary bits and compute the result
    // x0[3] -> y[1], x0[4] -> y[2], x0[0] -> y[0]

    and x2, x1, #1         // Extract bit 0
    and x3, x1, #8         // Extract bit 3
    and x4, x1, #16        // Extract bit 4

    lsr x3, x3, #2         // Shift bit 3 to bit 1 position
    lsr x4, x4, #2         // Shift bit 4 to bit 2 position

    orr x0, x2, x3         // Combine bit 0 and shifted bit 3
    orr x0, x0, x4         // Combine with shifted bit 4

    
    ret                              // Return the combined ID
endfunc plat_my_core_pos

func get_mailbox_address

    /* Call plat_my_core_pos to get the core position */
    bl      plat_my_core_pos

    /* Multiply the result by 8 */
    lsl     x0, x0, #3

    /* Add CPU_MAILBOX_BASE to get the final mailbox address */
    mov     x1, 0xf0700000
    add     x0, x1, x0
    /* Return with mailbox address in x0 */
    ret

endfunc get_mailbox_address