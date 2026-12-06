#include "../include/VelocityRule.h"
#include "../include/RiskExceptions.h"
#include "../include/TransactionUtils.h"

#include <limits>
#include <string>
#include <vector>

VelocityRule::VelocityRule(std::size_t maxTransactions, std::int64_t windowSeconds, int riskScore)
    : maxTransactions(maxTransactions), windowSeconds(windowSeconds), riskScore(riskScore) {
    if (maxTransactions == 0) {
        throw InvalidRiskConfiguration("VelocityRule maxTransactions must be greater than zero.");
    }
    if (windowSeconds <= 0) {
        throw InvalidRiskConfiguration("VelocityRule windowSeconds must be positive.");
    }
    if (riskScore < 0) {
        throw InvalidRiskConfiguration("VelocityRule riskScore cannot be negative.");
    }
}

RuleResult VelocityRule::evaluate(const Transaction& tx, const RiskContext& context) const {
    RuleResult result;
    result.ruleName = getName();

    std::vector<Transaction> recentBySender;

        for (std::size_t i = 0; i < context.recentTransactions.size(); i++) {

            const Transaction& prior = context.recentTransactions[i];
            if (prior.getSender() != tx.getSender()) {
                continue;
            }
            const std::int64_t t = prior.getTimestamp();
            if (t > context.evaluationTime) {
                continue;
            }
            if (context.evaluationTime >=
                std::numeric_limits<std::int64_t>::min() + windowSeconds) {
                if (t > context.evaluationTime - windowSeconds) {
                    recentBySender.push_back(prior);
                }
            }
            else {
                recentBySender.push_back(prior);
            }
        }
        const std::size_t priorCount = recentBySender.size();
        if (priorCount + 1 > maxTransactions) {
            result.triggered = true;
            result.score = riskScore;
            result.reason = "Sender '" + tx.getSender() + "' submitted " +
                            std::to_string(priorCount + 1) + " transactions within " +
                            std::to_string(windowSeconds) + "s window (limit: " +
                            std::to_string(maxTransactions) + ").";
        } else {
            result.triggered = false;
            result.score = 0;
            result.reason.clear();
        }

    return result;
}

std::string VelocityRule::getName() const {
    return "VelocityRule";
}

std::size_t VelocityRule::getMaxTransactions() const {
    return maxTransactions;
}

std::int64_t VelocityRule::getWindowSeconds() const {
    return windowSeconds;
}

int VelocityRule::getRiskScore() const {
    return riskScore;
}
