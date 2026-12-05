#include <algorithm>
#include <cctype>
#include <cstdint>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "include/Block.h"
#include "include/Blockchain.h"
#include "include/HashUtil.h"
#include "include/RiskExceptions.h"
#include "include/TerminalUI.h"
#include "include/Transaction.h"
#include "include/TransactionUtils.h"

namespace {

// Safely read a complete line and parse a 64-bit integer.
bool readIntegerInput(const std::string& prompt, std::int64_t& value, bool& parseSuccess) {
    std::string line;
    parseSuccess = false;

    std::cout << prompt;

    if (!std::getline(std::cin, line)) {
        return false;
    }

    std::stringstream input(line);
    std::int64_t enteredValue = 0;
    char extra = '\0';

    if ((input >> enteredValue) && !(input >> extra)) {
        value = enteredValue;
        parseSuccess = true;
    }

    return true;
}

std::string toLowerCopy(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return s;
}

// Explicitly create an account with an initial demo balance (Option 1).
void handleAccountCreation(Blockchain& blockchain) {
    std::string name;
    std::int64_t initialBalance = 0;
    bool parseSuccess = false;

    TerminalUI::printSection("CREATE ACCOUNT / INITIALIZE DEMO BALANCE");
    std::cout << "  Enter account name     : ";
    if (!std::getline(std::cin, name)) {
        return;
    }

    if (!readIntegerInput("  Enter initial balance  : ", initialBalance, parseSuccess)) {
        return;
    }

    if (!parseSuccess) {
        TerminalUI::displayAccountCreationResult(
            false,
            "Invalid balance format. Please enter a non-negative whole number."
        );
        TerminalUI::promptContinue();
        return;
    }

    std::string errorMessage;
    if (blockchain.createAccount(name, initialBalance, &errorMessage)) {
        TerminalUI::displayAccountCreationResult(
            true,
            "Account '" + name + "' created with balance " + std::to_string(initialBalance) + " units."
        );
    } else {
        TerminalUI::displayAccountCreationResult(false, errorMessage);
    }
    TerminalUI::promptContinue();
}

// Read transaction details, submit to Blockchain + RiskEngine, and display assessment (Option 2).
void handleTransactionInput(Blockchain& blockchain) {
    std::string sender;
    std::string receiver;
    std::int64_t amount = 0;
    bool parseSuccess = false;

    TerminalUI::printSection("CREATE AND SUBMIT TRANSACTION");

    std::cout << "  Enter sender account   : ";
    if (!std::getline(std::cin, sender)) {
        return;
    }

    std::cout << "  Enter receiver account : ";
    if (!std::getline(std::cin, receiver)) {
        return;
    }

    if (!readIntegerInput("  Enter transfer amount  : ", amount, parseSuccess)) {
        return;
    }

    if (!parseSuccess) {
        TerminalUI::displayTransactionResult(
            false, sender, receiver, 0,
            "Invalid amount format. Please enter a valid positive integer."
        );
        TerminalUI::promptContinue();
        return;
    }

    if (amount <= 0) {
        TerminalUI::displayTransactionResult(
            false, sender, receiver, amount,
            "Transfer amount must be a positive integer greater than zero."
        );
        TerminalUI::promptContinue();
        return;
    }

    if (sender.empty() || receiver.empty()) {
        TerminalUI::displayTransactionResult(
            false, sender, receiver, amount,
            "Sender and receiver account names cannot be empty."
        );
        TerminalUI::promptContinue();
        return;
    }

    if (sender == receiver) {
        TerminalUI::displayTransactionResult(
            false, sender, receiver, amount,
            "Self-transfer not allowed: sender and receiver accounts must differ."
        );
        TerminalUI::promptContinue();
        return;
    }

    Transaction transaction(sender, receiver, amount);
    const SubmissionResult result = blockchain.submitTransaction(transaction);

    if (!result.accepted) {
        std::string explanation = result.message;
        if (blockchain.accountExists(sender) && blockchain.accountExists(receiver)) {
            const std::int64_t senderBalance = blockchain.getBalance(sender);
            std::int64_t pendingOutgoing = 0;
            for (const Transaction& pending : blockchain.getPendingTransactions()) {
                if (pending.getSender() == sender) {
                    pendingOutgoing += pending.getAmount();
                }
            }
            const std::int64_t availableBalance = senderBalance - pendingOutgoing;
            if (amount > availableBalance) {
                explanation = "Insufficient funds: sender '" + sender + "' has confirmed balance of " +
                              std::to_string(senderBalance) + " and " + std::to_string(pendingOutgoing) +
                              " pending outgoing (available: " + std::to_string(availableBalance) + " units).";
            }
        }

        TerminalUI::displayTransactionResult(false, sender, receiver, amount, explanation);
        TerminalUI::promptContinue();
        return;
    }

    const bool addedToPending = (result.decision == RiskDecision::APPROVED);
    TerminalUI::displayTransactionResult(addedToPending, sender, receiver, amount, result.message);
    TerminalUI::displayRiskAssessment(result.assessment);
    TerminalUI::promptContinue();
}

// Commit approved pending transactions into a new block (Option 3).
void handleBlockCreation(Blockchain& blockchain) {
    TerminalUI::printSection("MINE APPROVED PENDING TRANSACTIONS");

    const std::vector<Transaction>& pending = blockchain.getPendingTransactions();

    if (pending.empty()) {
        std::string msg = "No approved pending transactions in pool. Submit or approve a transaction first.";
        if (!blockchain.getFlaggedTransactions().empty()) {
            msg += " Note: " + std::to_string(blockchain.getFlaggedTransactions().size()) +
                   " transaction(s) are flagged for review and will never be mined until approved.";
        }
        TerminalUI::displayBlockCreationResult(false, 0, "", "", 0, msg);
        TerminalUI::promptContinue();
        return;
    }

    const std::size_t pendingCount = pending.size();
    std::string errorMessage;

    if (blockchain.minePendingTransactions(&errorMessage)) {
        const Block& latestBlock = blockchain.getLatestBlock();
        TerminalUI::displayBlockCreationResult(
            true,
            latestBlock.getIndex(),
            latestBlock.getPreviousHash(),
            latestBlock.getHash(),
            latestBlock.getTransactions().size(),
            "Block successfully created, linked to chain, and ledger balances updated (" +
            std::to_string(pendingCount) + " transaction(s) committed)."
        );
    } else {
        TerminalUI::displayBlockCreationResult(
            false, 0, "", "", 0,
            errorMessage.empty()
                ? "Block creation failed. Verify pending transaction batch integrity and capacity."
                : errorMessage
        );
    }

    TerminalUI::promptContinue();
}

// Display all committed blocks (Option 4).
void handleChainDisplay(const Blockchain& blockchain) {
    TerminalUI::displayBlockchain(blockchain.getChain());
    TerminalUI::promptContinue();
}

// Query an account balance without creating accounts (Option 5).
void handleBalanceQuery(const Blockchain& blockchain) {
    std::string account;

    TerminalUI::printSection("CHECK ACCOUNT BALANCE");
    std::cout << "  Enter account name: ";

    if (!std::getline(std::cin, account)) {
        return;
    }

    if (account.empty()) {
        TerminalUI::displayWarningMessage("Account name cannot be empty.");
        TerminalUI::promptContinue();
        return;
    }

    if (!blockchain.accountExists(account)) {
        TerminalUI::displayWarningMessage("Account '" + account + "' not found.");
        TerminalUI::promptContinue();
        return;
    }

    const std::int64_t confirmedBalance = blockchain.getBalance(account);
    std::int64_t pendingOutgoing = 0;
    std::int64_t pendingIncoming = 0;

    for (const Transaction& tx : blockchain.getPendingTransactions()) {
        if (tx.getSender() == account) {
            pendingOutgoing += tx.getAmount();
        }
        if (tx.getReceiver() == account) {
            pendingIncoming += tx.getAmount();
        }
    }

    TerminalUI::displayBalance(account, confirmedBalance, pendingOutgoing, pendingIncoming);
    TerminalUI::promptContinue();
}

// Validate block hashes and previous-hash links (Option 6).
void handleValidation(const Blockchain& blockchain) {
    const std::vector<Block>& chain = blockchain.getChain();
    const bool overallValid = blockchain.isChainValid();

    const bool genesisValid = !chain.empty() && chain[0].getIndex() == 0 && chain[0].getPreviousHash() == "0";
    bool indexesValid = true;
    bool hashesValid = true;
    bool linksValid = true;

    for (std::size_t i = 0; i < chain.size(); ++i) {
        if (chain[i].getHash() != chain[i].calculateHash()) {
            hashesValid = false;
        }
        if (i > 0) {
            if (chain[i].getPreviousHash() != chain[i - 1].getHash()) {
                linksValid = false;
            }
            if (chain[i].getIndex() != chain[i - 1].getIndex() + 1) {
                indexesValid = false;
            }
        }
    }

    TerminalUI::displayValidationResult(
        overallValid, chain.size(), genesisValid, hashesValid, linksValid, indexesValid
    );
    TerminalUI::promptContinue();
}

// Demonstrate how changing a block copy changes its hash (Option 7).
void handleTamperingDemo(const Blockchain& blockchain) {
    const std::vector<Block>& chain = blockchain.getChain();

    if (chain.size() < 2) {
        TerminalUI::printSection("CONTROLLED TAMPERING DEMONSTRATION");
        TerminalUI::displayWarningMessage(
            "Requires at least one committed block after the genesis block (Block #1)."
        );
        TerminalUI::displayInfoMessage(
            "Please create accounts [Option 1], submit a transaction [Option 2], and mine [Option 3] first."
        );
        TerminalUI::promptContinue();
        return;
    }

    const Block& originalBlock = chain[1];
    const std::string originalStoredHash = originalBlock.getHash();

    Block alteredBlock = originalBlock;
    Transaction fakeTransaction("TamperDemoSender", "TamperDemoReceiver", 1);
    alteredBlock.addTransaction(fakeTransaction);
    const std::string alteredHash = alteredBlock.calculateHash();

    const bool chainStillValid = blockchain.isChainValid();

    TerminalUI::displayTamperingDemo(
        originalBlock, originalStoredHash,
        alteredBlock, alteredHash,
        chainStillValid
    );
    TerminalUI::promptContinue();
}

// Display approved pending transactions waiting to be committed (Option 8).
void handlePendingTransactions(const Blockchain& blockchain) {
    TerminalUI::displayPendingTransactions(blockchain.getPendingTransactions(), blockchain.getBlockSize());
    TerminalUI::promptContinue();
}

// Display transactions held in the flagged review queue (Option 9).
void handleFlaggedTransactions(const Blockchain& blockchain) {
    TerminalUI::displayFlaggedTransactions(blockchain.getFlaggedTransactions());
    TerminalUI::promptContinue();
}

// Manually approve or reject a flagged transaction (Option 10).
void handleFlaggedReview(Blockchain& blockchain) {
    TerminalUI::printSection("REVIEW FLAGGED TRANSACTION");

    const std::vector<Transaction>& flagged = blockchain.getFlaggedTransactions();
    TerminalUI::displayFlaggedTransactions(flagged);

    if (flagged.empty()) {
        TerminalUI::promptContinue();
        return;
    }

    std::cout << "  Enter transaction ID (or list # 1-" << flagged.size() << "): ";
    std::string idOrIndex;
    if (!std::getline(std::cin, idOrIndex)) {
        return;
    }

    if (idOrIndex.empty()) {
        TerminalUI::displayReviewResult(false, "Transaction ID cannot be empty.");
        TerminalUI::promptContinue();
        return;
    }

    std::string targetId = idOrIndex;
    {
        std::stringstream ss(idOrIndex);
        std::size_t idx = 0;
        char extra = '\0';
        if ((ss >> idx) && !(ss >> extra) && idx >= 1 && idx <= flagged.size()) {
            targetId = flagged[idx - 1].getTransactionId();
        }
    }

    std::cout << "  Action [approve / reject]: ";
    std::string action;
    if (!std::getline(std::cin, action)) {
        return;
    }

    const std::string normalized = toLowerCopy(action);
    std::string errorMessage;
    if (normalized == "approve" || normalized == "a") {
        if (blockchain.approveFlaggedTransaction(targetId, &errorMessage)) {
            TerminalUI::displayReviewResult(
                true,
                "Flagged transaction '" + targetId + "' approved and moved to the pending pool."
            );
        } else {
            TerminalUI::displayReviewResult(false, errorMessage);
        }
    } else if (normalized == "reject" || normalized == "r") {
        if (blockchain.rejectFlaggedTransaction(targetId, &errorMessage)) {
            TerminalUI::displayReviewResult(
                true,
                "Flagged transaction '" + targetId + "' rejected and removed from the review queue."
            );
        } else {
            TerminalUI::displayReviewResult(false, errorMessage);
        }
    } else {
        TerminalUI::displayReviewResult(
            false,
            "Invalid review action '" + action + "'. Enter 'approve' or 'reject'."
        );
    }

    TerminalUI::promptContinue();
}

// Display the latest risk report and summary counts (Option 11).
void handleLatestRiskReport(const Blockchain& blockchain) {
    TerminalUI::printSection("LATEST RISK ASSESSMENT / REPORT");
    const std::vector<RiskReport>& reports = blockchain.getRiskReports();

    if (reports.empty()) {
        TerminalUI::displayInfoMessage("No risk assessments have been recorded yet.");
        TerminalUI::promptContinue();
        return;
    }

    const auto flaggedOrRejected = filterRecords(reports, [](const RiskReport& report) {
        return report.getAssessment().decision != RiskDecision::APPROVED;
    });
    TerminalUI::displayInfoMessage(
        "Total assessments: " + std::to_string(reports.size()) +
        " | Flagged/Rejected: " + std::to_string(flaggedOrRejected.size())
    );
    TerminalUI::displayRiskReport(reports.back());
    TerminalUI::promptContinue();
}

// Configure risk thresholds and recipient watchlist atomically (Option 12).
void handleRiskConfiguration(Blockchain& blockchain) {
    TerminalUI::printSection("CONFIGURE RISK THRESHOLDS AND WATCHLIST");
    TerminalUI::displayRiskConfig(blockchain.getRiskConfig());

    std::cout << "\n  [1] Update thresholds & rule parameters\n"
              << "  [2] Add account to recipient watchlist\n"
              << "  [3] Remove account from recipient watchlist\n"
              << "  [4] Clear recipient watchlist\n"
              << "  [0] Return to main menu\n";

    std::int64_t subChoice = -1;
    bool parseSuccess = false;
    if (!readIntegerInput("\n  Select configuration option [0-4]: ", subChoice, parseSuccess)) {
        return;
    }

    if (!parseSuccess) {
        TerminalUI::displayErrorMessage("Invalid input format. Enter a number from 0 to 4.");
        TerminalUI::promptContinue();
        return;
    }

    if (subChoice == 0) {
        return;
    }

    // Edit a copy and apply atomically via setRiskConfig().
    RiskConfig copy = blockchain.getRiskConfig();

    if (subChoice == 1) {
        auto promptInt64 = [](const std::string& label, std::int64_t& target) -> bool {
            std::int64_t val = 0;
            bool ok = false;
            if (!readIntegerInput(label, val, ok)) {
                return false;
            }
            if (!ok) {
                throw InvalidRiskConfiguration("Invalid numeric input.");
            }
            target = val;
            return true;
        };

        try {
            std::int64_t temp = 0;
            if (!promptInt64("  Amount threshold (" + std::to_string(copy.amountThreshold) + "): ", temp)) return;
            copy.amountThreshold = temp;

            if (!promptInt64("  Amount rule score (" + std::to_string(copy.amountScore) + "): ", temp)) return;
            copy.amountScore = static_cast<int>(temp);

            if (!promptInt64("  Velocity max txs (" + std::to_string(copy.velocityMax) + "): ", temp)) return;
            if (temp < 0) {
                throw InvalidRiskConfiguration("Velocity max transactions cannot be negative.");
            }
            copy.velocityMax = static_cast<std::size_t>(temp);

            if (!promptInt64("  Velocity window seconds (" + std::to_string(copy.velocityWindowSecs) + "): ", temp)) return;
            copy.velocityWindowSecs = temp;

            if (!promptInt64("  Velocity rule score (" + std::to_string(copy.velocityScore) + "): ", temp)) return;
            copy.velocityScore = static_cast<int>(temp);

            if (!promptInt64("  Recipient rule score (" + std::to_string(copy.recipientScore) + "): ", temp)) return;
            copy.recipientScore = static_cast<int>(temp);

            if (!promptInt64("  Flag threshold (" + std::to_string(copy.flagThreshold) + "): ", temp)) return;
            copy.flagThreshold = static_cast<int>(temp);

            if (!promptInt64("  Reject threshold (" + std::to_string(copy.rejectThreshold) + "): ", temp)) return;
            copy.rejectThreshold = static_cast<int>(temp);

            blockchain.setRiskConfig(copy);
            TerminalUI::displaySuccessMessage("Risk configuration updated successfully.");
        } catch (const InvalidRiskConfiguration& e) {
            TerminalUI::displayErrorMessage(std::string("Configuration rejected (previous config retained): ") + e.what());
        }
    } else if (subChoice == 2) {
        std::cout << "  Enter account name to add to watchlist: ";
        std::string addr;
        if (!std::getline(std::cin, addr)) {
            return;
        }
        if (addr.empty()) {
            TerminalUI::displayErrorMessage("Watchlist account name cannot be empty.");
        } else {
            copy.watchlist.insert(addr);
            try {
                blockchain.setRiskConfig(copy);
                TerminalUI::displaySuccessMessage("Added '" + addr + "' to recipient watchlist.");
            } catch (const InvalidRiskConfiguration& e) {
                TerminalUI::displayErrorMessage(std::string("Configuration rejected: ") + e.what());
            }
        }
    } else if (subChoice == 3) {
        std::cout << "  Enter account name to remove from watchlist: ";
        std::string addr;
        if (!std::getline(std::cin, addr)) {
            return;
        }
        if (copy.watchlist.erase(addr) == 0) {
            TerminalUI::displayWarningMessage("Account '" + addr + "' was not on the watchlist.");
        } else {
            try {
                blockchain.setRiskConfig(copy);
                TerminalUI::displaySuccessMessage("Removed '" + addr + "' from recipient watchlist.");
            } catch (const InvalidRiskConfiguration& e) {
                TerminalUI::displayErrorMessage(std::string("Configuration rejected: ") + e.what());
            }
        }
    } else if (subChoice == 4) {
        copy.watchlist.clear();
        try {
            blockchain.setRiskConfig(copy);
            TerminalUI::displaySuccessMessage("Recipient watchlist cleared.");
        } catch (const InvalidRiskConfiguration& e) {
            TerminalUI::displayErrorMessage(std::string("Configuration rejected: ") + e.what());
        }
    } else {
        TerminalUI::displayErrorMessage("Invalid configuration selection. Choose 0 to 4.");
    }

    TerminalUI::promptContinue();
}

} // namespace

int main() {
    TerminalUI::initialize();

    Blockchain blockchain;
    bool running = true;

    while (running) {
        TerminalUI::printDashboard(
            blockchain.getChain().size(),
            blockchain.getPendingTransactions().size(),
            blockchain.isChainValid(),
            blockchain.getBlockSize(),
            blockchain.getFlaggedTransactions().size()
        );

        std::int64_t choice = -1;
        bool parseSuccess = false;

        if (!readIntegerInput("\n  Select operation [0-12]: ", choice, parseSuccess)) {
            break;
        }

        if (!parseSuccess) {
            TerminalUI::displayErrorMessage("Invalid input format. Please enter a whole number from 0 to 12.");
            TerminalUI::promptContinue();
            continue;
        }

        try {
            switch (choice) {
                case 1:
                    handleAccountCreation(blockchain);
                    break;
                case 2:
                    handleTransactionInput(blockchain);
                    break;
                case 3:
                    handleBlockCreation(blockchain);
                    break;
                case 4:
                    handleChainDisplay(blockchain);
                    break;
                case 5:
                    handleBalanceQuery(blockchain);
                    break;
                case 6:
                    handleValidation(blockchain);
                    break;
                case 7:
                    handleTamperingDemo(blockchain);
                    break;
                case 8:
                    handlePendingTransactions(blockchain);
                    break;
                case 9:
                    handleFlaggedTransactions(blockchain);
                    break;
                case 10:
                    handleFlaggedReview(blockchain);
                    break;
                case 11:
                    handleLatestRiskReport(blockchain);
                    break;
                case 12:
                    handleRiskConfiguration(blockchain);
                    break;
                case 0:
                    running = false;
                    TerminalUI::displayExitBanner();
                    break;
                default:
                    TerminalUI::displayErrorMessage("Invalid menu selection. Please choose an option between 0 and 12.");
                    TerminalUI::promptContinue();
                    break;
            }
        } catch (const HashComputationError& e) {
            TerminalUI::displayErrorMessage(std::string("Cryptographic hashing error: ") + e.what());
            TerminalUI::promptContinue();
        } catch (const std::exception& e) {
            TerminalUI::displayErrorMessage(std::string("Operation error: ") + e.what());
            TerminalUI::promptContinue();
        }
    }

    return 0;
}
