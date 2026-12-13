









#pragma once

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

#if defined(_WIN32) && !defined(MENUU_WINDOWS)
#define MENUU_WINDOWS 1
#endif

#ifdef MENUU_WINDOWS
#if defined(_MSC_VER)
#include <BaseTsd.h>
using ssize_t = SSIZE_T;
#define strncasecmp _strnicmp
#define strcasecmp _stricmp
#else
#include <sys/types.h>
#include <strings.h>
#endif
#else
#include <sys/types.h>
#include <strings.h>
#endif

#ifndef MAX
#define MAX(A, B)               ((A) > (B) ? (A) : (B))
#endif
#ifndef MIN
#define MIN(A, B)               ((A) < (B) ? (A) : (B))
#endif

ssize_t menuu_getline(char** lineptr, size_t* n, FILE* stream);
bool menuu_isatty(int fd);
std::string menuu_home_dir();
std::string menuu_config_dir();
std::string menuu_temp_dir();
std::string menuu_shell_quote(const std::string& arg);
const char* menuu_null_device();
