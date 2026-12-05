#ifndef RISKEXCEPTIONS_H
#define RISKEXCEPTIONS_H

#include <stdexcept>

class InvalidRiskConfiguration : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

class RiskEvaluationError : public std::runtime_error {
    using std::runtime_error::runtime_error;
};

#endif
