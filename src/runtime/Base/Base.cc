#include "module.h"
#include "BaseInternal.h"
#include <stdlib.h>
#include <Windows.h>

void* Computer_CreateInstance(struct ComputerConfiguration config) {
	if (!config.InstalledMemorySize) return NULL;
	auto data = (InternalComputerInstanceState*)malloc(sizeof(InternalComputerInstanceState));
	if (!data) return NULL;
	data->config = config;
	data->memory = VirtualAlloc(0, (SIZE_T)config.InstalledMemorySize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!data->memory) {
		free(data);
		return NULL;
	}
	return data;
}

uint8_t* Computer_GetMemory(void* hComputer) {
	if (!hComputer) return nullptr;
	return (uint8_t*)(((InternalComputerInstanceState*)hComputer)->memory);
}

bool Computer_DestroyInstance(void* hComputer) {
	if (!hComputer) return false;
	auto data = ((InternalComputerInstanceState*)hComputer);
	if (data->memory) VirtualFree(data->memory, 0, MEM_RELEASE);
	free(data);
	return true;
}

