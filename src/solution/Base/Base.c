#include "module.h"
#include "BaseInternal.h"
#include <libmemoryprimitives.h>
#include <libfileprimitives.h>
#include <stdlib.h>
#include <Windows.h>

void* Computer_CreateInstance(struct ComputerConfiguration config) {
	if (!config.InstalledMemorySize) return NULL;
	struct InternalComputerInstanceState* data = (struct InternalComputerInstanceState*)CALLOC(1, sizeof(struct InternalComputerInstanceState));
	if (!data) return NULL;
	data->config = config;
	data->memory = NULL;
	for (int64_t i = 0; i < COMPUTER_MAX_DISKS; ++i) {
		data->disks[i] = -1;
	}
	for (int64_t i = 0; i < COMPUTER_MAX_DISKS; ++i) {
		FILE_fd_t fd;
		if (!config.HarddiskFile[i]) continue;
		fd = FOPEN(config.HarddiskFile[i], FO_O_RDWR);
		if (fd < 0) {
			for (int64_t j = 0; j < i; ++j) {
				if (data->disks[j] >= 0) FCLOSE(data->disks[j]);
			}
			FREE(data);
			return NULL;
		}
		data->disks[i] = fd;
	}
	data->memory = VirtualAlloc(0, (SIZE_T)config.InstalledMemorySize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (!data->memory) {
		for (int64_t i = 0; i < COMPUTER_MAX_DISKS; ++i) {
			if (data->disks[i] >= 0) FCLOSE(data->disks[i]);
		}
		FREE(data);
		return NULL;
	}
	return data;
}

bool Computer_DestroyInstance(void* hComputer) {
	if (!hComputer) return false;
	struct InternalComputerInstanceState* data = ((struct InternalComputerInstanceState*)hComputer);
	bool ok = true;
	for (int64_t i = 0; i < COMPUTER_MAX_DISKS; ++i) {
		if (data->disks[i] >= 0) {
			if (FFLUSH(data->disks[i]) < 0) ok = false;
			if (FCLOSE(data->disks[i]) < 0) ok = false;
			data->disks[i] = -1;
		}
	}
	if (data->memory) VirtualFree(data->memory, 0, MEM_RELEASE);
	data->memory = NULL;
	FREE(data);
	return ok;
}

uint8_t* Computer_GetMemory(void* hComputer) {
	if (!hComputer) return NULL;
	return (uint8_t*)(((struct InternalComputerInstanceState*)hComputer)->memory);
}

uint64_t Computer_GetMemorySize(void* hComputer) {
	if (!hComputer) return 0;
	return ((struct InternalComputerInstanceState*)hComputer)->config.InstalledMemorySize;
}

FILE_fd_t Computer_GetDisk(void* hComputer, uint64_t nDiskIndex) {
	if (!hComputer || nDiskIndex >= (uint64_t)COMPUTER_MAX_DISKS) return -1;
	return ((struct InternalComputerInstanceState*)hComputer)->disks[nDiskIndex];
}
