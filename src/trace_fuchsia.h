// Copyright 2021 The Fuchsia Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef THIRD_PARTY_IPERF_SRC_TRACE_FUCHSIA_H_
#define THIRD_PARTY_IPERF_SRC_TRACE_FUCHSIA_H_

#include <stdint.h>
#include <zircon/compiler.h>

__BEGIN_CDECLS

void trace_init_koid(int fd);
void trace_set_rx_flow(int fd, uint32_t val);
void trace_set_tx_flow(int fd, uint32_t val);
uint64_t trace_incr_rx_flow_id(int fd);
uint64_t trace_incr_tx_flow_id(int fd);

__END_CDECLS

#endif  // THIRD_PARTY_IPERF_SRC_TRACE_FUCHSIA_H_
