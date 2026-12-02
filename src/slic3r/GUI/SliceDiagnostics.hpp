#pragma once

#include "I18N.hpp"

namespace Slic3r::GUI::SliceDiagnostics {

inline std::string object_outside_plate()
{
    return _u8L("An object is outside the printable volume of the current plate. "
                "Move it fully onto or off the plate, or adjust its height.");
}

inline std::string toolpath_conflict(bool involves_prime_tower)
{
    if (involves_prime_tower)
        return _u8L("Toolpaths from a model and the prime tower overlap. "
                    "Move the model or prime tower apart, then slice again.");
    return _u8L("Toolpaths from two model instances overlap. "
                "Move the instances farther apart or remove an extra instance, then slice again.");
}

} // namespace Slic3r::GUI::SliceDiagnostics
