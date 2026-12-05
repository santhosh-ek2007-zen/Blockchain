#include "test_framework.h"
#include "Transaction.h"

#include <cstdint>

int main() {
    // Valid transaction with default timestamp
    Transaction validTx("alice", "bob", 250);
    CHECK(validTx.isValid());
    CHECK_EQ(validTx.getSender(), std::string("alice"));
    CHECK_EQ(validTx.getReceiver(), std::string("bob"));
    CHECK_EQ(validTx.getAmount(), static_cast<std::int64_t>(250));
    CHECK(!validTx.getTransactionId().empty());
    CHECK(validTx.getTimestamp() > 0);

    // Explicit timestamp constructor and stable serialization
    Transaction fixedTx("alice", "bob", 100, 1700000000);
    CHECK(fixedTx.isValid());
    CHECK_EQ(fixedTx.getTimestamp(), static_cast<std::int64_t>(1700000000));
    const std::string s1 = fixedTx.toString();
    const std::string s2 = fixedTx.toString();
    CHECK_EQ(s1, s2);
    CHECK_EQ(s1, fixedTx.getTransactionId() + ":alice:bob:100:1700000000");

    // Empty sender / receiver
    Transaction emptySender("", "bob", 50, 1700000001);
    CHECK(!emptySender.isValid());
    Transaction emptyReceiver("alice", "", 50, 1700000002);
    CHECK(!emptyReceiver.isValid());

    // Self-transfer
    Transaction selfTx("alice", "alice", 50, 1700000003);
    CHECK(!selfTx.isValid());

    // Zero and negative amounts
    Transaction zeroTx("alice", "bob", 0, 1700000004);
    CHECK(!zeroTx.isValid());
    Transaction negTx("alice", "bob", -10, 1700000005);
    CHECK(!negTx.isValid());

    // Distinct IDs
    Transaction txA("alice", "bob", 10, 1700000006);
    Transaction txB("alice", "bob", 10, 1700000006);
    CHECK(txA.getTransactionId() != txB.getTransactionId());

    return testfw::finish();
}
