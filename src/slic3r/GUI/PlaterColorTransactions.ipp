// Included in Plater's public interface. Implemented in PlaterUndoRedo.ipp.
bool apply_project_config(DynamicPrintConfig config, std::vector<std::string> presets,
    const std::string& action, std::string& error);
bool apply_printer_filament_config(const PresetBundle& staged, const std::vector<size_t>& inserted,
    int removed, int replacement, std::string& error);
bool apply_printer_filament_config(const PresetBundle& staged,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes, std::string& error);
bool apply_local_print_colors(ModelVolume& volume, LocalPrintColorCommit::Prepared& painting,
    const PresetBundle* staged, std::string& error);
// One new color-assigned model and its optional material table share an Action.
bool adopt_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error, bool apply_round_base_preparation = false);
void finish_local_print_model_import(size_t index);
bool load_project_impl(const wxString& filename, const wxString& originfile,
        const std::function<void(Model&, const DynamicPrintConfig&)>& staged_model = {},
        const std::function<bool(int)>& progress = {}, wxString* restore_error = nullptr);
void open_files_from_other_instance(const std::vector<boost::filesystem::path>& paths);
AI::ModelImportResult import_external_workbench_source(const AI::ModelImportRequest& request,
    const std::function<bool(int)>& progress = {});
AI::ModelImportResult import_workbench_model(const AI::ModelImportRequest& request);
std::function<bool(std::string&)> capture_workbench_import_rollback(const AI::ModelImportRequest& request);
bool capture_local_print_placement(ModelImportPlacement::Target& placement, std::string& error);
bool commit_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error);
bool import_workbench_model_async(const AI::ModelImportRequest& request,
    std::shared_ptr<WorkbenchImportSession> session, WorkbenchImportProgress progress,
    WorkbenchImportCompletion completion, std::function<bool()> asset_current);
