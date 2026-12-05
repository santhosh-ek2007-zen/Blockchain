#include "test_framework.h"
#include "Transaction.h"
#include "TransactionUtils.h"

#include <vector>

int main() {
    std::vector<Transaction> empty;
    auto emptyRes = filterRecords(empty, [](const Transaction&) { return true; });
    CHECK(emptyRes.empty());

    std::vector<Transaction> txs = {
        Transaction("alice", "bob", 100, 1000),
        Transaction("bob", "carol", 2500, 1010),
        Transaction("alice", "dave", 1500, 1020),
        Transaction("carol", "alice", 50, 1030)
    };

    // No match
    auto noMatch = filterRecords(txs, [](const Transaction& tx) {
        return tx.getSender() == "nobody";
    });
    CHECK(noMatch.empty());

    // All match
    auto allMatch = filterRecords(txs, [](const Transaction& tx) {
        return tx.getAmount() > 0;
    });
    CHECK_EQ(allMatch.size(), static_cast<std::size_t>(4));

    // Filter by sender
    auto byAlice = filterRecords(txs, [](const Transaction& tx) {
        return tx.getSender() == "alice";
    });
    CHECK_EQ(byAlice.size(), static_cast<std::size_t>(2));
    CHECK_EQ(byAlice[0].getReceiver(), std::string("bob"));
    CHECK_EQ(byAlice[1].getReceiver(), std::string("dave"));

    // High-value filter (> 1000)
    auto highValue = filterRecords(txs, [](const Transaction& tx) {
        return tx.getAmount() > 1000;
    });
    CHECK_EQ(highValue.size(), static_cast<std::size_t>(2));
    CHECK_EQ(highValue[0].getAmount(), static_cast<std::int64_t>(2500));
    CHECK_EQ(highValue[1].getAmount(), static_cast<std::int64_t>(1500));

    return testfw::finish();
}
