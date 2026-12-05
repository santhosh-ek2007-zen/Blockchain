#include "../include/Money.h"

#include <limits>
#include <stdexcept>

Money::Money(std::int64_t units) : minorUnits(units) {}

std::int64_t Money::getMinorUnits() const {
    return minorUnits;
}

Money Money::operator+(const Money& other) const {
    constexpr std::int64_t maxVal = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t minVal = std::numeric_limits<std::int64_t>::min();

    if (other.minorUnits > 0 && minorUnits > maxVal - other.minorUnits) {
        throw std::overflow_error("Money addition overflow.");
    }
    if (other.minorUnits < 0 && minorUnits < minVal - other.minorUnits) {
        throw std::underflow_error("Money addition underflow.");
    }
    return Money(minorUnits + other.minorUnits);
}

Money Money::operator-(const Money& other) const {
    constexpr std::int64_t maxVal = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t minVal = std::numeric_limits<std::int64_t>::min();

    if (other.minorUnits < 0 && minorUnits > maxVal + other.minorUnits) {
        throw std::overflow_error("Money subtraction overflow.");
    }
    if (other.minorUnits > 0 && minorUnits < minVal + other.minorUnits) {
        throw std::underflow_error("Money subtraction underflow.");
    }
    return Money(minorUnits - other.minorUnits);
}

bool Money::operator==(const Money& other) const {
    return minorUnits == other.minorUnits;
}

bool Money::operator!=(const Money& other) const {
    return minorUnits != other.minorUnits;
}

bool Money::operator<(const Money& other) const {
    return minorUnits < other.minorUnits;
}

bool Money::operator<=(const Money& other) const {
    return minorUnits <= other.minorUnits;
}

bool Money::operator>(const Money& other) const {
    return minorUnits > other.minorUnits;
}

bool Money::operator>=(const Money& other) const {
    return minorUnits >= other.minorUnits;
}

std::ostream& operator<<(std::ostream& os, const Money& money) {
    return os << money.minorUnits;
}
