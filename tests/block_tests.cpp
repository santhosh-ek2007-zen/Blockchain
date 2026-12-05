#include "test_framework.h"
#include "Block.h"
#include "HashUtil.h"
#include "Transaction.h"

#include <sstream>
#include <string>
#include <vector>

namespace {

std::string sha256Of(const std::string& input) {
    HashUtil hasher;
    std::string out;
    std::string err;
    CHECK(hasher.sha256(input, out, err));
    CHECK(err.empty());
    return out;
}

} // namespace

int main() {
    // Known NIST SHA-256 test vectors
    CHECK_EQ(
        sha256Of("abc"),
        std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
    );
    CHECK_EQ(
        sha256Of(""),
        std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855")
    );

    // Genesis / empty block
    Block genesis(0, {}, "0");
    CHECK_EQ(genesis.getIndex(), static_cast<std::size_t>(0));
    CHECK_EQ(genesis.getPreviousHash(), std::string("0"));
    CHECK(genesis.getTransactions().empty());
    CHECK_EQ(genesis.getHash().size(), static_cast<std::size_t>(64));

    std::ostringstream genesisCanonical;
    genesisCanonical << genesis.getIndex() << "|"
                     << genesis.getTimestamp() << "|"
                     << genesis.getPreviousHash() << "|"
                     << 0 << "|";
    CHECK_EQ(genesis.getHash(), sha256Of(genesisCanonical.str()));
    CHECK_EQ(genesis.getHash(), genesis.calculateHash());

    // Block with transactions: hash matches canonical SHA-256
    Transaction tx1("alice", "bob", 40, 1700000100);
    Transaction tx2("bob", "carol", 15, 1700000200);

    Block block1(1, {tx1, tx2}, genesis.getHash());
    CHECK_EQ(block1.getPreviousHash(), genesis.getHash());
    CHECK_EQ(block1.getTransactions().size(), static_cast<std::size_t>(2));

    std::ostringstream block1Canonical;
    block1Canonical << block1.getIndex() << "|"
                    << block1.getTimestamp() << "|"
                    << block1.getPreviousHash() << "|"
                    << 2 << "|"
                    << tx1.toString() << "|"
                    << tx2.toString() << "|";
    CHECK_EQ(block1.getHash(), sha256Of(block1Canonical.str()));

    // Ordering affects hash
    Block reordered(1, {tx2, tx1}, genesis.getHash());
    CHECK(reordered.getHash() != block1.getHash());

    // Changing/adding a transaction changes the hash
    Block tampered = block1;
    const std::string originalHash = tampered.getHash();
    tampered.addTransaction(Transaction("carol", "dave", 5, 1700000300));
    CHECK(tampered.getHash() != originalHash);
    CHECK_EQ(tampered.getHash(), tampered.calculateHash());

    return testfw::finish();
}
