#pragma once

#include "libslic3r/Print.hpp"
#include "slic3r/Utils/DiagnosticLogs.hpp"
#include <nlohmann/json.hpp>
#include <boost/filesystem/fstream.hpp>
#include <boost/filesystem/operations.hpp>
#include <algorithm>
#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace Slic3r::GUI::SmartSlicingParameterLog {

using Json = nlohmann::json;

inline bool sensitive_field(const std::string& key)
{
    for (const char* pattern : {"password", "token", "api_key", "secret", "credential",
                                "print_host", "printhost", "serial_number", "account", "private_key"})
        if (key.find(pattern) != std::string::npos) return true;
    return false;
}

inline Json option_value(const std::string& key, const ConfigOption* option)
{
    if (!option) return nullptr;
    const bool textual = option->type() == coString || option->type() == coStrings;
    if (sensitive_field(key) || (textual && (key.find("gcode") != std::string::npos ||
        key.find("post_process") != std::string::npos || key.find("script") != std::string::npos)))
        return "<redacted>";
    const std::string value = option->serialize();
    if (textual && (value.find(":/") != std::string::npos || value.find(":\\") != std::string::npos ||
        value.find("\\\\") != std::string::npos || (!value.empty() && value.front() == '/')))
        return "<redacted>";
    return textual ? Diagnostics::redact_log_text(value) : value;
}

inline bool same_option(const ConfigOption* a, const ConfigOption* b)
{
    return a != nullptr && b != nullptr && a->serialize() == b->serialize();
}

inline Json values(const ConfigBase& config)
{
    Json result = Json::object();
    for (const auto& key : config.keys()) result[key] = option_value(key, config.option(key));
    return result;
}

struct Process
{
    std::uint64_t request{0};
    std::int64_t plate{-1};
    std::string input, applied_input, goal, source, version;
    DynamicPrintConfig baseline, recommended, patch, manual;
};

inline Json parameters(const ConfigBase& actual, const Process& process,
                       const DynamicPrintConfig* local_manual = nullptr)
{
    Json result = Json::object();
    for (const auto& key : actual.keys()) {
        const auto* value = actual.option(key);
        const auto* base = process.baseline.option(key);
        const auto* recommendation = process.recommended.option(key);
        const auto* patch = process.patch.option(key);
        const char* source = "preset";
        if ((local_manual && local_manual->has(key)) || process.manual.has(key)) source = "manual_override";
        else if (same_option(value, recommendation) && (!patch || same_option(patch, recommendation)))
            source = "smart_recommendation";
        else if (patch || !same_option(value, base)) source = "native_adjustment";
        result[key] = {{"baseline", option_value(key, base)},
                       {"recommended", option_value(key, recommendation)},
                       {"applied", option_value(key, value)}, {"source", source}};
    }
    return result;
}

struct VolumeSnapshot
{
    std::uint64_t id;
    int region;
    DynamicPrintConfig overrides;
};

struct LayerRangeSnapshot
{
    double z_min, z_max;
    std::optional<DynamicPrintConfig> overrides;
    std::vector<VolumeSnapshot> volumes;
};

struct ObjectSnapshot
{
    std::uint64_t id;
    DynamicPrintConfig config, overrides;
    std::vector<double> layer_profile;
    bool smart_layers;
    std::vector<int> regions;
    std::vector<LayerRangeSnapshot> layer_ranges;
};

struct NativeSnapshot
{
    DynamicPrintConfig config;
    std::map<int, DynamicPrintConfig> regions;
    std::vector<ObjectSnapshot> objects;
};

inline NativeSnapshot capture(const Print& native,
    const std::vector<std::pair<std::uint64_t, std::vector<double>>>& smart_layers)
{
    // Take owned values while Print still belongs to this completed task.
    NativeSnapshot result;
    result.config = native.full_print_config();
    auto remember_region = [&](const PrintRegion& region) {
        const int id = region.print_region_id();
        result.regions.try_emplace(id, region.config());
        return id;
    };
    for (const auto* object : native.objects()) {
        const auto& model = *object->model_object();
        ObjectSnapshot item{model.id().id, DynamicPrintConfig(object->config()), model.config.get(),
                            model.layer_height_profile.get(), false, {}, {}};
        item.smart_layers = std::any_of(smart_layers.begin(), smart_layers.end(), [&](const auto& layer) {
            return layer.first == item.id;
        });
        if (const auto* regions = object->shared_regions()) {
            for (const auto& range : regions->layer_ranges) {
                LayerRangeSnapshot layer{range.layer_height_range.first, range.layer_height_range.second, {}, {}};
                if (range.config) layer.overrides = *range.config;
                for (const auto& volume : range.volume_regions) {
                    if (volume.region && volume.model_volume)
                        layer.volumes.push_back({volume.model_volume->id().id, remember_region(*volume.region),
                                                 volume.model_volume->config.get()});
                }
                item.layer_ranges.push_back(std::move(layer));
            }
        }
        for (const auto& region : object->all_regions())
            item.regions.push_back(remember_region(region.get()));
        result.objects.push_back(std::move(item));
    }
    return result;
}

inline Json snapshot(const NativeSnapshot& native, const Process& process, Json statistics, bool automatic_tower)
{
    Json output = {{"schema_version", 1}, {"version", process.version}, {"request_id", process.request},
                   {"plate_id", process.plate}, {"reviewed_input", process.input}, {"applied_input", process.applied_input},
                   {"goal", process.goal}, {"recommendation_source", process.source}, {"statistics", std::move(statistics)},
                   {"parameters", parameters(native.config, process)},
                   {"plate_overrides", values(process.manual)}, {"automatic_tower", automatic_tower},
                   {"objects", Json::array()}};
    for (const auto& item : native.objects) {
        const auto& manual = item.overrides;
        Json object_snapshot = {{"object_id", item.id}, {"overrides", values(manual)},
                                {"parameters", parameters(item.config, process, &manual)},
                                {"layer_profile", item.layer_profile},
                                {"layer_profile_source", item.smart_layers ? "smart_recommendation" :
                                    item.layer_profile.empty() ? "preset" : "manual_override"},
                                {"regions", Json::array()}, {"layer_ranges", Json::array()}};
        for (const auto& range : item.layer_ranges) {
            Json layer = {{"z_min", range.z_min}, {"z_max", range.z_max}, {"volume_regions", Json::array()}};
            if (range.overrides) layer["overrides"] = values(*range.overrides);
            for (const auto& volume : range.volumes) {
                DynamicPrintConfig overrides(manual);
                if (range.overrides) overrides.apply(*range.overrides);
                overrides.apply(volume.overrides);
                layer["volume_regions"].push_back({{"volume_id", volume.id}, {"region_id", volume.region},
                    {"overrides", values(overrides)},
                    {"parameters", parameters(native.regions.at(volume.region), process, &overrides)}});
            }
            object_snapshot["layer_ranges"].push_back(std::move(layer));
        }
        for (int region : item.regions)
            object_snapshot["regions"].push_back({{"region_id", region},
                {"parameters", parameters(native.regions.at(region), process, &manual)}});
        output["objects"].push_back(std::move(object_snapshot));
    }
    return output;
}

inline boost::filesystem::path write(const boost::filesystem::path& directory, const Json& snapshot)
{
    namespace fs = boost::filesystem;
    static std::mutex writer_mutex;
    const std::lock_guard<std::mutex> lock(writer_mutex);
    fs::create_directories(directory);
    const auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const auto file = directory / ("smart-slice-" + std::to_string(stamp) + "-" +
        fs::unique_path("%%%%%%%%").string() + ".json");
    auto temporary = file;
    temporary += ".tmp";
    try {
        fs::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        stream << snapshot.dump(2, ' ', false, Json::error_handler_t::replace) << '\n';
        stream.close();
        if (!stream) throw std::runtime_error("Could not write the smart slicing parameter log");
        fs::rename(temporary, file);
    } catch (...) {
        boost::system::error_code ignored;
        fs::remove(temporary, ignored);
        throw;
    }
    std::vector<fs::path> logs;
    boost::system::error_code error;
    for (fs::directory_iterator it(directory, error), end; !error && it != end; it.increment(error)) {
        const auto candidate = it->path();
        if (candidate != file && candidate.filename().string().rfind("smart-slice-", 0) == 0 &&
            candidate.extension() == ".json" && fs::is_regular_file(it->symlink_status(error)))
            logs.push_back(candidate);
    }
    std::sort(logs.begin(), logs.end());
    constexpr size_t retained_count = 40;
    for (size_t index = 0; index + retained_count <= logs.size(); ++index)
        fs::remove(logs[index], error);
    return file;
}

} // namespace Slic3r::GUI::SmartSlicingParameterLog
