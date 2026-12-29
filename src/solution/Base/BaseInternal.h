#pragma once
#include "module.h"
#include <libfileprimitives.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

struct InternalComputerInstanceState {
	struct ComputerConfiguration config;
	void* memory;
	FILE_fd_t disks[COMPUTER_MAX_DISKS];
	void* bus;
};

#ifdef __cplusplus
}
#endif // __cplusplus
