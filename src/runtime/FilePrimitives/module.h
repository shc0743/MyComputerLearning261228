#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef int32_t FILE_fd_t;
typedef int64_t FILE_off_t;
typedef int64_t FILE_ssize_t;
typedef uintptr_t FILE_size_t;
typedef struct FILE_dir FILE_dir_t;
typedef struct FILE_dirent {
	uint64_t d_ino;
	uint8_t d_type;
	char d_name[768];
} FILE_dirent_t;
enum {
	FO_O_RDONLY = 0x0000,
	FO_O_WRONLY = 0x0001,
	FO_O_RDWR = 0x0002,
	FO_O_CREAT = 0x0040,
	FO_O_TRUNC = 0x0200,
	FO_O_APPEND = 0x0400
};
enum {
	FO_SEEK_SET = 0,
	FO_SEEK_CUR = 1,
	FO_SEEK_END = 2
};
enum {
	FO_AT_FDCWD = -100,
	FO_AT_REMOVEDIR = 0x200
};
FILE_fd_t FOPEN(const char* path, int flags);
FILE_ssize_t FREAD(FILE_fd_t fd, void* buf, FILE_size_t count);
FILE_ssize_t FWRITE(FILE_fd_t fd, const void* buf, FILE_size_t count);
FILE_off_t FSEEK(FILE_fd_t fd, FILE_off_t offset, int whence);
FILE_off_t FTELL(FILE_fd_t fd);
int FCLOSE(FILE_fd_t fd);
int FUNLINKAT(FILE_fd_t dirfd, const char* pathname, int flags);
int FFLUSH(FILE_fd_t fd);
int MKDIR(const char* path);
int RMDIR(const char* path);
FILE_dir_t* OPENDIR(const char* path);
FILE_dirent_t* READDIR(FILE_dir_t* dir);
void CLOSEDIR(FILE_dir_t* dir);
int FMOVE(const char* src, const char* dst);
int FCOPY(const char* src, const char* dst);

#ifdef __cplusplus
}
#endif // __cplusplus
