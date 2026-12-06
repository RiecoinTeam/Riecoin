// Copyright (c) 2012-present The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_NODE_PROTOCOL_VERSION_H
#define BITCOIN_NODE_PROTOCOL_VERSION_H

#include <clientversion.h>

/**
 * network protocol versioning
 */

inline constexpr int PROTOCOL_VERSION = CLIENT_VERSION;

//! initial proto version, to be increased after version/verack negotiation
inline constexpr int INIT_PROTO_VERSION = 209;

//! disconnect from peers older than this proto version
inline constexpr int MIN_PEER_PROTO_VERSION = 70016;

//! "wtxidrelay" message type for wtxid-based relay starts with this version.
//! All supported peers have it; only kept as the fixed version advertised by private broadcast connections.
inline constexpr int WTXID_RELAY_VERSION = 70016;

//! "feature" message type for feature negotiation (BIP434) starts with this version.
//! Riecoin uses the client version as protocol version: older Riecoin nodes advertise versions
//! greater than Bitcoin's 70017 without supporting it, so this is the first client version with support.
inline constexpr int FEATURE_VERSION = 260601;

#endif // BITCOIN_NODE_PROTOCOL_VERSION_H
