# Phase 1 Baseline Report

**Branch:** `feature/risk-monitoring` (branched from `main` at `ad8b529`)
**Date:** 2026-12-05

## 1. Baseline Build and Run

- **Toolchain used:** MSYS2 UCRT64 `g++` (`C:\msys64\ucrt64\bin\g++.exe`, GCC 16.2.0) with OpenSSL (`-lcrypto`).
  - Note: `C:\MinGW\bin\g++.exe` on `PATH` failed with `{Illegal System DLL Relocation}`; MSYS2 UCRT64 matches `.vscode/c_cpp_properties.json`.
- **Build command:**
  ```powershell
  g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp src/Transaction.cpp src/Block.cpp src/Blockchain.cpp src/HashUtil.cpp src/TerminalUI.cpp -o blockchain.exe -lcrypto
  ```
  *(Note: `README.md` omitted `src/TerminalUI.cpp`, which `main.cpp` requires.)*
- **Build result:** Exited with code `0`, zero compiler warnings.
- **Runtime check:** Executed `blockchain.exe` with options `[3]` (Display blockchain) and `[0]` (Exit). Genesis block (`Block #0`) rendered with `Previous Hash : 0` and a 32-hex-character `std::hash` fallback digest (`d121c3646ab9752f4bfabfc39a47b1f2`).

## 2. Recorded Baseline Facts

### `Transaction` (`include/Transaction.h`, `src/Transaction.cpp`)
- **Amount type:** `std::int64_t` (integer units; no floating-point `double` used).
- **Timestamp type:** `std::int64_t` (Unix seconds from `std::time(nullptr)`).
- **Constructor signature:**
  ```cpp
  Transaction(const std::string& sender, const std::string& receiver, std::int64_t amount);
  ```
  (No explicit-timestamp overload yet.)
- **`toString()` format:** `transactionId:sender:receiver:amount:timestamp`.

### `Block` (`include/Block.h`, `src/Block.cpp`)
- **Timestamp type:** `std::int64_t` (Unix seconds from `std::time(nullptr)`).
- **Constructor signature:**
  ```cpp
  Block(std::size_t index, const std::vector<Transaction>& transactions, const std::string& previousHash);
  ```
- **Hash computation in constructor:** **Yes.** `Block::Block(...)` calls `hash = calculateHash();` in the constructor body.
- **`calculateHash()` implementation:** Currently uses `OPTION B` (`std::hash<std::string>` fallback producing 32 hex chars) instead of `HashUtil::sha256`.
- **`getTransactions()` return type:** At `HEAD` (`ad8b529`), returns `std::vector<Transaction>` by value.
- **Copy behavior:** `Block` is copied in `main.cpp` (`Block alteredBlock = originalBlock;`) and stored in `std::vector<Block>`.

### `Blockchain` (`include/Blockchain.h`, `src/Blockchain.cpp`)
- **Constructor signature:** `Blockchain();` (initializes `blockSize = 10` and pushes genesis block with index `0`, empty transactions, `previousHash = "0"`).
- **Is `Blockchain` copied?** **No.** In `main.cpp`, `Blockchain` is instantiated once and passed by reference (`Blockchain&` or `const Blockchain&`). (Using `std::shared_ptr<const RiskRule>` in `RiskEngine` will still keep `Blockchain` copy-safe.)
- **Account creation / balance lookup:**
  - `initializeAccount(const std::string& account, long long amount)` exists (`void`, silent no-op if invalid or duplicate).
  - `getBalance(const std::string& address) const` returns `0` without inserting if missing.
  - `isTransactionValid()` does not require `sender` or `receiver` to pre-exist in `balances`; `minePendingTransactions()` inserts a missing `receiver` via `updatedBalances.emplace(receiver, amount)`.

### `HashUtil` (`include/HashUtil.h`, `src/HashUtil.cpp`)
- **Signature:** Non-static member function:
  ```cpp
  bool sha256(const std::string& input, std::string& output, std::string& errorMessage) const;
  ```
- Uses OpenSSL EVP (`EVP_sha256()`); no `HashComputationError` exception class exists yet.

### Implicit Funding in `main.cpp`
- `handleTransactionInput()` (`main.cpp:94-95`) implicitly calls:
  - `blockchain.initializeAccount(sender, 100);`
  - `blockchain.initializeAccount(receiver, 100);`
- `handleBalanceQuery()` (`main.cpp:195`) implicitly calls:
  - `blockchain.initializeAccount(account, 100);`
- Menu currently supports options `0`–`7` (`TerminalUI::printDashboard` hardcodes options `1`–`7` and `0`).
