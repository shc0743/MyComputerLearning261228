#include "module.h"
#include <libmemoryprimitives.h>

typedef struct {
	uint8_t* memory;
	uint64_t memory_size;
} Bus;

void* Bus_Create() {
	Bus* bus = (Bus*)CALLOC(1, sizeof(Bus));
	if (!bus) return NULL;
	return bus;
}

bool Bus_Destroy(void* hBus) {
	if (!hBus) return false;
	FREE(hBus);
	return true;
}

bool Bus_SetMemory(void* hBus, uint8_t* memory, uint64_t memory_size) {
	if (!hBus) return false;
	Bus* bus = (Bus*)hBus;
	bus->memory = memory;
	bus->memory_size = memory_size;
	return true;
}

// Stub!
