#include <stdint.h>
#include <stdbool.h>
#include <Windows.h>

uint8_t Firmware[] = {
	0
};

uint64_t Computer_GetFirmware(void* _Out_opt__pFirmware, uint64_t cbBuffer) {
	if (cbBuffer == 0 || !_Out_opt__pFirmware) return sizeof(Firmware);
	else if (cbBuffer < sizeof(Firmware)) return 0;
	memcpy(_Out_opt__pFirmware, Firmware, sizeof(Firmware));
	return sizeof(Firmware);
}


