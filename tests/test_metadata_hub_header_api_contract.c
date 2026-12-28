#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>
#include "metadata/hub.h"

typedef int (*update_string_record_with_data_sig_t)(char **str, const char *data, size_t length);
typedef int (*update_string_record_sig_t)(char **str, const char *s);
typedef int (*update_uint64_record_sig_t)(uint64_record_t *record, const uint64_t value);
typedef void (*add_metadata_watcher_sig_t)(metadata_watcher fn);
typedef void (*metadata_hub_init_sig_t)(void);
typedef void (*metadata_hub_stop_sig_t)(void);
typedef void (*metadata_hub_process_metadata_sig_t)(uint32_t type, uint32_t code, const char *data,
                                                    uint32_t length);
typedef int (*metadata_hub_process_picture_sig_t)(const char *data, const size_t length);
typedef void (*metadata_hub_reset_npi_sig_t)(metadata_npi_bundle *npi);
typedef void (*metadata_hub_modify_prolog_sig_t)(const char *filename, const int linenumber);
typedef void (*metadata_hub_modify_epilog_sig_t)(int modified, const char *filename,
                                                 const int linenumber);
typedef void (*metadata_hub_read_prolog_sig_t)(const char *filename, const int linenumber);
typedef void (*metadata_hub_read_epilog_sig_t)(const char *filename, const int linenumber);
typedef void (*metadata_hub_queue_init_sig_t)(void);
typedef void (*metadata_hub_queue_stop_sig_t)(void);
typedef int (*send_metadata_to_hub_queue_sig_t)(const uint32_t type, const uint32_t code,
                                                const char *data, const uint32_t length,
                                                rtsp_message *carrier, int block);

_Static_assert(__builtin_types_compatible_p(__typeof__(&update_string_record_with_data),
                                            update_string_record_with_data_sig_t),
               "update_string_record_with_data signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&update_string_record),
                                            update_string_record_sig_t),
               "update_string_record signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&update_uint64_record),
                                            update_uint64_record_sig_t),
               "update_uint64_record signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&add_metadata_watcher),
                                            add_metadata_watcher_sig_t),
               "add_metadata_watcher signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_init), metadata_hub_init_sig_t),
               "metadata_hub_init signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_stop), metadata_hub_stop_sig_t),
               "metadata_hub_stop signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_process_metadata),
                                            metadata_hub_process_metadata_sig_t),
               "metadata_hub_process_metadata signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_process_picture),
                                            metadata_hub_process_picture_sig_t),
               "metadata_hub_process_picture signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_reset_npi),
                                            metadata_hub_reset_npi_sig_t),
               "metadata_hub_reset_npi signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&_metadata_hub_modify_prolog),
                                            metadata_hub_modify_prolog_sig_t),
               "_metadata_hub_modify_prolog signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&_metadata_hub_modify_epilog),
                                            metadata_hub_modify_epilog_sig_t),
               "_metadata_hub_modify_epilog signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&_metadata_hub_read_prolog),
                                            metadata_hub_read_prolog_sig_t),
               "_metadata_hub_read_prolog signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&_metadata_hub_read_epilog),
                                            metadata_hub_read_epilog_sig_t),
               "_metadata_hub_read_epilog signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_queue_init),
                                            metadata_hub_queue_init_sig_t),
               "metadata_hub_queue_init signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&metadata_hub_queue_stop),
                                            metadata_hub_queue_stop_sig_t),
               "metadata_hub_queue_stop signature drifted from hub.h contract");

_Static_assert(__builtin_types_compatible_p(__typeof__(&send_metadata_to_hub_queue),
                                            send_metadata_to_hub_queue_sig_t),
               "send_metadata_to_hub_queue signature drifted from hub.h contract");

static void test_metadata_hub_header_api_contract_compiles(__attribute__((unused)) void **state) {}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_metadata_hub_header_api_contract_compiles),
  };

  return cmocka_run_group_tests(tests, NULL, NULL);
}
