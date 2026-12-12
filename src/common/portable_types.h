#pragma once
// Small shared surface for code extracted from the Windows executable.
// Keep the ABI-specific aliases out of the portable translation units.
#ifdef HT2_PORTABLE
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
using BYTE = uint8_t;
using BOOL = int32_t;
#define HT2_CALL
#define CHECK_OFFSET(type, field, offset) \
    static_assert(offsetof(type, field) == offset, #type "::" #field)
#else
#include "king.h"
#define HT2_CALL __cdecl
#endif
