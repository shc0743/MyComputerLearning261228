#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

// DFF8: 8-bit edge-triggered register = master/slave pair of LATCH8.
//   master is transparent while clk = 0 -> samples di
//   slave  is transparent while clk = 1 -> copies master to q
// q only changes on the rising edge of clk (0 -> 1).
// one clock cycle = call once with clk=0, then once with clk=1.
struct DFF8;
typedef struct DFF8* HDFF8;

HDFF8 DFF8_Create(const bool q0[8]);   // q0 may be null -> all zero
bool   DFF8(HDFF8 hDff, bool clk, const bool di[8], bool qo[8]);
bool   DFF8_Free(HDFF8 hDff);

#ifdef __cplusplus
}
#endif // __cplusplus
