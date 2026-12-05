#include "test_framework.h"
#include "Blockchain.h"
#include "RiskExceptions.h"
#include "Transaction.h"

#include <limits>
#include <string>

int main() {
    // 1. Genesis & account management
    {
        Blockchain bc;
        CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(1));
        CHECK(bc.isChainValid());
        CHECK_EQ(bc.getLatestBlock().getHash().size(), static_cast<std::size_t>(64));

        // Balance query does not create accounts
        CHECK(!bc.accountExists("nobody"));
        CHECK_EQ(bc.getBalance("nobody"), static_cast<std::int64_t>(0));
        CHECK(!bc.accountExists("nobody"));

        std::string err;
        CHECK(!bc.createAccount("", 100, &err));
        CHECK(!bc.createAccount("neg", -5, &err));
        CHECK(!bc.accountExists("neg"));

        CHECK(bc.createAccount("alice", 500, &err));
        CHECK(bc.accountExists("alice"));
        CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(500));
        CHECK(!bc.createAccount("alice", 999, &err));
        CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(500));

        // Missing sender or receiver fails
        CHECK(!bc.addTransaction(Transaction("alice", "ghost", 10, 1000)));
        CHECK(!bc.accountExists("ghost"));
        CHECK(!bc.addTransaction(Transaction("ghost", "alice", 10, 1001)));
        CHECK(!bc.accountExists("ghost"));
    }

    // 2. Pending outgoing, receiver overflow, block capacity, mining once, tamper detected
    {
        RiskConfig cfg;
        cfg.amountThreshold = 1000000000;
        cfg.velocityMax = 100;
        Blockchain bc(cfg);

        bc.createAccount("alice", 500);
        bc.createAccount("bob", 100);
        bc.createAccount("whale", std::numeric_limits<std::int64_t>::max() - 50);

        // Receiver overflow check
        CHECK(!bc.addTransaction(Transaction("alice", "whale", 51, 1000)));
        CHECK(bc.addTransaction(Transaction("alice", "whale", 50, 1001)));

        // Pending outgoing reduces spendable funds (500 - 50 = 450)
        CHECK(bc.addTransaction(Transaction("alice", "bob", 400, 1002)));
        CHECK(!bc.addTransaction(Transaction("alice", "bob", 51, 1003)));
        CHECK(bc.addTransaction(Transaction("alice", "bob", 50, 1004)));

        // Mine once -> balances applied exactly once
        std::string err;
        CHECK(bc.minePendingTransactions(&err));
        CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(2));
        CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(0));
        CHECK_EQ(bc.getBalance("bob"), static_cast<std::int64_t>(550));
        CHECK_EQ(bc.getBalance("whale"), std::numeric_limits<std::int64_t>::max());
        CHECK(bc.getPendingTransactions().empty());
        CHECK(bc.isChainValid());

        // Failed mine (empty pending) leaves state unchanged
        CHECK(!bc.minePendingTransactions(&err));
        CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(2));
        CHECK_EQ(bc.getBalance("bob"), static_cast<std::int64_t>(550));

        // Block capacity (10 txs max)
        for (int i = 0; i < 10; ++i) {
            CHECK(bc.addTransaction(Transaction("bob", "alice", 10, 2000 + i)));
        }
        CHECK_EQ(bc.getPendingTransactions().size(), static_cast<std::size_t>(10));
        CHECK(!bc.addTransaction(Transaction("bob", "alice", 10, 2010)));

        // Tamper detected on isolated copy
        Block tampered = bc.getLatestBlock();
        tampered.addTransaction(Transaction("bob", "alice", 1, 2020));
        CHECK(tampered.getHash() != bc.getLatestBlock().getHash());
    }

    // 3. Risk monitoring integration: flagged items NEVER mined, review queue approve/reject, fund recheck
    {
        Blockchain bc; // default RiskConfig: amountThreshold=1000 (+30), velocityMax=3 (+30), flag=20, reject=60
        bc.createAccount("alice", 500);
        bc.createAccount("bob", 500);
        bc.createAccount("carol", 5000);
        bc.createAccount("mallory", 0);

        // Approved small transfer
        SubmissionResult r1 = bc.submitTransaction(Transaction("alice", "bob", 100, 1000));
        CHECK(r1.accepted);
        CHECK(r1.decision == RiskDecision::APPROVED);
        CHECK_EQ(bc.getPendingTransactions().size(), static_cast<std::size_t>(1));
        CHECK(bc.getFlaggedTransactions().empty());

        // Flagged high-amount transfer (carol -> bob, 1500 > 1000 => score 30 -> FLAGGED)
        Transaction flaggedTx("carol", "bob", 1500, 1010);
        SubmissionResult r2 = bc.submitTransaction(flaggedTx);
        CHECK(r2.accepted);
        CHECK(r2.decision == RiskDecision::FLAGGED);
        CHECK_EQ(bc.getFlaggedTransactions().size(), static_cast<std::size_t>(1));
        CHECK_EQ(bc.getPendingTransactions().size(), static_cast<std::size_t>(1));

        // Mine: ONLY the approved tx is mined; flagged tx stays in flagged queue and is NOT mined
        CHECK(bc.minePendingTransactions());
        CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(2));
        CHECK_EQ(bc.getLatestBlock().getTransactions().size(), static_cast<std::size_t>(1));
        CHECK_EQ(bc.getBalance("alice"), static_cast<std::int64_t>(400));
        CHECK_EQ(bc.getBalance("bob"), static_cast<std::int64_t>(600));
        CHECK_EQ(bc.getBalance("carol"), static_cast<std::int64_t>(5000));
        CHECK_EQ(bc.getFlaggedTransactions().size(), static_cast<std::size_t>(1));

        // Attempting to mine when only flagged items exist fails and mines nothing
        std::string mineErr;
        CHECK(!bc.minePendingTransactions(&mineErr));
        CHECK_EQ(bc.getChain().size(), static_cast<std::size_t>(2));
        CHECK_EQ(bc.getFlaggedTransactions().size(), static_cast<std::size_t>(1));

        // Unknown ID returns false for approve and reject
        std::string revErr;
        CHECK(!bc.approveFlaggedTransaction("nonexistent_id", &revErr));
        CHECK(!revErr.empty());
        CHECK(!bc.rejectFlaggedTransaction("nonexistent_id", &revErr));
        CHECK(!revErr.empty());

        // Approve moves flagged to pending (human override; does not re-run risk scoring)
        CHECK(bc.approveFlaggedTransaction(flaggedTx.getTransactionId(), &revErr));
        CHECK(bc.getFlaggedTransactions().empty());
        CHECK_EQ(bc.getPendingTransactions().size(), static_cast<std::size_t>(1));

        // Mine approved tx -> carol balance decreases
        CHECK(bc.minePendingTransactions());
        CHECK_EQ(bc.getBalance("carol"), static_cast<std::int64_t>(3500));
        CHECK_EQ(bc.getBalance("bob"), static_cast<std::int64_t>(2100));

        // Funds are NOT reserved while sitting in flagged queue -> test approve recheck failure
        Transaction txLargeA("alice", "bob", 350, 2000);
        // Set amountThreshold=300 so 350 is flagged
        RiskConfig cfg = bc.getRiskConfig();
        cfg.amountThreshold = 300;
        bc.setRiskConfig(cfg);

        SubmissionResult rFlagA = bc.submitTransaction(txLargeA);
        CHECK(rFlagA.accepted);
        CHECK(rFlagA.decision == RiskDecision::FLAGGED);
        CHECK_EQ(bc.getFlaggedTransactions().size(), static_cast<std::size_t>(1));

        // Meanwhile alice spends 300 (approved because <= 300 and flagged funds weren't reserved)
        SubmissionResult rSmallA = bc.submitTransaction(Transaction("alice", "bob", 300, 2005));
        CHECK(rSmallA.accepted);
        CHECK(rSmallA.decision == RiskDecision::APPROVED);

        // Now alice only has 400 - 300 = 100 spendable; approving 350 MUST fail and stay queued
        CHECK(!bc.approveFlaggedTransaction(txLargeA.getTransactionId(), &revErr));
        CHECK(!revErr.empty());
        CHECK_EQ(bc.getFlaggedTransactions().size(), static_cast<std::size_t>(1));

        // Reject removes it cleanly
        CHECK(bc.rejectFlaggedTransaction(txLargeA.getTransactionId(), &revErr));
        CHECK(bc.getFlaggedTransactions().empty());

        // Watchlisted receiver -> REJECTED (stored nowhere in queues, logged in riskReports)
        cfg.watchlist.insert("mallory");
        bc.setRiskConfig(cfg);
        const std::size_t reportsBefore = bc.getRiskReports().size();
        SubmissionResult rReject = bc.submitTransaction(Transaction("carol", "mallory", 50, 2010));
        CHECK(rReject.accepted);
        CHECK(rReject.decision == RiskDecision::REJECTED);
        CHECK(bc.getFlaggedTransactions().empty());
        CHECK_EQ(bc.getRiskReports().size(), reportsBefore + 1);
        CHECK_EQ(bc.getPendingTransactions().size(), static_cast<std::size_t>(1)); // only rSmallA

        // Rejected submissions are NOT counted toward velocity history
        cfg.watchlist.clear();
        cfg.amountThreshold = 1000;
        cfg.velocityMax = 3;
        bc.setRiskConfig(cfg);
        // carol had 1 committed (flaggedTx) at t=1010; rejected tx at t=2010 must not count.
        // Submit 2 approved txs at t=2020, 2021 (within 300s of 2010): if rejected counted, 3rd would trigger.
        CHECK(bc.submitTransaction(Transaction("carol", "bob", 10, 2020)).decision == RiskDecision::APPROVED);
        CHECK(bc.submitTransaction(Transaction("carol", "bob", 10, 2021)).decision == RiskDecision::APPROVED);
        CHECK(bc.submitTransaction(Transaction("carol", "bob", 10, 2022)).decision == RiskDecision::APPROVED);
        // 4th in window triggers velocity -> FLAGGED
        CHECK(bc.submitTransaction(Transaction("carol", "bob", 10, 2023)).decision == RiskDecision::FLAGGED);

        // Invalid setRiskConfig preserves active config
        RiskConfig badCfg = bc.getRiskConfig();
        badCfg.flagThreshold = 90;
        badCfg.rejectThreshold = 60;
        CHECK_THROWS(bc.setRiskConfig(badCfg), InvalidRiskConfiguration);
        CHECK_EQ(bc.getRiskConfig().flagThreshold, 20);
        CHECK_EQ(bc.getRiskConfig().rejectThreshold, 60);
    }

    return testfw::finish();
}
