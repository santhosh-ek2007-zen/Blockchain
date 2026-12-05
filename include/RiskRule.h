#ifndef RISKRULE_H
#define RISKRULE_H

#include <string>
#include <vector>
#include "RiskContext.h"
#include "Transaction.h"

enum class RiskDecision {
    APPROVED,
    FLAGGED,
    REJECTED
};

struct RuleResult {
    bool triggered = false;
    int score = 0;               // 0 when not triggered
    std::string ruleName;
    std::string reason;          // human-readable; non-empty when triggered
};

struct RiskAssessment {
    RiskDecision decision = RiskDecision::APPROVED;
    int totalScore = 0;
    std::vector<RuleResult> ruleResults;   // one entry per rule, triggered or not
};

class RiskRule {
public:
    virtual RuleResult evaluate(const Transaction& tx, const RiskContext& context) const = 0;
    virtual std::string getName() const = 0;
    virtual ~RiskRule() = default;
};

#endif
