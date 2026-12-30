#include "module.h"
#include <libreg16.h>
#include <libalu8.h>
#include <libmemoryprimitives.h>

struct CPU {
	CPU_Configuration config;
	void* bus;
};

void* CPU_Create(CPU_Configuration config, void* bus) {
	if (config.type != 386) return NULL;
	auto pCpu = (CPU*)CALLOC(1, sizeof(CPU));
	if (!pCpu) return NULL;
	pCpu->config = config;
	pCpu->bus = bus;

	if (!CPU_Reset(pCpu)) {
		CPU_Destroy(pCpu);
		return NULL;
	}
	return pCpu;
}

bool CPU_Destroy(void* hCpu) {
	if (!hCpu) return false;
	auto pCpu = (CPU*)hCpu;
	FREE(hCpu);
	return true;
}

bool CPU_Reset(void* hCpu) {
	if (!hCpu) return false;
	auto pCpu = (CPU*)hCpu;
	// TODO: reset
	return true;
}

bool CPU_Step(void* hCpu) {
	if (!hCpu) return false;
	auto pCpu = (CPU*)hCpu;
	
}
