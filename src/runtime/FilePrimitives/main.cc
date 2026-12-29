#include "module.h"
#include <Windows.h>
#include <string>
#include <string.h>
#include <stdlib.h>
#include <limits.h>

static std::string utf16_utf8(PCWSTR utf16Str) {
	if (utf16Str == nullptr || *utf16Str == L'\0') return std::string();
	const std::size_t wlen = wcslen(utf16Str);
	if (wlen > static_cast<std::size_t>(INT_MAX)) return std::string();
	const int utf16Len = static_cast<int>(wlen);
	const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, utf16Str, utf16Len,
		nullptr, 0, nullptr, nullptr);
	if (utf8Len <= 0) return std::string();
	std::string utf8Str(static_cast<std::size_t>(utf8Len), '\0');
	if (WideCharToMultiByte(CP_UTF8, 0, utf16Str, utf16Len,
		utf8Str.data(), utf8Len,
		nullptr, nullptr) != utf8Len) return std::string();
	return utf8Str;
}

static std::wstring utf8_utf16(PCSTR utf8Str) {
	if (utf8Str == nullptr || *utf8Str == '\0') return std::wstring();
	const std::size_t blen = strlen(utf8Str);
	if (blen > static_cast<std::size_t>(INT_MAX)) return std::wstring();
	const int utf8Len = static_cast<int>(blen);
	const int utf16Len = MultiByteToWideChar(CP_UTF8, 0, utf8Str, utf8Len,
		nullptr, 0);
	if (utf16Len <= 0) return std::wstring();
	std::wstring utf16Str(static_cast<std::size_t>(utf16Len), L'\0');
	if (MultiByteToWideChar(CP_UTF8, 0, utf8Str, utf8Len,
		utf16Str.data(), utf16Len) != utf16Len) return std::wstring();
	return utf16Str;
}

#define FO_MAX_FD 1024
struct FO_fd_entry { HANDLE h; int in_use; };
static FO_fd_entry g_fds[FO_MAX_FD];

static int fo_alloc_fd(HANDLE h) {
	for (int i = 0; i < FO_MAX_FD; i++) {
		if (!g_fds[i].in_use) { g_fds[i].h = h; g_fds[i].in_use = 1; return i; }
	}
	return -1;
}
static FO_fd_entry* fo_get_fd(FILE_fd_t fd) {
	if (fd < 0 || fd >= FO_MAX_FD || !g_fds[fd].in_use) return NULL;
	return &g_fds[fd];
}

FILE_fd_t FOPEN(const char* path, int flags) {
	if (!path) return -1;
	std::wstring wpath = utf8_utf16(path);
	if (wpath.empty() && *path != '\0') return -1;

	DWORD access = 0;
	switch (flags & 3) {
	case FO_O_RDONLY: access = GENERIC_READ; break;
	case FO_O_WRONLY: access = GENERIC_WRITE; break;
	case FO_O_RDWR:   access = GENERIC_READ | GENERIC_WRITE; break;
	default:          access = GENERIC_READ; break;
	}
	DWORD disp = OPEN_EXISTING;
	if (flags & FO_O_CREAT)
		disp = (flags & FO_O_TRUNC) ? CREATE_ALWAYS : OPEN_ALWAYS;
	else if (flags & FO_O_TRUNC)
		disp = TRUNCATE_EXISTING;

	HANDLE h = CreateFileW(wpath.c_str(), access,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		NULL, disp, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h == INVALID_HANDLE_VALUE) return -1;

	if (flags & FO_O_APPEND) {
		LARGE_INTEGER zero{}; zero.QuadPart = 0;
		SetFilePointerEx(h, zero, NULL, FILE_END);
	}
	int fd = fo_alloc_fd(h);
	if (fd < 0) { CloseHandle(h); return -1; }
	return fd;
}

FILE_ssize_t FREAD(FILE_fd_t fd, void* buf, FILE_size_t count) {
	FO_fd_entry* e = fo_get_fd(fd);
	if (!e) return -1;
	const uint64_t total_count = (uint64_t)count;
	uint8_t* p = (uint8_t*)buf;
	uint64_t total = 0;
	while (total < total_count) {
		const uint64_t left = total_count - total;
		const DWORD chunk = (DWORD)(left > (uint64_t)MAXDWORD ? (uint64_t)MAXDWORD : left);
		DWORD n = 0;
		if (!ReadFile(e->h, p + total, chunk, &n, NULL))
			return total ? (FILE_ssize_t)total : -1;
		if (n == 0) break;
		total += n;
		if (n < chunk) break;
	}
	return (FILE_ssize_t)total;
}

FILE_ssize_t FWRITE(FILE_fd_t fd, const void* buf, FILE_size_t count) {
	FO_fd_entry* e = fo_get_fd(fd);
	if (!e) return -1;
	const uint64_t total_count = (uint64_t)count;
	const uint8_t* p = (const uint8_t*)buf;
	uint64_t total = 0;
	while (total < total_count) {
		const uint64_t left = total_count - total;
		const DWORD chunk = (DWORD)(left > (uint64_t)MAXDWORD ? (uint64_t)MAXDWORD : left);
		DWORD n = 0;
		if (!WriteFile(e->h, p + total, chunk, &n, NULL))
			return total ? (FILE_ssize_t)total : -1;
		if (n == 0) break;
		total += n;
		if (n < chunk) break;
	}
	return (FILE_ssize_t)total;
}

FILE_off_t FSEEK(FILE_fd_t fd, FILE_off_t offset, int whence) {
	FO_fd_entry* e = fo_get_fd(fd);
	if (!e) return -1;
	DWORD move;
	switch (whence) {
	case FO_SEEK_SET: move = FILE_BEGIN;   break;
	case FO_SEEK_CUR: move = FILE_CURRENT; break;
	case FO_SEEK_END: move = FILE_END;     break;
	default: return -1;
	}
	LARGE_INTEGER li{}, np; li.QuadPart = offset;
	if (!SetFilePointerEx(e->h, li, &np, move)) return -1;
	return np.QuadPart;
}

FILE_off_t FTELL(FILE_fd_t fd) {
	return FSEEK(fd, 0, FO_SEEK_CUR);
}

int FCLOSE(FILE_fd_t fd) {
	FO_fd_entry* e = fo_get_fd(fd);
	if (!e) return -1;
	CloseHandle(e->h);
	e->in_use = 0;
	return 0;
}

int FFLUSH(FILE_fd_t fd) {
	FO_fd_entry* e = fo_get_fd(fd);
	if (!e) return -1;
	return FlushFileBuffers(e->h) ? 0 : -1;
}

int FUNLINKAT(FILE_fd_t dirfd, const char* pathname, int flags) {
	if (dirfd != FO_AT_FDCWD) return -1;
	if (!pathname) return -1;
	std::wstring wpath = utf8_utf16(pathname);
	if (wpath.empty() && *pathname != '\0') return -1;

	if (flags & FO_AT_REMOVEDIR)
		return RemoveDirectoryW(wpath.c_str()) ? 0 : -1;

	DWORD attrs = GetFileAttributesW(wpath.c_str());
	if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY))
		return RemoveDirectoryW(wpath.c_str()) ? 0 : -1;
	return DeleteFileW(wpath.c_str()) ? 0 : -1;
}

int MKDIR(const char* path) {
	if (!path) return -1;
	std::wstring wpath = utf8_utf16(path);
	if (wpath.empty() && *path != '\0') return -1;
	return CreateDirectoryW(wpath.c_str(), NULL) ? 0 : -1;
}

int RMDIR(const char* path) {
	if (!path) return -1;
	std::wstring wpath = utf8_utf16(path);
	if (wpath.empty() && *path != '\0') return -1;
	return RemoveDirectoryW(wpath.c_str()) ? 0 : -1;
}

struct FILE_dir {
	HANDLE hFind;
	WIN32_FIND_DATAW fd;
	FILE_dirent_t dirent;
	int first;
};

FILE_dir_t* OPENDIR(const char* path) {
	if (!path) return NULL;
	std::wstring wpath = utf8_utf16(path);
	if (wpath.empty()) return NULL; // empty path would otherwise become "\\*" = drive root

	std::wstring pattern = wpath;
	if (!pattern.empty() && (pattern.back() == L'\\' || pattern.back() == L'/'))
		pattern += L'*';
	else { pattern += L'\\'; pattern += L'*'; }

	FILE_dir_t* d = (FILE_dir_t*)calloc(1, sizeof(FILE_dir_t));
	if (!d) return NULL;
	d->hFind = FindFirstFileW(pattern.c_str(), &d->fd);
	if (d->hFind == INVALID_HANDLE_VALUE) { free(d); return NULL; }
	d->first = 1;
	return d;
}

FILE_dirent_t* READDIR(FILE_dir_t* dir) {
	if (!dir || dir->hFind == INVALID_HANDLE_VALUE) return NULL;
	for (;;) {
		if (dir->first) dir->first = 0;
		else if (!FindNextFileW(dir->hFind, &dir->fd)) return NULL;

		if (wcscmp(dir->fd.cFileName, L".") == 0 ||
			wcscmp(dir->fd.cFileName, L"..") == 0) continue;

		dir->dirent.d_ino = 0;
		dir->dirent.d_type = (dir->fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			? 4 : 8;

		std::string name = utf16_utf8(dir->fd.cFileName);
		if (name.size() >= sizeof(dir->dirent.d_name)) continue;
		memcpy(dir->dirent.d_name, name.data(), name.size());
		dir->dirent.d_name[name.size()] = '\0';
		return &dir->dirent;
	}
}

void CLOSEDIR(FILE_dir_t* dir) {
	if (!dir) return;
	if (dir->hFind != INVALID_HANDLE_VALUE) FindClose(dir->hFind);
	free(dir);
}

int FMOVE(const char* src, const char* dst) {
	if (!src || !dst) return -1;
	std::wstring wsrc = utf8_utf16(src);
	std::wstring wdst = utf8_utf16(dst);
	if ((wsrc.empty() && *src) || (wdst.empty() && *dst)) return -1;
	return MoveFileExW(wsrc.c_str(), wdst.c_str(),
		MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)
		? 0 : -1;
}

int FCOPY(const char* src, const char* dst) {
	if (!src || !dst) return -1;
	std::wstring wsrc = utf8_utf16(src);
	std::wstring wdst = utf8_utf16(dst);
	if ((wsrc.empty() && *src) || (wdst.empty() && *dst)) return -1;
	return CopyFileW(wsrc.c_str(), wdst.c_str(), FALSE) ? 0 : -1;
}

