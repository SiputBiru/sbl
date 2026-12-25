#include <assert.h>
#include <string.h>

#include "../sbl_void.h"
#define SBL_VOID_IMPLEMENTATION
#include "../sbl_void.h"
#include "../sbl_void.h"

static void test_record_modes(void) {
  const char partial[] = "0.7.1 0 0 0 0\nwuejp-0 15000\t0 -Z.i b\nc 1 2 3";
  const char full[] = "0.7.1 1 0 0 0  a b c  1 2 3  4 5 6 \n";
  char bytes[sizeof(partial) - 1];
  sblv_parser parser;
  sblv_record record;

  memcpy(bytes, partial, sizeof(bytes));
  assert(sblv_parser_init(&parser, bytes, sizeof(bytes)) == SBLV_OK);
  assert(sblv_parser_next(&parser, &record) == SBLV_OK);
  assert(record.mode == SBLV_MODE_PARTIAL);
  assert(record.first.raw[0].data == bytes + (sizeof("0.7.1 0 0 0 0\n") - 1));
  assert(record.first.raw[0].length == 7);
  assert(memcmp(record.first.raw[0].data, "wuejp-0", 7) == 0);
  assert(record.first.raw[1].length == 5);
  assert(memcmp(record.first.raw[1].data, "15000", 5) == 0);
  assert(record.first.raw[2].length == 1 && record.first.raw[2].data[0] == '0');
  assert(record.second.x == -35.5 && record.second.y == 11 && record.second.z == 12);
  assert(record.third.x == 1 && record.third.y == 2 && record.third.z == 3);
  assert(sblv_parser_next(&parser, &record) == SBLV_EOF);

  assert(sblv_parser_init(&parser, full, sizeof(full) - 1) == SBLV_OK);
  assert(sblv_parser_next(&parser, &record) == SBLV_OK);
  assert(record.mode == SBLV_MODE_FULL);
  assert(record.first.numeric.x == 10 && record.first.numeric.y == 11 && record.first.numeric.z == 12);
  assert(record.second.x == 1 && record.second.y == 2 && record.second.z == 3);
  assert(record.third.x == 4 && record.third.y == 5 && record.third.z == 6);
  assert(sblv_parser_next(&parser, &record) == SBLV_EOF);
}

static void test_failed_record(const char *data, size_t length, sblv_result expected) {
  sblv_parser parser;
  sblv_record record;
  size_t offset;

  assert(sblv_parser_init(&parser, data, length) == SBLV_OK);
  assert(sblv_parser_next(&parser, &record) == SBLV_OK);
  offset = parser.offset;

  assert(sblv_parser_next(&parser, &record) == expected);
  assert(parser.offset == offset);
  assert(record.mode == SBLV_MODE_FULL);
  assert(record.first.numeric.x == 1 && record.first.numeric.y == 2 && record.first.numeric.z == 3);
  assert(record.second.x == 4 && record.second.y == 5 && record.second.z == 6);
  assert(record.third.x == 7 && record.third.y == 8 && record.third.z == 9);
}

static void test_numeric_overflow(void) {
  /* This many base-36 digits exceed even the maximum long double. */
  char digits[LDBL_MAX_10_EXP + 2];
  sblv_real value = 42;

  memset(digits, 'z', sizeof(digits));
  assert(sblv_decode_base36(digits, sizeof(digits), &value) == SBLV_ERROR_OVERFLOW);
  assert(value == 42);
}

int main(void) {
  const char malformed[] = "0.7.1 1 0 0 0  1 2 3 4 5 6 7 8 9  a b c d e f g h ?";
  const char truncated[] = "0.7.1 1 0 0 0  1 2 3 4 5 6 7 8 9  a b c d e f g h";

  test_record_modes();
  test_failed_record(malformed, sizeof(malformed) - 1, SBLV_ERROR_INVALID_NUMBER);
  test_failed_record(truncated, sizeof(truncated) - 1, SBLV_ERROR_INCOMPLETE_RECORD);
  test_numeric_overflow();
  return 0;
}
