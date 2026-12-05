# Design and Implementation of Blockchain

*A modular, transaction-based blockchain simulator and rule-based transaction risk monitor built with C++17 and Object-Oriented Programming.*

## 1. Overview

This project implements fundamental blockchain concepts in C++17 alongside a deterministic, rule-based **Transaction Risk Monitoring and Review System**. It demonstrates how accounts are explicitly initialized, how transactions are validated and risk-scored (`APPROVED`, `FLAGGED`, or `REJECTED`), how approved transactions are grouped into blocks linked with OpenSSL SHA-256 cryptographic hashes, and how chain validation detects tampering.

It is designed as an educational, single-process blockchain simulator. The risk monitor uses deterministic demonstration rules and is **not** production fraud detection; transactions exceeding the flag threshold are **flagged for review**.

## 2. Features

- **Explicit Account Management:** Accounts must be created explicitly (`createAccount()`); neither transfers nor balance queries implicitly create or fund accounts.
- **Transaction Management:** Represents transfers between existing accounts with `std::int64_t` integer units and Unix-second timestamps.
- **Rule-Based Risk Monitoring:** Scores valid transactions using `AmountRule`, `VelocityRule`, and `RecipientRule` via `RiskEngine` before entering the pending pool.
- **Flagged Review Queue:** Holds transactions flagged for review separately from `pendingTransactions`; flagged transactions are never mined unless manually approved (with fund revalidation) or explicitly rejected.
- **Configurable Thresholds & Watchlist:** `RiskConfig` and atomic `setRiskConfig()` allow runtime tuning of rule thresholds, scores, and recipient watchlists.
- **Block Creation & SHA-256 Hashing:** Groups approved pending transactions into blocks and computes SHA-256 digests through OpenSSL (`HashUtil`).
- **Blockchain Validation & Tampering Demo:** Verifies block hashes, consecutive indexes, and previous-hash links, and demonstrates hash mismatch on isolated block copies.
- **Object-Oriented & Generic C++ Utilities:** Demonstrates inheritance/polymorphism (`RiskRule`), operator overloading with overflow/underflow checks (`Money`), templates (`filterRecords`), and typed exceptions (`HashComputationError`, `InvalidRiskConfiguration`, `RiskEvaluationError`).

## 3. Technology Stack

- **Programming Language:** C++17
- **Programming Paradigm:** Object-Oriented Programming (OOP)
- **Cryptographic Algorithm:** SHA-256
- **Cryptographic Library:** OpenSSL (`-lcrypto`)
- **Compiler:** GCC / G++ (MSYS2 UCRT64 / MinGW-w64)
- **Version Control:** Git

## 4. Architecture / Project Structure

```text
Blockchain/
├── include/
│   ├── AmountRule.h
│   ├── Block.h
│   ├── Blockchain.h
│   ├── HashUtil.h
│   ├── Money.h
│   ├── RecipientRule.h
│   ├── RiskContext.h
│   ├── RiskEngine.h
│   ├── RiskExceptions.h
│   ├── RiskReport.h
│   ├── RiskRule.h
│   ├── TerminalUI.h
│   ├── Transaction.h
│   ├── TransactionUtils.h
│   └── VelocityRule.h
├── src/
│   ├── AmountRule.cpp
│   ├── Block.cpp
│   ├── Blockchain.cpp
│   ├── HashUtil.cpp
│   ├── Money.cpp
│   ├── RecipientRule.cpp
│   ├── RiskEngine.cpp
│   ├── RiskReport.cpp
│   ├── TerminalUI.cpp
│   ├── Transaction.cpp
│   └── VelocityRule.cpp
├── tests/
│   ├── test_framework.h
│   ├── run_all.sh
│   ├── transaction_tests.cpp
│   ├── block_tests.cpp
│   ├── blockchain_tests.cpp
│   ├── risk_engine_tests.cpp
│   ├── money_tests.cpp
│   └── transaction_utils_tests.cpp
├── Documentation/
│   ├── Transaction.md
│   ├── Block.md
│   ├── Blockchain.md
│   ├── HashUtil.md
│   ├── RiskMonitoring.md
│   ├── BASELINE.md
│   └── SPEC_DEVIATIONS.md
├── main.cpp
└── README.md
```

### Core Components

- **Transaction:** Stores sender, receiver, `std::int64_t` amount, `std::int64_t` timestamp, and generated ID.
- **Block:** Groups ordered transactions, links to the preceding block's hash, and computes SHA-256 digests via `HashUtil`.
- **Blockchain:** Owns account balances, committed blocks, `pendingTransactions`, `flaggedTransactions`, `RiskEngine`, and `riskReports`.
- **RiskEngine & Rules (`RiskRule`, `AmountRule`, `VelocityRule`, `RecipientRule`):** Evaluates transactions deterministically against `RiskConfig`.
- **Money & TransactionUtils:** Provides overflow/underflow-checked integer currency (`Money`) and generic `filterRecords` template filtering.
- **HashUtil:** Provides OpenSSL EVP SHA-256 hashing and `HashComputationError`.
- **TerminalUI & `main.cpp`:** Console interface (`0`–`12` menu) for account creation, transaction submission, mining, inspection, review queue management, and risk configuration.

## 5. Prerequisites

- A C++17 compiler (`g++`)
- Git
- OpenSSL development libraries (`-lcrypto`)

## 6. Installing OpenSSL for a C++ Blockchain Project on Windows (MSYS2)

Official website: https://www.msys2.org/

1. Download and install MSYS2 (typically `C:\msys64`).
2. Open the **MSYS2 UCRT64** (or MINGW64) terminal.
3. Update MSYS2 packages:
   ```bash
   pacman -Syu
   ```
4. Install the compiler toolchain and OpenSSL (for UCRT64):
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-openssl
   ```
   *(Or `mingw-w64-x86_64-toolchain mingw-w64-x86_64-openssl` if using MINGW64.)*
5. Verify installation:
   ```bash
   g++ --version
   openssl version
   ```

## 7. Build and Test Instructions

### Build the Application

From the repository root using direct `g++`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp src/Transaction.cpp src/Block.cpp src/Blockchain.cpp src/HashUtil.cpp src/TerminalUI.cpp src/AmountRule.cpp src/VelocityRule.cpp src/RecipientRule.cpp src/RiskEngine.cpp src/RiskReport.cpp src/Money.cpp -o blockchain.exe -lcrypto
```

### Run the Application

On Windows PowerShell (with MSYS2 toolchain on `PATH`):
```powershell
.\blockchain.exe
```

On Linux / macOS / MSYS2 bash:
```bash
./blockchain.exe
```

### Run the Test Suite

From MSYS2 bash:
```bash
bash tests/run_all.sh
```

This compiles and runs all six `tests/*_tests.cpp` suites (`transaction_tests`, `block_tests`, `blockchain_tests`, `risk_engine_tests`, `money_tests`, `transaction_utils_tests`) with `-std=c++17 -Wall -Wextra`.

## 8. Limitations

- **Single-process educational simulator:** No persistent storage across restarts.
- **No networking or consensus:** Does not implement peer-to-peer nodes or proof-of-work/consensus protocols.
- **No digital signatures or account authentication:** Account identifiers are plain strings without cryptographic key signing.
- **Deterministic educational risk rules:** Default `RiskConfig` values are demonstration parameters, not production fraud detection.
