# Specification Deviations Log

This document records differences between assumptions in `SPEC.md` and the actual baseline repository state (per Constraint C10), along with minimal adaptations.

## 1. Pre-Existing Working-Tree Edits and Stubs on `main`
- **Observed:** When branching `feature/risk-monitoring` from `main` (`ad8b529`), the working tree had uncommitted changes (`include/Block.h` changing `getTransactions()` to `const std::vector<Transaction>&`, `include/RecipientRule.h` populated, `include/RiskContext.h` deleted) and committed stubs (`include/AmountRule.h`, typo `include/RiskContent.h`, 0-byte `RiskEngine.h`, `RiskReport.h`, `RiskRule.h`, `VelocityRule.h`, and placeholder `tests/test.cpp`).
- **Adaptation:** Restored `include/Block.h` on `feature/risk-monitoring` for a clean Phase 1 baseline build (`src/Block.cpp` still returned by value); `const std::vector<Transaction>&` will be applied consistently to both `Block.h` and `Block.cpp` in Phase 2. Typo `include/RiskContent.h` and placeholder `tests/test.cpp` will be removed in Phase 3 / Phase 2 respectively.

## 2. `README.md` Build Command Omits `src/TerminalUI.cpp`
- **Observed:** `README.md` lists `main.cpp src/Transaction.cpp src/Block.cpp src/Blockchain.cpp src/HashUtil.cpp`, omitting `src/TerminalUI.cpp` even though `main.cpp` depends on `TerminalUI`.
- **Adaptation:** Include `src/TerminalUI.cpp` in all application build commands and update `README.md` in Phase 6.

## 3. Compiler Toolchain on Windows
- **Observed:** `C:\MinGW\bin\g++.exe` on default `PATH` fails with `{Illegal System DLL Relocation}`. MSYS2 UCRT64 (`C:\msys64\ucrt64\bin\g++.exe`, GCC 16.2.0) and OpenSSL (`evp.h`) are installed and configured in `.vscode/c_cpp_properties.json`.
- **Adaptation:** Build and run tests using MSYS2 UCRT64 `g++` and MSYS2 `bash`.

## 4. `Transaction` Types Already Match Target
- **Observed:** `Transaction::amount` and `Transaction::timestamp` are already `std::int64_t` (no `double` migration needed).
- **Adaptation:** `Money` wraps `std::int64_t` units matching `Transaction::amount`.

## 5. Header Guards Style
- **Observed:** Existing headers (`Transaction.h`, `Block.h`, `Blockchain.h`, `HashUtil.h`, `TerminalUI.h`, `AmountRule.h`, `RecipientRule.h`) use `#ifndef ..._H` / `#define ..._H` guards rather than `#pragma once`.
- **Adaptation:** Per Constraint C12 ("Use include guards or `#pragma once` consistently with the existing headers"), all new headers will use `#ifndef ..._H` include guards.

## 6. `AmountRule.h` and `RecipientRule.h` Extra Accessors/Mutators
- **Observed:** Pre-existing `AmountRule.h` declares `getThreshold()` / `setThreshold()`, and working-tree `RecipientRule.h` declares `addToWatchlist()`, `removeFromWatchlist()`, `getWatchlist()`.
- **Adaptation:** Preserved those helpers (with `InvalidRiskConfiguration` validation on `setThreshold`) alongside `RecipientRule::updateWatchlist(std::set<std::string>)` from section 6.3.

## 7. `ReviewOperationError` Omitted (Section 6.8)
- **Observed:** Section 6.8 states to keep `ReviewOperationError` only if thrown somewhere and not leave dead classes. Because `approveFlaggedTransaction()` and `rejectFlaggedTransaction()` return `bool` + `errorMessage` per sections 3 and 6.5, no review operation throws it.
- **Adaptation:** Omitted `ReviewOperationError` from `include/RiskExceptions.h`.

## 8. `TerminalUI::displayTransactionResult` Overload
- **Observed:** Existing `TerminalUI::displayTransactionResult(bool accepted, ...)` only distinguishes `[ ACCEPTED ]` vs `[ REJECTED ]`.
- **Adaptation:** Added an overload taking `RiskDecision` so transactions flagged for review display `[ FLAGGED FOR REVIEW ]` consistently in the transaction result header as well as the risk assessment box.
