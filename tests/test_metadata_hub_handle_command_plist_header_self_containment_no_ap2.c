#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>
#ifdef CONFIG_AIRPLAY_2
#undef CONFIG_AIRPLAY_2
#endif

#include "metadata/metadata_hub_handle_command_plist.h"

#if defined(__GNUC__) || defined(__clang__)
typedef void (*metadata_hub_handle_command_plist_no_ap2_sig_t)(rtsp_conn_info *conn,
                                                               const void *command_dict);

_Static_assert(
    __builtin_types_compatible_p(__typeof__(&metadata_hub_handle_command_plist),
                                 metadata_hub_handle_command_plist_no_ap2_sig_t),
    "metadata_hub_handle_command_plist no-AP2 signature drifted from "
    "metadata_hub_handle_command_plist.h contract");
#endif

static void test_metadata_hub_handle_command_plist_header_self_containment_no_ap2_compiles(
    __attribute__((unused)) void **state) {}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(
          test_metadata_hub_handle_command_plist_header_self_containment_no_ap2_compiles),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
