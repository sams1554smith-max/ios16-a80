/*
 * a80-shim: Payload packer (kernel + ADT + boot-args)
 * Based on ios-sweet loader.c
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdarg.h>
#include "loader.h"

#define PAYLOAD_MAGIC 0x41383050  /* 'A80P' */
#define PAYLOAD_VERSION 1

struct payload_header {
    uint32_t magic;
    uint32_t version;
    uint64_t kernel_offset;
    uint64_t kernel_size;
    uint64_t adt_offset;
    uint64_t adt_size;
    uint64_t bootargs_offset;
    uint64_t bootargs_size;
} __attribute__((packed));

/* Simple memory copy */
static void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = dst;
    const uint8_t *s = src;
    while (n--) *d++ = *s++;
    return dst;
}

/* Minimal sprintf implementation - forward declared */
int sprintf(char *buf, const char *fmt, ...);

int pack_payload(const void *kernel, uint64_t kernel_size,
                 const void *adt, uint64_t adt_size,
                 const void *bootargs, uint64_t bootargs_size,
                 void *output) {
    struct payload_header *hdr = (struct payload_header *)output;
    uint8_t *ptr = (uint8_t *)output + sizeof(struct payload_header);

    hdr->magic = PAYLOAD_MAGIC;
    hdr->version = PAYLOAD_VERSION;
    hdr->kernel_offset = sizeof(struct payload_header);
    hdr->kernel_size = kernel_size;
    hdr->adt_offset = sizeof(struct payload_header) + kernel_size;
    hdr->adt_size = adt_size;
    hdr->bootargs_offset = sizeof(struct payload_header) + kernel_size + adt_size;
    hdr->bootargs_size = bootargs_size;

    memcpy(ptr, kernel, kernel_size);
    ptr += kernel_size;
    memcpy(ptr, adt, adt_size);
    ptr += adt_size;
    memcpy(ptr, bootargs, bootargs_size);

    return 0;
}

char *prepare_bootargs(void *fdt) {
    /* Build iOS boot arguments */
    (void)fdt;
    static char bootargs[1024];
    char *p = bootargs;

    /* Basic iOS boot args */
    p += sprintf(p, "rd=md0 debug=0x144 kextlog=0xfff cpus=1 ");
    p += sprintf(p, "amfi=0 sandbox=0 ");  /* Permissive mode */
    p += sprintf(p, "kcsuffix=development ");
    p += sprintf(p, "serial=3 ");
    p += sprintf(p, "boot-uuid=00000000-0000-0000-0000-000000000000 ");
    p += sprintf(p, "boot-sig=0x0 ");
    p += sprintf(p, "dtb=qualcomm,sdmmagpie ");

    return bootargs;
}

/* Minimal sprintf implementation */
int sprintf(char *buf, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = 0;
    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 's': {
                    char *s = va_arg(args, char *);
                    while (*s) buf[len++] = *s++;
                    break;
                }
                case 'x': {
                    uint32_t v = va_arg(args, uint32_t);
                    char hex[9];
                    for (int i = 7; i >= 0; i--) {
                        uint8_t n = (v >> (i * 4)) & 0xF;
                        hex[7 - i] = n < 10 ? '0' + n : 'a' + n - 10;
                    }
                    hex[8] = 0;
                    for (int i = 0; i < 8; i++) buf[len++] = hex[i];
                    break;
                }
                case 'd': {
                    uint32_t v = va_arg(args, uint32_t);
                    char dec[12];
                    int i = 11;
                    dec[i] = 0;
                    if (v == 0) dec[--i] = '0';
                    while (v > 0) {
                        dec[--i] = '0' + (v % 10);
                        v /= 10;
                    }
                    while (dec[i]) buf[len++] = dec[i++];
                    break;
                }
                case 'p': {
                    uint64_t v = va_arg(args, uint64_t);
                    buf[len++] = '0';
                    buf[len++] = 'x';
                    for (int i = 15; i >= 0; i--) {
                        uint8_t n = (v >> (i * 4)) & 0xF;
                        buf[len++] = n < 10 ? '0' + n : 'a' + n - 10;
                    }
                    break;
                }
            }
        } else {
            buf[len++] = *fmt;
        }
        fmt++;
    }
    buf[len] = 0;
    va_end(args);
    return len;
}