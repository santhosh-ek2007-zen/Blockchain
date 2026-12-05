#include "../include/RiskReport.h"

#include <sstream>
#include <utility>

namespace {

std::string decisionToString(RiskDecision decision) {
    switch (decision) {
        case RiskDecision::APPROVED:
            return "APPROVED";
        case RiskDecision::FLAGGED:
            return "FLAGGED FOR REVIEW";
        case RiskDecision::REJECTED:
            return "REJECTED";
    }
    return "UNKNOWN";
}

} // namespace

RiskReport::RiskReport(std::string transactionId, RiskAssessment assessment)
    : transactionId(std::move(transactionId)), assessment(std::move(assessment)) {}

const std::string& RiskReport::getTransactionId() const {
    return transactionId;
}

const RiskAssessment& RiskReport::getAssessment() const {
    return assessment;
}

std::string RiskReport::toString() const {
    std::ostringstream ss;
    ss << "Transaction ID : " << transactionId << "\n"
       << "Decision       : " << decisionToString(assessment.decision) << "\n"
       << "Total Score    : " << assessment.totalScore << "\n"
       << "Rule Results   : " << assessment.ruleResults.size() << "\n";

    for (const RuleResult& res : assessment.ruleResults) {
        ss << "  - " << res.ruleName
           << " [" << (res.triggered ? "TRIGGERED" : "PASS") << "]"
           << " (score=" << res.score << ")";
        if (res.triggered && !res.reason.empty()) {
            ss << " : " << res.reason;
        }
        ss << "\n";
    }

    return ss.str();
}
