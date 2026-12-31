// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Shared declarations for the melh client and server.

#ifndef MELH_COMMON_HPP
#define MELH_COMMON_HPP

#include <stdint.h>

namespace melh {

namespace common {

// these identify a melh packet
constexpr uint32_t MELH_DATA = 0xCA1F4812; // LE

// These identify version 1.0.0.0
constexpr uint32_t MELH_VERS = 0x00000001;

typedef uint32_t Maddr;

constexpr Maddr ZERO_MADDR = 0x00000000;
constexpr Maddr SOURCE_MADDR = 0x00000011;
constexpr Maddr CLIENT_MADDR = 0x000000CC;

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
typedef uint32_t PacketCount;

// initial sequence number
constexpr PacketCount SEQ_BEGIN = 1;

typedef uint16_t PortNum;

constexpr PortNum P_UNKNOWN = 0;
constexpr PortNum P_CONTROL = 1;
constexpr PortNum P_WILDCARD = 0xFFFF;

struct PacketHeader {
  // +00
  // MELH_DATA
  uint32_t melh_data;
  // MELH_VERS
  uint32_t melh_vers;

  // total size of this packet
  uint32_t totalSize;
  // packet checksum
  uint32_t packetChecksum;

  // +10
  // source machine addr
  Maddr sourceMaddr;
  // target machine addr
  Maddr targetMaddr;
  // optional operand
  PacketOperand packetOperand;
  // the max sequence we've sent
  PacketCount sendMax;
  // +20
  // highest ack'ed sequence
  PacketCount sendAck;
  // highest in-order received sequence
  PacketCount recvMax;
  // highest out of order received sequence
  PacketCount recvOoo;
  // sequence number
  PacketCount seqNum;
  // +30
  // port number of source, or 1 for control
  PortNum srcPort;
  // port number of dst, or 1 for control
  PortNum destPort;
  // 0 if all OK
  uint32_t err;
  // type of this packet
  PacketType packetType;
  // trailing zeros
  uint8_t pad[7];

  /** important: object MUST be valid over all of totalSize bytes. */
  bool isValidChecksum() const;
  /** important: object MUST be valid over all of newTotalSize bytes, as they
   * will be zeroed. */
  void clear(uint32_t newTotalSize);
  /** important: object MUST be valid over all of totalSize bytes. */
  void calculateChecksum();

  /**
   * Allocate new empty packet
   * @param dataSize size of data area (header + dataSize)
   */
  static PacketHeader *alloc(uint32_t dataSize);
  static void free(PacketHeader *p);
};

static_assert(sizeof(PacketHeader) == 64,
              "Expect PacketHeader to be exactly 64 bytes");

} // namespace common
} // namespace melh

#endif