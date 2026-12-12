#pragma once
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace orca::mobile::slicing::detail {
struct ResourceLimits {
    int maxThreads = 4;
    int64_t maxRecommendationMs = 600000;
    uint64_t maxMemoryBytes = 2147483648ULL;
};

// JSON conversion must precede neither sign nor integer validation: get<uint64_t>
// wraps negatives and get<int> truncates fractions. Preserve upper-cap clamping
// for positive integer callers, but reject malformed or nonpositive budgets.
inline uint64_t positive_resource_limit(const nlohmann::json& request, const char* key, uint64_t cap)
{
    if (!request.contains(key)) return cap;
    const auto& value = request.at(key);
    uint64_t number = 0;
    if (value.is_number_unsigned()) number = value.get<uint64_t>();
    else if (value.is_number_integer()) {
        const auto signedNumber = value.get<int64_t>();
        if (signedNumber > 0) number = static_cast<uint64_t>(signedNumber);
    }
    if (number == 0) throw std::invalid_argument(std::string("INVALID_RESOURCE_LIMIT:") + key);
    return std::min(number, cap);
}

inline ResourceLimits resource_limits(const nlohmann::json& request)
{
    if (!request.is_object()) throw std::invalid_argument("INVALID_RESOURCE_LIMIT:request");
    return {static_cast<int>(positive_resource_limit(request, "maxThreads", 4)),
        static_cast<int64_t>(positive_resource_limit(request, "maxRecommendationMs", 600000)),
        positive_resource_limit(request, "maxMemoryBytes", 2147483648ULL)};
}

inline nlohmann::json resource_limit_capabilities()
{
    return {{"resourceLimitsVersion", 1}, {"maxWorkers", 1}, {"maxThreads", 4},
        {"maxRecommendationMs", 600000}, {"maxMemoryBytes", 2147483648ULL},
        {"resourceLimitInput", "positive-json-integer-upper-capped"}};
}
}
