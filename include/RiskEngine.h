#ifndef RISKENGINE_H
#define RISKENGINE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "RiskRule.h"

// Demonstration defaults for educational rule-based risk scoring.
struct RiskConfig {
    std::int64_t amountThreshold    = 1000;
    int          amountScore        = 30;
    std::size_t  velocityMax        = 3;
    std::int64_t velocityWindowSecs = 300;
    int          velocityScore      = 30;
    std::set<std::string> watchlist;        // empty by default
    int          recipientScore     = 60;
    int          flagThreshold      = 20;   // score >= 20 -> FLAGGED
    int          rejectThreshold    = 60;   // score >= 60 -> REJECTED
};

class RiskEngine {
private:
    std::vector<RiskRule*> rules;
    int flagThreshold;
    int rejectThreshold;
    RiskEngine(const RiskEngine& other);
    RiskEngine& operator=(const RiskEngine& other);

public:
    // Builds the three standard rules from the supplied RiskConfig.
    explicit RiskEngine(const RiskConfig& config = RiskConfig{});

    // Constructs an engine with no rules and explicit thresholds (for custom rule setups).
    RiskEngine(int flagScore, int rejectScore);

    ~RiskEngine();
    // Takes ownership of the dynamically allocated rule.
    void addRule(RiskRule* rule);
    void clearRules();
    RiskAssessment evaluate(const Transaction& tx, const RiskContext& ctx) const;

    void setThresholds(int flagScore, int rejectScore);

    // Atomically replaces rules with the three standard rules from config.
    // Custom rules added via addRule() are not retained after reconfigure().
    void reconfigure(const RiskConfig& config);

    int getFlagThreshold() const;
    int getRejectThreshold() const;
    std::size_t getRuleCount() const;
};

#endif
