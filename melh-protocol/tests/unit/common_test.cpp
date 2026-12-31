// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0

// Unit tests for the melh common library.

#include "melh/common/melh_common.hpp"
using namespace melh::common;

#include <gtest/gtest.h>

TEST(MelhCommon, AllocTest) {
  {
    PacketHeader *p = PacketHeader::alloc(0);
    ASSERT_NE(p, nullptr);
    ASSERT_TRUE(p->isValidChecksum());
    p->packetChecksum++; // "twiddle" the checksum
    ASSERT_FALSE(p->isValidChecksum());
    PacketHeader::free(p);
  }
  {
    PacketHeader *p = PacketHeader::alloc(1);
    ASSERT_NE(p, nullptr);
    ASSERT_TRUE(p->isValidChecksum());
    p->melh_vers++; // "twiddle" the version
    ASSERT_FALSE(p->isValidChecksum());
    PacketHeader::free(p);
  }
  {
    PacketHeader *p = PacketHeader::alloc(1);
    ASSERT_NE(p, nullptr);
    ASSERT_TRUE(p->isValidChecksum());
    p->melh_data++; // "twiddle" the data marker
    ASSERT_FALSE(p->isValidChecksum());
    PacketHeader::free(p);
  }
  {
    // too big for uint32_t totalSize -> wraparound, will fail to alloc
    ASSERT_EQ(PacketHeader::alloc(0xFFFFFFC0), nullptr);
  }
}