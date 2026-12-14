#pragma once

#include "ExternalWorkbenchModel.hpp"
#include "slic3r/GUI/AI/Model/ModelFilePath.hpp"
#include "ModelHistoryOpen.hpp"
#include "ModelHistoryRepairIndex.hpp"
#include "ModelLibraryRepository.hpp"
#include "ModelLibraryDeletion.hpp"
#include "ModelPreview3D.hpp"
#include "ModelGenerationPresentation.hpp"
#include "WorkbenchHistoryEvidence.hpp"

namespace Slic3r::GUI {
inline bool prepare_history_preview(std::shared_ptr<ModelPreview3D::PreparedModel>& prepared,
    const std::shared_ptr<ModelHistoryOpenRequest>& request,
    const std::shared_ptr<ModelHistoryMetadata>& history_metadata, std::string& error,
    const std::function<bool()>& canceled)
{
    if (canceled()) return false;
    const auto& root = request->root;
    const auto original = request->entry;
    if (request->selection.model_path.empty()) request->selection = original;
    if (ModelLibraryDeletion::removed(root, original.job_id, original.model_path)) {
        error = "该历史模型已删除，请选择其他模型。";
        return false;
    }
    if (!request->expected_model_sha256.empty() &&
        AI::model_artifact_sha256(original.model_path) != request->expected_model_sha256) {
        error = "模型内容已变化，请重新打开模型后重试。";
        return false;
    }
    using Stage = ModelHistoryOpenEvent::Stage;
    const auto progress = [&](Stage stage) {
        if (!canceled() && request->progress) request->progress(stage);
    };
    progress(Stage::Validating);
    // A creator may hand off a downloaded mirror while the sidebar registers
    // the task-directory copy. Such requests have no sidebar index yet. Build
    // it here, or refresh a stale one, through the same background reader.
    if (!request->restoring && (!request->repairs || !request->repairs->current())) {
        const auto entries = ModelLibraryRepository::read(root, request->canceled);
        if (canceled()) return false;
        request->repairs = entries.empty() ? nullptr : entries.front().repair_index;
    }
    auto original_record = std::make_shared<ModelHistoryMetadata>();
    const auto record_path = [&](const ModelLibraryEntry& entry) {
        return root / "downloads" / ("orcaslicer-ai-" + entry.job_id + ".json");
    };
    const auto prepare = [&](const ModelLibraryEntry& entry,
                             std::shared_ptr<ModelPreview3D::PreparedModel>& model,
                             const std::shared_ptr<ModelHistoryMetadata>& record) {
        model = std::make_shared<ModelPreview3D::PreparedModel>();
        progress(Stage::Reading);
        const auto record_file = record_path(entry);
        for (const auto& scene : request->cached_scenes) {
            if (scene->model != entry.model_path || scene->record != record_file ||
                scene->generated != request->generated) continue;
            auto proof = std::make_shared<VerifiedModelFiles>();
            if (canceled() || !proof->verify(scene->model, scene->model_hash) ||
                !proof->verify(scene->record, scene->record_hash, true)) break;
            const bool current = std::all_of(scene->dependencies.begin(), scene->dependencies.end(),
                [&](const auto& dependency) {
                    return !canceled() && proof->verify(dependency.path, dependency.sha256, dependency.missing);
                });
            if (!current) break;
            if (!scene->record_hash.empty() &&
                (!record->read(record_file, canceled) || record->fingerprint() != scene->record_hash)) break;
            model->history_scene = scene;
            model->reuse_history_scene = true;
            model->path = entry.model_path;
            model->artifact_sha256 = scene->model_hash;
            model->geometry_id = scene->geometry;
            model->installation_files = std::move(proof);
            return true;
        }
        return ModelPreview3D::prepare_model(entry.model_path, *model, error, {},
            record_file, true, canceled, record.get());
    };
    const auto certified = [&](const ModelLibraryEntry& entry,
                               const ModelPreview3D::PreparedModel& model) {
        WorkbenchCheckResult restored;
        progress(Stage::Validating);
        const auto appearance = model.reuse_history_scene ? model.history_scene->appearance :
            model.semantic_source ? model.semantic_source->content_id : model.artifact_sha256;
        if (!read_validated_workbench_history_check(entry.model_path, record_path(entry),
                model.artifact_sha256, model.geometry_id, appearance, restored, canceled, &request->record_hash)) return false;
        request->check = std::move(restored);
        return true;
    };
    const auto candidates = request->repairs && !request->restoring
        ? request->repairs->candidates(original.model_path) : std::vector<ModelHistoryRepairIndex::Node>{};
    bool might_be_certified = false;
    if (!candidates.empty()) {
        boost::filesystem::ifstream input(AI::model_io_path(record_path(original)), std::ios::binary);
        const auto summary = nlohmann::json::parse(input, [](int depth, nlohmann::json::parse_event_t event,
                                                            nlohmann::json& value) {
            return event != nlohmann::json::parse_event_t::key || depth != 1 ||
                value.get_ref<const std::string&>() == "workbench_check_certificate";
        }, false);
        might_be_certified = summary.is_object() && summary.contains("workbench_check_certificate");
    }
    const bool prepared_original = candidates.empty() || might_be_certified;
    const bool original_loaded = prepared_original && prepare(original, prepared, original_record);
    const auto original_error = error;
    if (canceled()) return false;
    // A specifically selected checked version always wins, including recolors.
    if (original_loaded && certified(original, *prepared)) {
        *history_metadata = std::move(*original_record);
        return true;
    }
    const auto original_model = prepared;
    if (request->repairs && !request->restoring) {
        for (const auto& candidate : candidates) {
            if (canceled()) return false;
            if (ModelLibraryDeletion::removed(root, candidate.job_id, candidate.model)) continue;
            progress(Stage::Validating);
            if (!request->repairs->current_chain(candidate, original.model_path, canceled)) continue;
            ModelLibraryEntry entry;
            entry.model_path = candidate.model;
            entry.job_id = candidate.job_id;
            auto record = std::make_shared<ModelHistoryMetadata>();
            if (!prepare(entry, prepared, record) || canceled() || !certified(entry, *prepared) ||
                !request->repairs->current_chain(candidate, original.model_path, canceled)) {
                request->check.reset();
                continue;
            }
            const auto& metadata = record->restoration_fields();
            const auto path_field = [&](const char* key) {
                const auto relative = metadata.value(key, std::string{});
                const auto path = root / relative;
                boost::system::error_code ec;
                return !relative.empty() && ModelGenerationPresentation::path_is_inside(root, path) &&
                    boost::filesystem::is_regular_file(AI::model_io_path(path), ec) && !ec ? path : boost::filesystem::path{};
            };
            entry.reference_image_path = path_field("reference_image_path");
            entry.ai_image_path = path_field("ai_image_path");
            entry.color_intent_path = path_field("color_intent_path");
            entry.color_intent_schema = metadata.value("color_intent_schema", std::string{});
            entry.color_intent_sha256 = metadata.value("color_intent_sha256", std::string{});
            entry.palette = metadata.value("palette", std::vector<std::string>{});
            entry.palette_roles = metadata.value("palette_roles", std::map<std::string, std::string>{});
            entry.use_printable_colors = metadata.value("use_printable_colors", false);
            entry.title = wxString::FromUTF8(metadata.value("prompt", candidate.job_id));
            request->entry = std::move(entry);
            *history_metadata = std::move(*record);
            error.clear();
            return true;
        }
    }
    request->check.reset();
    if (!prepared_original) {
        error.clear();
        const bool loaded = prepare(original, prepared, original_record);
        *history_metadata = std::move(*original_record);
        return loaded;
    }
    error = original_error;
    prepared = original_model;
    *history_metadata = std::move(*original_record);
    if (original_loaded) {
        error.clear();
        if (request->restoring && request->previous_check &&
            request->previous_check->model_sha256 == prepared->artifact_sha256)
            request->check = request->previous_check;
    }
    return original_loaded;
}

// The resolver may replace its shared_ptr while selecting a repaired artifact.
// Return that final pointer across the worker/GUI boundary, never capture the
// initially empty allocation in a separately constructed completion handler.
struct ModelPreviewLoadResult {
    std::shared_ptr<ModelPreview3D::PreparedModel> prepared;
    std::string error;
    const char* stage {"reading"};
};

inline ModelPreviewLoadResult prepare_model_preview_load(const boost::filesystem::path& path,
    const boost::filesystem::path& metadata_path,
    const std::shared_ptr<ModelHistoryMetadata>& history_metadata,
    const std::shared_ptr<ModelHistoryOpenRequest>& history_open,
    const std::function<bool()>& stopped, bool share_exact_vertices, bool workbench_entry = false)
{
    ModelPreviewLoadResult result;
    result.prepared = std::make_shared<ModelPreview3D::PreparedModel>();
    if (history_open && !history_metadata) {
        result.error = "模型归档记录无效。";
        return result;
    }
    try {
        const bool ready = history_open
            ? prepare_history_preview(result.prepared, history_open, history_metadata, result.error, stopped)
            : ModelPreview3D::prepare_model(path, *result.prepared, result.error, {}, metadata_path,
                true, stopped, history_metadata.get());
        if (!ready) {
            if (result.error.empty()) result.error = "模型预览准备已取消。";
            return result;
        }
        const bool reused = result.prepared->reuse_history_scene;
        if (history_open && !reused && !history_open->generated && !result.prepared->color_trial) {
            const auto& saved = history_metadata->restoration_fields();
            const auto source = saved.is_object() ? saved.value("source", std::string{}) : std::string{};
            const bool generation_palette = source == "text" || source == "image" || source == "text_image";
            std::vector<PreviewPalette::Color> colors;
            if ((!workbench_entry || !generation_palette) && saved.is_object() &&
                saved.contains("palette") && saved["palette"].is_array() &&
                saved["palette"].size() <= PreviewPalette::max_preview_colors) {
                for (const auto& item : saved["palette"]) {
                    const wxColour color(item.is_string() ? wxString::FromUTF8(item.get_ref<const std::string&>()) : wxString{});
                    if (!color.IsOk()) { colors.clear(); break; }
                    colors.push_back({color.Red() / 255.f, color.Green() / 255.f, color.Blue() / 255.f});
                }
            }
            if (!workbench_entry && colors.empty()) colors = std::move(result.prepared->discrete_colors);
            if (!colors.empty() || !workbench_entry) result.prepared->history_colors = std::move(colors);
        }
        result.stage = "render_geometry";
        if (history_open && history_open->progress && !stopped())
            history_open->progress(ModelHistoryOpenEvent::Stage::Preview);
        if (!reused) result.prepared->prepare_render_geometry(stopped, share_exact_vertices);
        const auto* saved_record = history_metadata ? &history_metadata->restoration_fields() : nullptr;
        const bool has_external_model = saved_record && saved_record->contains("external_model");
        if (has_external_model && !external_workbench_model((*saved_record)["external_model"])) {
            result.error = "模型归档记录无效。";
            return result;
        }
        if (workbench_entry && !reused && !stopped() && !has_external_model) {
            result.stage = "default_palette";
            result.prepared->prepare_default_workbench_palette();
        }
        if (stopped()) { result.error = "模型预览准备已取消。"; return result; }
        if (history_open) {
            result.stage = "file_validation";
            const auto& selection = history_open->selection;
            const auto& resolved = history_open->entry;
            if (ModelLibraryDeletion::removed(history_open->root, selection.job_id, selection.model_path) ||
                ModelLibraryDeletion::removed(history_open->root, resolved.job_id, resolved.model_path)) {
                result.error = "该历史模型在加载期间已删除，请选择其他模型。";
                return result;
            }
            history_open->model_hash = result.prepared->artifact_sha256;
            const auto record = history_open->root / "downloads" /
                ("orcaslicer-ai-" + history_open->entry.job_id + ".json");
            if (reused) {
                history_open->record_hash = result.prepared->history_scene->record_hash;
                history_open->verified_files = result.prepared->installation_files;
            } else {
                if (!history_open->check) history_open->record_hash = AI::model_artifact_sha256(record);
                auto proof = std::make_shared<VerifiedModelFiles>();
                if (!proof->verify(resolved.model_path, history_open->model_hash) ||
                    !proof->verify(record, history_open->record_hash, true)) {
                    result.error = "历史模型或检查凭证在加载期间发生变化，请重新打开。";
                } else {
                    history_open->verified_files = std::move(proof);
                    const auto& model = *result.prepared;
                    const auto& appearance = model.original_appearance;
                    // Optional editing caches have their own lifetimes and require a full restore.
                    const auto& saved = history_metadata->restoration_fields();
                    const bool has_edit_cache = saved.contains("semantic_region_evidence") ||
                        saved.contains("secondary_region_evidence") || saved.contains("portrait_shape_reference") ||
                        saved.contains("portrait_color_blocks") || saved.contains("printer_filament_restore");
                    if (!has_edit_cache && !model.external_texture_dependencies &&
                        (history_open->record_hash.empty() || history_metadata->fingerprint() == history_open->record_hash) &&
                        (!saved.contains("native_portrait_partition") || model.native_workbench_checkpoint) &&
                        (model.original_appearance_error.empty() || appearance.valid())) {
                        auto scene = std::make_shared<ModelHistoryScene>();
                        scene->model = resolved.model_path;
                        scene->record = record;
                        scene->model_hash = model.artifact_sha256;
                        scene->record_hash = history_open->record_hash;
                        scene->geometry = model.geometry_id;
                        scene->appearance = model.semantic_source ? model.semantic_source->content_id : model.artifact_sha256;
                        scene->generated = history_open->generated;
                        if (model.installation_files) scene->dependencies = model.installation_files->identities();
                        if (appearance.valid()) {
                            scene->dependencies.push_back({appearance.origin_model, appearance.origin_sha256});
                            scene->dependencies.push_back({appearance.carrier_model, appearance.carrier_sha256});
                        }
                        if (model.native_workbench_checkpoint) {
                            const auto& ref = model.native_workbench_checkpoint->reference;
                            const boost::filesystem::path cache(boost::nowide::widen(ref.value("cache_path", std::string{})));
                            const auto digest = AI::model_artifact_sha256(cache);
                            if (!digest.empty()) scene->dependencies.push_back({cache, digest});
                            else scene.reset();
                        }
                        result.prepared->history_scene = std::move(scene);
                    }
                }
            }
        }
        if (result.error.empty()) result.stage = "prepared";
    } catch (const std::exception& failure) { result.error = failure.what(); }
    return result;
}

// A failed presentation does not undo an already published check. Resolve it
// through the same read-only index and full evidence validation as history,
// before the native producer is allowed to create another carrier.
inline std::optional<ModelPreviewLoadResult> prepare_published_workbench_retry(
    const std::shared_ptr<ModelHistoryOpenRequest>& request,
    const std::function<bool()>& stopped, bool share_exact_vertices)
{
    if (stopped()) return {};
    const auto entries = ModelLibraryRepository::read(request->root, request->canceled);
    if (entries.empty() || stopped()) return {};
    request->repairs = entries.front().repair_index;
    if (!request->repairs || request->repairs->candidates(request->entry.model_path).empty()) return {};
    auto metadata = std::make_shared<ModelHistoryMetadata>();
    // A retry re-enters the workbench. An empty history display palette would
    // otherwise suppress both the automatic basis and the region corrections.
    auto result = prepare_model_preview_load(request->entry.model_path, {}, metadata, request,
        stopped, share_exact_vertices, /*workbench_entry=*/true);
    if (stopped() || !request->check) return {};
    if (result.error.empty() && (!result.prepared->native_workbench_checkpoint ||
        !result.prepared->native_portrait_partition || !result.prepared->native_portrait_partition->valid()))
        result.error = "已发布检查成果的预览数据未能完整恢复，请重新打开；原成果已保留。";
    // A valid publication with a failed CPU presentation remains a reuse
    // result. Its error must not fall through into another expensive repair.
    return result;
}

} // namespace Slic3r::GUI
