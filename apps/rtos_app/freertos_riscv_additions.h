#ifndef FREERTOS_RISCV_ADDITIONS_H
#define FREERTOS_RISCV_ADDITIONS_H

#ifndef __ASSEMBLER__
#ifdef __cplusplus
extern "C" {
#endif

void vPortEnterCritical(void);
void vPortExitCritical(void);

#ifdef __cplusplus
}
#endif
#endif /* __ASSEMBLER__ */

#endif /* FREERTOS_RISCV_ADDITIONS_H */
