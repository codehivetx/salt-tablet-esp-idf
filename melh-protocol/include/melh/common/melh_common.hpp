// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Shared declarations for the melh client and server.

#ifndef MELH_COMMON_HPP
#define MELH_COMMON_HPP

#include <memory>
#include <stdint.h>

namespace melh {

namespace common {

// // these identify a melh packet
// constexpr uint8_t MELH_DATA_0 = 0x12;
// constexpr uint8_t MELH_DATA_1 = 0x48;
// constexpr uint8_t MELH_DATA_2 = 0x1F;
// constexpr uint8_t MELH_DATA_3 = 0xCA;
constexpr uint32_t MELH_DATA = 0x12481fca;

// // These identify version 1.0.0.0
// constexpr uint8_t MELH_VERS_0 = 0x01;
// constexpr uint8_t MELH_VERS_1 = 0x00;
// constexpr uint8_t MELH_VERS_2 = 0x00;
// constexpr uint8_t MELH_VERS_3 = 0x00;

typedef uint32_t Guid;

constexpr Guid ZERO_GUID = 0x00000000;
constexpr Guid SOURCE_GUID = 0x00000011;
constexpr Guid CLIENT_GUID = 0x000000CC;

constexpr uint32_t MELH_VERS = 0x01000000;

typedef unsigned char PacketType;

static_assert(sizeof(PacketType) == 1, "PacketType needs to be 1 byte");

constexpr PacketType T_DATA = 'd';
constexpr PacketType T_IDLE = 'i';
constexpr PacketType T_PING = 'p';
constexpr PacketType T_PONG = 'P';
constexpr PacketType T_DATA_ACK = 'D';
constexpr PacketType T_DATA_NACK = 'N';
constexpr PacketType T_CLOSE = 'c';
constexpr PacketType T_CLOSE_ACK = 'C';
constexpr PacketType T_OPEN = 'o';
constexpr PacketType T_OPEN_ACK = 'O';

typedef uint32_t PacketOperand;
typedef uint16_t PacketCount;

// initial sequence number
constexpr PacketCount SEQ_BEGIN = 1;

typedef uint16_t PortNum;

constexpr PortNum P_UNKNOWN = 0;
constexpr PortNum P_CONTROL = 1;
constexpr PortNum P_WILDCARD = 0xFFFF;

struct PacketHeader {
  // = =MELH_DATA
  uint32_t melh_data;
  // == MELH_VERS
  uint32_t melh_vers;

  // total size of this packet
  uint16_t totalSize;
  // packet checksum - high 32 bits are zero
  uint16_t packetChecksum;
  // Guid sourceZeroGuid;
  // low 32 bits of source
  Guid sourceGuid;
  // packet checksum - high 32 bits are zero
  // Guid targetZeroGuid;
  // low 32 bits of target
  Guid targetGuid;
  PacketType packetType;
  PacketOperand packetOperand;
  PacketCount sendMax;
  PacketCount sendAck;
  PacketCount recvMax;
  PacketCount recvOoo;
  PortNum srcPort;
  PortNum destPort;
  // trailing zeros
  uint8_t pad[6];

  /** important: object MUST be valid over all of totalSize bytes. */
  bool isValidChecksum() const;
  /** important: object MUST be valid over all of newTotalSize bytes, as they
   * will be zeroed. */
  void clear(uint16_t newTotalSize);
  /** important: object MUST be valid over all of totalSize bytes. */
  void calculateChecksum();

  /**
   * Allocate new empty packet
   * @param dataSize size of data area (header + dataSize)
   */
  static PacketHeader *alloc(uint16_t dataSize);
  static void free(PacketHeader *p);
};

static_assert(sizeof(PacketHeader) == 48,
              "Expect PacketHeader to be exactly 64 bytes");

} // namespace common
} // namespace melh

#endif