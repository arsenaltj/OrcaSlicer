#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "ModelGenerationPresentation.hpp"
#include "BeautyWorkbenchControls.hpp"
#include "ExternalWorkbenchModel.hpp"
#include "slic3r/GUI/AI/Model/ModelFilePath.hpp"
#include "LocalModelImportState.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "libslic3r/AppConfig.hpp"
#include "libslic3r/Utils.hpp"
#include "libslic3r/Format/ExternalModelFileTypes.hpp"
#include "libslic3r/Format/bbs_3mf.hpp"
#include "slic3r/GUI/GUI.hpp"
#include "slic3r/GUI/GeometryImportDialog.hpp"
#include "slic3r/GUI/MainFrame.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <boost/filesystem.hpp>
#include <boost/algorithm/string/predicate.hpp>
#include <nlohmann/json.hpp>
#include <wx/filedlg.h>
#include <wx/msgdlg.h>
#include <wx/stattext.h>

namespace Slic3r::GUI {
using namespace ModelGenerationPresentation;
void ModelGenerationPanel::choose_local_model() {
    if(!can_replace_model_asset())return;
    if(m_beauty_controls && m_beauty_controls->has_changes()) {
        m_status->SetLabel(_L("请先保存当前美颜修改，再导入其他模型。"));return;
    }
    std::string patterns;
    for (const auto extension : external_model_extensions) {
        if (!patterns.empty()) patterns += ';';
        patterns += '*';
        patterns += extension;
    }
    auto* parent = wxGetTopLevelParent(this);
    wxFileDialog picker(parent, _L("导入模型"), from_u8(wxGetApp().app_config->get_last_dir()), wxEmptyString,
        _L("支持的模型文件") + "|" + from_u8(patterns), wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (picker.ShowModal() != wxID_OK) return;
#ifdef __WXMSW__
    wxGetApp().mainframe->request_external_model_import({into_path(picker.GetPath())});
#else
    import_local_model(into_path(picker.GetPath()));
#endif
}

void ModelGenerationPanel::import_local_model(const boost::filesystem::path& source)
{
    if (!can_replace_model_asset()) return;
    std::optional<Desktop3mfIdentity> confirmed_geometry_fallback;
    const auto source_name = AI::model_io_string(source);
    if (boost::iends_with(source_name, ".3mf")) {
        const auto identity = probe_desktop_3mf_identity(source_name);
        const auto reason = desktop_3mf_version_error(identity);
        if (!reason.empty()) {
            if (!confirm_external_3mf_geometry(wxGetTopLevelParent(this), reason) || !can_replace_model_asset()) return;
            confirmed_geometry_fallback = identity;
        }
    }
    const auto id = "finish-import-" + new_request_id();
    const auto destination = temp_path(id, "glb");
    const auto metadata_path = library_metadata_path(id);
    const auto root = generated_models_root();
    const auto archive = external_workbench_archive(destination);
    const auto title = from_path(source.filename());
    auto* operation = local_model_import_state(m_library_import);
    if (!operation) return;

    const auto token = std::make_shared<std::atomic<bool>>(false);
    const auto owned = std::make_shared<std::atomic<bool>>(false);
    const auto remove_archive = [destination, metadata_path, archive] {
        boost::system::error_code ignored;
        boost::filesystem::remove(AI::model_io_path(metadata_path), ignored);
        boost::filesystem::remove(AI::model_io_path(destination), ignored);
        boost::filesystem::remove_all(AI::model_io_path(archive), ignored);
    };
    operation->cancel = token;
    operation->parsing = true;
    operation->rollback_after_join = [owned, remove_archive] {
        if (owned->exchange(false)) remove_archive();
    };
    auto request = std::make_shared<ModelHistoryOpenRequest>();
    const auto palette = m_palette_provider.printable_palette();
    const auto usable = std::find_if(palette.physical_channels.begin(), palette.physical_channels.end(),
        [](const auto& channel) { return channel.compatible; });
    const auto default_color = usable == palette.physical_channels.end() ? std::string{} : usable->display_color;
    request->before_parse = [source, destination, metadata_path, root, id, title = into_u8(title), default_color,
                            confirmed_geometry_fallback, owned, remove_archive]
        (const std::function<bool()>& canceled) {
        if (boost::filesystem::exists(AI::model_io_path(metadata_path)))
            throw std::runtime_error("This model archive already exists.");
        auto external = archive_external_workbench_model(source, destination, root, canceled, default_color, confirmed_geometry_fallback);
        bool saved = false;
        ScopeGuard cleanup([&] { if (!saved) remove_archive(); });
        external["job"] = id;
        nlohmann::json metadata = {
            {"schema_version", 4}, {"job_id", id}, {"source", "local_import"}, {"prompt", title},
            {"model_path", destination.lexically_relative(root).generic_string()},
            {"model_sha256", external["plates"][0]["sha256"]}, {"generated_at", std::time(nullptr)},
            {"palette", nlohmann::json::array()}, {"palette_roles", nlohmann::json::object()},
            {"use_printable_colors", false}, {"external_model", std::move(external)}
        };
        if (canceled() || !write_json(metadata_path, metadata) || canceled())
            throw std::runtime_error("模型归档未完成。请检查保存目录和磁盘空间。");
        saved = true;
        owned->store(true);
    };
    if (!load_library_entry(destination, {}, {}, {}, {}, false, {}, {}, {}, id, title,
            true, {}, request))
        complete_local_model_import(m_library_import, token, true);
}

} // namespace Slic3r::GUI
