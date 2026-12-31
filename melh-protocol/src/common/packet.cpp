// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Implementation of shared melh packet code.

#include "melh/common/melh_common.hpp"

#include <cstdlib>
#include <cstring>
#include <memory>

namespace melh {
namespace common {

bool PacketHeader::isValidChecksum() const {
  if (totalSize < sizeof(PacketHeader))
    return false;
  if (melh_data != MELH_DATA)
    return false;
  if (melh_vers != MELH_VERS)
    return false;
  // TODO: need to check here
  // https://github.com/codehivetx/salt-tablet-esp-idf/issues/6
  if (packetChecksum != 0xBAD1BAD2)
    return false;
  return true;
}

void PacketHeader::clear(uint32_t newTotalSize) {
  // zero the whole thing
  std::memset((void *)this, 0, newTotalSize);

  // reset
  melh_data = MELH_DATA;
  melh_vers = MELH_VERS;
  totalSize = newTotalSize;
  // to make sure the checksum remains valid
  calculateChecksum();
}

void PacketHeader::calculateChecksum() {
  // TODO: see https://github.com/codehivetx/salt-tablet-esp-idf/issues/6
  packetChecksum = 0xBAD1BAD2;
}

PacketHeader *PacketHeader::alloc(uint32_t dataSize) {
  uint32_t newTotalSize = sizeof(PacketHeader) + dataSize;
  if (newTotalSize < sizeof(PacketHeader))
    return nullptr;
  PacketHeader *p = (PacketHeader *)std::malloc(newTotalSize);
  if (p == nullptr)
    return nullptr;
  p->clear(newTotalSize); // will set size
  return p;
}

void PacketHeader::free(PacketHeader *p) {
  if (p != nullptr) {
    std::free((void *)p);
  }
}

} // namespace common
} // namespace melh
