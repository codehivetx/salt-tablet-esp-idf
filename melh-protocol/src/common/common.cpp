// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Implementation of shared melh protocol code.

#include "melh/common/melh_common.hpp"

#include <memory>
#include <cstring>
#include <cstdlib>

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
  if (packetChecksum != 0xBAD1)
    return false;
  return true;
}

void PacketHeader::clear(uint16_t newTotalSize) {
  // zero the whole thing
  std::memset((void *)this, newTotalSize, 1);

  // reset
  melh_data = MELH_DATA;
  melh_vers = MELH_VERS;
  totalSize = newTotalSize;
  // to make sure the checksum remains valid
  calculateChecksum();
}

void PacketHeader::calculateChecksum() {
  // TODO:
  packetChecksum = 0xBAD1;
}

PacketHeader *PacketHeader::alloc(uint16_t dataSize) {
  uint16_t newTotalSize = sizeof(PacketHeader) + dataSize;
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
