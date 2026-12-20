#pragma once
// Only the self-contained inflate API is needed by UnX (Win32/x86).
#define MINIZ_LITTLE_ENDIAN 1
#define MINIZ_USE_UNALIGNED_LOADS_AND_STORES 0
#define MINIZ_HAS_64BIT_REGISTERS 0
#include "miniz_tinfl.h"
