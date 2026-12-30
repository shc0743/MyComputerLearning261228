#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

int32_t Device_Run(void* hComputer, void* hBus);
bool Device_InitializeBus(void* hComputer, void* hBus);

#ifdef __cplusplus
}
#endif // __cplusplus
