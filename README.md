# Mini Blockchain Simulator with Rule-Based Transaction Risk Monitoring
 
A transaction-based blockchain simulator written in C++17 using Object-Oriented Programming. It also has a rule-based risk monitor that checks every transaction before it goes into the pending pool.
 
This is our End-Semester Group Project for Object Oriented Programming at IIIT Design & Manufacturing Kancheepuram (Department of CSE).
 
## Overview
 
- Accounts are created explicitly with initial balances.
- Each transaction is validated and risk-scored as `APPROVED`, `FLAGGED` or `REJECTED`.
- Approved transactions are grouped into blocks linked with SHA-256 hashes (OpenSSL).
- Chain validation detects tampering.
 
This is an educational single-process simulator. The risk rules are simple demo rules and not real fraud detection.
 
## Mid-Semester and End-Semester Versions
 
The project was built in two phases.
 
### Mid-Semester Version (core blockchain)
 
We built the basic blockchain first, using four classes: `Transaction`, `Block`, `Blockchain` and `HashUtil`.
 
- Transactions between two accounts with sender, receiver, amount, timestamp and ID
- Basic validation: both accounts must exist and be different, amount must be positive, and the sender must have enough balance after counting pending outgoing transactions
- Pending pool that stores valid transactions until a block is created
- Block creation with index, timestamp, transactions, previous hash and its own SHA-256 hash (OpenSSL EVP)
- Blockchain validation: indexes, stored hashes and previous-hash links
- Tampering demo on an isolated copy of a block
 
### End-Semester Version (risk monitoring)
 
We added a separate risk monitoring subsystem without changing the ledger logic. `Blockchain` just hands every valid transaction to `RiskEngine`.
 
- `RiskRule` abstract class with `AmountRule`, `VelocityRule` and `RecipientRule`
- `RiskEngine` that runs all rules, adds up the score and decides Approved, Flagged or Rejected
- `RiskContext` and `RiskReport` for transaction history and storing results
- Separate flagged queue with manual approve (revalidated first) and manual reject
- `RiskConfig` so thresholds and the watchlist can be changed at runtime, with validation
- `Money` class (operator overloading), `filterRecords` template and custom exceptions
- Console menu extended with options 8 to 12 for pending, flagged, review, reports and configuration
 
| | Mid-Semester | End-Semester |
|---|---|---|
| Classes | `Transaction`, `Block`, `Blockchain`, `HashUtil` | Added `RiskRule`, 3 rule classes, `RiskEngine`, `RiskContext`, `RiskReport`, `Money`, `TransactionUtils`, exceptions |
| Transaction path | Validate, then pending pool | Validate, risk assessment, then pending pool / flagged queue / rejected |
| OOP focus | Classes, encapsulation, composition | Inheritance, polymorphism, dynamic memory, operator overloading, templates, exceptions |
 
## Features
 
- Explicit account creation (transfers and balance queries never create accounts)
- Transactions with `std::int64_t` amounts and Unix-second timestamps
- Risk monitoring using `AmountRule`, `VelocityRule` and `RecipientRule`
- Separate review queue for flagged transactions (they are never mined unless manually approved)
- Risk thresholds and recipient watchlist can be changed at runtime
- Block creation with SHA-256 hashing through `HashUtil`
- Blockchain validation and a tampering demo
- Custom exceptions, operator overloading (`Money`) and function templates (`filterRecords`)
 
## Tech Stack
 
- C++17
- OpenSSL (SHA-256, linked with `-lcrypto`)
- GCC / G++ (MSYS2 UCRT64 on Windows)
- Git
 
## Project Structure
 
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
├── main.cpp
└── README.md
```
 
## Main Classes
 
| Class | Purpose |
|-------|---------|
| `Transaction` | Sender, receiver, amount, timestamp and generated ID |
| `Block` | Holds transactions, stores the previous hash and computes its own SHA-256 hash |
| `Blockchain` | Manages accounts, blocks, pending and flagged queues, the risk engine and reports |
| `RiskRule` | Abstract base class for all rules |
| `AmountRule`, `VelocityRule`, `RecipientRule` | The three risk rules |
| `RiskEngine` | Runs all rules and adds up the score |
| `RiskReport` | Stores the risk result of each transaction |
| `Money` | Integer currency class with overloaded operators and overflow checks |
| `HashUtil` | SHA-256 hashing using the OpenSSL EVP interface |
| `TerminalUI` | Console menu and dashboard |
 
## How a Transaction Flows
 
1. Create accounts.
2. Enter sender, receiver and amount.
3. Basic validation (accounts exist, amount is positive, enough balance after pending outflows).
4. `RiskEngine` evaluates the three rules and adds up the score.
5. The score decides the result:
   - Approved: goes to the pending pool
   - Flagged: goes to the review queue
   - Rejected: dropped
6. Flagged transactions can be approved (revalidated first) or rejected manually.
7. Mining groups approved transactions into a block and commits it to the chain.
8. Chain validation checks hashes, links and indexes.
 
## Risk Rules (default values)
 
| Rule | Triggers when | Default | Score |
|------|---------------|---------|-------|
| `AmountRule` | Amount is above the threshold | 1000 units | 30 |
| `VelocityRule` | Sender makes more than the allowed number of transactions in the time window | 3 transactions in 300 s | 30 |
| `RecipientRule` | Receiver is on the watchlist | Empty watchlist | 60 |
 
| Total score | Decision |
|-------------|----------|
| Below 20 | Approved |
| 20 to 59 | Flagged |
| 60 and above | Rejected |
 
The flag threshold must always be less than the reject threshold. If an invalid configuration is entered, the old one is kept.
 
## Setup
 
You need a C++17 compiler (`g++`), OpenSSL development libraries and Git.
 
### Windows (MSYS2)
 
1. Download and install MSYS2 from https://www.msys2.org/ (usually `C:\msys64`).
2. Open the **MSYS2 UCRT64** terminal.
3. Update packages:
```bash
pacman -Syu
```
4. Install the compiler, OpenSSL and Git:
```bash
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-openssl git
```
   (If you use MINGW64, install `mingw-w64-x86_64-toolchain` and `mingw-w64-x86_64-openssl` instead.)
5. Check the installation:
```bash
g++ --version
openssl version
```
6. Clone the repository:
```bash
git clone https://github.com/santhosh-ek2007-zen/Blockchain.git
cd Blockchain
```
 
To run from PowerShell, add `C:\msys64\ucrt64\bin` to your `PATH`.
 
### Linux
 
1. Install the compiler, OpenSSL headers and Git.
 
   Ubuntu / Debian:
```bash
sudo apt update
sudo apt install build-essential libssl-dev git
```
   Fedora:
```bash
sudo dnf install gcc-c++ openssl-devel git
```
   Arch:
```bash
sudo pacman -S --needed base-devel openssl git
```
2. Check the installation:
```bash
g++ --version
openssl version
```
3. Clone the repository:
```bash
git clone https://github.com/santhosh-ek2007-zen/Blockchain.git
cd Blockchain
```
 
## Build and Run
 
Run these from the repository root.
 
Windows (MSYS2):
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp src/Transaction.cpp src/Block.cpp src/Blockchain.cpp src/HashUtil.cpp src/TerminalUI.cpp src/AmountRule.cpp src/VelocityRule.cpp src/RecipientRule.cpp src/RiskEngine.cpp src/RiskReport.cpp src/Money.cpp -o blockchain.exe -lcrypto
```
 
Linux:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude main.cpp src/Transaction.cpp src/Block.cpp src/Blockchain.cpp src/HashUtil.cpp src/TerminalUI.cpp src/AmountRule.cpp src/VelocityRule.cpp src/RecipientRule.cpp src/RiskEngine.cpp src/RiskReport.cpp src/Money.cpp -o blockchain -lcrypto
```
 
Run:
```bash
# Windows PowerShell
.\blockchain.exe
 
# MSYS2 bash
./blockchain.exe
 
# Linux
./blockchain
```
 
If you get `openssl/evp.h: No such file or directory` or `cannot find -lcrypto`, the OpenSSL development package is missing for your toolchain. Install it as shown in the setup steps.
 
## Menu
 
| Option | Operation |
|:------:|-----------|
| 1 | Create account |
| 2 | Create and submit transaction |
| 3 | Mine approved pending transactions |
| 4 | Display blockchain |
| 5 | Check account balance |
| 6 | Validate blockchain |
| 7 | Run tampering demonstration |
| 8 | View pending transactions |
| 9 | View flagged transactions |
| 10 | Review a flagged transaction (approve / reject) |
| 11 | View latest risk assessment report |
| 12 | Configure risk thresholds and recipient watchlist |
| 0 | Exit |
 
### Quick demo
 
1. Create `Anish` (500), `Joshan` (500), `Rubesh` (5000) and `Santhosh` (0) using option 1.
2. Send 100 from Anish to Joshan. Risk score is 0 so it is approved.
3. Send 1500 from Rubesh to Joshan. It crosses the amount threshold, so it is flagged.
4. Make 4 transactions from Anish within 300 seconds. The 4th one is flagged by the velocity rule.
5. Add Santhosh to the watchlist (option 12), then send 50 from Joshan to Santhosh. Score is 60, so it is rejected.
6. Review the flagged queue (options 9 and 10), mine the approved transactions (option 3), then validate the chain (option 6).
7. Run option 7 to see how a tampered copy of a block gets a different hash while the real chain stays valid.
 
## OOP Concepts Used
 
This is how each OOP concept was mapped to our project.
 
### Classes and Objects
The system is split into classes where each one has one job: `Transaction` (a transfer), `Block` (a group of transactions), `Blockchain` (the whole ledger), `RiskEngine` (risk evaluation), `Money` (a monetary value) and the three rule classes. At runtime a `Blockchain` object works with `Transaction` objects and calls the `RiskEngine` to check them.
 
### Encapsulation
Data members are private and accessed only through public functions. `Money` keeps its value in a private `minorUnits` and exposes it through `getMinorUnits()` and the overloaded operators. `Blockchain` keeps its chain, pending and flagged queues, balances and risk reports private, so rules like "pending outflows never exceed the sender's balance" are enforced inside the class.
 
```cpp
class Money {
private:
    std::int64_t minorUnits;
public:
    std::int64_t getMinorUnits() const;
    Money operator+(const Money& other) const;
    Money operator-(const Money& other) const;
};
```
 
### Abstraction
`RiskRule` gives one interface for all rules, so `RiskEngine` does not need to know how each rule works inside. `HashUtil` hides the OpenSSL code behind a simple hash function. The menu also hides the internals, the user only picks operations like "submit transaction" or "mine".
 
### Inheritance
`AmountRule`, `VelocityRule` and `RecipientRule` inherit from `RiskRule`. Each one keeps its own data (amount threshold, max count and time window, watchlist). The custom exceptions `InvalidRiskConfiguration` and `RiskEvaluationError` inherit from `std::runtime_error`.
 
### Runtime Polymorphism
`RiskRule` has pure virtual functions that every rule overrides.
 
```cpp
virtual RuleResult evaluate(const Transaction& tx, const RiskContext& context) const = 0;
virtual std::string getName() const = 0;
```
 
`RiskEngine` stores `RiskRule` pointers and calls them in a loop, so the correct rule runs at runtime.
 
```cpp
for (const auto& rule : rules) {
    RuleResult result = rule->evaluate(tx, ctx);
}
```
 
New rules can be added by deriving a new class, without changing `RiskEngine`.
 
### Composition
`Block` contains a collection of `Transaction` objects. `Blockchain` contains a `RiskEngine` and collections of `Block` and `Transaction` objects.
 
### Dynamic Memory Allocation
`RiskEngine` creates the rule objects with `new` and stores them as `RiskRule` pointers. They are deleted in `clearRules()` when the engine is destroyed or reconfigured. Copy construction and copy assignment are disabled so the raw pointers are never copied by mistake. If building the new rule set fails halfway, the rules already created are deleted.
 
```cpp
built.push_back(new AmountRule(config.amountThreshold, config.amountScore));
```
 
### Operator Overloading
`Money` overloads `+`, `-`, `==`, `!=`, `<`, `<=`, `>`, `>=` and `<<`. Addition and subtraction check for overflow and underflow.
 
```cpp
Money total = first + second;
Money remaining = total - payment;
if (remaining >= payment) { /* compare Money objects */ }
```
 
### Exception Handling
Custom exceptions are used for specific failures:
- `InvalidRiskConfiguration`: thrown for invalid thresholds, and the old configuration is kept
- `RiskEvaluationError`: thrown when a rule fails during evaluation
- `HashComputationError`: thrown when an OpenSSL EVP call fails, so a block is never committed with a bad hash
 
The menu code uses try-catch so these errors do not crash the program.
 
### Function Templates
`filterRecords` in `TransactionUtils.h` takes any vector and a condition and returns the matching records. We use it to filter risk reports (for example, the ones that are not approved).
 
```cpp
template <typename T, typename Predicate>
std::vector<T> filterRecords(const std::vector<T>& records, Predicate pred) {
    std::vector<T> out;
    for (const auto& record : records) {
        if (pred(record)) out.push_back(record);
    }
    return out;
}
```
 
## Limitations
 
- Single-process simulator, no data is saved after exit
- No networking, proof-of-work or consensus
- No digital signatures or account authentication
- Risk rules are simple demo rules, not production fraud detection
 
## Future Work
 
- Persistent storage
- Multiple nodes and consensus
- Digital signatures
- More risk rules using the `RiskRule` interface
- ML-based anomaly detection
- GUI
 
## Team
 
| Member | Roll No. | Contribution |
|--------|----------|--------------|
| A Anish Patel | CS25B1085 | Transaction files: transaction creation and submission, ledger validation, balance checks and the pending pool |
| Joshan K | CS25B1086 | Block structure and mining, and the risk monitoring files (rules, score accumulation, recipient watchlist) |
| Rubesh BB | CS25B1099 | Documentation and report, supporting diagrams and demo write-ups |
| Santhosh EK | CS25B1100 | Blockchain files (chain management, linking, integrity validation, tampering detection) and integration of all modules through the menu interface |
 
All members worked together on debugging, integration testing and the final demo.
 
## References
 
1. B. Stroustrup, *The C++ Programming Language*, 4th ed., Addison-Wesley, 2013.
2. OpenSSL Documentation: https://docs.openssl.org/
3. OpenSSL EVP Message Digest: https://docs.openssl.org/master/man3/EVP_DigestInit/
4. C++ Reference: https://en.cppreference.com/
5. MSYS2: https://www.msys2.org/
