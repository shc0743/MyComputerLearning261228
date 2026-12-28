#pragma once
#include <stdint.h>

struct ComputerConfiguration {
    uint64_t InstalledMemorySize;
};

void* Computer_CreateInstance(struct ComputerConfiguration);
uint8_t* Computer_GetMemory(void* hComputer);
bool Computer_DestroyInstance(void* hComputer);
