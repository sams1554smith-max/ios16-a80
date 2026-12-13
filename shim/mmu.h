#ifndef A80_SHIM_MMU_H
#define A80_SHIM_MMU_H

void mmu_init(void);
uint64_t mmu_map(uint64_t va, uint64_t pa, uint64_t size, int flags);
void mmu_invalidate_tlb(void);

#define MMU_FLAG_READ     (1 << 0)
#define MMU_FLAG_WRITE    (1 << 1)
#define MMU_FLAG_EXEC     (1 << 2)
#define MMU_FLAG_DEVICE   (1 << 3)
#define MMU_FLAG_CACHED   (1 << 4)

#endif