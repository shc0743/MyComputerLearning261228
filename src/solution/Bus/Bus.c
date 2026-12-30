#include "module.h"
#include <libmemoryprimitives.h>
#include <stddef.h>
#include <string.h>

typedef struct {
	uint64_t base;
	uint64_t size;
	uint8_t* data;
	bool writable;
} MmioRegion;

typedef struct {
	uint16_t base;
	uint16_t size;
	uint8_t (*read)(void* context, uint16_t offset);
	void (*write)(void* context, uint16_t offset, uint8_t value);
	void* context;
} IoRegion;

typedef struct {
	MmioRegion* mmio;
	size_t mmio_count;
	IoRegion* io;
	size_t io_count;
	size_t mmio_capacity;
	size_t io_capacity;
} Bus;

void* Bus_Create() {
	return CALLOC(1, sizeof(Bus));
}

bool Bus_Destroy(void* hBus) {
	if (!hBus) return false;
	Bus* bus = (Bus*)hBus;
	if (bus->mmio) FREE(bus->mmio);
	if (bus->io) FREE(bus->io);
	FREE(bus);
	return true;
}

static bool GrowMmio(Bus* bus) {
	if (bus->mmio_count < bus->mmio_capacity) return true;
	size_t capacity = bus->mmio_capacity ? bus->mmio_capacity * 2 : 4;
	MmioRegion* p = (MmioRegion*)CALLOC(capacity, sizeof(MmioRegion));
	if (!p) return false;
	if (bus->mmio) {
		memcpy(p, bus->mmio, bus->mmio_count * sizeof(MmioRegion));
		FREE(bus->mmio);
	}
	bus->mmio = p;
	bus->mmio_capacity = capacity;
	return true;
}

static bool GrowIo(Bus* bus) {
	if (bus->io_count < bus->io_capacity) return true;
	size_t capacity = bus->io_capacity ? bus->io_capacity * 2 : 4;
	IoRegion* p = (IoRegion*)CALLOC(capacity, sizeof(IoRegion));
	if (!p) return false;
	if (bus->io) {
		memcpy(p, bus->io, bus->io_count * sizeof(IoRegion));
		FREE(bus->io);
	}
	bus->io = p;
	bus->io_capacity = capacity;
	return true;
}

bool Bus_AddMmio(void* hBus, uint64_t base, uint64_t size, uint8_t* data, bool writable) {
	if (!hBus || !data || !size) return false;
	Bus* bus = (Bus*)hBus;
	if (!GrowMmio(bus)) return false;
	MmioRegion* region = &bus->mmio[bus->mmio_count++];
	region->base = base;
	region->size = size;
	region->data = data;
	region->writable = writable;
	return true;
}

bool Bus_SetMemory(void* hBus, uint8_t* memory, uint64_t memory_size) {
	return Bus_AddMmio(hBus, 0, memory_size, memory, true);
}

bool Bus_AddIo(void* hBus, uint16_t base, uint16_t size,
	uint8_t (*read)(void* context, uint16_t offset),
	void (*write)(void* context, uint16_t offset, uint8_t value),
	void* context) {
	if (!hBus || !size) return false;
	Bus* bus = (Bus*)hBus;
	if (!GrowIo(bus)) return false;
	IoRegion* region = &bus->io[bus->io_count++];
	region->base = base;
	region->size = size;
	region->read = read;
	region->write = write;
	region->context = context;
	return true;
}

static MmioRegion* FindMmio(Bus* bus, uint64_t address) {
	for (size_t i = 0; i < bus->mmio_count; ++i) {
		MmioRegion* region = &bus->mmio[i];
		if (address >= region->base && address - region->base < region->size) return region;
	}
	return NULL;
}

static IoRegion* FindIo(Bus* bus, uint16_t port) {
	for (size_t i = 0; i < bus->io_count; ++i) {
		IoRegion* region = &bus->io[i];
		if (port >= region->base && (uint32_t)(port - region->base) < region->size) return region;
	}
	return NULL;
}

bool Bus_Read8(void* hBus, uint64_t address, uint8_t* value) {
	if (!hBus || !value) return false;
	MmioRegion* region = FindMmio((Bus*)hBus, address);
	if (!region) return false;
	*value = region->data[address - region->base];
	return true;
}

bool Bus_Write8(void* hBus, uint64_t address, uint8_t value) {
	if (!hBus) return false;
	MmioRegion* region = FindMmio((Bus*)hBus, address);
	if (!region || !region->writable) return false;
	region->data[address - region->base] = value;
	return true;
}

bool Bus_Read8Io(void* hBus, uint16_t port, uint8_t* value) {
	if (!hBus || !value) return false;
	IoRegion* region = FindIo((Bus*)hBus, port);
	if (!region || !region->read) return false;
	*value = region->read(region->context, (uint16_t)(port - region->base));
	return true;
}

bool Bus_Write8Io(void* hBus, uint16_t port, uint8_t value) {
	if (!hBus) return false;
	IoRegion* region = FindIo((Bus*)hBus, port);
	if (!region || !region->write) return false;
	region->write(region->context, (uint16_t)(port - region->base), value);
	return true;
}
