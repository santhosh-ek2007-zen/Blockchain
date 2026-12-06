#include "../include/RiskEngine.h"
#include "../include/AmountRule.h"
#include "../include/RecipientRule.h"
#include "../include/RiskExceptions.h"
#include "../include/VelocityRule.h"

#include <exception>
#include <limits>
#include <string>
#include <vector>

static void validateThresholds(int flagScore, int rejectScore) {
    if (flagScore < 0 || flagScore >= rejectScore) {
        throw InvalidRiskConfiguration(
            "Risk thresholds must satisfy 0 <= flagThreshold < rejectThreshold."
        );
    }
}

static std::vector<RiskRule*> buildStandardRules(const RiskConfig& config) {
    validateThresholds(config.flagThreshold, config.rejectThreshold);
    std::vector<RiskRule*> built;
    try {
        built.push_back(
            new AmountRule(config.amountThreshold, config.amountScore)
        );
        built.push_back(
            new VelocityRule(
                config.velocityMax,
                config.velocityWindowSecs,
                config.velocityScore
            )
        );
        built.push_back(
            new RecipientRule(config.watchlist, config.recipientScore)
        );
    }
    catch (...) {
        for (std::size_t i = 0; i < built.size(); i++) {
            delete built[i];
        }

        throw;
    }
    return built;
}

RiskEngine::RiskEngine(const RiskConfig& config)
    : flagThreshold(config.flagThreshold), rejectThreshold(config.rejectThreshold) {
    reconfigure(config);
}

RiskEngine::RiskEngine(int flagScore, int rejectScore)
    : flagThreshold(flagScore), rejectThreshold(rejectScore) {
    validateThresholds(flagScore, rejectScore);
}

RiskEngine::~RiskEngine() {
    clearRules();
}

void RiskEngine::clearRules() {
    for (std::size_t i = 0; i < rules.size(); i++) {
        delete rules[i];
    }
    rules.clear();
}

void RiskEngine::addRule(RiskRule* rule) {
    if (rule == nullptr) {
        throw InvalidRiskConfiguration("Cannot add a null risk rule.");
    }
    try {
        rules.push_back(rule);
    }
    catch (...) {
        delete rule;
        throw;
    }
}

RiskAssessment RiskEngine::evaluate(const Transaction& tx, const RiskContext& ctx) const {
    RiskAssessment assessment;
    assessment.ruleResults.reserve(rules.size());

    int totalScore = 0;

    for (const auto& rule : rules) {
        if (rule == nullptr) {
            throw RiskEvaluationError("Encountered null risk rule during evaluation.");
        }

        const std::string ruleName = rule->getName();
        RuleResult res;
        try {
            res = rule->evaluate(tx,ctx);
        } 
        catch (const std::exception& e) {
            throw RiskEvaluationError("Rule '" + ruleName + "' failed: " + e.what());
        } 
        catch (...) {
            throw RiskEvaluationError("Rule '" + ruleName + "' failed with unknown error.");
        }

        if (res.triggered) {
            if (res.score < 0) {
                throw RiskEvaluationError("Rule '" + ruleName + "' returned a negative score.");
            }
            if (totalScore > std::numeric_limits<int>::max() - res.score) {
                totalScore = std::numeric_limits<int>::max();
            } else {
                totalScore += res.score;
            }
        } 
        else {
            res.score = 0;
        }

        assessment.ruleResults.push_back(res);
    }

    assessment.totalScore = totalScore;
    if (totalScore >= rejectThreshold) {
        assessment.decision = RiskDecision::REJECTED;
    } else if (totalScore >= flagThreshold) {
        assessment.decision = RiskDecision::FLAGGED;
    } else {
        assessment.decision = RiskDecision::APPROVED;
    }

    return assessment;
}

void RiskEngine::setThresholds(int flagScore, int rejectScore) {
    validateThresholds(flagScore, rejectScore);
    flagThreshold = flagScore;
    rejectThreshold = rejectScore;
}

void RiskEngine::reconfigure(const RiskConfig& config) {
    // Build the new rules before deleting the existing rules.
    std::vector<RiskRule*> nextRules = buildStandardRules(config);
    // Exchange ownership of the two vectors.
    rules.swap(nextRules);
    // nextRules now contains the old rules.
    for (std::size_t i = 0; i < nextRules.size(); i++) {
        delete nextRules[i];
    }
    flagThreshold = config.flagThreshold;
    rejectThreshold = config.rejectThreshold;
}

int RiskEngine::getFlagThreshold() const {
    return flagThreshold;
}

int RiskEngine::getRejectThreshold() const {
    return rejectThreshold;
}

std::size_t RiskEngine::getRuleCount() const {
    return rules.size();
}
