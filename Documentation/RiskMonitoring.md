# Transaction Risk Monitoring System

## 1. Overview

The Transaction Risk Monitoring System extends the educational C++ blockchain simulator with deterministic, rule-based pre-screening for valid transactions before they enter the pending mining pool.

> **Important Scope Notice:** This is a deterministic educational risk monitor. It is **not** production fraud detection and never claims a user committed fraud. Transactions exceeding the flag threshold are **flagged for review**.

**Key headers and sources:**
- Interfaces & utilities: `include/RiskRule.h`, `include/RiskContext.h`, `include/RiskExceptions.h`, `include/TransactionUtils.h`
- Rules: `include/AmountRule.h` / `src/AmountRule.cpp`, `include/VelocityRule.h` / `src/VelocityRule.cpp`, `include/RecipientRule.h` / `src/RecipientRule.cpp`
- Engine & reporting: `include/RiskEngine.h` / `src/RiskEngine.cpp`, `include/RiskReport.h` / `src/RiskReport.cpp`, `include/Money.h` / `src/Money.cpp`
- Ledger integration: `include/Blockchain.h` / `src/Blockchain.cpp`

---

## 2. Scoring Policy & Demonstration Defaults

All thresholds and scores are stored in `RiskConfig` (`include/RiskEngine.h`). The default values below are **demonstration defaults** for educational testing:

| Rule | `RiskConfig` Fields | Trigger Condition | Default Score |
|---|---|---|---:|
| `AmountRule` | `amountThreshold = 1000`, `amountScore = 30` | `tx.getAmount() > amountThreshold` (strictly greater) | `30` |
| `VelocityRule` | `velocityMax = 3`, `velocityWindowSecs = 300`, `velocityScore = 30` | `(priorSenderTxsInWindow + 1) > velocityMax` within `(evaluationTime - windowSeconds, evaluationTime]` | `30` |
| `RecipientRule` | `watchlist = {}`, `recipientScore = 60` | `tx.getReceiver()` is present in `watchlist` | `60` |

### Decision Thresholds

`RiskEngine::evaluate()` runs **every** configured rule (no short-circuiting), sums triggered scores, and maps `totalScore` to a `RiskDecision`:

| Total Score | Decision | Routing |
|---|---|---|
| `totalScore < flagThreshold` (`< 20` by default) | `APPROVED` | Added to `pendingTransactions` (eligible for mining) |
| `flagThreshold <= totalScore < rejectThreshold` (`20..59` by default) | `FLAGGED` | Added to `flaggedTransactions` (flagged for review; **never mined**) |
| `totalScore >= rejectThreshold` (`>= 60` by default) | `REJECTED` | Not stored in pending or flagged queues; logged in `riskReports` |

If `RiskEngine` has no rules configured, `evaluate()` returns `APPROVED` with `totalScore = 0`.

---

## 3. Transaction Submission & Review Flow

```text
submitTransaction(tx)
   |
   +--[1] tx.isValid() && isTransactionValid(tx) ?
   |        |-- NO  --> accepted=false (no state modified)
   |        '-- YES
   v
[2] Build RiskContext{ committed + pending + flagged, tx.getTimestamp() }
   v
[3] RiskEngine::evaluate(tx, ctx)
   |        |-- throws RiskEvaluationError --> accepted=false (no state modified)
   v
[4] Check capacity if APPROVED; record RiskReport in riskReports
   |
   +--> APPROVED --> pendingTransactions --> minePendingTransactions() --> Block
   +--> FLAGGED  --> flaggedTransactions (never mined)
   |                    |
   |                    +-- approveFlaggedTransaction(id)
   |                    |      |-- re-runs isTransactionValid(tx) & capacity check
   |                    |      |-- FAIL: remains in flaggedTransactions
   |                    |      '-- PASS: moves to pendingTransactions
   |                    |
   |                    '-- rejectFlaggedTransaction(id) --> removed from queue
   '--> REJECTED --> not queued; reasons returned in SubmissionResult.message
```

---

## 4. `RiskConfig` Fields & Atomic Reconfiguration

```cpp
struct RiskConfig {
    std::int64_t amountThreshold    = 1000;
    int          amountScore        = 30;
    std::size_t  velocityMax        = 3;
    std::int64_t velocityWindowSecs = 300;
    int          velocityScore      = 30;
    std::set<std::string> watchlist;        // empty by default
    int          recipientScore     = 60;
    int          flagThreshold      = 20;   // 0 <= flagThreshold < rejectThreshold
    int          rejectThreshold    = 60;
};
```

Validation rules (throwing `InvalidRiskConfiguration` on failure):
- `0 <= flagThreshold < rejectThreshold`
- `amountThreshold > 0`
- `velocityMax > 0`
- `velocityWindowSecs > 0`
- `amountScore >= 0`, `velocityScore >= 0`, `recipientScore >= 0`

`RiskEngine::reconfigure(config)` and `Blockchain::setRiskConfig(config)` build and validate all three standard rules before swapping state, preserving the previous configuration if any validation fails. Note that `reconfigure()` replaces the engine's rule list with the three standard rules from `RiskConfig` (any custom rules added via `addRule()` are not retained across `reconfigure()`).

---

## 5. Velocity History & Manual Review Policy

- **Deterministic evaluation time:** `Blockchain::submitTransaction()` uses `tx.getTimestamp()` as `RiskContext::evaluationTime` so evaluations are reproducible and testable.
- **Velocity history scope:** `RiskContext::recentTransactions` includes transactions from committed blocks, `pendingTransactions`, and `flaggedTransactions`. Previously `REJECTED` submissions are logged only in `riskReports` and are **not** counted toward velocity history.
- **Flagged queue isolation:** `minePendingTransactions()` only processes `pendingTransactions`; items in `flaggedTransactions` are never mined.
- **No fund reservation while flagged:** Funds are not reserved while a transaction sits in `flaggedTransactions`.
- **Manual approval policy:** `approveFlaggedTransaction(id)` acts as a human override and does **not** re-run risk scoring, but **does** re-run `isTransactionValid()` against current confirmed balances and pending outgoing transfers (plus block capacity). If validation fails, it returns `false` with an explanation and leaves the transaction in `flaggedTransactions` so the reviewer can reject it explicitly.

---

## 6. Limitations

- **Single-process simulator:** Runs in memory within one console process with no persistence across restarts.
- **No peer-to-peer networking or consensus:** Blocks are committed locally without proof-of-work or distributed agreement.
- **No digital signatures or account authorization:** Accounts are identified by string names; transactions are not cryptographically signed.
- **Demonstration thresholds:** Default `RiskConfig` values (`1000`, `3` txs / `300s`, scores `30`/`60`, thresholds `20`/`60`) are arbitrary educational defaults, not calibrated production parameters.
