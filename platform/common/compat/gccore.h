/* The parts of libogc's <gccore.h> that the shared code uses, for Wii U and Switch. */
#ifndef KP_COMPAT_GCCORE_H
#define KP_COMPAT_GCCORE_H

#include <malloc.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef __SWITCH__
#include <switch.h>
#else
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
#include <coreinit/cache.h>
#include <coreinit/time.h>
#define gettick() ((u32)OSGetSystemTick())
#endif

#ifdef __SWITCH__
#define gettick()          ((u32)armGetSystemTick())
#define DCFlushRange(p, n) ((void)(p), (void)(n))
#endif

#endif
