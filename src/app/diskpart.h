#pragma once
#include <cstdint>

// Minimal MBR disk partitioning (subset of "diskpart").
//   DiskPart_Run(path, argc, argv):
//     argv = { "init" }
//     argv = { "list" }
//     argv = { "create", <type_hex>, <start_lba>, <sectors> }
//     argv = { "delete", <1-4> }
// returns 0 on success.
int DiskPart_Run(const char* diskFile, int argc, char** argv);

int DiskPart_Init(const char* diskFile);
int DiskPart_List(const char* diskFile);
int DiskPart_Create(const char* diskFile, uint32_t type, uint32_t startLba, uint32_t sectors);
int DiskPart_Delete(const char* diskFile, uint32_t index);
