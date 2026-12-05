#include "../include/AmountRule.h"
#include "../include/RiskExceptions.h"

#include <string>

AmountRule::AmountRule(std::int64_t threshold, int riskScore)
    : threshold(threshold), riskScore(riskScore) {
    if (threshold <= 0) {
        throw InvalidRiskConfiguration("AmountRule threshold must be positive.");
    }
    if (riskScore < 0) {
        throw InvalidRiskConfiguration("AmountRule riskScore cannot be negative.");
    }
}

RuleResult AmountRule::evaluate(const Transaction& tx, const RiskContext& context) const {
    (void)context;
    RuleResult result;
    result.ruleName = getName();

    if (tx.getAmount() > threshold) {
        result.triggered = true;
        result.score = riskScore;
        result.reason = "Transfer amount (" + std::to_string(tx.getAmount()) +
                        ") exceeds threshold (" + std::to_string(threshold) + ").";
    } else {
        result.triggered = false;
        result.score = 0;
        result.reason.clear();
    }

    return result;
}

std::string AmountRule::getName() const {
    return "AmountRule";
}

std::int64_t AmountRule::getThreshold() const {
    return threshold;
}

int AmountRule::getRiskScore() const {
    return riskScore;
}

void AmountRule::setThreshold(std::int64_t newThreshold) {
    if (newThreshold <= 0) {
        throw InvalidRiskConfiguration("AmountRule threshold must be positive.");
    }
    threshold = newThreshold;
}
