#!/usr/bin/env python3
# Copyright (c) 2016-present The Bitcoin Core developers
# Copyright (c) 2013-present The Riecoin developers
# Distributed under the MIT software license, see the accompanying
# file COPYING or http://www.opensource.org/licenses/mit-license.php.
"""Test Wallet commands for signing and verifying messages."""

import time

from test_framework.segwit_addr import encode_segwit_address
from test_framework.test_framework import BitcoinTestFramework
from test_framework.util import (
    assert_equal,
    assert_raises_rpc_error,
)

class SignMessagesWithAddressTest(BitcoinTestFramework):
    def set_test_params(self):
        self.setup_clean_chain = True
        self.num_nodes = 1

    def skip_test_if_missing_module(self):
        self.skip_if_no_wallet()

    def code_message(self, context=""):
        """Message signed by generatecode for the current minute."""
        timestamp = int(time.time())
        timestamp -= timestamp % 60
        return f"Riecoin Code:{context}:{timestamp}" if context else str(timestamp)

    def test_codes(self):
        node = self.nodes[0]
        address = node.getnewaddress()
        other_address = node.getnewaddress()
        # Codes depend on the current minute (system clock, not mockable): try again if a minute boundary was crossed
        for _ in range(3):
            minute = int(time.time()) // 60
            results = []

            self.log.info('test codes without context (historical behaviour: the bare timestamp is signed)')
            code = node.generatecode(address)
            results.append((node.verifycode(address, code), True))
            results.append((node.verifycode(address, code, ""), True))
            results.append((node.verifymessage(address, code, self.code_message()), True))
            results.append((node.verifycode(other_address, code), False))
            results.append((node.verifycode(address, code, "Pool A"), False))

            self.log.info('test codes bound to a context')
            code_a = node.generatecode(address, "Pool A")
            results.append((node.verifycode(address, code_a, "Pool A"), True))
            results.append((node.verifycode(address=address, code=code_a, context="Pool A"), True))
            results.append((node.verifymessage(address, code_a, self.code_message("Pool A")), True))
            results.append((node.verifycode(address, code_a, "Pool B"), False))
            results.append((node.verifycode(address, code_a), False))
            results.append((node.verifycode(other_address, code_a, "Pool A"), False))

            self.log.info('test that a signed timestamp cannot be used as a code bound to a context')
            signed_timestamp = node.signmessage(address, self.code_message())
            results.append((node.verifycode(address, signed_timestamp, "Pool A"), False))

            if int(time.time()) // 60 != minute:
                continue
            for result, expected in results:
                assert_equal(result, expected)
            break
        else:
            raise AssertionError("Could not test the codes within a single minute")

        self.log.info('test that signmessage refuses messages reserved for codes bound to a context')
        assert_raises_rpc_error(-8, "are reserved for generatecode", node.signmessage, address, self.code_message("Pool A"))
        assert_raises_rpc_error(-8, "are reserved for generatecode", node.signmessage, address, "Riecoin Code:")
        node.signmessage(address, " Riecoin Code:Pool A:0") # Only the exact prefix is reserved

        self.log.info('test that anyone can spend addresses never verify')
        empty_witness = "AA=="
        anchor_address = encode_segwit_address("rric", 1, bytes.fromhex("4e73"))
        unknown_witness_address = encode_segwit_address("rric", 2, bytes(range(32)))
        for keyless_address in [anchor_address, unknown_witness_address]:
            assert node.validateaddress(keyless_address)["isvalid"]
            assert_raises_rpc_error(-3, "Address does not refer to key", node.verifymessage, keyless_address, empty_witness, "Anyone can sign this")
            assert_raises_rpc_error(-3, "Address does not refer to key", node.verifycode, keyless_address, empty_witness)
            assert_raises_rpc_error(-3, "Address does not refer to key", node.verifycode, keyless_address, empty_witness, "Pool A")

        self.log.info('test code parameter validity and error codes')
        assert_raises_rpc_error(-5, "Invalid address", node.generatecode, "invalid_addr")
        assert_raises_rpc_error(-5, "Invalid address", node.generatecode, "invalid_addr", "Pool A")
        assert_raises_rpc_error(-1, "generatecode", node.generatecode, address, "Pool A", "dummy")
        assert_raises_rpc_error(-1, "verifycode", node.verifycode, address, empty_witness, "Pool A", "dummy")

    def run_test(self):
        self.test_codes()

        message = 'This is just a test message'

        self.log.info('test signing with an address with wallet')
        address = self.nodes[0].getnewaddress()
        signature = self.nodes[0].signmessage(address, message)
        assert self.nodes[0].verifymessage(address, signature, message)

        self.log.info('test verifying with another address should not work')
        other_address = self.nodes[0].getnewaddress()
        other_signature = self.nodes[0].signmessage(other_address, message)
        assert not self.nodes[0].verifymessage(other_address, signature, message)
        assert not self.nodes[0].verifymessage(address, other_signature, message)

        self.log.info('test parameter validity and error codes')
        # signmessage has two required parameters
        for num_params in [0, 1, 3, 4, 5]:
            param_list = ["dummy"]*num_params
            assert_raises_rpc_error(-1, "signmessage", self.nodes[0].signmessage, *param_list)
        # invalid key or address provided
        assert_raises_rpc_error(-5, "Invalid address", self.nodes[0].signmessage, "invalid_addr", message)


if __name__ == '__main__':
    SignMessagesWithAddressTest(__file__).main()
