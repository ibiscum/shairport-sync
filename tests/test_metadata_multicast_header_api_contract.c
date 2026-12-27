#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>
#include "metadata/multicast.h"

typedef void (*metadata_multicast_queue_init_sig_t)(void);
typedef void (*metadata_multicast_queue_stop_sig_t)(void);
typedef int (*send_metadata_to_multicast_queue_sig_t)(const uint32_t type, const uint32_t code,
                                                      const char *data, const uint32_t length,
                                                      rtsp_message *carrier, int block);

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_multicast_queue_init),
                                            metadata_multicast_queue_init_sig_t),
               "metadata_multicast_queue_init signature drifted from multicast.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_multicast_queue_stop),
                                            metadata_multicast_queue_stop_sig_t),
               "metadata_multicast_queue_stop signature drifted from multicast.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&send_metadata_to_multicast_queue),
                                            send_metadata_to_multicast_queue_sig_t),
               "send_metadata_to_multicast_queue signature drifted from multicast.h contract");

static void test_metadata_multicast_header_api_contract_compiles(
    __attribute__((unused)) void **state) {}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_metadata_multicast_header_api_contract_compiles),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
