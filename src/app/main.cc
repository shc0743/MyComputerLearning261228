#include <iostream>
#include <cstdint>
#include <string>
#include <memory>
#include <libbase.h>
#include <libbus.h>
#include <libdevice.h>
#include <libfileprimitives.h>
#include "diskpart.h"
using namespace std::string_literals;

int main(int argc, char** argv) {
	do {
		bool showHelp = argc > 1 && argv[1] == "--help"s;
		if (argc < 3 && !showHelp) {
			std::cerr << "Fatal startup error: Invalid parameters\n";
			showHelp = true;
		}
		if (showHelp) {
			std::cout << "Usage: \n\tapp <memory_size_bytes> <disk_file> [<hard|compact|floppy>=<another_disk_file>]"
				"\n\tapp create_disk <disk_file> <disk_size_bytes>"
				"\n\tapp diskpart <disk_file>"
				"\n";
			return 1;
		}
	} while (0);

	if (argv[1] == "create_disk"s) {
		if (argc < 4) {
			std::cerr << "Fatal action error: Invalid parameters\n";
			return 2;
		}
		uint64_t diskSize;
		try {
			diskSize = std::stoull(argv[3]);
		}
		catch (...) {
			std::cerr << "Fatal action error: Invalid disk size\n";
			return 2;
		}
		if (FCLOSE(FOPEN(argv[2], FO_O_RDONLY)) >= 0) {
			std::cerr << "Fatal action error: The disk file already exists\n";
			return 1;
		}
		auto fd = FOPEN(argv[2], FO_O_WRONLY | FO_O_CREAT | FO_O_TRUNC);
		if (fd < 0) {
			std::cerr << "Fatal action error: Cannot create file\n";
			return 1;
		}
		constexpr size_t bufSize = 1048576;
		uint64_t bufs = diskSize / bufSize, remaining = diskSize % bufSize;
		auto buffer = std::make_unique<uint8_t[]>(bufSize);
		memset(buffer.get(), 0, bufSize);
		std::cout << "Writing blocks... " << std::flush;
		bool writeOk = true;
		for (uint64_t i = 0; i < bufs; ++i) {
			if (FWRITE(fd, buffer.get(), bufSize) != (FILE_ssize_t)bufSize) { writeOk = false; break; }
		}
		if (writeOk && remaining != 0 && FWRITE(fd, buffer.get(), remaining) != (FILE_ssize_t)remaining) writeOk = false;
		if (!writeOk) {
			std::cerr << "\nFatal action error: Cannot write to disk file\n";
			FCLOSE(fd);
			FUNLINKAT(FO_AT_FDCWD, argv[2], 0);
			return 1;
		}
		if (FFLUSH(fd) < 0) {
			std::cerr << "\nFatal action error: Cannot flush disk file\n";
			FCLOSE(fd);
			FUNLINKAT(FO_AT_FDCWD, argv[2], 0);
			return 1;
		}
		std::cout << diskSize << " written" << std::endl;
		if (FCLOSE(fd) < 0) {
			std::cerr << "Fatal action error: Cannot close disk file\n";
			return 1;
		}
		std::cout << "Disk file created successfully\n";
		return 0;
	}

	if (argv[1] == "diskpart"s) {
		if (argc < 3) {
			std::cerr << "Fatal action error: Invalid parameters\n";
			return 2;
		}
		return DiskPart_Run(argv[2], argc - 3, argv + 3);
	}

	uint64_t memorySize;
	try {
		memorySize = std::stoull(argv[1]);
	}
	catch (...) {
		std::cerr << "Fatal startup error: Invalid memory size\n";
		return 2;
	}

	// --------

	int value = -1;
	void* hComputer = NULL;
	void* hBus = NULL;

	hComputer = Computer_CreateInstance(ComputerConfiguration{
		.InstalledMemorySize = memorySize,
		.HarddiskFile = {
			argv[2],
		},
	});
	if (!hComputer) {
		std::cerr << "Fatal Error: Cannot create computer instance\n";
		goto end;
	}

	hBus = Bus_Create();
	if (!hBus) {
		std::cerr << "Fatal Error: Cannot create bus\n";
		goto end;
	}

	if (!Bus_SetMemory(hBus, Computer_GetMemory(hComputer), Computer_GetMemorySize(hComputer))) {
		std::cerr << "Fatal Error: Cannot set bus memory\n";
		goto end;
	}

	value = Device_Run(hComputer, hBus);

	end:
	if (hBus && !Bus_Destroy(hBus)) {
		std::cerr << "Error: Cannot destroy bus\n";
	}
	if (hComputer && !Computer_DestroyInstance(hComputer)) {
		std::cerr << "Error: Cannot destroy computer instance\n";
	}
	return value;
}
