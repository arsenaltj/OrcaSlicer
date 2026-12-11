#pragma once

#include "../AI/ModelGeneration/ModelGenerationHost.hpp"

#include <string_view>

namespace Slic3r::GUI {

enum class SmartCreationInputMode { Image, Text };

inline bool smart_creation_has_description(std::string_view prompt)
{
    // Recognize ASCII whitespace and the full-width space used by Chinese input.
    while (!prompt.empty()) {
        if (std::string_view(" \t\r\n\v\f").find(prompt.front()) != std::string_view::npos)
            prompt.remove_prefix(1);
        else if (prompt.substr(0, 3) == "\xE3\x80\x80")
            prompt.remove_prefix(3);
        else
            return true;
    }
    return false;
}

inline ModelGenerationUIInput smart_creation_submission_input(ModelGenerationUIInput input,
    SmartCreationInputMode mode, bool image_ready)
{
    if (mode != SmartCreationInputMode::Image || !image_ready)
        input.image_path.clear();
    if (mode != SmartCreationInputMode::Text)
        input.prompt.clear();
    return input;
}

inline const char* smart_creation_missing_input(const ModelGenerationUIInput& input, SmartCreationInputMode mode)
{
    if (mode == SmartCreationInputMode::Image)
        return input.image_path.empty() ? "smart_missing_image" : nullptr;
    return smart_creation_has_description(input.prompt) ? nullptr : "smart_missing_description";
}

inline SmartCreationInputMode smart_creation_history_mode(const ModelGenerationUIInput& input, bool image_ready)
{
    return !image_ready && smart_creation_has_description(input.prompt) ?
        SmartCreationInputMode::Text : SmartCreationInputMode::Image;
}

} // namespace Slic3r::GUI
