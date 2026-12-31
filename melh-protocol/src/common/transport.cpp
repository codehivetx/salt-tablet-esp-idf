// SPDX-FileCopyrightText: © 2026 Code Hive Tx, LLC
// SPDX-License-Identifier: Apache-2.0
#include "melh/common/melh_transport.hpp"
// Implementation of shared melh transport code.
namespace melh {
    namespace common {

        bool
        Transport::send(const PacketHeader& packet) {
            if (!packet.isValidChecksum()) return false;

            return send(((const uint8_t *)&packet), packet.totalSize);
        }

    }
}