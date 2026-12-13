/*
 * a80-shim: Linker script for Qualcomm sdmmagpie boot shim
 * Based on ios-sweet shim.ld
 */
OUTPUT_FORMAT("elf64-littleaarch64", "elf64-littleaarch64", "elf64-littleaarch64")
OUTPUT_ARCH(aarch64)
ENTRY(_start)

SECTIONS
{
    . = 0x40000000;  /* Load address in RAM */

    .text : {
        *(.text.entry)
        *(.text)
        *(.rodata*)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss*)
        *(COMMON)
    }

    .bss.stack : {
        *(.bss.stack)
    }

    /DISCARD/ : {
        *(.note.*)
        *(.comment)
        *(.eh_frame*)
    }
}