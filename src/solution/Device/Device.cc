#include "module.h"
#include <libbase.h>
#include <libbus.h>
#include <libcpu.h>
#include <stdlib.h>
#include <stdio.h>

// the firmware ROM is mapped here; the reset vector 0xFFFFFFF0 lives inside it
#define FIRMWARE_BASE 0xFFFF0000ULL

bool Device_InitializeBus(void* hComputer, void* hBus) {
	if (!hComputer || !hBus) return false;
	uint8_t* firmware = Computer_GetFirmware(hComputer);
	uint64_t firmwareSize = Computer_GetFirmwareSize(hComputer);
	if (!firmware || !firmwareSize) return false;
	return Bus_AddMmio(hBus, FIRMWARE_BASE, firmwareSize, firmware, false);
}

int32_t Device_Run(void* hComputer, void* hBus) {
	if (!hComputer) return -2;
	if (!hBus) return -2;
	int32_t returnValue = 1;
	void* hCpu = NULL;

	if (!Device_InitializeBus(hComputer, hBus)) {
		returnValue = -4;
		goto end;
	}

	hCpu = CPU_Create(CPU_Configuration{
		.type = 386,
		}, hBus);
	if (!hCpu) {
		returnValue = -3;
		goto end;
	}
	// Stub!
	getchar();
	returnValue = 0;
end:
	if (hCpu) CPU_Destroy(hCpu);
	return returnValue;
}
