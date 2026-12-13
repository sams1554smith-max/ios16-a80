/*
 * a80-shim: Main boot shim for Qualcomm sdmmagpie (Galaxy A80)
 * Based on ios-sweet shim.c
 */
#include <stdint.h>
#include <stddef.h>
#include "console.h"
#include "mmu.h"
#include "fdt.h"
#include "ufs.h"
#include "loader.h"

/* Memory map for sdmmagpie */
#define KERNEL_LOAD_ADDR    0x40000000
#define DTB_LOAD_ADDR       0x48000000
#define BOOTARGS_LOAD_ADDR  0x48100000
#define PAYLOAD_LOAD_ADDR   0x49000000
#define SHIM_HEAP_BASE      0x4A000000
#define SHIM_HEAP_SIZE      0x1000000   /* 16MB */

extern char _stack_top;

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = dst;
    const uint8_t *s = src;
    while (n--) *d++ = *s++;
    return dst;
}

void *memset(void *s, int c, size_t n) {
    uint8_t *p = s;
    while (n--) *p++ = c;
    return s;
}

size_t strlen(const char *s) {
    size_t n = 0;
    while (*s++) n++;
    return n;
}

int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *(unsigned char *)a - *(unsigned char *)b;
}

/* Simple heap allocator */
static uint8_t *heap_ptr = (uint8_t *)SHIM_HEAP_BASE;
static uint8_t *heap_end = (uint8_t *)(SHIM_HEAP_BASE + SHIM_HEAP_SIZE);

void *malloc(size_t size) {
    size = (size + 15) & ~15;
    if (heap_ptr + size > heap_end) return NULL;
    void *ptr = heap_ptr;
    heap_ptr += size;
    return ptr;
}

void free(void *ptr) {
    /* No-op for boot shim */
    (void)ptr;
}

/* Main shim entry */
void shim_main(uint64_t dtb_addr, uint64_t bootargs_addr,
               uint64_t kernel_addr, uint64_t kernel_size) {
    console_init();

    console_puts("\r\n=== a80-shim: iOS 16 Boot Shim for Qualcomm sdmmagpie ===\r\n");
    console_puts("Galaxy A80 (SM-A805F) - Snapdragon 730G / sdmmagpie\r\n\r\n");

    console_printf("DTB at: 0x%llx\r\n", dtb_addr);
    console_printf("Boot args at: 0x%llx\r\n", bootargs_addr);
    console_printf("Kernel at: 0x%llx (size: 0x%llx)\r\n", kernel_addr, kernel_size);

    /* Initialize MMU with 1:1 mapping for low memory */
    mmu_init();
    console_puts("MMU initialized\r\n");

    /* Parse and patch DTB */
    console_puts("Parsing DTB...\r\n");
    void *fdt = fdt_parse((void *)dtb_addr);
    if (!fdt) {
        console_puts("ERROR: Failed to parse DTB\r\n");
        while (1) asm volatile("wfe");
    }
    console_puts("DTB parsed successfully\r\n");

    /* Patch DTB for iOS */
    console_puts("Patching DTB for iOS...\r\n");
    fdt_patch_for_ios(fdt);
    console_puts("DTB patched\r\n");

    /* Initialize UFS and load kernel/rootfs if needed */
    console_puts("Initializing UFS...\r\n");
    if (ufs_init() != 0) {
        console_puts("WARNING: UFS init failed\r\n");
    } else {
        console_puts("UFS initialized\r\n");
    }

    /* Prepare boot arguments */
    console_puts("Preparing boot arguments...\r\n");
    char *bootargs = prepare_bootargs(fdt);
    console_printf("Boot args: %s\r\n", bootargs);

    /* Pack payload (kernel + DTB + bootargs) */
    console_puts("Packing payload...\r\n");
    uint64_t payload_addr = PAYLOAD_LOAD_ADDR;
    if (pack_payload((void *)kernel_addr, kernel_size,
                     fdt, fdt_totalsize(fdt),
                     bootargs, strlen(bootargs) + 1,
                     (void *)payload_addr) != 0) {
        console_puts("ERROR: Failed to pack payload\r\n");
        while (1) asm volatile("wfe");
    }
    console_puts("Payload packed\r\n");

    /* Final memory map dump */
    console_puts("\r\n=== Memory Map ===\r\n");
    console_printf("Kernel:     0x%llx - 0x%llx\r\n", kernel_addr, kernel_addr + kernel_size);
    console_printf("DTB:        0x%llx - 0x%llx\r\n", (uint64_t)fdt, (uint64_t)fdt + fdt_totalsize(fdt));
    console_printf("Bootargs:   0x%llx\r\n", (uint64_t)bootargs);
    console_printf("Payload:    0x%llx\r\n", payload_addr);
    console_printf("Heap:       0x%llx - 0x%llx\r\n", SHIM_HEAP_BASE, SHIM_HEAP_BASE + SHIM_HEAP_SIZE);

    console_puts("\r\n=== Booting XNU ===\r\n");

    /* Jump to kernel entry point */
    typedef void (*kernel_entry_t)(uint64_t, uint64_t, uint64_t, uint64_t);
    kernel_entry_t kernel_entry = (kernel_entry_t)kernel_addr;

    /* Disable interrupts */
    asm volatile("msr daifset, #0xf" ::: "memory");

    /* Clean caches */
    asm volatile("dc civac, %0" :: "r"(fdt) : "memory");
    asm volatile("dc civac, %0" :: "r"(bootargs) : "memory");
    asm volatile("dsb sy; isb" ::: "memory");

    /* Boot kernel with: x0=dtb, x1=bootargs, x2=0, x3=0 */
    kernel_entry((uint64_t)fdt, (uint64_t)bootargs, 0, 0);

    /* Should never reach here */
    console_puts("ERROR: Kernel returned!\r\n");
    while (1) asm volatile("wfe");
}