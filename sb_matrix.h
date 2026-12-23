/*
 * sb_matrix.h
 *
 * Single-header, allocation-free matrix library.
 *
 * HISTORY
 *
 * v0.2.1 2026-12-23 Public API: count, overlaps, validate,
 *                     validate_elementwise, and index; unified sum and mean
 *                     into sb_matrix_sum_mean with accumulator precision;
 *                     fixed public inline linkage and private C++ identifiers.
 * v0.2.0 2026-12-22 Matrix Utilities: fill, zero, copy, identity, hadamard, max, min, random(SplitMix64)
 * v0.1.2 2026-12-22 separate implementation dependencies
 * v0.1.1 2026-12-22 capacity validation added + always enable assertion
 * v0.1.0 2026-12-22 first version
 *
 * USAGE
 *
 * In exactly one C or C++ source file, define:
 * ```C
 *  #define SB_MATRIX_IMPLEMENTATION
 *  #include "sb_matrix.h"
 * ```
 *
 * In all other source files, include "sb_matrix.h" without
 * defining SB_MATRIX_IMPLEMENTATION.
 *
 * Do not include this header more than once in a translation
 * unit while SB_MATRIX_IMPLEMENTATION is defined.
 *
 * Optionally define SB_MATRIX_STATIC before including the header
 * to give the functions internal linkage. In this mode, each
 * translation unit using the functions needs its own implementation.
 *
 * Use consistent scalar and accumulator types across translation units
 * sharing an external implementation.
 *
 * EXAMPLE:
 * ```C
 * #define SB_MATRIX_TYPE float
 * #define SB_MATRIX_ACCUM_TYPE double
 * #define SB_MATRIX_IMPLEMENTATION
 *
 * #include "sb_matrix.h"
 * #include <stdio.h>
 *
 * #define A_ROWS 2
 * #define A_COLS 3
 *
 * #define B_ROWS 3
 * #define B_COLS 2
 *
 * static sb_matrix_scalar a_data[A_ROWS * A_COLS] = {
 *     1, 2, 3,
 *     4, 5, 6,
 * };
 *
 * static sb_matrix_scalar b_data[B_ROWS * B_COLS] = {
 *     7,  8,
 *     9,  10,
 *     11, 12,
 * };
 *
 * static sb_matrix_scalar out_data[A_ROWS * B_COLS];
 *
 * static sb_matrix a = {
 *     .rows = A_ROWS,
 *     .cols = A_COLS,
 *     .capacity = SB_MATRIX_ARRAY_COUNT(a_data),
 *     .data = a_data,
 * };
 *
 * static sb_matrix b = {
 *     .rows = B_ROWS,
 *     .cols = B_COLS,
 *     .capacity = SB_MATRIX_ARRAY_COUNT(b_data),
 *     .data = b_data,
 * };
 *
 * static sb_matrix out = {
 *     .rows = A_ROWS,
 *     .cols = B_COLS,
 *     .capacity = SB_MATRIX_ARRAY_COUNT(out_data),
 *     .data = out_data,
 * };
 *
 * static void print_matrix(const sb_matrix *m) {
 *   for (size_t i = 0; i < m->rows; i++) {
 *     for (size_t j = 0; j < m->cols; j++) {
 *       printf("%10.4Lf ",
 *              (long double)sb_matrix_get(m, i, j));
 *     }
 *
 *     printf("\n");
 *   }
 * }
 *
 * int main(void) {
 *   sb_matrix_mul(&a, &b, &out);
 *
 *   printf("Multiplication:\n");
 *   print_matrix(&out);
 *
 *   sb_matrix_reduction result = sb_matrix_sum_mean(&out);
 *   printf("\nSum: %.4Lf\n", (long double)result.sum);
 *   printf("Mean: %.4Lf\n", (long double)result.mean);
 *
 *   sb_matrix_softmax(&out);
 *
 *   printf("\nSoftmax:\n");
 *   print_matrix(&out);
 *
 *   return 0;
 * }
 * ```
 *
 * expected output:
 * ```
 * Multiplication:
 *    58.0000    64.0000
 *   139.0000   154.0000
 *
 * Sum: 415.0000
 * Mean: 103.7500
 *
 * Softmax:
 *     0.0025     0.9975
 *     0.0000     1.0000
 * ```
 *
 *
 * CUSTOM ASSERTION EXAMPLE
 * ```
 * #include <stdlib.h>
 *
 * #define SB_MATRIX_ASSERT(condition) \
 *   do {                             \
 *     if (!(condition)) {            \
 *       abort();                     \
 *     }                              \
 *   } while (0)
 *
 * #define SB_MATRIX_IMPLEMENTATION
 * #include "sb_matrix.h"
 * ```
 *
 * ABOUT
 *
 * ASSERTION CONFIGURATION
 *
 * SB_MATRIX_ASSERT(condition)
 *
 * By default, assertions are always enabled,
 * regardless of whether NDEBUG is defined.
 *
 * Assertions are used to enforce:
 *   - Non-null matrix and data pointers.
 *   - Valid matrix dimensions.
 *   - Integer overflow protection.
 *   - Memory capacity requirements.
 *   - Element indexing bounds.
 *   - Memory aliasing restrictions.
 *
 * You may override SB_MATRIX_ASSERT by defining
 * it before including sb_matrix.h with SB_MATRIX_IMPLEMENTATION defined.
 *
 * A custom assertion implementation MUST:
 *
 *   1. Evaluate the condition exactly once.
 *   2. Prevent execution from continuing if the
 *      condition evaluates to false.
 *   3. Behave as a single statement.
 *   4. Remain enabled regardless of NDEBUG.
 *
 * Assertion conditions must not contain side effects.
 *
 * Disabling assertions or continuing execution after
 * a failed assertion violates the library's safety
 * contract and may result in undefined behavior.
 *
 * Assertions detect programming errors and are not
 * intended for recoverable runtime errors.
 *
 * PLAN
 * 0.1.x  Matrix Foundation
 * 0.2.x  Matrix Utilities: fill, zero, copy, identity, random, hadamard, max, min
 *
 * Configuration:
 *   SB_MATRIX_TYPE
 *   SB_MATRIX_ACCUM_TYPE
 *   SB_MATRIX_STATIC
 *   SB_MATRIX_API
 *   SB_MATRIX_ASSERT
 *   SB_MATRIX_EXP
 *   SB_MATRIX_ISFINITE
 *
 *   NOTE:
 *    SB_MATRIX_TYPE and SB_MATRIX_ACCUM_TYPE must be float or double.
 *
 *    Random generation uses double precision internally.
 *
 * LICENSE
 * See end of file for license information.
 */

#ifndef SB_MATRIX_H
#define SB_MATRIX_H

#include <stddef.h>
#include <stdint.h>

/* ========================================
 * Configuration
 * ======================================== */

#ifndef SB_MATRIX_API
#ifdef SB_MATRIX_STATIC
#define SB_MATRIX_API static
#else
#define SB_MATRIX_API extern
#endif
#endif

#ifndef SB_MATRIX_TYPE
#define SB_MATRIX_TYPE float
#endif

#ifndef SB_MATRIX_ACCUM_TYPE
#define SB_MATRIX_ACCUM_TYPE SB_MATRIX_TYPE
#endif

/* ========================================
 * Types
 * ======================================== */

typedef SB_MATRIX_TYPE sb_matrix_scalar;
typedef SB_MATRIX_ACCUM_TYPE sb_matrix_accum;

typedef struct {
  sb_matrix_accum sum;
  sb_matrix_accum mean;
} sb_matrix_reduction;

/* Only use with actual arrays, not pointers. */
#define SB_MATRIX_ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

/* Caller-owned contiguous storage; capacity is measured in elements. */
typedef struct {
  size_t rows;
  size_t cols;
  size_t capacity;
  sb_matrix_scalar *data;
} sb_matrix;

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================
 * Public API
 * ======================================== */

SB_MATRIX_API sb_matrix_scalar sb_matrix_get(const sb_matrix *m, size_t row, size_t col);

SB_MATRIX_API int sb_matrix_overlaps(const sb_matrix *a, const sb_matrix *b);

SB_MATRIX_API void sb_matrix_validate(const sb_matrix *m);

SB_MATRIX_API void sb_matrix_validate_elementwise(const sb_matrix *a, const sb_matrix *b);

SB_MATRIX_API size_t sb_matrix_count(const sb_matrix *m);

SB_MATRIX_API size_t sb_matrix_index(const sb_matrix *m, size_t row, size_t col);

SB_MATRIX_API void sb_matrix_set(sb_matrix *m, size_t row, size_t col, sb_matrix_scalar value);

SB_MATRIX_API void sb_matrix_add(sb_matrix *a, const sb_matrix *b);

SB_MATRIX_API void sb_matrix_sub(sb_matrix *a, const sb_matrix *b);

SB_MATRIX_API void sb_matrix_mul(const sb_matrix *a, const sb_matrix *b, sb_matrix *out);

SB_MATRIX_API void sb_matrix_transpose(const sb_matrix *m, sb_matrix *out);

SB_MATRIX_API void sb_matrix_scale(sb_matrix *m, sb_matrix_scalar scalar);

SB_MATRIX_API sb_matrix_reduction sb_matrix_sum_mean(const sb_matrix *m);

SB_MATRIX_API void sb_matrix_exp(sb_matrix *m);

SB_MATRIX_API void sb_matrix_softmax(sb_matrix *m);

SB_MATRIX_API void sb_matrix_fill(sb_matrix *m, sb_matrix_scalar val);

SB_MATRIX_API void sb_matrix_zero(sb_matrix *m);

SB_MATRIX_API void sb_matrix_copy(const sb_matrix *src, sb_matrix *out);

SB_MATRIX_API void sb_matrix_hadamard(sb_matrix *a, const sb_matrix *b);

SB_MATRIX_API sb_matrix_scalar sb_matrix_max(const sb_matrix *m);

SB_MATRIX_API sb_matrix_scalar sb_matrix_min(const sb_matrix *m);

SB_MATRIX_API void sb_matrix_identity(sb_matrix *m);

SB_MATRIX_API void sb_matrix_random(sb_matrix *m, sb_matrix_scalar min, sb_matrix_scalar max, uint64_t *state);

#ifdef __cplusplus
}
#endif

#endif /* SB_MATRIX_H */

/* ========================================
 * Implementation
 * ======================================== */

#ifdef SB_MATRIX_IMPLEMENTATION

/* ========================================
 * Assertion dependencies
 * ======================================== */

#ifndef SB_MATRIX_ASSERT

#include <stdio.h>
#include <stdlib.h>

#define SB_MATRIX_ASSERT(condition)          \
  do {                                       \
    if (!(condition)) {                      \
      fprintf(                               \
          stderr,                            \
          "SB_MATRIX assertion failed: %s\n" \
          "File: %s\n"                       \
          "Line: %d\n",                      \
          #condition,                        \
          __FILE__,                          \
          __LINE__);                         \
      abort();                               \
    }                                        \
  } while (0)

#endif

/* ========================================
 * Mathematical dependencies
 * ======================================== */

#ifndef SB_MATRIX_EXP
#ifdef __cplusplus
#include <cmath>
#define SB_MATRIX_EXP(x) std::exp(x)
#else
#include <tgmath.h>
#define SB_MATRIX_EXP(x) exp(x)
#endif
#endif
#ifndef SB_MATRIX_ISFINITE
#ifdef __cplusplus
#include <cmath>
#define SB_MATRIX_ISFINITE(x) std::isfinite(x)
#else
#include <math.h>
#define SB_MATRIX_ISFINITE(x) isfinite(x)
#endif
#endif

/* ========================================
 * helpers
 * ======================================== */

#ifdef __cplusplus
extern "C" {
#endif

/* Check the Matrix */
SB_MATRIX_API void sb_matrix_validate(const sb_matrix *m) {
  SB_MATRIX_ASSERT(m != NULL);
  SB_MATRIX_ASSERT(m->data != NULL);

  SB_MATRIX_ASSERT(m->rows > 0);
  SB_MATRIX_ASSERT(m->cols > 0);

  /* Prevent integer overflow. */
  SB_MATRIX_ASSERT(m->rows <= SIZE_MAX / m->cols);

  /* Prevent byte-size overflow. */
  SB_MATRIX_ASSERT(m->capacity <= SIZE_MAX / sizeof(sb_matrix_scalar));

  /* Logical element count must fit in the declared storage. */
  SB_MATRIX_ASSERT(m->rows * m->cols <= m->capacity);
}

/* Check and count elements */
SB_MATRIX_API size_t sb_matrix_count(const sb_matrix *m) {
  sb_matrix_validate(m);

  return (m->rows * m->cols);
}

/* Check if two matrix overlaps */
SB_MATRIX_API int sb_matrix_overlaps(const sb_matrix *a, const sb_matrix *b) {
  size_t a_bytes = sb_matrix_count(a) * sizeof(sb_matrix_scalar);

  size_t b_bytes = sb_matrix_count(b) * sizeof(sb_matrix_scalar);

  uintptr_t a_start = (uintptr_t)a->data;
  uintptr_t b_start = (uintptr_t)b->data;

  if (a_start <= b_start) {
    return (b_start - a_start) < a_bytes;
  }

  return (a_start - b_start) < b_bytes;
}

/*
 * Validate element-wise operation preconditions.
 *
 * Both matrices must have identical dimensions.
 * Exact aliasing is permitted.
 * Partial overlap is forbidden.
 */
SB_MATRIX_API void sb_matrix_validate_elementwise(const sb_matrix *a, const sb_matrix *b) {
  sb_matrix_validate(a);
  sb_matrix_validate(b);

  SB_MATRIX_ASSERT(a->rows == b->rows);
  SB_MATRIX_ASSERT(a->cols == b->cols);

  SB_MATRIX_ASSERT(a->data == b->data || !sb_matrix_overlaps(a, b));
}

/* Check and calculate index */
SB_MATRIX_API size_t sb_matrix_index(const sb_matrix *m, size_t row, size_t col) {
  sb_matrix_validate(m);

  SB_MATRIX_ASSERT(row < m->rows);
  SB_MATRIX_ASSERT(col < m->cols);

  return row * m->cols + col;
}

static inline uint64_t sb_matrix_internal_random_next(uint64_t *state) {
  *state += UINT64_C(0x9e3779b97f4a7c15);

  uint64_t z = *state;

  z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
  z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
  z = z ^ (z >> 31);

  return z;
}

/* Convert the upper 53 random bits into a double in [0, 1).
 * 9007199254740992.0 is exactly 2^53.
 */
static inline double sb_matrix_internal_random_unit(uint64_t *state) {
  uint64_t value = sb_matrix_internal_random_next(state);
  return (double)(value >> 11) / 9007199254740992.0;
}

/* ========================================
 * Element access
 * ======================================== */

SB_MATRIX_API sb_matrix_scalar sb_matrix_get(const sb_matrix *m, size_t row, size_t col) {
  size_t index = sb_matrix_index(m, row, col);

  return m->data[index];
}

SB_MATRIX_API void sb_matrix_set(sb_matrix *m, size_t row, size_t col, sb_matrix_scalar value) {
  size_t index = sb_matrix_index(m, row, col);

  m->data[index] = value;
}

/* ========================================
 * Element-wise arithmetic
 * ======================================== */

SB_MATRIX_API void sb_matrix_add(sb_matrix *a, const sb_matrix *b) {
  sb_matrix_validate_elementwise(a, b);

  size_t count = a->rows * a->cols;

  for (size_t i = 0; i < count; i++) {
    a->data[i] += b->data[i];
  }
}

SB_MATRIX_API void sb_matrix_sub(sb_matrix *a, const sb_matrix *b) {
  sb_matrix_validate_elementwise(a, b);

  size_t count = a->rows * a->cols;

  for (size_t i = 0; i < count; i++) {
    a->data[i] -= b->data[i];
  }
}

/* ========================================
 * Matrix multiplication
 *
 * Output must not overlap either input.
 * ======================================== */

SB_MATRIX_API void sb_matrix_mul(const sb_matrix *a, const sb_matrix *b, sb_matrix *out) {
  sb_matrix_validate(a);
  sb_matrix_validate(b);
  sb_matrix_validate(out);

  SB_MATRIX_ASSERT(a->cols == b->rows);
  SB_MATRIX_ASSERT(out->rows == a->rows);
  SB_MATRIX_ASSERT(out->cols == b->cols);

  SB_MATRIX_ASSERT(!sb_matrix_overlaps(out, a));
  SB_MATRIX_ASSERT(!sb_matrix_overlaps(out, b));

  for (size_t i = 0; i < a->rows; i++) {
    for (size_t j = 0; j < b->cols; j++) {
      sb_matrix_accum sum = 0;

      for (size_t k = 0; k < a->cols; k++) {
        sb_matrix_accum av = (sb_matrix_accum)a->data[i * a->cols + k];

        sb_matrix_accum bv = (sb_matrix_accum)b->data[k * b->cols + j];

        sum += av * bv;
      }

      out->data[i * out->cols + j] = (sb_matrix_scalar)sum;
    }
  }
}

/* ========================================
 * Matrix transpose
 *
 * Output must not overlap input.
 * ======================================== */

SB_MATRIX_API void sb_matrix_transpose(const sb_matrix *m, sb_matrix *out) {
  sb_matrix_validate(m);
  sb_matrix_validate(out);

  SB_MATRIX_ASSERT(out->rows == m->cols);
  SB_MATRIX_ASSERT(out->cols == m->rows);

  SB_MATRIX_ASSERT(!sb_matrix_overlaps(out, m));

  for (size_t i = 0; i < m->rows; i++) {
    for (size_t j = 0; j < m->cols; j++) {
      out->data[j * out->cols + i] = m->data[i * m->cols + j];
    }
  }
}

/* ========================================
 * Scalar arithmetic
 * ======================================== */

SB_MATRIX_API void sb_matrix_scale(sb_matrix *m, sb_matrix_scalar scalar) {
  /* the sb_matrix_count() will also do the validation */
  size_t count = sb_matrix_count(m);

  for (size_t i = 0; i < count; i++) {
    m->data[i] *= scalar;
  }
}

/* ========================================
 * Reduction operations
 * ======================================== */

/* Compute both reductions in one pass over logical elements. */
SB_MATRIX_API sb_matrix_reduction sb_matrix_sum_mean(const sb_matrix *m) {
  size_t count = sb_matrix_count(m);
  sb_matrix_reduction result = {0, 0};

  for (size_t i = 0; i < count; i++) {
    result.sum += (sb_matrix_accum)m->data[i];
  }

  result.mean = result.sum / (sb_matrix_accum)count;
  return result;
}

/* ========================================
 * Exponential
 * ======================================== */

SB_MATRIX_API void sb_matrix_exp(sb_matrix *m) {
  size_t count = sb_matrix_count(m);

  for (size_t i = 0; i < count; i++) {
    m->data[i] = (sb_matrix_scalar)SB_MATRIX_EXP(m->data[i]);
  }
}

/* ========================================
 * Numerically stable softmax
 *
 * Normalizes each row independently.
 * Requires finite input values.
 * ======================================== */

SB_MATRIX_API void sb_matrix_softmax(sb_matrix *m) {

  sb_matrix_validate(m);

  for (size_t i = 0; i < m->rows; i++) {
    sb_matrix_scalar *row = &m->data[i * m->cols];

    /* Find the maximum value. */

    sb_matrix_scalar max_value = row[0];

    for (size_t j = 1; j < m->cols; j++) {
      if (row[j] > max_value) {
        max_value = row[j];
      }
    }

    /* Compute shifted exponential values. */

    sb_matrix_accum sum = 0;

    for (size_t j = 0; j < m->cols; j++) {
      sb_matrix_accum shifted =
          (sb_matrix_accum)row[j] - (sb_matrix_accum)max_value;

      row[j] = (sb_matrix_scalar)SB_MATRIX_EXP(shifted);

      sum += (sb_matrix_accum)row[j];
    }

    SB_MATRIX_ASSERT(sum > 0);

    /* Normalize the row. */

    for (size_t j = 0; j < m->cols; j++) {
      row[j] = (sb_matrix_scalar)((sb_matrix_accum)row[j] / sum);
    }
  }
}

/* just fill the matrix with the val  */
SB_MATRIX_API void sb_matrix_fill(sb_matrix *m, sb_matrix_scalar val) {
  size_t count = sb_matrix_count(m);

  for (size_t i = 0; i < count; i++) {
    m->data[i] = val;
  }
}

/* just fill the matrix with 0  */
SB_MATRIX_API void sb_matrix_zero(sb_matrix *m) {
  sb_matrix_fill(m, 0);
}

SB_MATRIX_API void sb_matrix_copy(const sb_matrix *src, sb_matrix *out) {
  sb_matrix_validate_elementwise(src, out);

  size_t count = src->rows * src->cols;

  for (size_t i = 0; i < count; i++) {
    out->data[i] = src->data[i];
  }
}

SB_MATRIX_API void sb_matrix_hadamard(sb_matrix *a, const sb_matrix *b) {
  sb_matrix_validate_elementwise(a, b);

  size_t count = a->rows * a->cols;

  for (size_t i = 0; i < count; i++) {
    a->data[i] *= b->data[i];
  }
}

/* ========================================
 * Reduction operations
 *
 * max and min operate on all logical elements.
 * Input values must not contain NaN.
 * Unused capacity is ignored.
 * The input matrix is not modified.
 * ======================================== */
SB_MATRIX_API sb_matrix_scalar sb_matrix_max(const sb_matrix *m) {
  size_t count = sb_matrix_count(m);

  sb_matrix_scalar max_val = m->data[0];

  for (size_t i = 1; i < count; i++) {
    if (m->data[i] > max_val) {
      max_val = m->data[i];
    }
  }

  return max_val;
}

SB_MATRIX_API sb_matrix_scalar sb_matrix_min(const sb_matrix *m) {
  size_t count = sb_matrix_count(m);

  sb_matrix_scalar min_val = m->data[0];

  for (size_t i = 1; i < count; i++) {
    if (m->data[i] < min_val) {
      min_val = m->data[i];
    }
  }

  return min_val;
}

/* Identity */
SB_MATRIX_API void sb_matrix_identity(sb_matrix *m) {
  sb_matrix_validate(m);

  SB_MATRIX_ASSERT(m->rows == m->cols);

  sb_matrix_zero(m);

  for (size_t i = 0; i < m->rows; i++) {
    m->data[i * m->cols + i] = 1;
  }
}

/* ========================================
 * Random initialization
 *
 * Uses the SplitMix64 PRNG.
 *
 * - State is owned and initialized by the caller.
 * - Any uint64_t initial state is valid.
 * - Bounds must be finite.
 * - Minimum must not exceed maximum.
 * - Values are approximately uniform in [min, max].
 * - State must not overlap the matrix descriptor
 *   or matrix storage.
 * - Unused capacity is not modified.
 * - No dynamic memory allocation.
 * - Not cryptographically secure.
 * ======================================== */

SB_MATRIX_API void sb_matrix_random(sb_matrix *m, sb_matrix_scalar min, sb_matrix_scalar max, uint64_t *state) {
  size_t count = sb_matrix_count(m);

  SB_MATRIX_ASSERT(state != NULL);
  SB_MATRIX_ASSERT(SB_MATRIX_ISFINITE(min));
  SB_MATRIX_ASSERT(SB_MATRIX_ISFINITE(max));
  SB_MATRIX_ASSERT(min <= max);

  double lower = (double)min;
  double upper = (double)max;

  for (size_t i = 0; i < count; i++) {
    double u = sb_matrix_internal_random_unit(state);

    m->data[i] = (sb_matrix_scalar)((1.0 - u) * lower + u * upper);
  }
}

#ifdef __cplusplus
}
#endif

#endif /* SB_MATRIX_IMPLEMENTATION */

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
