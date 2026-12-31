// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Shared declarations for the melh client and server.

#ifndef MELH_TRANSPORT_HPP
#define MELH_TRANSPORT_HPP

#include "melh/common/melh_packet.hpp"

#include <stdint.h>

namespace melh {

namespace common {

// encapsulates transport features
class Transport {
public:
  Transport() {}
  virtual ~Transport() {}

  /**
   * Abstract sender
   * @returns true if sent
   */
  virtual bool send(const uint8_t *data, uint32_t len) = 0;

  /**
   * Convenience to send a single packet (with its enclosed data)
   * @returns true if sent
   */
  bool send(const PacketHeader &packet);

  /**
   * Receive data
   * @param buf buffer to receive into
   * @param len length of buffer
   * @return length read, 0 on timeout, -1 on err
   */
  virtual uint32_t recv(const uint8_t *buf, uint32_t len) = 0;
};

} // namespace common

} // namespace melh

#endif