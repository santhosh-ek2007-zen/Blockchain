#include "../include/RecipientRule.h"
#include "../include/RiskExceptions.h"

#include <utility>

RecipientRule::RecipientRule(const std::set<std::string>& watchlist, int riskScore)
    : watchlist(watchlist), riskScore(riskScore) {
    if (riskScore < 0) {
        throw InvalidRiskConfiguration("RecipientRule riskScore cannot be negative.");
    }
}

RuleResult RecipientRule::evaluate(const Transaction& tx, const RiskContext& context) const {
    (void)context;
    RuleResult result;
    result.ruleName = getName();

    if (watchlist.find(tx.getReceiver()) != watchlist.end()) {
        result.triggered = true;
        result.score = riskScore;
        result.reason = "Receiver '" + tx.getReceiver() + "' is on the monitored watchlist.";
    } else {
        result.triggered = false;
        result.score = 0;
        result.reason.clear();
    }

    return result;
}

std::string RecipientRule::getName() const {
    return "RecipientRule";
}

void RecipientRule::updateWatchlist(std::set<std::string> newWatchlist) {
    watchlist = std::move(newWatchlist);
}

void RecipientRule::addToWatchlist(const std::string& address) {
    if (!address.empty()) {
        watchlist.insert(address);
    }
}

void RecipientRule::removeFromWatchlist(const std::string& address) {
    watchlist.erase(address);
}

const std::set<std::string>& RecipientRule::getWatchlist() const {
    return watchlist;
}

int RecipientRule::getRiskScore() const {
    return riskScore;
}
