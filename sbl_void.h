/* sbl_void.h
 * Single-header, allocation-free VOID reader for C99 and C++.
 *
 * HISTORY
 *
 * v0.1.1 2026-12-25 Fixed first-vector union lifetime in C++.
 *                   Static builds now use static inline by default.
 *                   Custom precision now requires an explicit limit.
 *
 * v0.1.0 2026-12-24 Initial release.
 *                   Support for partial and full compression modes.
 *                   Signed and fractional base-36 decoding.
 *                   Allocation-free header and record parsing.
 *                   Configurable floating-point precision.
 *
 * USAGE
 *
 * In exactly one C or C++ source file, define:
 * ```C
 * #define SBL_VOID_IMPLEMENTATION
 * #include "sbl_void.h"
 * ```
 *
 * In all other source files, include "sbl_void.h" without
 * defining SBL_VOID_IMPLEMENTATION.
 *
 * Optionally define SBL_VOID_STATIC before the first include
 * to give the functions internal linkage. In this mode, each
 * translation unit using the functions needs its own implementation.
 *
 * FULL COMPRESSION EXAMPLE
 *
 * ```C
 * #define SBL_VOID_IMPLEMENTATION
 * #include "sbl_void.h"
 * #include <stdio.h>
 *
 * int main(void) {
 *   const char data[] =
 *     "0.7.1 1 0 0 0\n"
 *     "0 0 0 a b c 1 2 3\n";
 *
 *   sblv_parser parser;
 *   sblv_record record;
 *   sblv_result result;
 *
 *   result = sblv_parser_init(&parser, data, sizeof(data) - 1);
 *   if (result != SBLV_OK) {
 *     puts(sblv_error_string(result));
 *     return 1;
 *   }
 *
 *   while ((result = sblv_parser_next(&parser, &record))
 *          == SBLV_OK) {
 *     printf("Vector 1: %g %g %g\n",
 *       (double)record.first.numeric.x,
 *       (double)record.first.numeric.y,
 *       (double)record.first.numeric.z);
 *
 *     printf("Vector 2: %g %g %g\n",
 *       (double)record.second.x,
 *       (double)record.second.y,
 *       (double)record.second.z);
 *
 *     printf("Vector 3: %g %g %g\n",
 *       (double)record.third.x,
 *       (double)record.third.y,
 *       (double)record.third.z);
 *   }
 *
 *   if (result != SBLV_EOF) {
 *     puts(sblv_error_string(result));
 *     return 1;
 *   }
 *
 *   return 0;
 * }
 * ```
 *
 * Expected output:
 * ```
 * Vector 1: 0 0 0
 * Vector 2: 10 11 12
 * Vector 3: 1 2 3
 * ```
 *
 * ABOUT
 *
 * VOID (Vector Object Inertial Data) is a text-based file format
 * that uses base-36 encoding to represent numerical data.
 *
 * Format documentation:
 * https://www.ravogames.com.au/archive/documentation/file-types/void-file-type
 *
 * Check record.mode before reading record.first:
 *
 *   SBLV_MODE_PARTIAL (0): read first.raw[0..2] for the three
 *       borrowed string tokens.
 *   SBLV_MODE_FULL (1): read first.numeric for the decoded vector.
 *
 * The second and third vectors are decoded numbers in both modes.
 *
 * The caller owns the input buffer. It must remain valid and
 * unchanged while the parser or any borrowed strings are in use.
 * The input buffer does not need to be null-terminated.
 *
 * Strings are represented as pointer-length pairs. They are not
 * guaranteed to be null-terminated and must not be passed directly
 * to functions expecting null-terminated strings.
 *
 * After the five header fields, the parser reads nine fields per
 * record. Newlines are whitespace, not record boundaries: a record
 * can span multiple lines, and a line can contain multiple records.
 * Parsing does not allocate memory or modify the input buffer.
 *
 * sblv_parser_next returns SBLV_OK when a record is successfully
 * decoded, SBLV_EOF when no records remain, or an error code when
 * parsing fails.
 *
 * Failed record parsing leaves the parser position and destination
 * record unchanged.
 *
 * Numerical values are decoded using long double internally before
 * conversion to the configured floating-point type. Values may be
 * rounded according to the precision of the selected type.
 *
 * The library performs no filesystem operations. Loading input
 * from files, streams, or other sources is the caller's responsibility.
 *
 * The library uses no dynamic memory allocation or mutable global
 * state. Independent parser instances may be used concurrently.
 * Use external synchronization when sharing a parser across threads.
 *
 * CONFIGURATION
 *
 * Before the first include:
 *
 *   SBL_VOID_STATIC
 *       Give the functions internal linkage.
 *
 *   SBL_VOID_REAL
 *       Floating-point type used for decoded numerical values
 *       and vector components. Defaults to double.
 *
 *       Standard floating-point types such as float, double,
 *       and long double may be used.
 *
 *       Use the same type across translation units that share
 *       data structures or an external implementation.
 *
 *   SBLVDEF
 *       Override the linkage specifier for public functions.
 *       Defaults to extern, or static inline when SBL_VOID_STATIC
 *       is defined.
 *
 * Implementation options:
 *
 *   SBL_VOID_REAL_MAX
 *       Maximum finite value representable by SBL_VOID_REAL.
 *       Used for numeric overflow detection.
 *
 *       Defaults to DBL_MAX when the header selects double.
 *       If you define SBL_VOID_REAL yourself, define its matching
 *       limit in every translation unit that includes the
 *       implementation. Declaration-only includes do not need it.
 *
 * CUSTOM PRECISION EXAMPLE
 *
 * ```C
 * #define SBL_VOID_REAL float
 * #define SBL_VOID_REAL_MAX FLT_MAX
 * #define SBL_VOID_IMPLEMENTATION
 * #include "sbl_void.h"
 * ```
 *
 * DEPENDENCIES
 *
 * Public declarations:
 *   <stddef.h>
 *
 * Implementation:
 *   <float.h>
 *   <string.h>
 *
 * No third-party dependencies are required.
 *
 * LIMITATIONS
 *
 * This version supports reading only. Base-36 encoding and VOID
 * serialization are not yet implemented.
 *
 * Full compatibility with existing VOID files and format versions
 * has not yet been independently verified.
 *
 * LICENSE
 *
 * See end of file for license information.
 */

#ifndef SBL_VOID_H
#define SBL_VOID_H

#include <stddef.h>

#ifndef SBL_VOID_REAL
#define SBL_VOID_REAL double
#define SBLV_INTERNAL_DEFAULT_REAL
#endif

#ifndef SBLVDEF
#ifdef SBL_VOID_STATIC
#define SBLVDEF static inline
#else
#define SBLVDEF extern
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef SBL_VOID_REAL sblv_real;

typedef struct {
  sblv_real x, y, z;
} sblv_vec3;

typedef struct {
  const char *data;
  size_t length;
} sblv_string;

typedef enum {
  SBLV_OK = 0,
  SBLV_EOF,
  SBLV_ERROR_INVALID_ARGUMENT,
  SBLV_ERROR_INVALID_HEADER,
  SBLV_ERROR_INVALID_MODE,
  SBLV_ERROR_INVALID_NUMBER,
  SBLV_ERROR_INCOMPLETE_RECORD,
  SBLV_ERROR_OVERFLOW
} sblv_result;

typedef enum {
  SBLV_MODE_PARTIAL = 0,
  SBLV_MODE_FULL = 1
} sblv_mode;

typedef struct {
  sblv_string version;
  sblv_mode mode;
  sblv_string metadata[3];
} sblv_header;

typedef struct {
  sblv_mode mode;
  union {
    sblv_string raw[3]; /* SBLV_MODE_PARTIAL */
    sblv_vec3 numeric;  /* SBLV_MODE_FULL */
  } first;
  sblv_vec3 second, third;
} sblv_record;

typedef struct {
  const char *data;
  size_t length, offset;
  sblv_header header;
} sblv_parser;

SBLVDEF sblv_result sblv_decode_base36(const char *data, size_t length, sblv_real *output);
SBLVDEF sblv_result sblv_parser_init(sblv_parser *parser, const char *data, size_t length);
SBLVDEF sblv_result sblv_parser_next(sblv_parser *parser, sblv_record *record);
SBLVDEF const char *sblv_error_string(sblv_result result);

#ifdef __cplusplus
}
#endif

#endif /* SBL_VOID_H */

#if defined(SBL_VOID_IMPLEMENTATION) && !defined(SBL_VOID_IMPLEMENTED)

#define SBL_VOID_IMPLEMENTED
#include <float.h>
#include <string.h>

#ifndef SBL_VOID_REAL_MAX
#ifdef SBLV_INTERNAL_DEFAULT_REAL
#define SBL_VOID_REAL_MAX DBL_MAX
#else
#error "Define SBL_VOID_REAL_MAX when overriding SBL_VOID_REAL"
#endif
#endif

static int sblv_internal_digit(char c) {
  const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
  const char *p;

  if (c >= 'A' && c <= 'Z') {
    const char *upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    p = strchr(upper, c);
    return p ? (int)(p - upper) + 10 : -1;
  }

  if (!c)
    return -1;

  p = strchr(digits, c);

  return p ? (int)(p - digits) : -1;
}

SBLVDEF sblv_result sblv_decode_base36(const char *data, size_t length, sblv_real *output) {
  size_t i = 0;

  int negative = 0, point = 0, seen = 0;
  long double value = 0, fraction = 1.0L / 36.0L;
  const long double limit = (long double)SBL_VOID_REAL_MAX;

  if (!data || !output)
    return SBLV_ERROR_INVALID_ARGUMENT;

  if (length && (data[0] == '-' || data[0] == '+'))
    negative = data[i++] == '-';

  for (; i < length; ++i) {
    int d;
    if (data[i] == '.') {
      if (point)
        return SBLV_ERROR_INVALID_NUMBER;
      point = 1;
      continue;
    }
    d = sblv_internal_digit(data[i]);
    if (d < 0)
      return SBLV_ERROR_INVALID_NUMBER;
    seen = 1;
    if (point) {
      long double add = d * fraction;
      if (value > limit - add)
        return SBLV_ERROR_OVERFLOW;
      value += add;
      fraction /= 36.0L;
    } else {
      if (value > (limit - d) / 36.0L)
        return SBLV_ERROR_OVERFLOW;
      value = value * 36.0L + d;
    }
    if (value > limit)
      return SBLV_ERROR_OVERFLOW;
  }

  if (!seen)
    return SBLV_ERROR_INVALID_NUMBER;

  *output = (sblv_real)(negative ? -value : value);

  return SBLV_OK;
}

static int sblv_internal_space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

static int sblv_internal_token(sblv_parser *p, sblv_string *s) {
  size_t start;

  while (p->offset < p->length && sblv_internal_space(p->data[p->offset]))
    ++p->offset;

  start = p->offset;

  while (p->offset < p->length && !sblv_internal_space(p->data[p->offset]))
    ++p->offset;

  if (start == p->offset)
    return 0;

  s->data = p->data + start;
  s->length = p->offset - start;

  return 1;
}

SBLVDEF sblv_result sblv_parser_init(sblv_parser *parser, const char *data, size_t length) {
  sblv_parser p;
  sblv_string mode;
  size_t i;

  if (!parser || !data)
    return SBLV_ERROR_INVALID_ARGUMENT;

  p.data = data;
  p.length = length;
  p.offset = 0;

  if (!sblv_internal_token(&p, &p.header.version) || !sblv_internal_token(&p, &mode))
    return SBLV_ERROR_INVALID_HEADER;

  if (mode.length != 1 || (mode.data[0] != '0' && mode.data[0] != '1'))
    return SBLV_ERROR_INVALID_MODE;

  p.header.mode = mode.data[0] == '0' ? SBLV_MODE_PARTIAL : SBLV_MODE_FULL;

  for (i = 0; i < 3; ++i)
    if (!sblv_internal_token(&p, &p.header.metadata[i]))
      return SBLV_ERROR_INVALID_HEADER;

  *parser = p;

  return SBLV_OK;
}

static sblv_result sblv_internal_vec(const sblv_string *s, sblv_vec3 *v) {
  sblv_result r;
  r = sblv_decode_base36(s[0].data, s[0].length, &v->x);

  if (r != SBLV_OK)
    return r;

  r = sblv_decode_base36(s[1].data, s[1].length, &v->y);

  if (r != SBLV_OK)
    return r;

  return sblv_decode_base36(s[2].data, s[2].length, &v->z);
}

SBLVDEF sblv_result sblv_parser_next(sblv_parser *parser, sblv_record *record) {
  sblv_parser p;
  sblv_record out;
  sblv_string fields[9];
  sblv_result r;
  size_t i;

  if (!parser || !record)
    return SBLV_ERROR_INVALID_ARGUMENT;
  p = *parser;

  if (!sblv_internal_token(&p, &fields[0]))
    return SBLV_EOF;

  for (i = 1; i < 9; ++i)
    if (!sblv_internal_token(&p, &fields[i]))
      return SBLV_ERROR_INCOMPLETE_RECORD;

  out.mode = p.header.mode;

  if (out.mode == SBLV_MODE_PARTIAL) {
    for (i = 0; i < 3; ++i)
      out.first.raw[i] = fields[i];
  } else if (out.mode == SBLV_MODE_FULL) {
    sblv_vec3 first;
    r = sblv_internal_vec(fields, &first);
    if (r != SBLV_OK)
      return r;
    out.first.numeric = first;
  } else
    return SBLV_ERROR_INVALID_MODE;

  r = sblv_internal_vec(fields + 3, &out.second);

  if (r != SBLV_OK)
    return r;

  r = sblv_internal_vec(fields + 6, &out.third);

  if (r != SBLV_OK)
    return r;

  *record = out;
  *parser = p;

  return SBLV_OK;
}

SBLVDEF const char *sblv_error_string(sblv_result result) {
  switch (result) {
  case SBLV_OK:
    return "success";
  case SBLV_EOF:
    return "end of input";
  case SBLV_ERROR_INVALID_ARGUMENT:
    return "invalid argument";
  case SBLV_ERROR_INVALID_HEADER:
    return "invalid header";
  case SBLV_ERROR_INVALID_MODE:
    return "invalid mode";
  case SBLV_ERROR_INVALID_NUMBER:
    return "invalid number";
  case SBLV_ERROR_INCOMPLETE_RECORD:
    return "incomplete record";
  case SBLV_ERROR_OVERFLOW:
    return "numeric overflow";
  default:
    return "unknown error";
  }
}
#endif /* implementation */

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
