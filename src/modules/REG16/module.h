#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

// REG16: 16-bit register = two REG8 (bits 0..7 low byte, 8..15 high byte).
//   we=1 -> on the rising edge of clk the register loads di
//   we=0 -> on the rising edge of clk the register keeps its value
// one clock cycle = call once with clk=0, then once with clk=1.
struct REG16;
typedef struct REG16* HREG16;

HREG16 REG16_Create(const bool q0[16]);   // q0 may be null -> all zero
bool    REG16(HREG16 hReg, bool clk, bool we, const bool di[16], bool qo[16]);
bool    REG16_Free(HREG16 hReg);

#ifdef __cplusplus
}
#endif // __cplusplus
