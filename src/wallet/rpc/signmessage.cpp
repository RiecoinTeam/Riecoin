// Copyright (c) 2011-present The Bitcoin Core developers
// Copyright (c) 2013-present The Riecoin developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <common/signmessage.h>
#include <key_io.h>
#include <rpc/util.h>
#include <wallet/rpc/util.h>
#include <wallet/wallet.h>

#include <univalue.h>

#include <chrono>
#include <cstdint>
#include <string>

namespace wallet {
RPCMethod signmessage()
{
    return RPCMethod{
        "signmessage",
        "Sign a message with the private key of an address.\n"
        "Messages starting with \"Riecoin Code:\" are refused, as they are reserved for generatecode." +
          HELP_REQUIRING_PASSPHRASE,
        {
            {"address", RPCArg::Type::STR, RPCArg::Optional::NO, "The Riecoin address to use for the private key."},
            {"message", RPCArg::Type::STR, RPCArg::Optional::NO, "The message to create a signature of."},
        },
        RPCResult{
            RPCResult::Type::STR, "signature", "The signature of the message encoded in base 64"
        },
        RPCExamples{
            "\nUnlock the wallet for 30 seconds\n"
            + HelpExampleCli("walletpassphrase", "\"mypassphrase\" 30") +
            "\nCreate the signature\n"
            + HelpExampleCli("signmessage", "\"ric1pv3mxn0d5g59n6w6qkxdmavw767wgwqpg499xssqfkjfu5gjt0wjqkffwja\" \"my message\"") +
            "\nVerify the signature\n"
            + HelpExampleCli("verifymessage", "\"ric1pv3mxn0d5g59n6w6qkxdmavw767wgwqpg499xssqfkjfu5gjt0wjqkffwja\" \"signature\" \"my message\"") +
            "\nAs a JSON-RPC call\n"
            + HelpExampleRpc("signmessage", "\"ric1pv3mxn0d5g59n6w6qkxdmavw767wgwqpg499xssqfkjfu5gjt0wjqkffwja\", \"my message\"")
        },
        [](const RPCMethod& self, const JSONRPCRequest& request) -> UniValue
        {
            const std::shared_ptr<const CWallet> pwallet = GetWalletForJSONRPCRequest(request);
            if (!pwallet) return UniValue::VNULL;

            LOCK(pwallet->cs_wallet);

            EnsureWalletIsUnlocked(*pwallet);

            std::string strAddress = request.params[0].get_str();
            std::string strMessage = request.params[1].get_str();

            if (strMessage.starts_with(CODE_MESSAGE_PREFIX)) { // Else a Signed Message Could Be Used as a Code for a Chosen Context and Minute
                throw JSONRPCError(RPC_INVALID_PARAMETER, "Messages starting with \"" + CODE_MESSAGE_PREFIX + "\" are reserved for generatecode");
            }

            CTxDestination dest = DecodeDestination(strAddress);
            if (!IsValidDestination(dest)) {
                throw JSONRPCError(RPC_INVALID_ADDRESS_OR_KEY, "Invalid address");
            }

            std::string signature;
            SigningResult err = pwallet->SignMessage(MessageSignatureFormat::SIMPLE, strMessage, dest, signature);
            if (err == SigningResult::SIGNING_FAILED) {
                throw JSONRPCError(RPC_INVALID_ADDRESS_OR_KEY, SigningResultString(err));
            } else if (err != SigningResult::OK) {
                throw JSONRPCError(RPC_WALLET_ERROR, SigningResultString(err));
            }

            return signature;
        },
    };
}

RPCMethod generatecode()
{
    return RPCMethod{
        "generatecode",
        "Generate an authentication code with an address.\n"
        "A code is a signature of the current time rounded down to the minute, so it expires the next minute.\n"
        "When a context is given, the signed message is \"Riecoin Code:\" + context + \":\" + timestamp, so the code is only valid for\n"
        "this context. signmessage and signmessagewithprivkey refuse such messages, so a code bound to a context cannot be obtained\n"
        "from them for a minute chosen in advance. Without context, only the timestamp is signed (historical behaviour): such a code\n"
        "is accepted by every service during the same minute and can also be produced with signmessage.\n"
        "Services should always require a context made of their own recognizable name followed by a fresh random challenge (for\n"
        "example \"example.org:5f3a9c\") and reject reused codes. Before generating a code, check that the context names the service\n"
        "you are logging in to: a context without the name of the service could have been obtained from another service." +
          HELP_REQUIRING_PASSPHRASE,
        {
            {"address", RPCArg::Type::STR, RPCArg::Optional::NO, "The Riecoin address to use for the code generation."},
            {"context", RPCArg::Type::STR, RPCArg::Default{""}, "The context (service name followed by a server challenge) to bind the code to, as asked by the service. If empty, the code is generated the historical way, without context."},
        },
        RPCResult{
            RPCResult::Type::STR, "signature", "The signature of the message encoded in base 64"
        },
        RPCExamples{
            "\nUnlock the wallet for 30 seconds\n"
            + HelpExampleCli("walletpassphrase", "\"mypassphrase\" 30") +
            "\nCreate the code\n"
            + HelpExampleCli("generatecode", "\"ric1pstellap55ue6keg3ta2qwlxr0h58g66fd7y4ea78hzkj3r4lstrsk4clvn\"") +
            "\nVerify the code\n"
            + HelpExampleCli("verifycode", "\"ric1pstellap55ue6keg3ta2qwlxr0h58g66fd7y4ea78hzkj3r4lstrsk4clvn\" \"signature\"") +
            "\nCreate and verify a code bound to a context\n"
            + HelpExampleCli("generatecode", "\"ric1pstellap55ue6keg3ta2qwlxr0h58g66fd7y4ea78hzkj3r4lstrsk4clvn\" \"MyService\"")
            + HelpExampleCli("verifycode", "\"ric1pstellap55ue6keg3ta2qwlxr0h58g66fd7y4ea78hzkj3r4lstrsk4clvn\" \"signature\" \"MyService\"") +
            "\nAs a JSON-RPC call\n"
            + HelpExampleRpc("generatecode", "\"ric1pstellap55ue6keg3ta2qwlxr0h58g66fd7y4ea78hzkj3r4lstrsk4clvn\", \"MyService\"")
        },
        [](const RPCMethod& self, const JSONRPCRequest& request) -> UniValue
        {
            const std::shared_ptr<const CWallet> pwallet = GetWalletForJSONRPCRequest(request);
            if (!pwallet) return UniValue::VNULL;

            LOCK(pwallet->cs_wallet);

            EnsureWalletIsUnlocked(*pwallet);

            const uint64_t timestamp(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());

            std::string strAddress = request.params[0].get_str();
            std::string strContext = request.params[1].isNull() ? std::string() : request.params[1].get_str();
            std::string strCodeMessage = CodeMessage(strContext, timestamp); // Bare Timestamp if There is No Context

            CTxDestination dest = DecodeDestination(strAddress);
            if (!IsValidDestination(dest)) {
                throw JSONRPCError(RPC_INVALID_ADDRESS_OR_KEY, "Invalid address");
            }

            std::string signature;
            SigningResult err = pwallet->SignMessage(MessageSignatureFormat::SIMPLE, strCodeMessage, dest, signature);
            if (err == SigningResult::SIGNING_FAILED) {
                throw JSONRPCError(RPC_INVALID_ADDRESS_OR_KEY, SigningResultString(err));
            } else if (err != SigningResult::OK) {
                throw JSONRPCError(RPC_WALLET_ERROR, SigningResultString(err));
            }

            return signature;
        },
    };
}
} // namespace wallet
