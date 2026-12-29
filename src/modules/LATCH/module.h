#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* LATCH_Create(bool q0);
bool LATCH(void* hLatch, bool w, bool di);
bool LATCH_Free(void* hLatch);

#ifdef __cplusplus
}
#endif // __cplusplus
