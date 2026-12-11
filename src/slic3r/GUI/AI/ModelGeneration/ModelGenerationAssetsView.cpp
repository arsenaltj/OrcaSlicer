#include "slic3r/GUI/ModelGenerationPanel.hpp"
#include "ModelGenerationInputStyle.hpp"
#include "ModelGenerationPresentation.hpp"
#include "ModelLibraryExport.hpp"
#include "ModelLibraryDeletion.hpp"
#include "ModelPreview3D.hpp"
#include "slic3r/GUI/AI/Model/ModelArtifact.hpp"
#include "slic3r/GUI/AIModelOutputDirectory.hpp"
#include "slic3r/GUI/GUI_App.hpp"
#include "slic3r/GUI/MsgDialog.hpp"
#include "slic3r/GUI/Redesign/RedesignMessageDialog.hpp"
#include "slic3r/GUI/I18N.hpp"
#include <wx/dirdlg.h>
#include <wx/filename.h>
#include <wx/notebook.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/utils.h>
#include <wx/stattext.h>
#include <wx/weakref.h>

namespace Slic3r::GUI {

bool ModelGenerationPanel::report_library_deletion_error(const wxString& message)
{
    if (m_shutdown) return false;
    if (m_status) m_status->SetLabel(message);
    if (m_workbench_history_status) m_workbench_history_status->SetLabel(message);
    show_redesign_confirmation(wxGetTopLevelParent(this), message, _L("无法删除模型"),
        {wxOK, 105, {{wxID_OK, _L("知道了"), true}}});
    return false;
}

void ModelGenerationPanel::export_library_entry(const GeneratedModelEntry& entry)
{
    auto* config = wxGetApp().app_config;
    const boost::filesystem::path model_root = ai_model_output_directory().root();
    const boost::filesystem::path exports = model_root / "exports";
    const auto remembered = config->get("model_library_export_directory");
    boost::filesystem::path folder = remembered.empty() ? exports : boost::filesystem::path(remembered);
    boost::system::error_code ec;
    const auto relative = folder.lexically_relative(model_root);
    if (relative.empty() || *relative.begin() == ".." || !boost::filesystem::is_directory(folder, ec)) folder = exports;
    boost::filesystem::create_directories(folder, ec);
    if (ec) {
        wxMessageBox(_L("无法创建安装目录下的 models/exports 文件夹，请检查写入权限。"), _L("导出未完成"), wxOK | wxICON_ERROR, this);
        return;
    }
    wxDirDialog dialog(this, _L("选择模型副本的保存文件夹"), from_path(folder), wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
    if (dialog.ShowModal() != wxID_OK) return;
    folder = into_path(dialog.GetPath());
    ModelLibraryExportRequest request;
    request.model = entry.model_path;
    request.design = entry.ai_image_path;
    request.reference = entry.reference_image_path;
    request.id = entry.job_id;
    request.title = into_u8(entry.title);
    request.task_id = entry.provider_task_id;
    request.conversion_task_id = entry.provider_conversion_task_id;
    boost::filesystem::path destination;
    std::string error;
    bool exported;
    {
        wxBusyCursor busy;
        exported = export_model_library_copy(request, folder, destination, error);
    }
    if (!exported) {
        wxMessageBox(wxString::FromUTF8(error), _L("导出未完成"), wxOK | wxICON_ERROR, this);
        return;
    }
    config->set("model_library_export_directory", folder.string());
    MessageDialog completed(this, _L("已保存独立副本：\n") + from_path(destination) + "\n\n" +
        (entry.design_only ? _L("设计图已导出。") : AI::is_model_artifact(entry.model_path)
            ? _L("model.glb 保留模型材质和贴图。打印工程请另存 3MF。") : _L("已保留原格式及文件内的打印配置。")),
        _L("导出完成"), wxYES_NO | wxNO_DEFAULT | wxICON_INFORMATION);
    completed.SetButtonLabel(wxID_YES, _L("打开文件夹"));
    completed.SetButtonLabel(wxID_NO, _L("完成"));
    if (completed.ShowModal() == wxID_YES) {
        wxString path = from_path(destination) + wxFileName::GetPathSeparator();
        if (!wxLaunchDefaultApplication(path))
            wxMessageBox(_L("副本已保存，但无法打开文件夹：") + from_path(destination), _L("导出完成"), wxOK, this);
    }
}

bool ModelGenerationPanel::request_library_action(ModelLibraryCommand command, const ModelLibraryEntry& entry)
{
    if (!can_replace_model_asset()) {
        if (command == ModelLibraryCommand::Remove)
            return report_library_deletion_error(_L("当前模型正在处理或有未保存的修改，请完成或取消当前操作后再删除。"));
        return false;
    }
    initialize_for_shell_host();
    if (!m_page_initialized || !can_replace_model_asset()) return false;
    switch (command) {
    case ModelLibraryCommand::OpenImage: return request_open_image_history(entry.job_id);
    case ModelLibraryCommand::OpenModel:
        return load_library_entry(entry.model_path, entry.reference_image_path, entry.ai_image_path, entry.palette,
            entry.palette_roles, entry.use_printable_colors, entry.color_intent_path, entry.color_intent_schema,
            entry.color_intent_sha256, entry.job_id, entry.title, false, entry.repair_index);
    case ModelLibraryCommand::Import: {
        AI::ModelImportRequest request;
        request.artifact.local_path = entry.model_path; request.artifact.job_id = entry.job_id;
        request.artifact.format = AI::model_artifact_format(entry.model_path);
        request.artifact.generation_palette = entry.palette; request.artifact.used_printable_colors = entry.use_printable_colors;
        if (!entry.color_intent_path.empty() && AIModelGenerationClient::validate_color_intent_manifest_file(
                entry.color_intent_path, entry.color_intent_schema, entry.color_intent_sha256, entry.model_path))
            request.artifact.color_intent_manifest = AI::ColorIntentManifestRef {
                entry.color_intent_path.string(), entry.color_intent_schema, entry.color_intent_sha256};
        const auto result = m_artifact_consumer.import_artifact(request);
        if (result.imported()) update_library_import_status(entry.job_id);
        else if (result.outcome != AI::ModelImportOutcome::Cancelled)
            wxMessageBox(result.error.empty() ? _L("无法导入这个模型，请检查文件和耗材配置。") : wxString::FromUTF8(result.error),
                _L("导入未完成"), wxOK | wxICON_ERROR, wxGetTopLevelParent(this));
        return result.imported();
    }
    case ModelLibraryCommand::Export: export_library_entry(entry); return true;
    case ModelLibraryCommand::RecordPrintResult: {
        if(entry.imported_at<=0) return false;
        const int result=show_redesign_confirmation(this,
            _L("请根据已经完成的真实打印记录结果。\n\n“打印成功”表示成品达到本次测试预期；“有问题”表示需要后续复盘。"),
            _L("记录实际打印结果"), {wxYES_NO|wxCANCEL,105,
                {{wxID_YES,_L("打印成功"),true},{wxID_NO,_L("有问题")},{wxID_CANCEL,_L("Cancel")}}});
        if(result==wxID_YES) record_library_print_feedback(entry.job_id,"success");
        else if(result==wxID_NO) record_library_print_feedback(entry.job_id,"issue");
        return result!=wxID_CANCEL;
    }
    case ModelLibraryCommand::Retexture: on_retexture_from_library(entry.job_id, entry.title); return true;
    case ModelLibraryCommand::Remove: return delete_library_entry(entry);
    case ModelLibraryCommand::MatchColors: return false; // Provided by the independent color host.
    }
    return false;
}

void ModelGenerationPanel::request_library_local_import(const boost::filesystem::path& source)
{
    if (!can_replace_model_asset()) {
        raise_workbench_modal();
        if (!source.empty())
            wxMessageBox(_L("请结束当前工作台操作后再导入模型。"), _L("导入模型"),
                wxOK | wxICON_INFORMATION, wxGetTopLevelParent(this));
        return;
    }
    initialize_for_shell_host();
    if (!m_page_initialized) return;
    if (source.empty())
        choose_local_model();
    else
        import_local_model(source);
}

void ModelGenerationPanel::mount_assets(wxWindow* parent)
{
    initialize_for_shell_host();
    if (!parent || !m_library_scroller) return;
    auto* surface = m_library_scroller->GetParent();
    if (surface->GetParent() == parent) return;
    m_assets_home_parent = surface->GetParent();
    if (auto* book = dynamic_cast<wxNotebook*>(m_assets_home_parent)) {
        const int index = book->FindPage(surface);
        if (index != wxNOT_FOUND) book->RemovePage(index);
    }
    if (auto* sizer = surface->GetContainingSizer()) sizer->Detach(surface);
    surface->Reparent(parent);
    parent->GetSizer()->Add(surface, 1, wxEXPAND);
    surface->Show();
    m_library_appearance_handler = [](wxWindow* card) {
        ModelGenerationInputStyle::apply(card, true);
    };
    ModelGenerationInputStyle::apply(surface, true);
    parent->Layout();
}

void ModelGenerationPanel::unmount_assets()
{
    if (!m_assets_home_parent || !m_library_scroller) return;
    auto* surface = m_library_scroller->GetParent();
    if (auto* sizer = surface->GetContainingSizer()) sizer->Detach(surface);
    surface->Reparent(m_assets_home_parent);
    if (auto* book = dynamic_cast<wxNotebook*>(m_assets_home_parent))
        book->AddPage(surface, _L("历史资产"), false);
    surface->Hide();
    m_assets_home_parent = nullptr;
    m_library_appearance_handler = {};
}

} // namespace Slic3r::GUI
