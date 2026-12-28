#define _POSIX_C_SOURCE 200809L
#undef NDEBUG

#include <assert.h>
#include <arpa/inet.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <cmocka.h>
#include <stdlib.h>
#include <string.h>

#include <plist/plist.h>

#include "metadata/hub.h"

#ifndef CONFIG_AIRPLAY_2
static void test_metadata_hub_handle_command_plist_disabled_build(__attribute__((unused)) void **state) {}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_metadata_hub_handle_command_plist_disabled_build),
  };
  return cmocka_run_group_tests(tests, NULL, NULL);
}
#else

shairport_cfg config;
struct metadata_bundle metadata_store;
metadata_watcher metadata_watchers[METADATA_HUB_WATCHER_SLOTS];
static unsigned pipe_send_calls;
static unsigned mqtt_send_calls;

void _metadata_hub_modify_prolog(__attribute__((unused)) const char *filename,
                                 __attribute__((unused)) const int linenumber) {}
void _metadata_hub_modify_epilog(__attribute__((unused)) int modified,
                                 __attribute__((unused)) const char *filename,
                                 __attribute__((unused)) const int linenumber) {}
void metadata_hub_reset_npi(__attribute__((unused)) metadata_npi_bundle *npi) {}
int metadata_hub_process_picture(__attribute__((unused)) const char *data,
                                 __attribute__((unused)) const size_t length) {
  return 0;
}
int update_string_record(char **str, const char *s) {
  if (*str) {
    free(*str);
    *str = NULL;
  }
  if (s)
    *str = strdup(s);
  return 1;
}
int update_uint64_record(uint64_record_t *record, const uint64_t value) {
  record->value = value;
  record->valid = 1;
  return 1;
}
uint64_t get_absolute_time_in_ns(void) { return 0; }
int send_metadata_to_pipe_queue(__attribute__((unused)) const uint32_t type,
                                __attribute__((unused)) const uint32_t code,
                                __attribute__((unused)) const char *data,
                                __attribute__((unused)) const uint32_t length,
                                __attribute__((unused)) rtsp_message *carrier,
                                __attribute__((unused)) int block) {
  pipe_send_calls++;
  return 0;
}
int send_metadata_to_mqtt_queue(__attribute__((unused)) const uint32_t type,
                                __attribute__((unused)) const uint32_t code,
                                __attribute__((unused)) const char *data,
                                __attribute__((unused)) const uint32_t length,
                                __attribute__((unused)) rtsp_message *carrier,
                                __attribute__((unused)) int block) {
  mqtt_send_calls++;
  return 0;
}
char *plist_as_xml_text(__attribute__((unused)) plist_t the_plist) { return NULL; }
int parse_prlg(__attribute__((unused)) const char *str, __attribute__((unused)) uint32_t *a,
               __attribute__((unused)) uint32_t *b, __attribute__((unused)) uint32_t *c) {
  return -1;
}
uint64_t hton64(uint64_t v) {
  uint32_t hi = htonl((uint32_t)(v >> 32));
  uint32_t lo = htonl((uint32_t)(v & 0xffffffffu));
  return ((uint64_t)lo << 32) | hi;
}

void _debug(__attribute__((unused)) const char *filename, __attribute__((unused)) const int linenumber,
            __attribute__((unused)) int level, __attribute__((unused)) const char *format, ...) {}
void _warn(__attribute__((unused)) const char *filename, __attribute__((unused)) const int linenumber,
           __attribute__((unused)) const char *format, ...) {}
void _die(__attribute__((unused)) const char *filename, __attribute__((unused)) const int linenumber,
          __attribute__((unused)) const char *format, ...) {
  abort();
}

#include "../metadata/metadata_hub_handle_command_plist.c"

static void free_npi_plist_if_set(void) {
  if (metadata_store.npi.npi_plist != NULL) {
    plist_free(metadata_store.npi.npi_plist);
    metadata_store.npi.npi_plist = NULL;
  }
}

static void reset_state(void) {
  memset(&metadata_store, 0, sizeof(metadata_store));
  pipe_send_calls = 0;
  mqtt_send_calls = 0;
  free_npi_plist_if_set();
}

static void test_merge_policy_initializes_empty_npi_plist(__attribute__((unused)) void **state) {
  rtsp_conn_info conn = {0};
  reset_state();

  plist_t command = plist_new_dict();
  plist_dict_set_item(command, "type", plist_new_string("updateMRNowPlayingInfo"));
  plist_t params = plist_new_dict();
  plist_dict_set_item(params, "type", plist_new_string("npi-text"));
  plist_dict_set_item(params, "mergePolicy", plist_new_string("merge"));
  plist_t npi_params = plist_new_dict();
  plist_dict_set_item(npi_params, "kMRMediaRemoteNowPlayingInfoTitle", plist_new_string("Song A"));
  plist_dict_set_item(params, "params", npi_params);
  plist_dict_set_item(command, "params", params);

  metadata_hub_handle_command_plist(&conn, command);

  assert_non_null(metadata_store.npi.npi_plist);
  plist_t title = plist_dict_get_item(metadata_store.npi.npi_plist, "kMRMediaRemoteNowPlayingInfoTitle");
  assert_non_null(title);
  char *title_text = NULL;
  plist_get_string_val(title, &title_text);
  assert_non_null(title_text);
  assert_string_equal(title_text, "Song A");
  free(title_text);

  plist_free(command);
  free_npi_plist_if_set();
}

static void test_non_string_album_does_not_emit_or_crash(__attribute__((unused)) void **state) {
  rtsp_conn_info conn = {0};
  reset_state();

  plist_t command = plist_new_dict();
  plist_dict_set_item(command, "type", plist_new_string("updateMRNowPlayingInfo"));
  plist_t params = plist_new_dict();
  plist_dict_set_item(params, "type", plist_new_string("npi-text"));
  plist_dict_set_item(params, "mergePolicy", plist_new_string("replace"));
  plist_t npi_params = plist_new_dict();
  plist_dict_set_item(npi_params, "kMRMediaRemoteNowPlayingInfoAlbum", plist_new_uint(7));
  plist_dict_set_item(params, "params", npi_params);
  plist_dict_set_item(command, "params", params);

  metadata_hub_handle_command_plist(&conn, command);

  assert_null(metadata_store.npi.album_name);
#ifdef CONFIG_METADATA_PIPE
  assert_int_equal(pipe_send_calls, 2); /* mdst + mden only */
#else
  assert_int_equal(pipe_send_calls, 0);
#endif
  assert_int_equal(mqtt_send_calls, 0);

  plist_free(command);
  free_npi_plist_if_set();
}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_merge_policy_initializes_empty_npi_plist),
      cmocka_unit_test(test_non_string_album_does_not_emit_or_crash),
  };
  return cmocka_run_group_tests(tests, NULL, NULL);
}

#endif
