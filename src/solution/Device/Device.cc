#include "module.h"
#include <libbase.h>
#include <libcpu.h>
#include <stdlib.h>
#include <stdio.h>

int32_t Device_Run(void* hComputer, void* hBus) {
	if (!hComputer) return -2;
	int32_t returnValue = 1;
	void* hCpu = NULL;
	hCpu = CPU_Create(CPU_Configuration{
		.type = 8086,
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
