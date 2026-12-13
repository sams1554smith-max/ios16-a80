#ifndef A80_SHIM_UFS_H
#define A80_SHIM_UFS_H

#include <stdint.h>

/* UFS Host Controller registers (Qualcomm UFS) */
#define UFS_HC_BASE     0x1D84000  /* From DTB: qcom,ufshc@1d84000 */

int ufs_init(void);
int ufs_read(uint64_t lba, void *buf, uint32_t blocks);
int ufs_write(uint64_t lba, const void *buf, uint32_t blocks);

#endif