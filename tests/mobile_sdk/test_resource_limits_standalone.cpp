// Pure input-boundary executable; no SDK/Core library is linked or loaded.
#include "orca_mobile_slicing_sdk/resource_limits.hpp"
#include <iostream>
#include <limits>
using nlohmann::json;
using orca::mobile::slicing::detail::resource_limits;
int main()
{
    int checked = 0;
    const auto check = [&](bool result) { if (!result) throw std::runtime_error("resource limit mismatch"); ++checked; };
    const auto defaults = resource_limits(json::object());
    check(defaults.maxThreads == 4);
    check(defaults.maxRecommendationMs == 600000);
    check(defaults.maxMemoryBytes == 2147483648ULL);
    const auto small = resource_limits({{"maxThreads", 1}, {"maxRecommendationMs", 17}, {"maxMemoryBytes", 123456789}});
    check(small.maxThreads == 1); check(small.maxRecommendationMs == 17); check(small.maxMemoryBytes == 123456789);
    const auto caps = resource_limits({{"maxThreads", std::numeric_limits<uint64_t>::max()},
        {"maxRecommendationMs", std::numeric_limits<uint64_t>::max()}, {"maxMemoryBytes", std::numeric_limits<uint64_t>::max()}});
    check(caps.maxThreads == 4); check(caps.maxRecommendationMs == 600000); check(caps.maxMemoryBytes == 2147483648ULL);
    for (const char* key : {"maxThreads", "maxRecommendationMs", "maxMemoryBytes"})
        for (const auto& value : json::array({-1, std::numeric_limits<int64_t>::min(), 0, 1.5, 1.0, true, false, nullptr, "1", json::array({1}), json::object()})) {
            bool rejected = false;
            try { resource_limits(json{{key, value}}); }
            catch (const std::invalid_argument& error) { rejected = error.what() == std::string("INVALID_RESOURCE_LIMIT:") + key; }
            check(rejected);
        }
    for (const auto& invalid : json::array({nullptr, true, 1, "request", json::array()})) {
        bool rejected = false;
        try { resource_limits(invalid); } catch (const std::invalid_argument&) { rejected = true; }
        check(rejected);
    }
    std::cout << checked << " resource boundary checks passed; no SDK runtime exercised\n";
}
