#include "SmartSliceApplier.hpp"

#include "libslic3r/Config.hpp"
#include "libslic3r/Model.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/PrintConfig.hpp"

#include <algorithm>
#include <cmath>
#include <memory>

namespace Slic3r::GUI {
namespace {

template<class Option>
void set_if_present(DynamicPrintConfig& config, const DynamicPrintConfig& base,
                    const char* key, std::unique_ptr<Option> value, DynamicPrintConfig* recommended_options)
{
    if (base.option(key) == nullptr)
        return; // A profile may legitimately omit an optional capability.
    if (recommended_options) recommended_options->set_key_value(key, value->clone());
    config.set_key_value(key, value.release());
}

template<class Enum>
bool enum_value(const std::string& id, int& value)
{
    const auto& values = ConfigOptionEnum<Enum>::get_enum_values();
    const auto found = values.find(id);
    if (found == values.end())
        return false;
    value = found->second;
    return true;
}

bool finite_positive(double value)
{
    return std::isfinite(value) && value > 0.0;
}

void set_diagnostic(std::string* diagnostic, const char* value)
{
    if (diagnostic != nullptr)
        *diagnostic = value;
}

} // namespace

SmartSliceApplier::SmartSliceApplier(const Model* model, DynamicPrintConfig base_config,
                                     StartSliceFn start_slice)
    : m_model(model), m_base_config(std::move(base_config)), m_start_slice(std::move(start_slice))
{}

bool SmartSliceApplier::BuildConfig(
    const DynamicPrintConfig& base_config,
    const AI::SmartSlicing::SliceRecommendation& selected_plan,
    DynamicPrintConfig& output_config,
    std::string* diagnostic,
    DynamicPrintConfig* recommended_options)
{
    output_config = base_config;
    if (recommended_options) *recommended_options = DynamicPrintConfig{};
    if (selected_plan.keep_current_process) {
        if (selected_plan.support_on_build_plate_only)
            set_if_present(output_config, base_config, "support_on_build_plate_only",
                std::make_unique<ConfigOptionBool>(*selected_plan.support_on_build_plate_only), recommended_options);
        return true;
    }
    if (!finite_positive(selected_plan.layer_height_mm) ||
        selected_plan.layer_height_mm > 0.8 || selected_plan.wall_loops < 1 ||
        selected_plan.wall_loops > 12 || selected_plan.sparse_infill_density_percent < 0.0 ||
        selected_plan.sparse_infill_density_percent > 100.0 ||
        !finite_positive(selected_plan.outer_wall_speed_mm_s) ||
        !finite_positive(selected_plan.line_width_mm)) {
        set_diagnostic(diagnostic, "smart_slice_plan_out_of_range");
        return false;
    }

    bool uniform_nozzles = true;
    if (const auto* nozzles = base_config.option<ConfigOptionFloats>("nozzle_diameter");
        nozzles != nullptr && !nozzles->values.empty()) {
        const auto [smallest, largest] = std::minmax_element(nozzles->values.begin(), nozzles->values.end());
        uniform_nozzles = std::abs(*largest - *smallest) <= 1e-6;
        const bool invalid_width = uniform_nozzles &&
            (selected_plan.line_width_mm < *smallest * 0.90 || selected_plan.line_width_mm > *largest * 1.25);
        if (!std::all_of(nozzles->values.begin(), nozzles->values.end(), finite_positive) ||
            selected_plan.layer_height_mm > std::min(0.8, *largest * 0.75) || invalid_width) {
            set_diagnostic(diagnostic, "smart_slice_plan_physical_bounds");
            return false;
        }
    }

    set_if_present(output_config, base_config, "layer_height",
                   std::make_unique<ConfigOptionFloat>(selected_plan.layer_height_mm), recommended_options);
    set_if_present(output_config, base_config, "wall_loops",
                   std::make_unique<ConfigOptionInt>(selected_plan.wall_loops), recommended_options);
    set_if_present(output_config, base_config, "sparse_infill_density",
                   std::make_unique<ConfigOptionPercent>(selected_plan.sparse_infill_density_percent), recommended_options);
    // Active nozzle limits constrain the recommendation's layer height.
    // Keep Orca's native line width on a mixed-diameter machine so a narrow
    // support nozzle does not replace the model's wall width.
    if (uniform_nozzles)
        set_if_present(output_config, base_config, "outer_wall_line_width",
                       std::make_unique<ConfigOptionFloatOrPercent>(selected_plan.line_width_mm, false), recommended_options);
    set_if_present(output_config, base_config, "outer_wall_speed",
                   std::make_unique<ConfigOptionFloatsNullable>(1, selected_plan.outer_wall_speed_mm_s), recommended_options);
    set_if_present(output_config, base_config, "enable_support",
                   std::make_unique<ConfigOptionBool>(selected_plan.enable_support), recommended_options);
    set_if_present(output_config, base_config, "support_threshold_angle",
                   std::make_unique<ConfigOptionInt>(static_cast<int>(std::lround(
                       std::clamp(selected_plan.support_threshold_angle_deg, 25.0, 75.0)))), recommended_options);

    int pattern = 0;
    const auto& infill_id = selected_plan.sparse_infill_pattern;
    if (!enum_value<InfillPattern>(infill_id == "lines" ? "line" : infill_id, pattern)) {
        set_diagnostic(diagnostic, "smart_slice_infill_pattern_unavailable");
        return false;
    }
    set_if_present(output_config, base_config, "sparse_infill_pattern",
                   std::make_unique<ConfigOptionEnum<InfillPattern>>(static_cast<InfillPattern>(pattern)), recommended_options);

    const std::string support_id = selected_plan.enable_support ? selected_plan.support_type : "none";
    int support = 0;
    if (!enum_value<SupportType>(support_id, support)) {
        // Native profiles use "tree(auto)"/"tree" and "none" is represented
        // by enable_support=false; only reject a requested enabled type.
        if (selected_plan.enable_support) {
            set_diagnostic(diagnostic, "smart_slice_support_type_unavailable");
            return false;
        }
    } else {
        set_if_present(output_config, base_config, "support_type",
                       std::make_unique<ConfigOptionEnum<SupportType>>(static_cast<SupportType>(support)), recommended_options);
    }

    if (base_config.option("wall_generator") != nullptr) {
        const auto generator = selected_plan.arachne_wall_generator ?
            PerimeterGeneratorType::Arachne : PerimeterGeneratorType::Classic;
        set_if_present(output_config, base_config, "wall_generator",
                       std::make_unique<ConfigOptionEnum<PerimeterGeneratorType>>(generator), recommended_options);
    }
    if (selected_plan.support_on_build_plate_only)
        set_if_present(output_config, base_config, "support_on_build_plate_only",
            std::make_unique<ConfigOptionBool>(*selected_plan.support_on_build_plate_only), recommended_options);
    return true;
}

bool SmartSliceApplier::ApplyAndExecute(
    Print* current_print, const AI::SmartSlicing::SliceRecommendation& selected_plan,
    std::string* diagnostic) const
{
    if (current_print == nullptr || m_model == nullptr) {
        set_diagnostic(diagnostic, "smart_slice_print_or_model_unavailable");
        return false;
    }
    DynamicPrintConfig effective;
    if (!BuildConfig(m_base_config, selected_plan, effective, diagnostic))
        return false;
    bool apply_attempted = false;
    const auto rollback = [&]() {
        if (!apply_attempted)
            return;
        try {
            // Print::apply is the native invalidation boundary. Reapplying the
            // captured base config restores that boundary when scheduling the
            // official slice cannot be started.
            current_print->apply(*m_model, m_base_config);
        } catch (...) {
            // Preserve the original diagnostic; rollback failure is recorded by
            // the owning workflow's normal Print validation path.
        }
    };
    try {
        apply_attempted = true;
        current_print->apply(*m_model, std::move(effective));
        if (current_print->empty()) {
            rollback();
            set_diagnostic(diagnostic, "smart_slice_print_apply_empty");
            return false;
        }
        if (!m_start_slice || !m_start_slice()) {
            rollback();
            set_diagnostic(diagnostic, "smart_slice_scheduler_not_started");
            return false;
        }
    } catch (...) {
        rollback();
        set_diagnostic(diagnostic, "smart_slice_apply_exception");
        return false;
    }
    if (diagnostic != nullptr)
        diagnostic->clear();
    return true;
}

} // namespace Slic3r::GUI
