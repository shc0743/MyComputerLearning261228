#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* Bus_Create();
bool Bus_Destroy(void* hBus);
bool Bus_SetMemory(void* hBus, uint8_t* memory, uint64_t memory_size);

#ifdef __cplusplus
}
#endif // __cplusplus
