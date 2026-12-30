#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void* Bus_Create();
bool Bus_Destroy(void* hBus);

// the main RAM: a writable mmio region at address 0
bool Bus_SetMemory(void* hBus, uint8_t* memory, uint64_t memory_size);

// memory-mapped regions: RAM, ROM, device registers, ...
bool Bus_AddMmio(void* hBus, uint64_t base, uint64_t size, uint8_t* data, bool writable);

// port-mapped io regions (IN / OUT)
bool Bus_AddIo(void* hBus, uint16_t base, uint16_t size,
	uint8_t (*read)(void* context, uint16_t offset),
	void (*write)(void* context, uint16_t offset, uint8_t value),
	void* context);

bool Bus_Read8(void* hBus, uint64_t address, uint8_t* value);
bool Bus_Write8(void* hBus, uint64_t address, uint8_t value);
bool Bus_Read8Io(void* hBus, uint16_t port, uint8_t* value);
bool Bus_Write8Io(void* hBus, uint16_t port, uint8_t value);

#ifdef __cplusplus
}
#endif // __cplusplus
