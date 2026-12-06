#ifndef RISKEXCEPTIONS_H
#define RISKEXCEPTIONS_H

#include <stdexcept>

class InvalidRiskConfiguration : public std::runtime_error {
public:
    InvalidRiskConfiguration(const std::string& message)
        : std::runtime_error(message) {
    }
};

class RiskEvaluationError : public std::runtime_error {
public:
    RiskEvaluationError(const std::string& message)
        : std::runtime_error(message) {
    }
};

#endif
