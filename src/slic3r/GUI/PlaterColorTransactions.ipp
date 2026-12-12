// Included in Plater's public interface. Implemented in PlaterUndoRedo.ipp.
bool apply_project_config(DynamicPrintConfig config, std::vector<std::string> presets,
    const std::string& action, std::string& error);
bool apply_printer_filament_config(const PresetBundle& staged, const std::vector<size_t>& inserted,
    int removed, int replacement, std::string& error);
bool apply_printer_filament_config(const PresetBundle& staged,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes, std::string& error);
bool replay_printer_filament_action(const UndoRedo::ActionSnapshotIdentity& action, bool redo, std::string& error);
bool apply_local_print_colors(ModelVolume& volume, LocalPrintColorCommit::Prepared& painting,
    const PresetBundle* staged, std::string& error);
// One new color-assigned model and its optional material table share an Action.
bool adopt_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error, bool apply_round_base_preparation = false);
void finish_local_print_model_import(size_t index);
struct StagedGeometryFile;
bool load_project_impl(const wxString& filename, const wxString& originfile,
        StagedGeometryFile* prepared = nullptr,
        const std::function<bool(int)>& progress = {}, wxString* restore_error = nullptr,
        UndoRedo::ActionSnapshotIdentity* import_snapshot = nullptr);
void open_files_from_other_instance(const std::vector<boost::filesystem::path>& paths);
AI::ModelImportResult import_workbench_model(const AI::ModelImportRequest& request);
WorkbenchImportSession::ProjectCompletion capture_workbench_project_import(
    std::shared_ptr<UndoRedo::ActionSnapshotIdentity> import_snapshot,
    const std::shared_ptr<WorkbenchImportSession>& session);
bool capture_local_print_placement(ModelImportPlacement::Target& placement, std::string& error);
bool commit_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error, UndoRedo::ActionSnapshotIdentity* import_snapshot = nullptr,
    const HonorSuiteMix* honor_mix = nullptr);
bool import_workbench_model_async(const AI::ModelImportRequest& request,
    std::shared_ptr<WorkbenchImportSession> session, WorkbenchImportProgress progress,
    WorkbenchImportCompletion completion, std::function<bool()> asset_current);
