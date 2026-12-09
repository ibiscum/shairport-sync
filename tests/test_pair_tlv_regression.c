#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>

#include "pair_ap/pair-tlv.h"

static void test_parse_truncated_255_chunk_fails_without_side_effects(void **state) {
  (void)state;

  pair_tlv_values_t *values = pair_tlv_new();
  uint8_t malformed[] = {TLVType_PublicKey, 255, 0xAA};
  int ret;

  assert_non_null(values);
  ret = pair_tlv_parse(malformed, sizeof(malformed), values);

  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);
  assert_null(values->head);

  pair_tlv_free(values);
}

static void test_parse_error_does_not_append_partial_results(void **state) {
  (void)state;

  pair_tlv_values_t *values = pair_tlv_new();
  uint8_t existing_state = 1;
  uint8_t malformed[] = {
      TLVType_Identifier, 1, 'A',
      TLVType_Proof, 2, 0x55,
  };
  int ret;

  assert_non_null(values);
  assert_int_equal(pair_tlv_add_value(values, TLVType_State, &existing_state, sizeof(existing_state)), 0);

  ret = pair_tlv_parse(malformed, sizeof(malformed), values);

  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);
  assert_non_null(pair_tlv_get_value(values, TLVType_State));
  assert_null(pair_tlv_get_value(values, TLVType_Identifier));
  assert_null(pair_tlv_get_value(values, TLVType_Proof));

  pair_tlv_free(values);
}

static void test_null_input_guards(void **state) {
  (void)state;

  pair_tlv_values_t *values = pair_tlv_new();
  uint8_t value = 7;
  size_t size = 0;
  int ret;

  assert_non_null(values);

  ret = pair_tlv_add_value(NULL, TLVType_State, &value, sizeof(value));
  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);

  ret = pair_tlv_add_value(values, TLVType_State, NULL, sizeof(value));
  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);

  ret = pair_tlv_format(NULL, NULL, &size);
  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);

  ret = pair_tlv_parse(NULL, 1, values);
  assert_int_equal(ret, PAIR_TLV_ERROR_INSUFFICIENT_SIZE);

  assert_null(pair_tlv_get_value(NULL, TLVType_State));

  pair_tlv_free(values);
}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_parse_truncated_255_chunk_fails_without_side_effects),
      cmocka_unit_test(test_parse_error_does_not_append_partial_results),
      cmocka_unit_test(test_null_input_guards),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
