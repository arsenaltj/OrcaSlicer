#include "slic3r/GUI/ModelGenerationPanel.hpp"

#include "ModelGenerationPresentation.hpp"
#include "ModelPreview3D.hpp"
#include "ModelViewportFacts.hpp"
#include "ModelHistoryPreview.hpp"
#include "LocalModelImportState.hpp"
#include "libslic3r/Geometry.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/GUI_Utils.hpp"

#include <boost/filesystem.hpp>

#include <wx/simplebook.h>
#include <wx/stattext.h>
#include <wx/weakref.h>

#include <chrono>
#include <utility>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;


wxWindow* ModelGenerationPanel::build_import_settings(wxWindow* parent)
{
    m_import_settings_panel = new wxPanel(parent);
    m_import_settings_panel->SetBackgroundColour(wxColour(250, 251, 251));
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(section_label(m_import_settings_panel, _L("导入设置")), 0, wxEXPAND | wxBOTTOM, FromDIP(6));
    auto* color_row = new wxBoxSizer(wxHORIZONTAL);
    color_row->Add(new wxStaticText(m_import_settings_panel, wxID_ANY, _L("颜色处理")),
                   0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(10));
    m_import_color_mode = new wxChoice(m_import_settings_panel, wxID_ANY);
    m_import_color_mode->Append(_L("完整颜色匹配（支持叠色，推荐）"));
    m_import_color_mode->Append(_L("自动匹配当前耗材"));
    m_import_color_mode->Append(_L("单色导入"));
    m_import_color_mode->Append(_L("简单匹配耗材槽"));
    m_import_color_mode->SetSelection(0);
    m_import_color_mode->SetToolTip(
        _L("默认打开完整颜色匹配窗口，可预览并选择叠色方案后确认导入；自动匹配仅使用当前物理耗材；单色导入忽略模型颜色。"));
    color_row->Add(m_import_color_mode, 1, wxALIGN_CENTER_VERTICAL);
    sizer->Add(color_row, 0, wxEXPAND | wxBOTTOM, FromDIP(6));

    auto* source_row = new wxBoxSizer(wxHORIZONTAL);
    source_row->Add(new wxStaticText(m_import_settings_panel, wxID_ANY, _L("配色来源")),
                    0, wxALIGN_CENTER_VERTICAL | wxRIGHT, FromDIP(10));
    m_import_color_source = new wxChoice(m_import_settings_panel, wxID_ANY);
    m_import_color_source->Append(_L("沿用当前试色（如已开启）"));
    m_import_color_source->Append(_L("从模型原色重新配色"));
    m_import_color_source->SetSelection(0);
    m_import_color_source->SetToolTip(_L("未开启试色时，直接从原色开始。重新配色可在匹配窗口调整目标颜色数量；两种方式都保留已保存的局部改色。目标颜色数量不等于实体耗材数量。"));
    source_row->Add(m_import_color_source, 1, wxALIGN_CENTER_VERTICAL);
    sizer->Add(source_row, 0, wxEXPAND | wxBOTTOM, FromDIP(6));
    m_import_settings_panel->SetSizer(sizer);
    return m_import_settings_panel;
}

void ModelGenerationPanel::load_model_preview_async(boost::filesystem::path path,
    std::vector<std::string> palette,
    std::function<void(size_t, Vec3d, size_t, double)> loaded,
    std::function<void(std::string)> failed, const boost::filesystem::path& metadata_path,
    std::shared_ptr<ModelHistoryMetadata> history_metadata, std::function<bool()> may_install,
    std::shared_ptr<ModelHistoryOpenRequest> history_open)
{
    // Refreshing controls can destroy the history card that supplied these arguments.
    // Own the inputs before refreshing or dispatching the worker.
    if (m_shutdown || m_preview_loading) return;
    if (path != m_displayed_model_path)
        m_model_preview->close_workbench_palette_popups();
    m_model_preview->set_library_thumbnail_root(generated_models_root());
    const auto* local=local_model_import_state(m_library_import);
    const auto local_cancel=local && local->parsing ? local->cancel : nullptr;
    size_t triangles = 0, colors = 0; Vec3d dimensions;
    // Explicit history navigation restores persisted state, not unsaved cached edits.
    if (metadata_path.empty() &&
        m_model_preview->try_use_current_model(path, palette, triangles, dimensions, colors)) {
        if(local_cancel) complete_local_model_import(m_library_import,local_cancel,false);
        loaded(triangles, dimensions, colors, 0.0);
        ensure_workbench_check();
        return;
    }
    m_preview_loading = true; m_busy = true;
    m_preview_canceled = std::make_shared<std::atomic<bool>>(false);
    const auto canceled = m_preview_canceled;
    const bool share_exact_vertices = !m_model_preview->retains_surface_attributes();
    const bool workbench_entry = m_role == Role::WorkbenchAssets;
    refresh_controls();
    const uint64_t sequence = m_sequence;
    wxWeakRef<ModelGenerationPanel> weak(this);
    if (history_open) {
        history_open->worker_pending = true;
        if (history_open->cached_scenes.empty() && !history_open->reuse_failed)
            history_open->cached_scenes = m_model_preview->reusable_history_scenes();
    }
    auto launch = [weak, path, palette, sequence, loaded, failed, metadata_path, local_cancel, canceled,
                   history_metadata, share_exact_vertices, workbench_entry, may_install, history_open] {
        if (!weak || weak->m_shutdown) return;
        auto* self = weak.get();
        if (history_open && history_open->canceled) {
            if (!history_open->worker_finished([self, sequence, canceled] {
                    if (sequence == self->m_sequence && self->m_preview_canceled == canceled) {
                        self->m_preview_loading = false; self->m_busy = false;
                    }
                })) self->refresh_controls();
            return;
        }
        try {
            const auto start = std::chrono::steady_clock::now();
            const auto task = self->m_preview_task_scope.begin(path.string());
            const bool accepted = Presentation::background_tasks().submit(task,
                [path, metadata_path, local_cancel, canceled, history_metadata, sequence,
                 share_exact_vertices, workbench_entry, history_open](const Presentation::TaskContext& context) {
                    BOOST_LOG_TRIVIAL(info) << "[ModelPreviewLoad] worker started request="
                        << (history_open ? history_open->generation : sequence)
                        << " sequence=" << sequence << " history=" << bool(history_open);
                    const auto stopped = [&context, canceled, local_cancel, history_open] {
                        return context.canceled() || canceled->load() || (local_cancel && local_cancel->load()) ||
                            (history_open && history_open->canceled.load());
                    };
                    if (history_open && history_open->before_parse && !stopped())
                        history_open->before_parse(stopped);
                    return prepare_model_preview_load(path, metadata_path, history_metadata, history_open,
                        stopped, share_exact_vertices, workbench_entry);
                }, [weak, path, palette, sequence, start, loaded, failed, local_cancel, canceled,
                    metadata_path, history_metadata, may_install, history_open, task](Presentation::TaskResult<ModelPreviewLoadResult> outcome) mutable {
                    if (!weak || weak->m_shutdown) return;
                    if (history_open && !history_open->worker_pending) return;
                    auto* self = weak.get();
                    auto result = outcome.value ? std::move(*outcome.value) : ModelPreviewLoadResult{};
                    auto prepared = std::move(result.prepared);
                    std::string error = std::move(result.error);
                    if (outcome.error) {
                        try { std::rethrow_exception(outcome.error); }
                        catch (const std::exception& failure) { error = failure.what(); }
                        catch (...) { error = "模型预览准备失败。"; }
                    }
                    if (!prepared && error.empty()) error = "模型预览准备已取消。";
                    const auto settle = [self, sequence, canceled, history_open] {
                        if (sequence != self->m_sequence || self->m_preview_canceled != canceled) return;
                        self->m_preview_loading = false; self->m_busy = false;
                        BOOST_LOG_TRIVIAL(info) << "[ModelPreviewLoad] settled request="
                            << (history_open ? history_open->generation : sequence)
                            << " canceled=" << bool(history_open && history_open->canceled.load());
                    };
                    if (history_open) {
                        if (history_open->worker_finished(settle)) return;
                    } else settle();
                    if (sequence != self->m_sequence || self->m_preview_canceled != canceled) {
                        if (local_cancel) complete_local_model_import(self->m_library_import, local_cancel, true);
                        return;
                    }
                    if (!self->m_preview_task_scope.matches(task) || outcome.canceled) {
                        if (local_cancel) complete_local_model_import(self->m_library_import, local_cancel, true);
                        if (sequence == self->m_sequence) {
                            self->m_preview_loading = false; self->m_busy = false;
                            failed({});
                        }
                        return;
                    }
                    self->m_preview_loading = false;
                    self->m_busy = false;
                    if(local_cancel && local_cancel->load()) {
                        complete_local_model_import(self->m_library_import,local_cancel,true);
                        failed({});
                        return;
                    }
                    if (sequence != self->m_sequence || canceled->load() ||
                        (error.empty() && may_install && !may_install())) {
                        if(local_cancel) complete_local_model_import(self->m_library_import,local_cancel,true);
                        if (history_open && !history_open->canceled && sequence == self->m_sequence && !canceled->load()) {
                            BOOST_LOG_TRIVIAL(error) << "[ModelPreviewLoad] failed stage=gui_validation request="
                                << history_open->generation << " reason=changed_asset_or_evidence";
                            failed("历史模型或检查凭证在加载期间发生变化，请重新打开。");
                        } else self->refresh_controls();
                        return;
                    }
                    if (local_cancel) complete_local_model_import(self->m_library_import, local_cancel, !error.empty());
                    size_t triangles = 0, colors = 0; Vec3d dimensions;
                    const auto& actual_palette = history_open ? history_open->entry.palette : palette;
                    if (history_open && history_open->restoring && self->m_model_preview->restore_retained_history_model(
                            history_open->entry.model_path, actual_palette, triangles, dimensions, colors)) {
                        // Restore the exact former scene, even if its file vanished
                        // during preparation. A changed source never regains proof.
                        if (!history_open->previous_check || !history_open->verified_files ||
                            !history_open->verified_files->current() || self->m_model_preview->model_sha256() !=
                                history_open->model_hash) history_open->check.reset();
                        else history_open->check = history_open->previous_check;
                        history_open->verified_files.reset();
                        loaded(triangles, dimensions, colors, 0.0);
                        self->ensure_workbench_check();
                        return;
                    }
                    if (!error.empty()) {
                        BOOST_LOG_TRIVIAL(error) << "[ModelPreviewLoad] failed stage=" << result.stage
                            << " request=" << (history_open ? history_open->generation : sequence) << " reason=" << error;
                        failed(error); return;
                    }
                    self->invalidate_printer_filament_trial_for_model_change();
                    if (history_open && !history_open->restoring && error.empty()) {
                        history_open->installed = true; // GL/appearance failure also needs rollback.
                        self->m_model_preview->retain_history_rollback(true);
                    }
                    const bool reused = prepared->reuse_history_scene;
                    if (reused && !self->m_model_preview->reuse_verified_history_scene(
                            prepared->history_scene, actual_palette, triangles, dimensions, colors)) {
                        history_open->installed = false;
                        history_open->reuse_failed = true;
                        history_open->cached_scenes.clear();
                        history_open->verified_files.reset();
                        history_open->check.reset();
                        history_open->entry = history_open->selection;
                        self->load_model_preview_async(path, palette, loaded, failed, metadata_path,
                            history_metadata, may_install, history_open);
                        return;
                    }
                    if (!reused && !self->m_model_preview->load_prepared_model(
                            std::move(*prepared), actual_palette, triangles, dimensions, colors, error)) {
                        BOOST_LOG_TRIVIAL(error) << "[ModelPreviewLoad] failed stage=gui_install"
                            << " request=" << (history_open ? history_open->generation : sequence)
                            << " reason=" << error;
                        failed(error); return;
                    }
                    BOOST_LOG_TRIVIAL(info) << "[ModelPreviewLoad] installed request="
                        << (history_open ? history_open->generation : sequence) << " triangles=" << triangles
                        << " scene_cache=" << (reused ? "hit" : "miss");
                    if (history_open) history_open->verified_files.reset();
                    loaded(triangles, dimensions, colors,
                        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
                    self->ensure_workbench_check();
                }, Presentation::TaskPriority::Visible);
            if (!accepted) throw std::runtime_error("模型预览任务暂时无法启动。");
        } catch (const std::exception& e) {
            const auto settle = [self, sequence, canceled] {
                if (sequence == self->m_sequence && self->m_preview_canceled == canceled) {
                    self->m_preview_loading = false; self->m_busy = false;
                }
            };
            if (history_open) {
                if (history_open->worker_finished(settle)) return;
            } else settle();
            if (sequence != self->m_sequence || self->m_preview_canceled != canceled) return;
            if (local_cancel) complete_local_model_import(self->m_library_import, local_cancel, true);
            failed(e.what());
        }
    };
    // Begin has laid out and painted the retained page/loading card. Yield this
    // event before any parser or restoration work, while keeping the busy gate.
    if (history_open && !history_open->restoring) CallAfter(std::move(launch));
    else launch();
}

void ModelGenerationPanel::download_model_preview(uint64_t sequence)
{
    if (!m_ready || m_job_id.empty() || m_shutdown)
        return;
    if ((m_artifact_format != "obj" && m_artifact_format != "glb")) {
        m_artifact_download_started = false;
        m_status->SetLabel(_L("支持预览和导入 OBJ、GLB 模型。"));
        m_result_summary->SetLabel(_L("当前生成结果不是受支持的 OBJ 或 GLB 格式。"));
        refresh_controls();
        return;
    }
    if (m_artifact_format == "obj" && m_artifact_color_encoding != "vertex_colors") {
        m_artifact_download_started = false;
        m_status->SetLabel(_L("生成的模型不包含受支持的顶点颜色。"));
        m_result_summary->SetLabel(_L("缺少颜色信息，无法继续彩色模型流程。"));
        refresh_controls();
        return;
    }

    m_artifact_path = temp_path(m_job_id, m_artifact_format);
    m_color_intent_path.clear();
    m_busy = true;
    update_progress(m_model_progress.download(0, 0), 4, _L("下载模型"));
    m_status->SetLabel(_L("正在下载并校验生成的模型..."));
    m_model_stats->SetLabel(_L("正在加载模型..."));
    m_model_preview_message->SetLabel(_L("下载完成后将在此处显示彩色 3D 预览。"));
    refresh_controls();

    wxWeakRef<ModelGenerationPanel> weak(this);
    m_client.download_artifact(m_job_id, m_artifact_format, m_artifact_path,
        [weak, sequence](boost::filesystem::path path) mutable {
            if (!weak)
                return;
            wxGetApp().CallAfter([weak, sequence, path = std::move(path)]() mutable {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence)
                    return;
                weak->m_artifact_path = path;
                if (weak->m_color_intent_schema.empty()) {
                    weak->finish_model_preview_download(path, sequence);
                    return;
                }
                weak->m_status->SetLabel(_L("正在校验模型颜色意图与模型的绑定..."));
                weak->m_color_intent_path = temp_path(weak->m_job_id + "-color-intent", "json");
                weak->m_client.download_color_intent(
                    weak->m_job_id, weak->m_color_intent_schema, weak->m_color_intent_sha256,
                    path, weak->m_color_intent_path,
                    [weak, sequence, path](boost::filesystem::path manifest_path) mutable {
                        if (!weak)
                            return;
                        wxGetApp().CallAfter([weak, sequence, path = std::move(path),
                                              manifest_path = std::move(manifest_path)]() mutable {
                            if (!weak || weak->m_shutdown || sequence != weak->m_sequence)
                                return;
                            weak->m_color_intent_path = std::move(manifest_path);
                            weak->finish_model_preview_download(path, sequence);
                        });
                    },
                    [weak, sequence, path](std::string error) mutable {
                        if (!weak)
                            return;
                        wxGetApp().CallAfter([weak, sequence, path, error = std::move(error)]() {
                            if (!weak || weak->m_shutdown || sequence != weak->m_sequence)
                                return;
                            weak->m_color_intent_path.clear();
                            weak->m_color_intent_schema.clear(); weak->m_color_intent_sha256.clear();
                            weak->m_result_summary->SetLabel(_L("颜色清单不可用，将使用模型自身颜色：") + from_u8(error));
                            weak->finish_model_preview_download(path, sequence);
                        });
                    });
            });
        },
        [weak, sequence](std::string error) mutable {
            if (!weak)
                return;
            wxGetApp().CallAfter([weak, sequence, error = std::move(error)]() {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence)
                    return;
                weak->m_busy = false;
                weak->m_artifact_download_started = false;
                weak->m_model_preview_ready = false;
                weak->m_status->SetLabel(_L("模型下载失败，请重试。"));
                weak->m_result_summary->SetLabel(_L("下载错误：") + from_u8(error));
                weak->m_model_stats->SetLabel(_L("模型尚未下载"));
                weak->refresh_controls();
            });
        },
        [weak, sequence](size_t received, size_t total) {
            if (!weak) return;
            wxGetApp().CallAfter([weak, sequence, received, total] {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence || !weak->m_busy ||
                    weak->m_preview_loading || weak->m_model_preview_ready) return;
                weak->update_progress(weak->m_model_progress.download(received, total), 4, _L("下载模型"));
                weak->publish_ui_state();
            });
        });
}

void ModelGenerationPanel::finish_model_preview_download(const boost::filesystem::path& path, uint64_t sequence, bool manifest_checked)
{
    if (m_shutdown || sequence != m_sequence)
        return;
    if (!manifest_checked && !m_color_intent_schema.empty()) {
        const auto task = m_artifact_validation_scope.begin(path.string(), Presentation::TaskLifetime::Session);
        const auto manifest = m_color_intent_path;
        const auto schema = m_color_intent_schema, hash = m_color_intent_sha256;
        wxWeakRef<ModelGenerationPanel> weak(this);
        if (Presentation::background_tasks().submit(task,
            [path, manifest, schema, hash](const Presentation::TaskContext&) {
                return AIModelGenerationClient::validate_color_intent_manifest_file(manifest, schema, hash, path);
            }, [weak, task, path, sequence](Presentation::TaskResult<bool> result) {
                if (!weak || weak->m_shutdown || sequence != weak->m_sequence ||
                    !weak->m_artifact_validation_scope.matches(task)) return;
                if (!result.value.value_or(false)) {
                    weak->m_color_intent_path.clear(); weak->m_color_intent_schema.clear(); weak->m_color_intent_sha256.clear();
                    weak->m_result_summary->SetLabel(_L("颜色清单不匹配，将使用模型自身颜色继续。"));
                }
                weak->finish_model_preview_download(path, sequence, true);
            }, Presentation::TaskPriority::Visible)) return;
        m_busy = false; m_artifact_download_started = false;
        m_result_summary->SetLabel(_L("模型下载失败，请重试。")); refresh_controls(); return;
    }

    update_progress(m_model_progress.loading(), 4, _L("加载模型"));
    load_model_preview_async(path, m_job_palette,
        [this, path](size_t triangle_count, Vec3d dimensions, size_t color_count, double load_seconds) {
    m_artifact_path = path;
    m_displayed_model_path = path;
    m_external_workbench_model = {};
    m_model_preview->set_external_workbench_colors(false, true);
    m_displayed_model_job_id = m_job_id;
    m_displayed_model_palette = m_job_palette;
    m_displayed_model_palette_roles = m_job_palette_roles;
    m_busy = false;
    m_model_preview_ready = true;
    refresh_model_quality_card();
    show_model_comparison();
    m_library_model_loaded = false;
    update_progress(m_model_progress.complete(), 4, _L("查看模型"));
    const bool visual_gate_blocked = m_visual_quality.available && !m_visual_quality.import_recommended;
    m_status->SetLabel(visual_gate_blocked
        ? _L("模型已生成，但人脸相似度或材料归属未通过；建议重新优化。")
        : _L("3D 模型已生成，可打开工作台查看与检查。"));
    set_model_viewport_facts(m_model_stats, triangle_count, color_count);
    m_model_stats->SetLabel(wxString::Format(
        _L("%llu 个三角面 · %llu 个原始色值\n%.1f × %.1f × %.1f mm\n%s"),
        static_cast<unsigned long long>(triangle_count), static_cast<unsigned long long>(color_count),
        dimensions.x(), dimensions.y(), dimensions.z(), model_load_summary(triangle_count, load_seconds).c_str()));
    m_model_preview_message->SetLabel(
        _L("拖动模型旋转，滚轮缩放；点击“完整显示模型”恢复全貌。上方缩放按钮用于图片。"));
    m_result_summary->SetLabel(visual_gate_blocked
        ? _L("模型已可用。外观检查仅作提示，可继续导入或进行本地美颜。")
        : m_color_intent_path.empty()
            ? _L("模型已下载并通过解析，可打开 3D 工作台。")
            : _L("模型与颜色意图已校验，可打开 3D 工作台。"));
    const size_t artifact_size = boost::filesystem::file_size(path);
    save_library_entry(artifact_size, triangle_count, dimensions.x(), dimensions.y(),
                       dimensions.z(), color_count, load_seconds);
    // A late preview load must not replace an explicitly opened library page.
    if (m_preview_book != nullptr && !m_library_requested_by_shell)
        m_preview_book->SetSelection(0);
    wxWeakRef<ModelGenerationPanel> weak(this);
    wxGetApp().CallAfter([weak]() {
        if (weak && weak->m_model_preview != nullptr)
            weak->m_model_preview->refresh();
    });
    refresh_controls();
    }, [this](std::string error) {
        m_busy = false;
        m_artifact_download_started = false;
        m_model_preview_ready = false;
        m_status->SetLabel(_L("模型解析失败，已保留本地文件。"));
        m_result_summary->SetLabel(_L("无法显示 3D 预览：") + from_u8(error));
        m_model_stats->SetLabel(_L("模型预览不可用"));
        m_model_preview_message->SetLabel(_L("请重试下载，或在资产页打开模型文件夹检查下载的模型。"));
        refresh_controls();
    });
}

} // namespace Slic3r::GUI
