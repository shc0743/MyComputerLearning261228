#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* MALLOC(size_t size);
void* CALLOC(size_t count, size_t size);
void FREE(void*);

#ifdef __cplusplus
}
#endif // __cplusplus

