#include "../include/Blockchain.h"
#include "../include/RiskContext.h"
#include <algorithm>
#include <exception>
#include <limits>
#include <map>
#include <string>
#include <utility>
#include <vector>


static void setErrorMessage(
    std::string* errorMessage,
    const std::string& message
) {
    if (errorMessage != nullptr) {
        *errorMessage = message;
    }
}
static std::string joinTriggeredReasons(
    const RiskAssessment& assessment
) {
    std::string joined;
    for (std::size_t i = 0; i < assessment.ruleResults.size(); i++) {
        const RuleResult& result = assessment.ruleResults[i];
        if (result.triggered) {
            if (!joined.empty()) {
                joined += "; ";
            }
            joined += result.ruleName + ": " + result.reason;
        }
    }
    return joined;
}
// Creates the blockchain and adds the genesis block.
Blockchain::Blockchain(const RiskConfig& config)
    : blockSize(10), riskConfig(config), riskEngine(config) {
    // The genesis block has index 0 and no transactions.
    std::vector<Transaction> genesisTransactions;

    // The genesis block has no previous block, so its previous hash is "0".
    Block genesisBlock(0, genesisTransactions, "0");

    // Store the genesis block as the first block in the chain.
    chain.push_back(genesisBlock);
}

// Checks whether a transaction is valid before accepting it.
bool Blockchain::isTransactionValid(const Transaction& transaction) const {
    // Read the transaction details.
    const std::string sender = transaction.getSender();
    const std::string receiver = transaction.getReceiver();
    const std::int64_t amount = transaction.getAmount();

    // Addresses must not be empty.
    if (sender.empty() || receiver.empty()) {
        return false;
    }

    // An account cannot transfer money to itself.
    if (sender == receiver) {
        return false;
    }

    // The transfer amount must be positive.
    if (amount <= 0) {
        return false;
    }

    // Find the sender's confirmed balance (sender must already exist).
    auto senderIt = balances.find(sender);
    if (senderIt == balances.end()) {
        return false;
    }

    const std::int64_t senderBalance = senderIt->second;

    // A negative balance indicates an invalid ledger state.
    if (senderBalance < 0) {
        return false;
    }

    // Calculate how much the sender has already committed
    // to transactions that are still waiting to be mined.
    std::int64_t pendingOutgoing = 0;

    for (const Transaction& pending : pendingTransactions) {
        if (pending.getSender() == sender) {
            const std::int64_t pendingAmount = pending.getAmount();

            // Pending outgoing transactions must be positive.
            if (pendingAmount <= 0) {
                return false;
            }

            // Check for overflow before adding the amount.
            if (pendingOutgoing >
                std::numeric_limits<std::int64_t>::max() - pendingAmount) {
                return false;
            }

            pendingOutgoing += pendingAmount;
        }
    }

    // Pending transfers must not exceed the sender's balance.
    if (pendingOutgoing > senderBalance) {
        return false;
    }

    // Calculate the balance that remains available to spend.
    const std::int64_t availableBalance =
        senderBalance - pendingOutgoing;

    // Reject a transfer that exceeds the available balance.
    if (amount > availableBalance) {
        return false;
    }

    // Find the receiver's confirmed balance (receiver must already exist).
    auto receiverIt = balances.find(receiver);
    if (receiverIt == balances.end()) {
        return false;
    }

    const std::int64_t receiverBalance = receiverIt->second;

    // A negative receiver balance indicates an invalid ledger state.
    if (receiverBalance < 0) {
        return false;
    }

    // Calculate the receiver's pending incoming transactions.
    std::int64_t pendingIncoming = 0;

    for (const Transaction& pending : pendingTransactions) {
        if (pending.getReceiver() == receiver) {
            const std::int64_t pendingAmount = pending.getAmount();

            // Incoming pending transactions must also be positive.
            if (pendingAmount <= 0) {
                return false;
            }

            // Prevent overflow while calculating pending incoming funds.
            if (pendingIncoming >
                std::numeric_limits<std::int64_t>::max() - pendingAmount) {
                return false;
            }

            pendingIncoming += pendingAmount;
        }
    }

    const std::int64_t maximum =
        std::numeric_limits<std::int64_t>::max();

    // Make sure the receiver's projected balance does not overflow.
    if (pendingIncoming > maximum - receiverBalance) {
        return false;
    }

    const std::int64_t projectedReceiverBalance =
        receiverBalance + pendingIncoming;

    // Check whether this new transfer would overflow the receiver's balance.
    if (amount > maximum - projectedReceiverBalance) {
        return false;
    }

    // All validation checks passed.
    return true;
}

// Validates, risk-scores, and routes a transaction.
SubmissionResult Blockchain::submitTransaction(const Transaction& tx) {
    SubmissionResult result;

    if (!tx.isValid()) {
        result.accepted = false;
        result.decision = RiskDecision::REJECTED;
        result.message = "Transaction failed basic validation (check sender, receiver, and positive amount).";
        return result;
    }

    if (!accountExists(tx.getSender())) {
        result.accepted = false;
        result.decision = RiskDecision::REJECTED;
        result.message = "Sender account '" + tx.getSender() + "' does not exist.";
        return result;
    }

    if (!accountExists(tx.getReceiver())) {
        result.accepted = false;
        result.decision = RiskDecision::REJECTED;
        result.message = "Receiver account '" + tx.getReceiver() + "' does not exist.";
        return result;
    }

    if (!isTransactionValid(tx)) {
        result.accepted = false;
        result.decision = RiskDecision::REJECTED;
        result.message = "Transaction rejected by ledger balance or overflow validation.";
        return result;
    }

    // Build read-only history snapshot: committed + pending + flagged (excludes rejected).
    std::vector<Transaction> history;
    for (const Block& block : chain) {
        const std::vector<Transaction>& blockTxs = block.getTransactions();
        history.insert(history.end(), blockTxs.begin(), blockTxs.end());
    }
    history.insert(history.end(), pendingTransactions.begin(), pendingTransactions.end());
    history.insert(history.end(), flaggedTransactions.begin(), flaggedTransactions.end());

    RiskContext context{history, tx.getTimestamp()};

    RiskAssessment assessment;
    try {
        assessment = riskEngine.evaluate(tx, context);
    } catch (const std::exception& e) {
        result.accepted = false;
        result.decision = RiskDecision::REJECTED;
        result.message = std::string("Risk evaluation failed: ") + e.what();
        return result;
    }

    if (assessment.decision == RiskDecision::APPROVED) {
        if (blockSize == 0 || pendingTransactions.size() >= blockSize) {
            result.accepted = false;
            result.decision = RiskDecision::REJECTED;
            result.message = "Pending transaction pool is at block capacity (" +
                             std::to_string(blockSize) + "). Mine pending transactions first.";
            return result;
        }
    }

    // Strong guarantee: all checks and evaluation succeeded; now record report and route.
    riskReports.emplace_back(tx.getTransactionId(), assessment);

    result.accepted = true;
    result.decision = assessment.decision;
    result.assessment = assessment;

    const std::string reasons = joinTriggeredReasons(assessment);
    switch (assessment.decision) {
        case RiskDecision::APPROVED:
            pendingTransactions.push_back(tx);
            result.message = "Transaction approved and added to pending pool (risk score: " +
                             std::to_string(assessment.totalScore) + ").";
            break;

        case RiskDecision::FLAGGED:
            flaggedTransactions.push_back(tx);
            result.message = "Transaction flagged for review (risk score: " +
                             std::to_string(assessment.totalScore) + ").";
            if (!reasons.empty()) {
                result.message += " Reasons: " + reasons;
            }
            break;

        case RiskDecision::REJECTED:
            result.message = "Transaction rejected by risk rules (risk score: " +
                             std::to_string(assessment.totalScore) + ").";
            if (!reasons.empty()) {
                result.message += " Reasons: " + reasons;
            }
            break;
    }

    return result;
}

// Adds a valid transaction to the pending transaction list only if APPROVED.
bool Blockchain::addTransaction(const Transaction& transaction) {
    const SubmissionResult res = submitTransaction(transaction);
    return res.accepted && res.decision == RiskDecision::APPROVED;
}

// Creates a block from the pending transactions and updates the ledger.
bool Blockchain::minePendingTransactions(std::string* errorMessage) {
    // The chain must contain a genesis block.
    if (chain.empty()) {
        setErrorMessage(errorMessage, "Blockchain has no genesis block.");
        return false;
    }

    // There is nothing to mine if no transactions are pending.
    if (pendingTransactions.empty()) {
        setErrorMessage(errorMessage, "No pending transactions to mine.");
        return false;
    }

    // Ensure the pending transaction count fits in one block.
    if (pendingTransactions.size() > blockSize) {
        setErrorMessage(errorMessage, "Pending transactions exceed block capacity.");
        return false;
    }

    // Work on a copy so failed validation does not partially
    // update the actual account balances.
    std::map<std::string, std::int64_t> updatedBalances = balances;

    const std::int64_t maximum =
        std::numeric_limits<std::int64_t>::max();

    // Validate and apply each transaction to the temporary ledger.
    for (const Transaction& transaction : pendingTransactions) {
        const std::string sender = transaction.getSender();
        const std::string receiver = transaction.getReceiver();
        const std::int64_t amount = transaction.getAmount();

        // Recheck basic transaction conditions before committing.
        if (sender.empty() || receiver.empty()) {
            setErrorMessage(errorMessage, "Invalid transaction: empty sender or receiver.");
            return false;
        }

        if (sender == receiver || amount <= 0) {
            setErrorMessage(errorMessage, "Invalid transaction: self-transfer or non-positive amount.");
            return false;
        }

        // Find the sender's balance in the temporary ledger.
        auto senderIt = updatedBalances.find(sender);

        // The sender must exist and have sufficient confirmed funds.
        if (senderIt == updatedBalances.end()) {
            setErrorMessage(errorMessage, "Sender account '" + sender + "' does not exist.");
            return false;
        }

        if (senderIt->second < amount) {
            setErrorMessage(errorMessage, "Insufficient funds for sender '" + sender + "'.");
            return false;
        }

        // Find the receiver's balance (receiver must already exist).
        auto receiverIt = updatedBalances.find(receiver);
        if (receiverIt == updatedBalances.end()) {
            setErrorMessage(errorMessage, "Receiver account '" + receiver + "' does not exist.");
            return false;
        }

        const std::int64_t receiverBalance = receiverIt->second;

        // Do not allow negative balances or integer overflow.
        if (receiverBalance < 0) {
            setErrorMessage(errorMessage, "Invalid negative balance for receiver '" + receiver + "'.");
            return false;
        }

        if (amount > maximum - receiverBalance) {
            setErrorMessage(errorMessage, "Receiver balance overflow for '" + receiver + "'.");
            return false;
        }

        // Apply the transfer to the temporary ledger.
        senderIt->second -= amount;
        receiverIt->second += amount;
    }

    // Get the last block to link the new block to it.
    const Block& latestBlock = chain.back();

    // Prevent the block index from overflowing.
    if (latestBlock.getIndex() ==
        std::numeric_limits<std::size_t>::max()) {
        setErrorMessage(errorMessage, "Block index overflow.");
        return false;
    }

    // Create the new block with the pending transactions (computes SHA-256 hash).
    // If hash computation fails, chain, balances, and pendingTransactions remain untouched.
    try {
        Block newBlock(
            latestBlock.getIndex() + 1,
            pendingTransactions,
            latestBlock.getHash()
        );

        // Append the block before changing the actual ledger.
        chain.push_back(std::move(newBlock));
    } catch (const HashComputationError& e) {
        setErrorMessage(errorMessage, std::string("Block hash computation failed: ") + e.what());
        return false;
    }

    // Commit the updated ledger.
    balances.swap(updatedBalances);

    // Remove transactions that have now been committed.
    pendingTransactions.clear();

    return true;
}

// Checks the hashes, links, indexes, and basic chain structure.
bool Blockchain::isChainValid() const {
    // A valid blockchain must contain at least its genesis block.
    if (chain.empty()) {
        return false;
    }

    // The first block must have index zero.
    if (chain[0].getIndex() != 0) {
        return false;
    }

    // The genesis block must not point to a previous block.
    if (chain[0].getPreviousHash() != "0") {
        return false;
    }

    // Check every block in the chain.
    try {
        for (std::size_t i = 0; i < chain.size(); ++i) {
            const Block& currentBlock = chain[i];

            // Recalculate the hash and compare it with the stored hash.
            if (currentBlock.getHash() != currentBlock.calculateHash()) {
                return false;
            }

            // The genesis block has no previous block to compare against.
            if (i == 0) {
                continue;
            }

            const Block& previousBlock = chain[i - 1];

            // The current block must point to the previous block's hash.
            if (currentBlock.getPreviousHash() != previousBlock.getHash()) {
                return false;
            }

            // Prevent overflow before checking the consecutive index.
            if (previousBlock.getIndex() ==
                std::numeric_limits<std::size_t>::max()) {
                return false;
            }

            // Block indexes must increase by exactly one.
            if (currentBlock.getIndex() != previousBlock.getIndex() + 1) {
                return false;
            }
        }
    } catch (const HashComputationError&) {
        return false;
    }

    // All implemented structural checks passed.
    return true;
}

// Returns the confirmed balance for an address.
std::int64_t Blockchain::getBalance(const std::string& address) const {
    // Search for the account in the balance ledger.
    auto it = balances.find(address);

    // An address not found in the ledger has a balance of zero.
    if (it == balances.end()) {
        return 0;
    }

    return it->second;
}

// Returns a reference to the most recently added block.
const Block& Blockchain::getLatestBlock() const {
    // The constructor creates the genesis block, so the chain
    // should not be empty during normal operation.
    return chain.back();
}

// Returns the complete chain as a read-only reference.
const std::vector<Block>& Blockchain::getChain() const {
    return chain;
}

// Returns the pending transactions as a read-only reference.
const std::vector<Transaction>& Blockchain::getPendingTransactions() const {
    return pendingTransactions;
}

const std::vector<Transaction>& Blockchain::getFlaggedTransactions() const {
    return flaggedTransactions;
}

bool Blockchain::approveFlaggedTransaction(const std::string& id, std::string* errorMessage) {
    auto it = std::find_if(flaggedTransactions.begin(), flaggedTransactions.end(),
                           [&](const Transaction& tx) { return tx.getTransactionId() == id; });
    if (it == flaggedTransactions.end()) {
        setErrorMessage(errorMessage, "Flagged transaction '" + id + "' not found.");
        return false;
    }

    if (blockSize == 0 || pendingTransactions.size() >= blockSize) {
        setErrorMessage(errorMessage, "Pending transaction pool is at capacity (" + std::to_string(blockSize) +
                 "). Mine pending transactions first.");
        return false;
    }

    if (!isTransactionValid(*it)) {
        setErrorMessage(errorMessage, "Cannot approve flagged transaction '" + id +
                 "': sender funds or validation checks failed under current ledger state.");
        return false;
    }

    pendingTransactions.push_back(*it);
    flaggedTransactions.erase(it);
    return true;
}

bool Blockchain::rejectFlaggedTransaction(const std::string& id, std::string* errorMessage) {
    auto it = std::find_if(flaggedTransactions.begin(), flaggedTransactions.end(),
                           [&](const Transaction& tx) { return tx.getTransactionId() == id; });
    if (it == flaggedTransactions.end()) {
        setErrorMessage(errorMessage, "Flagged transaction '" + id + "' not found.");
        return false;
    }

    flaggedTransactions.erase(it);
    return true;
}

const std::vector<RiskReport>& Blockchain::getRiskReports() const {
    return riskReports;
}

void Blockchain::setRiskConfig(const RiskConfig& cfg) {
    riskEngine.reconfigure(cfg);
    riskConfig = cfg;
}

const RiskConfig& Blockchain::getRiskConfig() const {
    return riskConfig;
}

std::size_t Blockchain::getBlockSize() const {
    return blockSize;
}

bool Blockchain::createAccount(const std::string& name,
                               std::int64_t initialBalance,
                               std::string* errorMessage) {
    if (name.empty()) {
        setErrorMessage(errorMessage, "Account name cannot be empty.");
        return false;
    }
    if (initialBalance < 0) {
        setErrorMessage(errorMessage, "Initial balance cannot be negative.");
        return false;
    }
    if (balances.find(name) != balances.end()) {
        setErrorMessage(errorMessage, "Account '" + name + "' already exists.");
        return false;
    }

    balances.emplace(name, initialBalance);
    return true;
}

bool Blockchain::accountExists(const std::string& name) const {
    return balances.find(name) != balances.end();
}

void Blockchain::initializeAccount(const std::string& account, long long amount) {
    createAccount(account, static_cast<std::int64_t>(amount));
}