#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "Block.h"
#include "HashUtil.h"
#include "RiskEngine.h"
#include "RiskReport.h"
#include "RiskRule.h"
#include "Transaction.h"

struct SubmissionResult {
    bool accepted = false;                  // passed structural + balance validation
    RiskDecision decision = RiskDecision::APPROVED; // meaningful only if accepted
    std::string message;                    // human-readable outcome
    RiskAssessment assessment;              // empty/default if !accepted
};

class Blockchain {
private:
    // Stores blocks in the order they are added.
    std::vector<Block> chain;

    // Stores transactions waiting to be mined.
    std::vector<Transaction> pendingTransactions;

    // Stores transactions awaiting manual review (never mined directly).
    std::vector<Transaction> flaggedTransactions;

    // Stores the confirmed balance of each address.
    std::map<std::string, std::int64_t> balances;

    // Maximum number of transactions allowed in one block.
    std::size_t blockSize;

    // Active risk configuration, evaluation engine, and assessment audit log.
    RiskConfig riskConfig;
    RiskEngine riskEngine;
    std::vector<RiskReport> riskReports;

public:
    // Creates a blockchain and its genesis block.
    explicit Blockchain(const RiskConfig& config = RiskConfig{});

    // Validates, risk-scores, and routes a transaction (APPROVED / FLAGGED / REJECTED).
    SubmissionResult submitTransaction(const Transaction& tx);

    // Adds a transaction only if it is valid and APPROVED by risk monitoring.
    bool addTransaction(const Transaction& transaction);

    // Checks whether a transaction is valid against the current ledger.
    bool isTransactionValid(const Transaction& transaction) const;

    // Mines pending transactions and updates confirmed balances.
    bool minePendingTransactions(std::string* errorMessage = nullptr);

    // Checks block hashes, links, indexes, and transaction integrity.
    bool isChainValid() const;

    // Account management (explicit only; never implicitly creates accounts).
    bool createAccount(const std::string& name,
                       std::int64_t initialBalance,
                       std::string* errorMessage = nullptr);
    bool accountExists(const std::string& name) const;

    // Returns the confirmed balance of an address.
    std::int64_t getBalance(const std::string& address) const;

    // Returns the latest block.
    const Block& getLatestBlock() const;

    // Returns the complete chain without allowing modification.
    const std::vector<Block>& getChain() const;

    // Returns pending transactions without allowing modification.
    const std::vector<Transaction>& getPendingTransactions() const;

    // Flagged transaction review queue and risk monitoring accessors/controls.
    const std::vector<Transaction>& getFlaggedTransactions() const;
    bool approveFlaggedTransaction(const std::string& id, std::string* errorMessage = nullptr);
    bool rejectFlaggedTransaction(const std::string& id, std::string* errorMessage = nullptr);
    const std::vector<RiskReport>& getRiskReports() const;
    void setRiskConfig(const RiskConfig& cfg);
    const RiskConfig& getRiskConfig() const;
    std::size_t getBlockSize() const;

    // Set the initial balances
    void initializeAccount(const std::string& account, long long amount);
};

#endif
