#include "test_framework.h"
#include "Money.h"

#include <limits>
#include <sstream>
#include <stdexcept>

int main() {
    Money a(150);
    Money b(50);

    CHECK_EQ(a.getMinorUnits(), static_cast<std::int64_t>(150));
    CHECK_EQ((a + b).getMinorUnits(), static_cast<std::int64_t>(200));
    CHECK_EQ((a - b).getMinorUnits(), static_cast<std::int64_t>(100));

    CHECK(a == Money(150));
    CHECK(a != b);
    CHECK(b < a);
    CHECK(b <= a);
    CHECK(a <= Money(150));
    CHECK(a > b);
    CHECK(a >= b);
    CHECK(a >= Money(150));

    std::ostringstream oss;
    oss << a;
    CHECK_EQ(oss.str(), std::string("150"));

    // Overflow and underflow checks
    constexpr std::int64_t maxVal = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t minVal = std::numeric_limits<std::int64_t>::min();

    CHECK_THROWS(Money(maxVal) + Money(1), std::overflow_error);
    CHECK_THROWS(Money(minVal) + Money(-1), std::underflow_error);
    CHECK_THROWS(Money(minVal) - Money(1), std::underflow_error);
    CHECK_THROWS(Money(maxVal) - Money(-1), std::overflow_error);

    return testfw::finish();
}
