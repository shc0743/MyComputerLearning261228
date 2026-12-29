#include "module.h"

#ifdef _WIN32

#include <Windows.h>

static HANDLE hHeap;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved) {
	UNREFERENCED_PARAMETER(hModule);
	UNREFERENCED_PARAMETER(lpReserved);
	switch (ul_reason_for_call) {
	case DLL_PROCESS_ATTACH:
		hHeap = HeapCreate(0, 0, 0);
		if (!hHeap) RaiseFailFastException(0, 0, 1);
		break;
	case DLL_PROCESS_DETACH:
		if (hHeap) HeapDestroy(hHeap);
		hHeap = NULL;
		break;
	}
	return TRUE;
}

void* MALLOC(size_t size) {
	return HeapAlloc(hHeap, 0, (SIZE_T)size);
}

void* CALLOC(size_t count, size_t size) {
	if (count != 0 && size > SIZE_MAX / count) return NULL;
	return HeapAlloc(hHeap, HEAP_ZERO_MEMORY, (SIZE_T)((unsigned long long)count * size));
}

void FREE(void* memory) {
	HeapFree(hHeap, 0, memory);
}

#else

#include <malloc.h>

void* MALLOC(size_t size) {
	return malloc(size);
}

void* CALLOC(size_t count, size_t size) {
	return calloc(count, size);
}

void FREE(void* memory) {
	free(memory);
}

#endif
