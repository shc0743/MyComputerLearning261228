#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <libfileprimitives.h>

#define COMPUTER_MAX_DISKS 2

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

struct ComputerConfiguration {
    uint64_t InstalledMemorySize;
    const char* HarddiskFile[COMPUTER_MAX_DISKS];
};

void* Computer_CreateInstance(struct ComputerConfiguration);
bool Computer_DestroyInstance(void* hComputer);

uint8_t* Computer_GetMemory(void* hComputer);
uint64_t Computer_GetMemorySize(void* hComputer);
FILE_fd_t Computer_GetDisk(void* hComputer, uint64_t nDiskIndex);

#ifdef __cplusplus
}
#endif // __cplusplus
