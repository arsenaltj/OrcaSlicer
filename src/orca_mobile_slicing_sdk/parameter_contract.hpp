#pragma once
#include <nlohmann/json.hpp>
namespace orca::mobile::slicing {
// Shared by both capability entry points and parameter metadata. This signals
// implemented command syntax, never platform qualification or per-key scope.
inline nlohmann::json parameter_command_capabilities()
{
    return {{"parameterCommandVersion",1},{"parameterCommandTypes",{"setParameters","resetParameters"}},
        {"parameterSetScopes",{"project","object","part"}},{"parameterResetScopes",{"object","part"}},
        {"parameterScopeMetadata","sdkWriteScopes"},{"parameterJournalOwner","caller"}};
}
}
