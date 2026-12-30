#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* LATCH8_Create(const bool q0[8]);   // q0 may be null -> all zero
bool LATCH8(void* hLatch, bool w, const bool di[8], bool qo[8]);
bool LATCH8_Free(void* hLatch);

#ifdef __cplusplus
}
#endif // __cplusplus
