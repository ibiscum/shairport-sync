#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <cmocka.h>

#include "pair_ap/pair.h"
#include "pair_ap/pair-internal.h"

static int g_next_state;
static int g_setup_response3_calls;
static int g_verify_response2_calls;

static int stub_pair_setup_new(struct pair_setup_context *sctx, const char *pin, pair_cb add_cb, void *cb_arg,
                               const char *device_id) {
  (void)pin;
  (void)add_cb;
  (void)cb_arg;
  (void)device_id;
  sctx->status = PAIR_STATUS_IN_PROGRESS;
  return 0;
}

static void stub_pair_setup_free(struct pair_setup_context *sctx) { (void)sctx; }

static uint8_t *stub_pair_setup_request1(size_t *len, struct pair_setup_context *sctx) {
  uint8_t *out;
  (void)sctx;
  out = malloc(1);
  assert_non_null(out);
  out[0] = 0x11;
  *len = 1;
  return out;
}

static uint8_t *stub_pair_setup_request2(size_t *len, struct pair_setup_context *sctx) {
  (void)len;
  (void)sctx;
  return NULL;
}

static uint8_t *stub_pair_setup_request3(size_t *len, struct pair_setup_context *sctx) {
  (void)len;
  (void)sctx;
  return NULL;
}

static int stub_pair_setup_response1(struct pair_setup_context *sctx, const uint8_t *in, size_t in_len) {
  (void)sctx;
  (void)in;
  (void)in_len;
  return 0;
}

static int stub_pair_setup_response2(struct pair_setup_context *sctx, const uint8_t *in, size_t in_len) {
  (void)sctx;
  (void)in;
  (void)in_len;
  return 0;
}

static int stub_pair_setup_response3(struct pair_setup_context *sctx, const uint8_t *in, size_t in_len) {
  (void)in;
  (void)in_len;
  sctx->status = PAIR_STATUS_COMPLETED;
  ++g_setup_response3_calls;
  return 0;
}

static int stub_pair_verify_new(struct pair_verify_context *vctx, const char *client_setup_keys, pair_cb cb,
                                void *cb_arg, const char *device_id) {
  (void)client_setup_keys;
  (void)cb;
  (void)cb_arg;
  (void)device_id;
  vctx->status = PAIR_STATUS_IN_PROGRESS;
  return 0;
}

static void stub_pair_verify_free(struct pair_verify_context *vctx) { (void)vctx; }

static uint8_t *stub_pair_verify_request1(size_t *len, struct pair_verify_context *vctx) {
  uint8_t *out;
  (void)vctx;
  out = malloc(1);
  assert_non_null(out);
  out[0] = 0x22;
  *len = 1;
  return out;
}

static uint8_t *stub_pair_verify_request2(size_t *len, struct pair_verify_context *vctx) {
  (void)len;
  (void)vctx;
  return NULL;
}

static int stub_pair_verify_response1(struct pair_verify_context *vctx, const uint8_t *in, size_t in_len) {
  (void)vctx;
  (void)in;
  (void)in_len;
  return 0;
}

static int stub_pair_verify_response2(struct pair_verify_context *vctx, const uint8_t *in, size_t in_len) {
  (void)in;
  (void)in_len;
  vctx->status = PAIR_STATUS_COMPLETED;
  ++g_verify_response2_calls;
  return 0;
}

static int stub_pair_state_get(const char **errmsg, const uint8_t *in, size_t in_len) {
  (void)in;
  (void)in_len;
  if (errmsg)
    *errmsg = NULL;
  return g_next_state;
}

struct pair_definition pair_client_fruit = {
    .pair_setup_new = stub_pair_setup_new,
    .pair_setup_free = stub_pair_setup_free,
    .pair_setup_request1 = stub_pair_setup_request1,
    .pair_setup_request2 = stub_pair_setup_request2,
    .pair_setup_request3 = stub_pair_setup_request3,
    .pair_setup_response1 = stub_pair_setup_response1,
    .pair_setup_response2 = stub_pair_setup_response2,
    .pair_setup_response3 = stub_pair_setup_response3,
    .pair_verify_new = stub_pair_verify_new,
    .pair_verify_free = stub_pair_verify_free,
    .pair_verify_request1 = stub_pair_verify_request1,
    .pair_verify_request2 = stub_pair_verify_request2,
    .pair_verify_response1 = stub_pair_verify_response1,
    .pair_verify_response2 = stub_pair_verify_response2,
    .pair_state_get = stub_pair_state_get,
};

struct pair_definition pair_client_homekit_normal = {
    .pair_setup_new = stub_pair_setup_new,
    .pair_setup_free = stub_pair_setup_free,
    .pair_setup_request1 = stub_pair_setup_request1,
    .pair_setup_request2 = stub_pair_setup_request2,
    .pair_setup_request3 = stub_pair_setup_request3,
    .pair_setup_response1 = stub_pair_setup_response1,
    .pair_setup_response2 = stub_pair_setup_response2,
    .pair_setup_response3 = stub_pair_setup_response3,
    .pair_verify_new = stub_pair_verify_new,
    .pair_verify_free = stub_pair_verify_free,
    .pair_verify_request1 = stub_pair_verify_request1,
    .pair_verify_request2 = stub_pair_verify_request2,
    .pair_verify_response1 = stub_pair_verify_response1,
    .pair_verify_response2 = stub_pair_verify_response2,
    .pair_state_get = stub_pair_state_get,
};

struct pair_definition pair_client_homekit_transient = {
    .pair_setup_new = stub_pair_setup_new,
    .pair_setup_free = stub_pair_setup_free,
    .pair_setup_request1 = stub_pair_setup_request1,
    .pair_setup_request2 = stub_pair_setup_request2,
    .pair_setup_request3 = stub_pair_setup_request3,
    .pair_setup_response1 = stub_pair_setup_response1,
    .pair_setup_response2 = stub_pair_setup_response2,
    .pair_setup_response3 = stub_pair_setup_response3,
    .pair_verify_new = stub_pair_verify_new,
    .pair_verify_free = stub_pair_verify_free,
    .pair_verify_request1 = stub_pair_verify_request1,
    .pair_verify_request2 = stub_pair_verify_request2,
    .pair_verify_response1 = stub_pair_verify_response1,
    .pair_verify_response2 = stub_pair_verify_response2,
    .pair_state_get = stub_pair_state_get,
};

struct pair_definition pair_server_homekit = {
    .pair_setup_new = stub_pair_setup_new,
    .pair_setup_free = stub_pair_setup_free,
    .pair_setup_request1 = stub_pair_setup_request1,
    .pair_setup_request2 = stub_pair_setup_request2,
    .pair_setup_request3 = stub_pair_setup_request3,
    .pair_setup_response1 = stub_pair_setup_response1,
    .pair_setup_response2 = stub_pair_setup_response2,
    .pair_setup_response3 = stub_pair_setup_response3,
    .pair_verify_new = stub_pair_verify_new,
    .pair_verify_free = stub_pair_verify_free,
    .pair_verify_request1 = stub_pair_verify_request1,
    .pair_verify_request2 = stub_pair_verify_request2,
    .pair_verify_response1 = stub_pair_verify_response1,
    .pair_verify_response2 = stub_pair_verify_response2,
    .pair_state_get = stub_pair_state_get,
};

static void test_pair_setup_state0_returns_request(void **state) {
  struct pair_setup_context *sctx;
  uint8_t *out = NULL;
  size_t out_len = 0;
  int ret;

  (void)state;
  g_next_state = 0;

  sctx = pair_setup_new(PAIR_CLIENT_FRUIT, NULL, NULL, NULL, NULL);
  assert_non_null(sctx);

  ret = pair_setup(&out, &out_len, sctx, NULL, 0);
  assert_int_equal(ret, 0);
  assert_non_null(out);
  assert_int_equal(out_len, 1);
  assert_int_equal(out[0], 0x11);

  free(out);
  pair_setup_free(sctx);
}

static void test_pair_setup_terminal_state_returns_success_without_output(void **state) {
  struct pair_setup_context *sctx;
  uint8_t input = 0;
  uint8_t *out = NULL;
  size_t out_len = 0;
  int ret;

  (void)state;
  g_next_state = 6;
  g_setup_response3_calls = 0;

  sctx = pair_setup_new(PAIR_CLIENT_FRUIT, NULL, NULL, NULL, NULL);
  assert_non_null(sctx);

  ret = pair_setup(&out, &out_len, sctx, &input, sizeof(input));
  assert_int_equal(ret, 0);
  assert_null(out);
  assert_int_equal(out_len, 0);
  assert_int_equal(g_setup_response3_calls, 1);

  pair_setup_free(sctx);
}

static void test_pair_verify_state0_returns_request(void **state) {
  struct pair_verify_context *vctx;
  uint8_t *out = NULL;
  size_t out_len = 0;
  int ret;

  (void)state;
  g_next_state = 0;

  vctx = pair_verify_new(PAIR_CLIENT_FRUIT, NULL, NULL, NULL, NULL);
  assert_non_null(vctx);

  ret = pair_verify(&out, &out_len, vctx, NULL, 0);
  assert_int_equal(ret, 0);
  assert_non_null(out);
  assert_int_equal(out_len, 1);
  assert_int_equal(out[0], 0x22);

  free(out);
  pair_verify_free(vctx);
}

static void test_pair_verify_terminal_state_returns_success_without_output(void **state) {
  struct pair_verify_context *vctx;
  uint8_t input = 0;
  uint8_t *out = NULL;
  size_t out_len = 0;
  int ret;

  (void)state;
  g_next_state = 4;
  g_verify_response2_calls = 0;

  vctx = pair_verify_new(PAIR_CLIENT_FRUIT, NULL, NULL, NULL, NULL);
  assert_non_null(vctx);

  ret = pair_verify(&out, &out_len, vctx, &input, sizeof(input));
  assert_int_equal(ret, 0);
  assert_null(out);
  assert_int_equal(out_len, 0);
  assert_int_equal(g_verify_response2_calls, 1);

  pair_verify_free(vctx);
}

static void test_invalid_pair_type_rejected(void **state) {
  enum pair_type invalid_type = (enum pair_type)9999;
  const char *errmsg = NULL;

  (void)state;

  assert_null(pair_setup_new(invalid_type, NULL, NULL, NULL, NULL));
  assert_null(pair_verify_new(invalid_type, NULL, NULL, NULL, NULL));
  assert_null(pair_cipher_new(invalid_type, 0, NULL, 0, NULL));
  assert_int_equal(pair_add(invalid_type, NULL, NULL, NULL, NULL, NULL, 0), -1);
  assert_int_equal(pair_remove(invalid_type, NULL, NULL, NULL, NULL, NULL, 0), -1);
  assert_int_equal(pair_list(invalid_type, NULL, NULL, NULL, NULL, NULL, 0), -1);
  assert_int_equal(pair_state_get(invalid_type, &errmsg, NULL, 0), -1);
  assert_string_equal(errmsg, "Unsupported pair type");

  pair_public_key_get(invalid_type, NULL, NULL);
}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_pair_setup_state0_returns_request),
      cmocka_unit_test(test_pair_setup_terminal_state_returns_success_without_output),
      cmocka_unit_test(test_pair_verify_state0_returns_request),
      cmocka_unit_test(test_pair_verify_terminal_state_returns_success_without_output),
      cmocka_unit_test(test_invalid_pair_type_rejected),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
