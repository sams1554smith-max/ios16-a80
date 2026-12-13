#ifndef A80_SHIM_FDT_H
#define A80_SHIM_FDT_H

#include <stdint.h>

/* FDT token definitions */
#define FDT_BEGIN_NODE  0x1
#define FDT_END_NODE    0x2
#define FDT_PROP        0x3
#define FDT_NOP         0x4
#define FDT_END         0x9

#define FDT_MAGIC       0xd00dfeed

struct fdt_header {
    uint32_t magic;
    uint32_t totalsize;
    uint32_t off_dt_struct;
    uint32_t off_dt_strings;
    uint32_t off_mem_rsvmap;
    uint32_t version;
    uint32_t last_comp_version;
    uint32_t boot_cpuid_phys;
    uint32_t size_dt_strings;
    uint32_t size_dt_struct;
} __attribute__((packed));

void *fdt_parse(void *fdt);
uint32_t fdt_totalsize(void *fdt);
int fdt_patch_for_ios(void *fdt);

/* Helper functions */
int fdt_find_node(void *fdt, const char *path);
int fdt_setprop(void *fdt, int node, const char *name, const void *data, int len);
int fdt_setprop_u32(void *fdt, int node, const char *name, uint32_t val);
int fdt_setprop_u64(void *fdt, int node, const char *name, uint64_t val);
int fdt_setprop_string(void *fdt, int node, const char *name, const char *str);
int fdt_delprop(void *fdt, int node, const char *name);
void *fdt_getprop(void *fdt, int node, const char *name, int *len);

#endif