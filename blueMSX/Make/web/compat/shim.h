/* Copyright (C) 2026 Hesoten
** SPDX-License-Identifier: BSD-3-Clause */
#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE     /* for strcasestr */
#endif
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define stricmp strcasecmp
#define _strdup strdup
#define _snprintf snprintf
#define sprintf_s snprintf
#define _strtoi64 strtoll
#define _atoi64 atoll
#ifndef __cplusplus
#define min(a,b) ((a)<(b)?(a):(b))
#define max(a,b) ((a)>(b)?(a):(b))
#endif
#ifdef __cplusplus
#include <string>
#include <vector>
#endif
