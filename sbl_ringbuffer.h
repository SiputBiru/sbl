/*
 * sbl_ringbuffer.h
 *
 * Single-header, allocation-free ring buffer for C and C++.
 *
 * HISTORY
 *
 * v0.1.1 (2026-12-22) Configurable size type, assertions, and freestanding mode.
 * v0.1.0 (2026-12-22) First version.
 *
 * USAGE
 *
 * In exactly one C or C++ source file, define:
 * ```C
 * #define SBL_RINGBUFFER_IMPLEMENTATION
 * #include "sbl_ringbuffer.h"
 * ```
 *
 * In all other source files, include "sbl_ringbuffer.h" without
 * defining SBL_RINGBUFFER_IMPLEMENTATION.
 *
 * Optionally define SBL_RINGBUFFER_STATIC before the first include
 * to give the functions internal linkage. In this mode, each
 * translation unit using the functions needs its own implementation.
 *
 * EXAMPLE
 *
 * ```C
 * #define SBL_RINGBUFFER_IMPLEMENTATION
 * #include "sbl_ringbuffer.h"
 * #include <stdio.h>
 *
 * int main(void) {
 *   SblRingBuffer ring;
 *   int storage[3];
 *   const int first[] = {10, 20};
 *   const int second[] = {30, 40};
 *   int output[3];
 *   SblRingBufferSize count, i;
 *
 *   if (!sbl_ringbuffer_init(&ring, storage, 3, sizeof(storage[0])))
 *     return 1;
 *
 *   sbl_ringbuffer_write(&ring, first, 2);
 *   sbl_ringbuffer_read(&ring, output, 1);
 *   printf("First read: %d\n", output[0]);
 *
 *   sbl_ringbuffer_write(&ring, second, 2);
 *   count = sbl_ringbuffer_read(&ring, output, 3);
 *   printf("Remaining:");
 *   for (i = 0; i < count; ++i)
 *     printf(" %d", output[i]);
 *   printf("\n");
 *
 *   return 0;
 * }
 * ```
 *
 * Expected output:
 * ```
 * First read: 10
 * Remaining: 20 30 40
 * ```
 *
 * ABOUT
 *
 * The caller owns the backing storage. It must remain valid and exclusive
 * to the ring while in use. All slots are usable, and capacity does not
 * need to be a power of two.
 *
 * Counts and capacity are measured in elements. Set the element size to 1
 * for a byte stream. Read, write, and peek return the number of elements
 * copied, which can be less than requested. Writes preserve unread elements,
 * peek leaves the queue intact, and reset discards all queued elements.
 *
 * Use external synchronization when sharing a ring across threads.
 *
 * CONFIGURATION
 *
 * Before the first include:
 *
 *   SBL_RINGBUFFER_STATIC
 *       Give the functions internal linkage.
 *
 *   SBL_RINGBUFFER_SIZE_TYPE
 *       Unsigned integer type for counts, indices, and byte sizes. Defaults
 *       to size_t. Use a type no wider than size_t (for example, unsigned short
 *       on a typical platform). The total storage size in bytes must fit this
 *       type. Check that arguments fit before passing them to a narrower API.
 *       Use the same type across translation units that share a ring or an
 *       external implementation.
 *
 * Implementation options:
 *
 *   SBL_RINGBUFFER_ASSERT(condition)
 *       Defaults to abort() on failure, even with NDEBUG defined. Checks for
 *       a null ring and null source or destination on nonempty transfers.
 *       A custom macro must evaluate its condition once and must not return
 *       on failure. Invalid storage and dimensions still return 0 from init.
 *
 *   SBL_RINGBUFFER_MEMCPY(dst, src, bytes)
 *       Override the byte copy for nonoverlapping ranges. The return value is
 *       ignored. Defaults to memcpy, or an internal byte loop in no-stdlib mode.
 *
 *   SBL_RINGBUFFER_NO_STDLIB
 *       Include no standard headers and call no libc functions. Set this
 *       and SBL_RINGBUFFER_SIZE_TYPE before the first include, and supply
 *       SBL_RINGBUFFER_ASSERT when building the implementation. Use your
 *       toolchain's freestanding mode when building without a C runtime.
 *
 * FREESTANDING EXAMPLE (Clang/GCC)
 *
 * ```C
 * #define SBL_RINGBUFFER_NO_STDLIB
 * #define SBL_RINGBUFFER_SIZE_TYPE unsigned short
 * #define SBL_RINGBUFFER_ASSERT(condition) \
 *   ((condition) ? (void)0 : __builtin_trap())
 * #define SBL_RINGBUFFER_IMPLEMENTATION
 * #include "sbl_ringbuffer.h"
 * ```
 *
 * LICENSE
 * See end of file for license information.
 */

#ifndef SBL_RINGBUFFER_H
#define SBL_RINGBUFFER_H

#ifndef SBL_RINGBUFFER_SIZE_TYPE
#ifdef SBL_RINGBUFFER_NO_STDLIB
#error "Define SBL_RINGBUFFER_SIZE_TYPE when using SBL_RINGBUFFER_NO_STDLIB"
#else
#include <stddef.h>
#define SBL_RINGBUFFER_SIZE_TYPE size_t
#endif
#endif

typedef SBL_RINGBUFFER_SIZE_TYPE SblRingBufferSize;

// The bitwise operation requires an integer, and the comparison excludes bool.
typedef char SblRingBufferSizeMustBeUnsigned[((SblRingBufferSize)-1 & 1) != 0 && (SblRingBufferSize)-1 > 1 ? 1 : -1];

// sizeof produces a size_t without needing <stddef.h>.
typedef char SblRingBufferSizeMustFitSizeT[sizeof(SblRingBufferSize) <= sizeof(sizeof(char)) ? 1 : -1];

#ifdef SBL_RINGBUFFER_STATIC
#define SBL_RINGBUFFER_DEF static inline
#else
#define SBL_RINGBUFFER_DEF extern
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SblRingBuffer {
  unsigned char *storage;
  SblRingBufferSize capacity;
  SblRingBufferSize element_size;
  SblRingBufferSize read_index;
  SblRingBufferSize write_index;
  SblRingBufferSize count;
} SblRingBuffer;

// Returns 1 on success, or 0 for NULL storage, zero dimensions, or size
// overflow. On failure the ring is unchanged. Storage must hold at least
// capacity * element_size bytes. Use only a successfully initialized ring.
SBL_RINGBUFFER_DEF int
sbl_ringbuffer_init(SblRingBuffer *ring, void *storage,
                    SblRingBufferSize capacity, SblRingBufferSize element_size);

// Discards queued elements and keeps the same storage.
SBL_RINGBUFFER_DEF void sbl_ringbuffer_reset(SblRingBuffer *ring);
SBL_RINGBUFFER_DEF SblRingBufferSize sbl_ringbuffer_count(const SblRingBuffer *ring);
SBL_RINGBUFFER_DEF SblRingBufferSize sbl_ringbuffer_available(const SblRingBuffer *ring);

// Returns the number of elements copied, limited by the free space or queued
// count. Writes never overwrite unread elements. Peek leaves the queue intact.
// Source and destination must not overlap ring storage and may be NULL when
// no elements are copied.
SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_write(SblRingBuffer *ring, const void *source, SblRingBufferSize count);
SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_read(SblRingBuffer *ring, void *destination, SblRingBufferSize count);
SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_peek(const SblRingBuffer *ring, void *destination, SblRingBufferSize count);

#ifdef __cplusplus
}
#endif
#endif // SBL_RINGBUFFER_H

#if defined(SBL_RINGBUFFER_IMPLEMENTATION) && !defined(SBL_RINGBUFFER_IMPLEMENTED)
#define SBL_RINGBUFFER_IMPLEMENTED

#ifndef SBL_RINGBUFFER_ASSERT
#ifdef SBL_RINGBUFFER_NO_STDLIB
#error "Define SBL_RINGBUFFER_ASSERT when using SBL_RINGBUFFER_NO_STDLIB"
#else
#include <stdlib.h>
#define SBL_RINGBUFFER_ASSERT(condition) ((condition) ? (void)0 : abort())
#endif
#endif

#ifndef SBL_RINGBUFFER_MEMCPY
#ifdef SBL_RINGBUFFER_NO_STDLIB
static void sbl_ringbuffer_copy_bytes(void *destination, const void *source,
                                      SblRingBufferSize bytes) {
  unsigned char *out = (unsigned char *)destination;
  const unsigned char *in = (const unsigned char *)source;

  for (SblRingBufferSize i = 0; i < bytes; ++i)
    out[i] = in[i];
}
#define SBL_RINGBUFFER_MEMCPY sbl_ringbuffer_copy_bytes
#else
#include <string.h>
#define SBL_RINGBUFFER_MEMCPY memcpy
#endif
#endif

SBL_RINGBUFFER_DEF int
sbl_ringbuffer_init(SblRingBuffer *ring, void *storage, SblRingBufferSize capacity, SblRingBufferSize element_size) {
  const SblRingBufferSize max_size = (SblRingBufferSize)-1;

  SBL_RINGBUFFER_ASSERT(ring != 0);
  if (!storage || !capacity || !element_size || capacity > max_size / element_size)
    return 0;

  ring->storage = (unsigned char *)storage;
  ring->capacity = capacity;
  ring->element_size = element_size;
  sbl_ringbuffer_reset(ring);
  return 1;
}

SBL_RINGBUFFER_DEF void sbl_ringbuffer_reset(SblRingBuffer *ring) {
  SBL_RINGBUFFER_ASSERT(ring != 0);
  ring->read_index = 0;
  ring->write_index = 0;
  ring->count = 0;
}

SBL_RINGBUFFER_DEF SblRingBufferSize sbl_ringbuffer_count(const SblRingBuffer *ring) {
  SBL_RINGBUFFER_ASSERT(ring != 0);
  return ring->count;
}

SBL_RINGBUFFER_DEF SblRingBufferSize sbl_ringbuffer_available(const SblRingBuffer *ring) {
  SBL_RINGBUFFER_ASSERT(ring != 0);
  return ring->capacity - ring->count;
}

static SblRingBufferSize sbl_ringbuffer_advance_index(SblRingBufferSize index, SblRingBufferSize count, SblRingBufferSize capacity) {
  SblRingBufferSize until_wrap = capacity - index;
  return count < until_wrap ? index + count : count - until_wrap;
}

SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_write(SblRingBuffer *ring, const void *source, SblRingBufferSize count) {
  SblRingBufferSize available = sbl_ringbuffer_available(ring);
  SblRingBufferSize first = ring->capacity - ring->write_index;
  SblRingBufferSize element_size = ring->element_size;

  if (count > available)
    count = available;
  if (count == 0)
    return 0;
  if (first > count)
    first = count;

  SBL_RINGBUFFER_ASSERT(source != 0);
  SblRingBufferSize first_bytes = (SblRingBufferSize)(first * element_size);
  SBL_RINGBUFFER_MEMCPY(ring->storage + ring->write_index * element_size, source, first_bytes);
  if (first < count)
    SBL_RINGBUFFER_MEMCPY(ring->storage, (const unsigned char *)source + first_bytes,
                          (SblRingBufferSize)((count - first) * element_size));

  ring->write_index = sbl_ringbuffer_advance_index(ring->write_index, count, ring->capacity);
  ring->count += count;
  return count;
}

SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_peek(const SblRingBuffer *ring, void *destination, SblRingBufferSize count) {
  SBL_RINGBUFFER_ASSERT(ring != 0);
  SblRingBufferSize first = ring->capacity - ring->read_index;
  SblRingBufferSize element_size = ring->element_size;

  if (count > ring->count)
    count = ring->count;
  if (count == 0)
    return 0;
  if (first > count)
    first = count;

  SBL_RINGBUFFER_ASSERT(destination != 0);
  SblRingBufferSize first_bytes = (SblRingBufferSize)(first * element_size);
  SBL_RINGBUFFER_MEMCPY(destination, ring->storage + ring->read_index * element_size, first_bytes);
  if (first < count)
    SBL_RINGBUFFER_MEMCPY((unsigned char *)destination + first_bytes, ring->storage,
                          (SblRingBufferSize)((count - first) * element_size));

  return count;
}

SBL_RINGBUFFER_DEF SblRingBufferSize
sbl_ringbuffer_read(SblRingBuffer *ring, void *destination, SblRingBufferSize count) {
  count = sbl_ringbuffer_peek(ring, destination, count);
  ring->read_index = sbl_ringbuffer_advance_index(ring->read_index, count, ring->capacity);
  ring->count -= count;
  return count;
}

#endif // SBL_RINGBUFFER_IMPLEMENTATION

/*
 * ------------------------------------------------------------------------------
 * This software is available under 2 licenses -- choose whichever you prefer.
 * ------------------------------------------------------------------------------
 * ALTERNATIVE A - Zlib license
 * Copyright (c) 2026 Raditya Mahatma (SiputBiru)
 *
 * This software is provided "as-is", without any express or implied warranty. In no event
 * will the authors be held liable for any damages arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose, including commercial
 * applications, and to alter it and redistribute it freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not claim that you
 * wrote the original software. If you use this software in a product, an acknowledgment
 * in the product documentation would be appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented
 * as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 * ------------------------------------------------------------------------------
 * ALTERNATIVE B - Public Domain (www.unlicense.org)
 * This is free and unencumbered software released into the public domain.
 * Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
 * software, either in source code form or as a compiled binary, for any purpose,
 * commercial or non-commercial, and by any means.
 * In jurisdictions that recognize copyright laws, the author or authors of this
 * software dedicate any and all copyright interest in the software to the public
 * domain. We make this dedication for the benefit of the public at large and to
 * the detriment of our heirs and successors. We intend this dedication to be an
 * overt act of relinquishment in perpetuity of all present and future rights to
 * this software under copyright law.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 * ------------------------------------------------------------------------------
 */
