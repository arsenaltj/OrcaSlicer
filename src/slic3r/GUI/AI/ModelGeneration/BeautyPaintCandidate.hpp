#pragma once

#include "BeautyPaintVersion.hpp"
#include "ModelPreview3D.hpp"

namespace Slic3r::GUI {
struct BeautyPaintCandidate {
    BeautyPaintCandidate(boost::filesystem::path model, boost::filesystem::path appearance)
        : files(std::move(model), std::move(appearance)) {}
    BeautyPaintVersionFiles files;
    StagedBeautyPaintVersion version;
    ModelPreview3D::PreparedModel preview;
};
} // namespace Slic3r::GUI
