/*
 * This file is part of Shairport Sync.
 * Copyright (c) Mike Brady 2020--2025
 * All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 */

#include "definitions.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#ifdef COMPILE_FOR_FREEBSD
#include <netinet/in.h>
#endif
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#define __STDC_FORMAT_MACROS
#include "common.h"
#include "ptp-utilities.h"
#include "utilities/network_utilities.h"
#include <inttypes.h>
#include <unistd.h>

int shm_fd;
void *mapped_addr = NULL;
static pthread_mutex_t ptp_shm_interface_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t ptp_control_address_mutex = PTHREAD_MUTEX_INITIALIZER;
static int ptp_control_address_available = 0;
static struct sockaddr_storage ptp_control_address;
static socklen_t ptp_control_address_length = 0;
static int ptp_control_address_family = AF_UNSPEC;
static int ptp_control_address_socktype = SOCK_DGRAM;
static int ptp_control_address_protocol = 0;

static const char *ptp_shared_memory_interface_name() {
#ifdef NQPTP_SHM_INTERFACE_NAME
  return NQPTP_SHM_INTERFACE_NAME;
#else
  return "/nqptp";
#endif
}

static int ptp_cache_control_address(void) {
  int response = -1;
  int ret;
  struct addrinfo hints, *info = NULL;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_DGRAM;
  hints.ai_flags = AI_PASSIVE;

  char portstr[20];
  snprintf(portstr, 20, "%d", NQPTP_CONTROL_PORT);

  ret = getaddrinfo("localhost", portstr, &hints, &info);
  if (ret != 0) {
    warn("Can't resolve NQPTP control address: %s", gai_strerror(ret));
    return -1;
  }

  if ((info == NULL) || (info->ai_addr == NULL) ||
      (info->ai_addrlen > sizeof(ptp_control_address))) {
    warn("Can't cache NQPTP control address: invalid address information.");
    freeaddrinfo(info);
    return -1;
  }

  memcpy(&ptp_control_address, info->ai_addr, info->ai_addrlen);
  ptp_control_address_length = info->ai_addrlen;
  ptp_control_address_family = info->ai_family;
  ptp_control_address_socktype = info->ai_socktype;
  ptp_control_address_protocol = info->ai_protocol;
  ptp_control_address_available = 1;
  response = 0;
  freeaddrinfo(info);
  return response;
}

static int ptp_ensure_control_address_cached(void) {
  int response = -1;
  pthread_mutex_lock(&ptp_control_address_mutex);
  if (ptp_control_address_available != 0)
    response = 0;
  else
    response = ptp_cache_control_address();
  pthread_mutex_unlock(&ptp_control_address_mutex);
  return response;
}

// returns a copy of the shared memory data from the nqptp
// shared memory interface, so long as it's open.
int get_nqptp_data(struct shm_structure *nqptp_data) {
  // uint64_t tn = get_absolute_time_in_ns(); // if interested in timing the function...
  struct shm_structure local_nqptp_data;
  int response = -1; // presume the worst. Fix it on success

  pthread_mutex_lock(&ptp_shm_interface_mutex);

  // We need to ensure that when we read the record, we are not reading it while it is partly
  // updated and therefore inconsistent. To achieve this, we do the following:

  // We ensure that the secondary record is written by NQPTP _strictly after_
  // all writes to the main record are complete.

  // Here we read two copies of the entire record, the second
  // _strictly after_ all reads from the first are complete.

  // (Strict write and read ordering is ensured using the __sync_synchronize() construct.)

  // We then compare the main record in the first read to the
  // secondary record in the second read.

  // If they are equal, we can be sure we have not read a record that has been
  // made inconsistent by an interrupted update.

  if ((mapped_addr != MAP_FAILED) && (mapped_addr != NULL)) {
    int loop_count = 1;
    int records_match = 0;
    do {
      __sync_synchronize();
      memcpy(nqptp_data, (char *)mapped_addr, sizeof(struct shm_structure));
      __sync_synchronize();
      // read again strictly after a full read -- this is to read the secondary strictly after the
      // primary
      memcpy(&local_nqptp_data, (char *)mapped_addr, sizeof(struct shm_structure));
      // check that the main and secondary data sets match
      records_match =
          (memcmp(&nqptp_data->main, &local_nqptp_data.secondary, sizeof(shm_structure_set)) == 0);
      if (records_match == 0) {
        usleep(2); // microseconds
        loop_count++;
      }
    } while ((records_match == 0) && (loop_count < 10));
    if (records_match == 0) {
      debug(1, "get_nqptp_data -- main and secondary records don't match after %d attempts!",
            loop_count);
      response = -1;
    } else {
      response = 0;
    }
  } else {
    if (mapped_addr == NULL)
      debug(1, "get_nqptp_data failed because the mapped_addr is NULL");
    else if (mapped_addr == MAP_FAILED)
      debug(1, "get_nqptp_data failed because the mapped_addr is MAP_FAILED");
    else
      debug(1, "get_nqptp_data failed");
  }
  pthread_mutex_unlock(&ptp_shm_interface_mutex);
  // int64_t et = get_absolute_time_in_ns() - tn;
  // debug(1, "get_nqptp_data time: %.3f microseconds.", 0.001 * et);
  return response;
}

int ptp_get_clock_version() {
  int response = 0; // no version number information available
  struct shm_structure nqptp_data;
  if (get_nqptp_data(&nqptp_data) == 0) {
    response = nqptp_data.version;
  }
  return response;
}

int ptp_get_clock_info(uint64_t *actual_clock_id, uint64_t *time_of_sample,
                      uint64_t *raw_offset,
                      int64_t *clock_change_offset,
                      uint64_t *mastership_start_time) {
  int response = clock_ok;
  if (actual_clock_id != NULL)
    *actual_clock_id = 0;
  if (raw_offset != NULL)
    *raw_offset = 0;
  if (time_of_sample != NULL)
    *time_of_sample = 0;
  if (mastership_start_time != NULL)
    *mastership_start_time = 0;
  //  if (ptp_shm_interface_open() == 0) {
  struct shm_structure nqptp_data;
  if (get_nqptp_data(&nqptp_data) == 0) {
    if (nqptp_data.version == NQPTP_SHM_STRUCTURES_VERSION) {
      // assuming a clock id can not be zero
      if (nqptp_data.main.master_clock_id != 0) {
        if (actual_clock_id != NULL)
          *actual_clock_id = nqptp_data.main.master_clock_id;
        if (time_of_sample != NULL)
          *time_of_sample = nqptp_data.main.local_time;
        if (raw_offset != NULL)
          *raw_offset = nqptp_data.main.local_to_master_time_offset;
        if (clock_change_offset != NULL)
          *clock_change_offset = nqptp_data.main.clock_change_offset;
        if (mastership_start_time != NULL)
          *mastership_start_time = nqptp_data.main.master_clock_start_time;
      } else {
        response = clock_no_master;
      }
    } else {
      // the version can not be zero. If zero is returned here, it means that the shared memory is
      // not yet initialised, so not availalbe
      if (nqptp_data.version == 0)
        response = clock_service_unavailable;
      else
        response = clock_version_mismatch;
    }
  } else {
    response = clock_data_unavailable;
  }
  return response;
}

int ptp_shm_interface_open() {
  int response = 0;
  pthread_mutex_lock(&ptp_shm_interface_mutex);
  debug(3, "ptp_shm_interface_open with mapped_addr = %" PRIuPTR "", (uintptr_t)mapped_addr);
  if ((mapped_addr == NULL) || (mapped_addr == MAP_FAILED)) {
    response = -1;
    if (mapped_addr == NULL)
      debug(3, "ptp_shm_interface_open is NULL");
    if (mapped_addr == MAP_FAILED)
      debug(3, "ptp_shm_interface_open is MAP_FAILED");

    const char *shared_memory_interface_name = ptp_shared_memory_interface_name();
    if ((shared_memory_interface_name != NULL) && (strcmp(shared_memory_interface_name, "") != 0)) {
      response = 0;
      int shared_memory_file_descriptor =
          shm_open(shared_memory_interface_name, O_RDONLY, 0);
      if (shared_memory_file_descriptor >= 0) {
        mapped_addr =
            // needs to be PROT_READ | PROT_WRITE to allow the mapped memory to be writable for the
            // mutex to lock and unlock
            mmap(NULL, sizeof(struct shm_structure), PROT_READ, MAP_SHARED,
                 shared_memory_file_descriptor, 0);
        if (mapped_addr == MAP_FAILED) {
          response = -1;
        }
        if (close(shared_memory_file_descriptor) == -1) {
          response = -1;
        }
      } else {
        response = -1;
      }
    } else {
      debug(1, "No NQPTP shared memory interface name");
    }
    if (response == 0)
      debug(3, "ptp_shm_interface_open -- success!");
    else
      debug(3, "ptp_shm_interface_open -- fail!");
  } else {
    debug(3, "ptp_shm_interface_open -- already open!");
  }
  pthread_mutex_unlock(&ptp_shm_interface_mutex);
  return response;
}

int ptp_shm_interface_close() {
  int response = 0;
  pthread_mutex_lock(&ptp_shm_interface_mutex);
  if ((mapped_addr != MAP_FAILED) && (mapped_addr != NULL)) {
    debug(2, "ptp_shm_interface_close");
    response = munmap(mapped_addr, sizeof(struct shm_structure));
    if (response != 0)
      debug(1, "error unmapping shared memory.");
  } else {
    debug(3, "ptp_shm_interface_close -- already closed!");
  }
  mapped_addr = NULL;
  pthread_mutex_unlock(&ptp_shm_interface_mutex);
  return response;
}

void ptp_send_control_message_string(const char *msg) {
  const char *shared_memory_interface_name = NULL;
#ifdef CONFIG_AIRPLAY_2
  shared_memory_interface_name = config.nqptp_shared_memory_interface_name;
#else
  shared_memory_interface_name = ptp_shared_memory_interface_name();
#endif
  if ((shared_memory_interface_name == NULL) || (shared_memory_interface_name[0] == '\0')) {
    warn("Can't send control message to NQPTP: shared memory interface name is not set.");
    return;
  }

  if ((msg == NULL) || (msg[0] == '\0')) {
    warn("Can't send control message to NQPTP: message is empty.");
    return;
  }

  size_t shared_memory_interface_name_length = strlen(shared_memory_interface_name);
  size_t msg_length = strlen(msg);
  if (shared_memory_interface_name_length > SIZE_MAX - msg_length - 2) {
    warn("Can't send control message to NQPTP: message too large.");
    return;
  }

  size_t full_message_size = shared_memory_interface_name_length + msg_length + 2;
  char stack_message[256];
  char *full_message = stack_message;
  int full_message_on_heap = 0;
  if (full_message_size > sizeof(stack_message)) {
    full_message = malloc(full_message_size);
    if (full_message == NULL) {
      debug(1, "Couldn't allocate memory to prepare a qualified ptp control message string.");
      return;
    }
    full_message_on_heap = 1;
  }

  snprintf(full_message, full_message_size, "%s %s", shared_memory_interface_name, msg);
  debug(2, "Send control message to NQPTP: \"%s\"", full_message);
  int s = -1;
  if (ptp_ensure_control_address_cached() != 0) {
    warn("Can't send control message to NQPTP: control address unavailable.");
    if (full_message_on_heap != 0)
      free(full_message);
    return;
  }

  /* Create a datagram socket in the internet domain and use the default protocol (UDP). */
  if ((s = socket(ptp_control_address_family, ptp_control_address_socktype,
                  ptp_control_address_protocol)) < 0) {
    char em[1024];
    strerror_r(errno, em, sizeof(em));
    warn("Can't open a socket to NQPTP: %s", em);
    if (full_message_on_heap != 0)
      free(full_message);
    return;
  }

  /* Send the message in buf to the server */
  if (sendto(s, full_message, full_message_size, 0, (const struct sockaddr *)&ptp_control_address,
             ptp_control_address_length) < 0) {
    char em[1024];
    strerror_r(errno, em, sizeof(em));
    warn("Error sending control message to NQPTP: %s", em);
  }
  /* Deallocate the socket */
  safe_socket_close(&s);

  /* deallocate the message string */
  if (full_message_on_heap != 0)
    free(full_message);
}
