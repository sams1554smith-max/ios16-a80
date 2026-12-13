/*
 * a80-shim: MMU initialization for Qualcomm sdmmagpie (ARMv8-A)
 * Creates 1:1 identity mapping for low memory (0-2GB)
 */
#include <stdint.h>
#include "mmu.h"
#include "console.h"

/* Translation table base - L1 table (4096 entries = 16KB) + L2 table (512 entries = 4KB) */
static uint64_t ttbr0_el2[4096 + 512] __attribute__((aligned(0x4000)));

/* MAIR_EL2 attributes */
#define MAIR_ATTR_DEVICE_nGnRnE  0x00  /* AttrIdx=0: Device-nGnRnE */
#define MAIR_ATTR_NORMAL_NC      0x44  /* AttrIdx=1: Normal Non-Cacheable */
#define MAIR_ATTR_NORMAL_WB      0xFF  /* AttrIdx=2: Normal Write-Back */

/* TCR_EL2 flags - use 64-bit constants */
#define TCR_T0SZ(x)     ((uint64_t)(64 - (x)) << 0)
#define TCR_T1SZ(x)     ((uint64_t)(64 - (x)) << 16)
#define TCR_TG0_4K      (0ULL << 14)
#define TCR_TG1_4K      (0ULL << 30)
#define TCR_SH0_INNER   (3ULL << 12)
#define TCR_SH1_INNER   (3ULL << 28)
#define TCR_ORGN0_WB    (1ULL << 10)
#define TCR_IRGN0_WB    (1ULL << 8)
#define TCR_ORGN1_WB    (1ULL << 26)
#define TCR_IRGN1_WB    (1ULL << 24)
#define TCR_EPD1        (1ULL << 23)  /* Disable TTBR1 walks */
#define TCR_ASID16      (1ULL << 36)
#define TCR_TBI0        (1ULL << 37)
#define TCR_TBI1        (1ULL << 38)

/* Block descriptor flags (64-bit) */
#define BLOCK_VALID     (1ULL << 0)
#define BLOCK_TABLE     (1ULL << 1)
#define BLOCK_ATTR_IDX(x)  ((x) << 2)
#define BLOCK_NS        (1ULL << 5)
#define BLOCK_AP_RW     (1ULL << 6)  /* AP[2:1]=01: RW at EL2/EL1 */
#define BLOCK_SH_INNER  (3ULL << 8)
#define BLOCK_AF        (1ULL << 10)
#define BLOCK_PXN       (1ULL << 53)
#define BLOCK_UXN       (1ULL << 54)

/* Assembly helpers for system register access - defined first */
static inline void msr_mair_el2(uint64_t val) {
    asm volatile("msr mair_el2, %0" :: "r"(val) : "memory");
}

static inline void msr_tcr_el2(uint64_t val) {
    asm volatile("msr tcr_el2, %0" :: "r"(val) : "memory");
}

static inline void msr_ttbr0_el2(uint64_t val) {
    asm volatile("msr ttbr0_el2, %0" :: "r"(val) : "memory");
}

static inline void msr_sctlr_el2(uint64_t val) {
    asm volatile("msr sctlr_el2, %0; isb" :: "r"(val) : "memory");
}

void mmu_init(void) {
    console_puts("Initializing MMU...\r\n");

    /* Clear translation tables */
    for (int i = 0; i < 4096 + 512; i++) {
        ttbr0_el2[i] = 0;
    }

    /* MAIR_EL2: Memory Attribute Indirection Register */
    uint64_t mair = 0;
    mair |= (uint64_t)MAIR_ATTR_DEVICE_nGnRnE << (0 * 8);  /* AttrIdx 0 */
    mair |= (uint64_t)MAIR_ATTR_NORMAL_NC   << (1 * 8);  /* AttrIdx 1 */
    mair |= (uint64_t)MAIR_ATTR_NORMAL_WB   << (2 * 8);  /* AttrIdx 2 */
    msr_mair_el2(mair);

    /* Build level 1 table (1GB blocks) for 0-4GB */
    /* Each entry covers 1GB (512 x 2MB) */
    for (int i = 0; i < 4; i++) {
        uint64_t pa = (uint64_t)i << 30;
        /* Block descriptor: valid, block, attr_idx=2 (WB), AF, SH=inner, AP=RW, PXN, UXN */
        ttbr0_el2[i] = pa | BLOCK_VALID | BLOCK_ATTR_IDX(2) | BLOCK_AF | BLOCK_SH_INNER | BLOCK_AP_RW | BLOCK_PXN | BLOCK_UXN;
    }

    /* For 0-1GB, create level 2 table (2MB blocks) for finer control */
    /* Level 1 entry points to level 2 table */
    uint64_t *l2_table = &ttbr0_el2[4096];  /* After L1 table */

    /* Clear L2 table */
    for (int i = 0; i < 512; i++) {
        l2_table[i] = 0;
    }

    /* Map 0-1GB as 2MB blocks */
    for (int i = 0; i < 512; i++) {
        uint64_t pa = (uint64_t)i << 21;
        /* Device memory for first 128MB (peripherals) */
        int attr_idx = (i < 64) ? 0 : 2;  /* 64 * 2MB = 128MB */
        l2_table[i] = pa | BLOCK_VALID | BLOCK_ATTR_IDX(attr_idx) | BLOCK_AF | BLOCK_SH_INNER | BLOCK_AP_RW | BLOCK_PXN | BLOCK_UXN;
    }

    /* Update L1 entry 0 to point to L2 table */
    ttbr0_el2[0] = ((uint64_t)l2_table) | BLOCK_VALID | BLOCK_TABLE;  /* Table descriptor */

    /* TCR_EL2: 48-bit VA (T0SZ=16), 4KB granule, WB cacheable, inner shareable */
    uint64_t tcr = TCR_T0SZ(48) | TCR_TG0_4K | TCR_SH0_INNER |
                   TCR_ORGN0_WB | TCR_IRGN0_WB |
                   TCR_EPD1 | TCR_ASID16 | TCR_TBI0;
    msr_tcr_el2(tcr);

    /* Set TTBR0_EL2 */
    msr_ttbr0_el2((uint64_t)ttbr0_el2);

    /* Enable MMU in SCTLR_EL2 */
    uint64_t sctlr = 0;
    sctlr |= (1 << 0);   /* M: MMU enable */
    sctlr |= (1 << 2);   /* C: Data cache enable */
    sctlr |= (1 << 12);  /* I: Instruction cache enable */
    sctlr |= (1 << 4);   /* SA0: Stack alignment check */
    sctlr |= (1 << 5);   /* SA: Stack alignment check */
    sctlr |= (1 << 11);  /* nTLSMD: No TLS memory detection */
    msr_sctlr_el2(sctlr);

    /* Invalidate TLBs */
    mmu_invalidate_tlb();

    console_puts("MMU enabled with 1:1 mapping (0-4GB)\r\n");
}

uint64_t mmu_map(uint64_t va, uint64_t pa, uint64_t size, int flags) {
    /* Simple page mapping - not fully implemented for boot shim */
    (void)va; (void)pa; (void)size; (void)flags;
    return 0;
}

void mmu_invalidate_tlb(void) {
    asm volatile(".inst 0xd5033bbf; dsb sy; isb" ::: "memory");  // TLBI VMALLE2IS
}