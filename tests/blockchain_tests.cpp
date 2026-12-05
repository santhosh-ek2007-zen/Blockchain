#include "test_framework.h"
#include "Blockchain.h"
#include "Transaction.h"

#include <limits>
#include <string>

int main() {
    Blockchain bc;
    CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(1));
    CHECK(bc.isChainValid());
    CHECK_EQ(bc.getLatestBlock().getHash().size(), static_cast<std::size_t>(64));

    // Balance query on missing account returns 0 and does NOT create account
    CHECK(!bc.accountExists("nobody"));
    CHECK_EQ(bc.getBalance("nobody"), static_cast<std::int64_t>(0));
    CHECK(!bc.accountExists("nobody"));

    // createAccount validation
    std::string err;
    CHECK(!bc.createAccount("", 100, &err));
    CHECK(!err.empty());
    CHECK(!bc.createAccount("neg", -1, &err));
    CHECK(!bc.accountExists("neg"));

    CHECK(bc.createAccount("alice", 500, &err));
    CHECK(bc.accountExists("alice"));
    CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(500));

    // Duplicate account rejected
    CHECK(!bc.createAccount("alice", 999, &err));
    CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(500));

    // Transfer to or from missing account fails
    Transaction toMissing("alice", "ghost", 10, 1700000000);
    CHECK(!bc.addTransaction(toMissing));
    CHECK(!bc.accountExists("ghost"));

    Transaction fromMissing("ghost", "alice", 10, 1700000001);
    CHECK(!bc.addTransaction(fromMissing));

    // Create bob and test valid/invalid transfers & pending outgoing
    CHECK(bc.createAccount("bob", 100, &err));
    CHECK(bc.addTransaction(Transaction("alice", "bob", 300, 1700000010)));
    CHECK(bc.addTransaction(Transaction("alice", "bob", 200, 1700000020)));
    // Exceeds spendable after pending outgoing
    CHECK(!bc.addTransaction(Transaction("alice", "bob", 1, 1700000030)));

    // Mining applies balances once and links with SHA-256
    CHECK(bc.minePendingTransactions(&err));
    CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(2));
    CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(0));
    CHECK_EQ(bc.getBalance("bob"), static_cast<std::int64_t>(600));
    CHECK(bc.getPendingTransactions().empty());
    CHECK(bc.isChainValid());

    // Tamper detection on block copy
    Block copy = bc.getLatestBlock();
    copy.addTransaction(Transaction("bob", "alice", 1, 1700000040));
    CHECK(copy.getHash() != bc.getLatestBlock().getHash());

    return testfw::finish();
}
