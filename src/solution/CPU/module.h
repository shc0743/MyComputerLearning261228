#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <libbus.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef struct {
	int32_t type;
} CPU_Configuration;
void* CPU_Create(CPU_Configuration config, void* bus);
bool CPU_Destroy(void* hCpu);
bool CPU_Reset(void* hCpu);
bool CPU_Step(void* hCpu);

#ifdef __cplusplus
}
#endif // __cplusplus
