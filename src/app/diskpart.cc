#include "diskpart.h"
#include <iostream>
#include <cstring>
#include <string>
#include <stdexcept>
#include <libfileprimitives.h>

namespace {

// ---- MBR layout (sector 0, 512 bytes) ----
//   0x000 .. 0x1BD  bootstrap code (446 bytes)
//   0x1BE .. 0x1CD  partition entry 1   \
//   0x1CE .. 0x1DD  partition entry 2    |  4 entries x 16 bytes
//   0x1DE .. 0x1ED  partition entry 3    |
//   0x1EE .. 0x1FD  partition entry 4   /
//   0x1FE .. 0x1FF  signature 0x55 0xAA
constexpr size_t kSectorSize = 512;
constexpr size_t kPartTableOffset = 0x1BE;
constexpr size_t kPartEntrySize = 16;
constexpr size_t kPartCount = 4;
constexpr size_t kSignatureOffset = 0x1FE;

enum class Access { Read, Write };

struct DiskFile {
	FILE_fd_t fd = -1;
	~DiskFile() { if (fd >= 0) FCLOSE(fd); }
};

bool OpenDisk(const char* path, Access access, DiskFile& out) {
	out.fd = FOPEN(path, access == Access::Write ? FO_O_RDWR : FO_O_RDONLY);
	if (out.fd < 0) {
		std::cerr << "Error: Cannot open disk file: " << path << "\n";
		return false;
	}
	return true;
}

uint32_t ReadLE32(const uint8_t* p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void WriteLE32(uint8_t* p, uint32_t value) {
	p[0] = (uint8_t)(value & 0xFF);
	p[1] = (uint8_t)((value >> 8) & 0xFF);
	p[2] = (uint8_t)((value >> 16) & 0xFF);
	p[3] = (uint8_t)((value >> 24) & 0xFF);
}

// classic CHS geometry: 255 heads, 63 sectors per track
void LbaToChs(uint32_t lba, uint8_t out[3]) {
	uint32_t cylinder = lba / (255u * 63u);
	uint32_t head = (lba / 63u) % 255u;
	uint32_t sector = lba % 63u + 1u;
	if (cylinder > 1023u) {
		cylinder = 1023u;
		head = 254u;
		sector = 63u;
	}
	out[0] = (uint8_t)head;
	out[1] = (uint8_t)(sector | ((cylinder >> 8) << 6));
	out[2] = (uint8_t)(cylinder & 0xFF);
}

uint8_t* EntryAt(uint8_t* sector, size_t index) {
	return sector + kPartTableOffset + index * kPartEntrySize;
}

const uint8_t* EntryAt(const uint8_t* sector, size_t index) {
	return sector + kPartTableOffset + index * kPartEntrySize;
}

bool ReadSector0(FILE_fd_t fd, uint8_t* buf) {
	if (FSEEK(fd, 0, FO_SEEK_SET) < 0) return false;
	return FREAD(fd, buf, kSectorSize) == (FILE_ssize_t)kSectorSize;
}

bool WriteSector0(FILE_fd_t fd, const uint8_t* buf) {
	if (FSEEK(fd, 0, FO_SEEK_SET) < 0) return false;
	if (FWRITE(fd, buf, kSectorSize) != (FILE_ssize_t)kSectorSize) return false;
	return FFLUSH(fd) >= 0;
}

} // namespace

int DiskPart_Init(const char* diskFile) {
	DiskFile disk;
	if (!OpenDisk(diskFile, Access::Write, disk)) return 2;

	uint8_t sector[kSectorSize];
	std::memset(sector, 0, sizeof(sector));
	sector[kSignatureOffset] = 0x55;
	sector[kSignatureOffset + 1] = 0xAA;
	if (!WriteSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot write MBR\n";
		return 1;
	}
	std::cout << "MBR initialized\n";
	return 0;
}

int DiskPart_List(const char* diskFile) {
	DiskFile disk;
	if (!OpenDisk(diskFile, Access::Read, disk)) return 2;

	uint8_t sector[kSectorSize];
	if (!ReadSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot read MBR\n";
		return 1;
	}
	if (sector[kSignatureOffset] != 0x55 || sector[kSignatureOffset + 1] != 0xAA) {
		std::cerr << "Warning: MBR signature 55 AA not found\n";
	}
	for (size_t i = 0; i < kPartCount; ++i) {
		const uint8_t* entry = EntryAt(sector, i);
		uint32_t first = ReadLE32(entry + 8);
		uint32_t sectors = ReadLE32(entry + 12);
		std::cout << "#" << (i + 1)
			<< " type=0x" << std::hex << (int)entry[4] << std::dec
			<< (entry[0] == 0x80 ? " boot" : "")
			<< " start=" << first
			<< " sectors=" << sectors
			<< " bytes=" << ((uint64_t)sectors * kSectorSize) << "\n";
	}
	return 0;
}

int DiskPart_Create(const char* diskFile, uint32_t type, uint32_t startLba, uint32_t sectors) {
	if (!type || !sectors) {
		std::cerr << "Error: Invalid partition type or sector count\n";
		return 1;
	}
	DiskFile disk;
	if (!OpenDisk(diskFile, Access::Write, disk)) return 2;

	uint8_t sector[kSectorSize];
	if (!ReadSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot read MBR\n";
		return 1;
	}
	size_t slot = kPartCount;
	for (size_t i = 0; i < kPartCount; ++i) {
		if (EntryAt(sector, i)[4] == 0) { slot = i; break; }
	}
	if (slot == kPartCount) {
		std::cerr << "Error: No free partition entry\n";
		return 1;
	}
	uint8_t* entry = EntryAt(sector, slot);
	std::memset(entry, 0, kPartEntrySize);
	entry[0] = 0x00;                             // status: not bootable
	LbaToChs(startLba, entry + 1);               // first sector CHS
	entry[4] = (uint8_t)type;                    // partition type
	LbaToChs(startLba + sectors - 1, entry + 5); // last sector CHS
	WriteLE32(entry + 8, startLba);              // LBA of first sector
	WriteLE32(entry + 12, sectors);              // number of sectors

	sector[kSignatureOffset] = 0x55;
	sector[kSignatureOffset + 1] = 0xAA;

	if (!WriteSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot write MBR\n";
		return 1;
	}
	std::cout << "Partition #" << (slot + 1) << " created\n";
	return 0;
}

int DiskPart_Delete(const char* diskFile, uint32_t index) {
	if (index < 1 || index > kPartCount) {
		std::cerr << "Error: Partition index must be 1..4\n";
		return 1;
	}
	DiskFile disk;
	if (!OpenDisk(diskFile, Access::Write, disk)) return 2;

	uint8_t sector[kSectorSize];
	if (!ReadSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot read MBR\n";
		return 1;
	}
	std::memset(EntryAt(sector, index - 1), 0, kPartEntrySize);
	if (!WriteSector0(disk.fd, sector)) {
		std::cerr << "Error: Cannot write MBR\n";
		return 1;
	}
	std::cout << "Partition #" << index << " deleted\n";
	return 0;
}

int DiskPart_Run(const char* diskFile, int argc, char** argv) {
	if (argc < 1 || !argv || !argv[0]) {
		std::cerr << "Usage: diskpart <disk_file> init|list|create|delete ...\n";
		return 1;
	}
	std::string command = argv[0];

	if (command == "init") return DiskPart_Init(diskFile);
	if (command == "list") return DiskPart_List(diskFile);

	if (command == "create") {
		if (argc < 4) {
			std::cerr << "Usage: create <type_hex> <start_lba> <sectors>\n";
			return 1;
		}
		try {
			uint32_t type = (uint32_t)std::stoul(argv[1], nullptr, 16);
			uint32_t startLba = (uint32_t)std::stoul(argv[2], nullptr, 0);
			uint32_t sectors = (uint32_t)std::stoul(argv[3], nullptr, 0);
			return DiskPart_Create(diskFile, type, startLba, sectors);
		}
		catch (const std::exception&) {
			std::cerr << "Error: Invalid number\n";
			return 1;
		}
	}

	if (command == "delete") {
		if (argc < 2) {
			std::cerr << "Usage: delete <1-4>\n";
			return 1;
		}
		try {
			uint32_t index = (uint32_t)std::stoul(argv[1], nullptr, 0);
			return DiskPart_Delete(diskFile, index);
		}
		catch (const std::exception&) {
			std::cerr << "Error: Invalid partition index\n";
			return 1;
		}
	}

	std::cerr << "Error: Unknown diskpart command: " << command << "\n";
	return 1;
}
