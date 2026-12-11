#pragma once
#include "libslic3r/Config.hpp"
#include <stdexcept>
#include <string>

namespace orca::mobile::slicing::detail {
// The caller supplies the real definition's concrete option (including its
// nullable representation and enum map). Do not re-enter profile migration.
inline void restore_typed_option(Slic3r::ConfigOption& option,const std::string& serialized)
{
    if(!option.deserialize(serialized,false))throw std::invalid_argument("SOURCE_EFFECTIVE_CONFIG_VALUE_INVALID");
    if(option.serialize()!=serialized)throw std::runtime_error("SOURCE_EFFECTIVE_CONFIG_READBACK_MISMATCH");
}
}
