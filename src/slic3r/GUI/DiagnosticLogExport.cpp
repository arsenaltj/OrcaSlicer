#include "DiagnosticLogExport.hpp"
#include "MsgDialog.hpp"
#include "Redesign/RedesignMessageDialog.hpp"
#include "Widgets/ProgressDialog.hpp"
#include "GUI_App.hpp"
#include "GUI.hpp"
#include "I18N.hpp"
#include "slic3r/Utils/DiagnosticLogs.hpp"
#include "libslic3r/Utils.hpp"
#include "libslic3r_version.h"
#include <wx/filedlg.h>
#include <wx/dirdlg.h>
#include <wx/msgdlg.h>
#include <wx/datetime.h>
#include "Presentation/UiRuntime.hpp"
#include <wx/timer.h>
#include <mutex>

namespace Slic3r::GUI {

void choose_diagnostic_log_directory(wxWindow* parent)
{
    const auto current = diagnostic_log_directory();
    const auto saved = saved_diagnostic_log_root();
    wxString message = _L("当前日志目录") + "\n" + from_path(current);
    if (!saved.empty())
        message += "\n\n" + _L("已保存的上级目录") + "\n" + from_path(saved);
    if (!diagnostic_log_override().empty())
        message += "\n\n" + _L("启动环境变量 ORCASLICER_LOG_ROOT 优先于此设置。");

    wxMessageDialog choice(parent, message, _L("诊断日志目录"), wxYES_NO | wxCANCEL | wxCENTRE);
    choice.SetYesNoLabels(_L("更改目录…"), _L("恢复默认"));
    const auto action = choice.ShowModal();
    boost::filesystem::path next;
    if (action == wxID_YES) {
        wxDirDialog picker(parent, _L("选择用于保存 Honor Forge Studio Logs 的上级目录"),
                           from_path(saved.empty() ? current.parent_path() : saved),
                           wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
        if (picker.ShowModal() != wxID_OK)
            return;
        next = into_path(picker.GetPath());
    } else if (action != wxID_NO) {
        return;
    }

    if (!save_diagnostic_log_root(next)) {
        wxMessageBox(_L("无法写入所选目录或保存设置。请检查目录权限和剩余空间。"),
                     _L("诊断日志目录"), wxOK | wxICON_WARNING, parent);
        return;
    }
    wxMessageBox(_L("日志目录已保存，下次启动生效。"),
                 _L("诊断日志目录"), wxOK | wxICON_INFORMATION, parent);
}

void export_diagnostic_logs(wxWindow* parent, DiagnosticLogAppearance appearance) {
    Presentation::assert_gui_thread();
    // Keep the existing dialog style without a GUI-thread wait/yield loop.
    static bool exporting=false;if(exporting) return;
    struct Guard {bool& value;bool transferred{false};Guard(bool& v):value(v){value=true;}~Guard(){if(!transferred)value=false;}} guard(exporting);
    wxFileDialog picker(parent,wxString::FromUTF8("导出日志"),wxEmptyString,
        "HonorForge_Logs_"+wxDateTime::Now().Format("%Y%m%d_%H%M%S")+".zip",
        "ZIP (*.zip)|*.zip",wxFD_SAVE|wxFD_OVERWRITE_PROMPT);
    if(picker.ShowModal()!=wxID_OK) return;
    struct ProgressState {
        std::shared_ptr<std::atomic_bool> canceled {std::make_shared<std::atomic_bool>(false)};
        std::mutex mutex;
        std::string stage {"正在读取日志…"};
    };
    struct Operation {
        std::shared_ptr<ProgressState> state;
        wxWeakRef<ProgressDialog> progress;
        std::unique_ptr<wxTimer> timer;
        Presentation::TaskScope scope;
        ~Operation() { exporting = false; }
    };
    auto operation = std::make_shared<Operation>();
    operation->state = std::make_shared<ProgressState>();
    operation->progress = new ProgressDialog(wxString::FromUTF8("导出日志"),
        wxString::FromUTF8(operation->state->stage),100,parent,wxPD_APP_MODAL|wxPD_CAN_ABORT|wxPD_ELAPSED_TIME,true);
    operation->timer = std::make_unique<wxTimer>(operation->progress.get());
    std::weak_ptr<Operation> pending = operation;
    operation->progress->Bind(wxEVT_TIMER,[pending](wxTimerEvent&) {
        const auto op = pending.lock(); if (!op || !op->progress) return;
        std::string message; { std::lock_guard<std::mutex> lock(op->state->mutex); message = op->state->stage; }
        if (!op->progress->PulseFromEvent(wxString::FromUTF8(*op->state->canceled ? "正在取消导出…" : message)))
            *op->state->canceled = true;
    });
#ifdef _WIN32
    const boost::filesystem::path target(picker.GetPath().ToStdWstring());
#else
    const boost::filesystem::path target(picker.GetPath().ToUTF8().data());
#endif
    const auto log_directory = diagnostic_log_directory();
    wxWeakRef<wxWindow> owner(parent);
    const auto task = operation->scope.begin("diagnostic-export",Presentation::TaskLifetime::Transaction);
    operation->state->canceled = task.cancellation;
    const bool accepted = Presentation::background_tasks().submit(task,
        [state=operation->state,log_directory,target](const Presentation::TaskContext&) {
            return Diagnostics::export_logs(log_directory,target,
                std::string(HONOR_PRODUCT_DISPLAY_VERSION)+" (engine "+SLIC3R_VERSION+")",*state->canceled,
                [state](const std::string& value) { std::lock_guard<std::mutex> lock(state->mutex); state->stage=value; });
        }, [operation, owner, appearance](Presentation::TaskResult<Diagnostics::LogExportResult> outcome) {
            operation->timer->Stop();
            if (operation->progress) { operation->progress->Hide(); operation->progress->Destroy(); }
            auto result = outcome.value.value_or(Diagnostics::LogExportResult{});
            if (outcome.canceled && !outcome.value) result.cancelled=true;
            if (outcome.error) result.error="日志导出失败，请重试。";
            exporting=false;
            if (!owner || wxGetApp().is_closing()) return;
            if (result.cancelled) return;
            std::string message = result.empty ? "当前没有可导出的日志。" :
                result.success ? "日志导出成功。" : result.error;
            if (result.success && !result.omitted.empty()) {
                message += "\n以下日志未能完整读取，已记录在 ZIP 清单中：";
                for (std::size_t i = 0; i < result.omitted.size() && i < 5; ++i)
                    message += "\n" + result.omitted[i];
                if (result.omitted.size() > 5) message += "\n其余遗漏请查看 ZIP 内清单。";
            }
            const auto caption = wxString::FromUTF8("导出日志");
            const auto text = wxString::FromUTF8(message);
            const auto style = wxOK | (result.success && result.omitted.empty() ? wxICON_INFORMATION : wxICON_WARNING);
            if (appearance == DiagnosticLogAppearance::Settings)
                RedesignMessageDialog(owner.get(), text, caption, style, RedesignMessageDialog::Appearance::Settings).ShowModal();
            else
                MessageDialog(owner.get(), text, caption, style).ShowModal();
        });
    if (!accepted) {
        operation->progress->Hide(); operation->progress->Destroy(); return;
    }
    guard.transferred=true;
    operation->timer->Start(100);
}
}
