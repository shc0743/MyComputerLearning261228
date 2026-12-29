#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef void* HLATCH8;

HLATCH8 LATCH8_Create(const bool q0[8]);   // q0 may be null -> all zero
bool     LATCH8(HLATCH8 hLatch, bool w, const bool di[8], bool qo[8]);
bool     LATCH8_Free(HLATCH8 hLatch);

#ifdef __cplusplus
}
#endif // __cplusplus
