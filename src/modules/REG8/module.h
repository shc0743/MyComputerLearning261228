#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

// REG8: 8-bit register = DFF8 + write enable.
//   we=1 -> on the rising edge of clk the register loads di
//   we=0 -> on the rising edge of clk the register keeps its value
// d = we ? di : q  (8 x MUX2 in front of the DFF8)
// one clock cycle = call once with clk=0, then once with clk=1.
struct REG8;
typedef struct REG8* HREG8;

HREG8 REG8_Create(const bool q0[8]);   // q0 may be null -> all zero
bool   REG8(HREG8 hReg, bool clk, bool we, const bool di[8], bool qo[8]);
bool   REG8_Free(HREG8 hReg);

#ifdef __cplusplus
}
#endif // __cplusplus
