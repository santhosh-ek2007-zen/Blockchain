#ifndef MONEY_H
#define MONEY_H

#include <cstdint>
#include <ostream>

class Money {
private:
    std::int64_t minorUnits;

public:
    explicit Money(std::int64_t units = 0);

    std::int64_t getMinorUnits() const;

    Money operator+(const Money& other) const;
    Money operator-(const Money& other) const;

    bool operator==(const Money& other) const;
    bool operator!=(const Money& other) const;
    bool operator<(const Money& other) const;
    bool operator<=(const Money& other) const;
    bool operator>(const Money& other) const;
    bool operator>=(const Money& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Money& money);
};

#endif
