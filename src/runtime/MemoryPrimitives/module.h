#pragma once
#include <stdint.h>
void* MALLOC(size_t size);
void* CALLOC(size_t count, size_t size);
void FREE(void*);
