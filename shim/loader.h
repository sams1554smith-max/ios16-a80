#ifndef A80_SHIM_LOADER_H
#define A80_SHIM_LOADER_H

#include <stdint.h>

int pack_payload(const void *kernel, uint64_t kernel_size,
                 const void *adt, uint64_t adt_size,
                 const void *bootargs, uint64_t bootargs_size,
                 void *output);

char *prepare_bootargs(void *fdt);

#endif