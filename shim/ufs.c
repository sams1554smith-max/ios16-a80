/*
 * a80-shim: UFS driver for Qualcomm sdmmagpie
 * Based on UFSHCI spec and Qualcomm UFS implementation
 */
#include <stdint.h>
#include <stddef.h>
#include "ufs.h"
#include "console.h"

/* UFSHCI Register Offsets */
#define UFS_CAPABILITIES        0x00
#define UFS_VERSION             0x04
#define UFS_HBA_CAPABILITIES    0x08
#define UFS_IS                  0x10
#define UFS_IE                  0x14
#define UFS_STATUS              0x18
#define UFS_CONTROLLER_ENABLE   0x1C
#define UFS_UIC_COMMAND         0x20
#define UFS_UIC_COMMAND_ARG_1   0x24
#define UFS_UIC_COMMAND_ARG_2   0x28
#define UFS_UIC_COMMAND_ARG_3   0x2C
#define UFS_UTP_TRANSFER_REQ_DOORBELL  0x30
#define UFS_UTP_TASK_REQ_DOORBELL      0x34
#define UFS_UIC_ISOCH_CMD       0x38
#define UFS_UIC_ISOCH_CMD_ARG_1 0x3C
#define UFS_UIC_ISOCH_CMD_ARG_2 0x40
#define UFS_UIC_ISOCH_CMD_ARG_3 0x44

/* UTP Transfer Descriptor */
struct utp_trd {
    uint32_t dword0;
    uint32_t dword1;
    uint32_t dword2;
    uint32_t dword3;
    uint32_t dword4;
    uint32_t dword5;
    uint32_t dword6;
    uint32_t dword7;
} __attribute__((packed));

/* UTP Task Descriptor */
struct utp_tmd {
    uint32_t dword0;
    uint32_t dword1;
    uint32_t dword2;
    uint32_t dword3;
} __attribute__((packed));

/* PRDT Entry */
struct prdt_entry {
    uint64_t base_addr;
    uint32_t reserved;
    uint32_t byte_count;
} __attribute__((packed));

static volatile uint32_t *ufs_hc = (volatile uint32_t *)UFS_HC_BASE;
static struct utp_trd *utrdl = NULL;  /* UTP Transfer Request Descriptor List */
static struct utp_tmd *utmrl = NULL;  /* UTP Task Management Request Descriptor List */
static struct prdt_entry *prdt = NULL;

static uint32_t ufs_read_reg(uint32_t reg) {
    return ufs_hc[reg / 4];
}

static void ufs_write_reg(uint32_t reg, uint32_t val) {
    ufs_hc[reg / 4] = val;
}

int ufs_init(void) {
    console_puts("UFS: Initializing host controller at 0x");
    console_print_hex(UFS_HC_BASE);
    console_puts("\r\n");

    /* Check controller version */
    uint32_t version = ufs_read_reg(UFS_VERSION);
    console_printf("UFS: Version 0x%x\r\n", version);

    /* Check capabilities */
    uint32_t caps = ufs_read_reg(UFS_CAPABILITIES);
    console_printf("UFS: Capabilities 0x%x\r\n", caps);

    /* Disable controller */
    ufs_write_reg(UFS_CONTROLLER_ENABLE, 0);

    /* Allocate descriptor lists (simplified - use static allocation) */
    /* In real implementation, these would be allocated from heap */
    console_puts("UFS: Descriptor allocation not fully implemented\r\n");

    /* Enable controller */
    ufs_write_reg(UFS_CONTROLLER_ENABLE, 1);

    /* Wait for enable */
    for (int i = 0; i < 10000; i++) {
        if (ufs_read_reg(UFS_CONTROLLER_ENABLE) & 1) break;
    }

    uint32_t status = ufs_read_reg(UFS_STATUS);
    console_printf("UFS: Status 0x%x\r\n", status);

    console_puts("UFS: Init complete (stub)\r\n");
    return 0;
}

int ufs_read(uint64_t lba, void *buf, uint32_t blocks) {
    (void)lba; (void)buf; (void)blocks;
    console_puts("UFS: Read not implemented\r\n");
    return -1;
}

int ufs_write(uint64_t lba, const void *buf, uint32_t blocks) {
    (void)lba; (void)buf; (void)blocks;
    console_puts("UFS: Write not implemented\r\n");
    return -1;
}