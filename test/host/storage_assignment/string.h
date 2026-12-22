#pragma once
#include <stddef.h>
extern "C" void* memset(void*, int, size_t);
extern "C" void* memcpy(void*, const void*, size_t);
extern "C" int memcmp(const void*, const void*, size_t);
extern "C" size_t strnlen(const char*, size_t);
