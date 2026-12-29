#include "module.h"
#include <libmemoryprimitives.h>

struct CPU {
	CPU_Configuration config;
	void* bus;
};

void* CPU_Create(CPU_Configuration config, void* bus) {
	if (config.type != 8086) return NULL;
	auto pCpu = (CPU*)MALLOC(sizeof(CPU));
	pCpu->config = config;
	pCpu->bus = bus;
	return pCpu;
}

bool CPU_Destroy(void* hCpu) {
	if (!hCpu) return false;
	FREE(hCpu);
	return true;
}

bool CPU_Step(void* hCpu) {
	if (!hCpu) return false;
	// Stub!
	return true;
}
