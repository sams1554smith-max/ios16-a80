/*
 * a80-shim: Entry point for Qualcomm sdmmagpie (Galaxy A80)
 * Based on ios-sweet start.S
 * Self-contained - no Linux kernel headers needed
 */

/* Exception vectors */
.macro VECTOR_LABEL label
\label:
.endm

/* Basic assembler macros */
.macro ENTRY name
	.globl \name
	.type \name, %function
\name:
.endm

.macro END name
	.size \name, .-\name
.endm

.section .text.entry, "ax"
.balign 0x1000

.globl _start
_start:
    /* X0 = DTB address from bootloader */
    /* X1 = boot args address */
    /* X2 = kernel entry point */
    /* X3 = kernel size */

    /* Save boot args */
    mov x19, x0      /* DTB pointer */
    mov x20, x1      /* boot args */
    mov x21, x2      /* kernel entry */
    mov x22, x3      /* kernel size */

    /* Set up exception vectors */
    adr x0, _exception_vectors
    msr vbar_el2, x0
    isb

    /* Disable MMU and caches */
    mrs x0, sctlr_el2
    bic x0, x0, #(1 << 0)   /* M=0: disable MMU */
    bic x0, x0, #(1 << 2)   /* C=0: disable data cache */
    bic x0, x0, #(1 << 12)  /* I=0: disable instruction cache */
    msr sctlr_el2, x0
    isb
    dsb sy

    /* Set up EL2 to EL1 transition */
    /* HCR_EL2: Enable EL1 execution, route interrupts to EL2 */
    /* HCR_EL2 = RW(31) | TGE(30) | TVM(29) | TTLB(28) | TWE(7) | TWI(3) | TIDCP(2) | TID1(1) | TID0(0) */
    movz x0, #0x8000
    movk x0, #0x7000, lsl #16
    movk x0, #0x008F, lsl #0
    msr hcr_el2, x0

    /* SCTLR_EL1 for kernel */
    mov x0, #(1 << 11) | (1 << 4) | (1 << 3) | (1 << 2) | (1 << 1) | (1 << 0)
    msr sctlr_el1, x0

    /* Set up stack pointer */
    adr x0, _stack_top
    mov sp, x0

    /* Jump to C code */
    bl shim_main

    /* Should not return */
1:  wfe
    b 1b

/* Exception vectors (minimal) */
_exception_vectors:
    .balign 0x800
    .rept 16
        b .  /* Synchronous */
        b .  /* IRQ */
        b .  /* FIQ */
        b .  /* SError */
    .endr

.section .bss.stack, "aw", %nobits
.balign 16
_stack_bottom:
    .space 16384  /* 16KB stack */
_stack_top: