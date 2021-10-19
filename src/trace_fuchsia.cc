// Copyright 2021 The Fuchsia Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "trace_fuchsia.h"

#include <fidl/fuchsia.io/cpp/wire.h>
#include <lib/fdio/limits.h>
#include <lib/fdio/namespace.h>
#include <lib/fdio/unsafe.h>
#include <stdio.h>
#include <zircon/assert.h>
#include <zircon/syscalls.h>
#include <zircon/types.h>

namespace fio = fuchsia_io;

zx_koid_t get_peer_koid(zx_handle_t handle) {
  zx_info_handle_basic_t info;
  zx_status_t status =
      zx_object_get_info(handle, ZX_INFO_HANDLE_BASIC, &info, sizeof(info), NULL, NULL);
  if (status != ZX_OK) {
    fprintf(stderr, "zx_info_handle_basic failed (status = %d)\n", status);
    return ZX_KOID_INVALID;
  }
  return info.related_koid;
}

zx_koid_t get_koid_of_secondary_handle(zx_handle_t channel) {
  fidl::WireResult describe_result =
      fidl::WireCall(fidl::UnownedClientEnd<fio::Node>(channel))->Describe();
  zx_status_t status = describe_result.status();
  if (status != ZX_OK) {
    fprintf(stderr, "Describe failed (status = %d)\n", status);
    return ZX_KOID_INVALID;
  }
  fio::wire::NodeInfo *nodeinfo = &describe_result.Unwrap()->info;
  zx_handle_t secondary = ZX_HANDLE_INVALID;
  if (nodeinfo->is_datagram_socket()) {
    secondary = nodeinfo->datagram_socket().event.get();
  } else if (nodeinfo->is_stream_socket()) {
    secondary = nodeinfo->stream_socket().socket.get();
  } else {
    fprintf(stderr, "Unexpected nodeinfo\n");
    return ZX_KOID_INVALID;
  }
  zx_koid_t koid = get_peer_koid(secondary);
  zx_handle_close(secondary);
  return koid;
}

zx_koid_t fd_to_koid(int fd) {
  if (fd >= FDIO_MAX_FD) {
    return ZX_KOID_INVALID;
  }
  fdio_t *fdio = fdio_unsafe_fd_to_io(fd);
  if (!fdio) {
    fprintf(stderr, "fdio_unsafe_fd_to_io failed\n");
    return ZX_KOID_INVALID;
  }
  zx_koid_t koid = get_koid_of_secondary_handle(fdio_unsafe_borrow_channel(fdio));
  fdio_unsafe_release(fdio);
  return koid;
}

struct flow_info {
  zx_koid_t koid;
  uint32_t tx_flow_count;
  uint32_t rx_flow_count;
};
typedef struct flow_info flow_info_t;

static flow_info_t flow_info_cache[FDIO_MAX_FD];

flow_info_t *get_finfo(int fd) {
  ZX_ASSERT(0 <= fd && fd < FDIO_MAX_FD);
  return &flow_info_cache[fd];
}

void init_flow_koid(int fd) { get_finfo(fd)->koid = fd_to_koid(fd); }

void set_rx_flow_count(int fd, uint32_t val) { get_finfo(fd)->rx_flow_count = val; }

void set_tx_flow_count(int fd, uint32_t val) { get_finfo(fd)->tx_flow_count = val; }

uint64_t get_rx_flow_id(int fd) {
  flow_info_t *finfo = get_finfo(fd);
  finfo->rx_flow_count++;
  return (finfo->koid << 32) + finfo->rx_flow_count;
}

uint64_t get_tx_flow_id(int fd) {
  flow_info_t *finfo = get_finfo(fd);
  finfo->tx_flow_count++;
  return (finfo->koid << 32) + finfo->tx_flow_count;
}
