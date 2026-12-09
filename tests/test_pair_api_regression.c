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

static void test_hash_streaming_matches_known_digests(void **state) {
  static const struct {
    enum hash_alg alg;
    const char *abc;
    const char *empty;
  } vectors[] = {
      {HASH_SHA1,
       "a9993e364706816aba3e25717850c26c9cd0d89d",
       "da39a3ee5e6b4b0d3255bfef95601890afd80709"},
      {HASH_SHA224,
       "23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7",
       "d14a028c2a3a2bc9476102bb288234c415a2b01f828ea62ac5b3e42f"},
      {HASH_SHA256,
       "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
       "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
      {HASH_SHA384,
       "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed"
       "8086072ba1e7cc2358baeca134c825a7",
       "38b060a751ac96384cd9327eb1b1e36a21fdb71114be07434c0cc7bf63f6e1da2"
       "74edebfe76f65fbd51ad2f14898b95b"},
      {HASH_SHA512,
       "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2"
       "192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
       "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce"
       "47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e"},
  };
  (void)state;

  for (size_t i = 0; i < sizeof(vectors) / sizeof(vectors[0]); ++i) {
    HashCTX ctx;
    unsigned char digest[SHA512_DIGEST_LENGTH];
    char hex[2 * SHA512_DIGEST_LENGTH + 1];
    int len = hash_length(vectors[i].alg);
#if CONFIG_OPENSSL
    const int success = 1;
#else
    const int success = 0;
#endif

    assert_int_equal(hash_init(vectors[i].alg, &ctx), success);
    assert_int_equal(hash_update(vectors[i].alg, &ctx, "a", 1), success);
    assert_int_equal(hash_update(vectors[i].alg, &ctx, "", 0), success);
    assert_int_equal(hash_update(vectors[i].alg, &ctx, "bc", 2), success);
    assert_int_equal(hash_final(vectors[i].alg, &ctx, digest), success);
    sodium_bin2hex(hex, sizeof(hex), digest, len);
    assert_string_equal(hex, vectors[i].abc);

    assert_int_equal(hash_init(vectors[i].alg, &ctx), success);
    assert_int_equal(hash_final(vectors[i].alg, &ctx, digest), success);
    sodium_bin2hex(hex, sizeof(hex), digest, len);
    assert_string_equal(hex, vectors[i].empty);

    assert_int_equal(hash_ab(vectors[i].alg, digest,
                             (const unsigned char *)"a", 1,
                             (const unsigned char *)"bc", 2), success);
    sodium_bin2hex(hex, sizeof(hex), digest, len);
    assert_string_equal(hex, vectors[i].abc);
  }
}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_pair_setup_state0_returns_request),
      cmocka_unit_test(test_pair_setup_terminal_state_returns_success_without_output),
      cmocka_unit_test(test_pair_verify_state0_returns_request),
      cmocka_unit_test(test_pair_verify_terminal_state_returns_success_without_output),
      cmocka_unit_test(test_invalid_pair_type_rejected),
      cmocka_unit_test(test_hash_streaming_matches_known_digests),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
