// BBS: backup
std::vector<size_t> Plater::load_files(const std::vector<fs::path>& input_files, LoadStrategy strategy, bool ask_multi, bool* published_out,
                                       const std::function<void()>& before_publish, wxString* restore_error) {
    auto reset_load_state = [this]() {
        //BBS: wish to reset state when load a new file
        p->m_slice_all_only_has_gcode = false;
        //BBS: wish to reset all plates stats item selected state when load a new file
        p->preview->get_canvas3d()->reset_select_plate_toolbar_selection();
    };
    // A deferred project replacement also defers this reset, so a cancelled import keeps the preview state.
    std::function<void()> publish;
    if (before_publish)
        publish = [&]() {
            before_publish();
            reset_load_state();
        };
    else
        reset_load_state();
    bool config_loaded = false;
    std::vector<size_t> result = p->load_files(input_files, strategy, ask_multi, ObjImportColorFn{}, nullptr, nullptr, published_out, &config_loaded, publish, {}, restore_error);
    if (config_loaded && !is_loading_project())
        normalize_bed_types(false);
    return result;
}

// To be called when providing a list of files to the GUI slic3r on command line.
std::vector<size_t> Plater::load_files(const std::vector<std::string>& input_files,
                                       LoadStrategy strategy,
                                       bool ask_multi,
                                       ObjImportColorFn obj_color_fn)
{
    std::vector<fs::path> paths;
    paths.reserve(input_files.size());
    for (const std::string& path : input_files)
        paths.emplace_back(path);
    return p->load_files(paths, strategy, ask_multi, std::move(obj_color_fn));
}

//BBS: remove GCodeViewer as seperate APP logic
bool Plater::load_files(const wxArrayString& filenames)
{
    const std::regex pattern_drop(".*[.](stp|step|stl|oltp|obj|amf|3mf|svg|zip|drc|glb|gltf|fbx)", std::regex::icase);
    const std::regex pattern_gcode_drop(".*[.](gcode|g)", std::regex::icase);

    std::vector<fs::path> normal_paths;
    std::vector<fs::path> gcode_paths;

    for (const auto& filename : filenames) {
        fs::path path(into_path(filename));
        if (std::regex_match(path.string(), pattern_drop))
            normal_paths.push_back(std::move(path));
        else if (std::regex_match(path.string(), pattern_gcode_drop))
            gcode_paths.push_back(std::move(path));
        else
            continue;
    }

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": normal_paths %1%, gcode_paths %2%")%normal_paths.size() %gcode_paths.size();
    if (normal_paths.empty() && gcode_paths.empty()) {
        BOOST_LOG_TRIVIAL(error) << __FUNCTION__ << boost::format(": can not find valid path, return directly");
        // Likely no supported files
        return false;
    }
    else if (normal_paths.empty()){
        //only gcode files
        if (gcode_paths.size() > 1) {
            show_info(this, _L("Only one G-code file can be opened at a time."), _L("G-code loading"));
            return false;
        }
        load_gcode(from_path(gcode_paths.front()));
        return true;
    }

    if (!gcode_paths.empty()) {
        show_info(this, _L("G-code files and models cannot be loaded together!"), _L("G-code loading"));
        return false;
    }

    //// searches for project files
    //for (std::vector<fs::path>::const_reverse_iterator it = normal_paths.rbegin(); it != normal_paths.rend(); ++it) {
    //    std::string filename = (*it).filename().string();
    //    ////BBS: only 3mf will be treated as project file
    //    if (open_3mf_file((*it)))
    //        return true;
    //}

    //// other files
    std::string snapshot_label;
    assert(!normal_paths.empty());
    if (normal_paths.size() == 1) {
        snapshot_label = "Load File";
        snapshot_label += ": ";
        snapshot_label += encode_path(normal_paths.front().filename().string().c_str());
    } else {
        snapshot_label = "Load Files";
        snapshot_label += ": ";
        snapshot_label += encode_path(normal_paths.front().filename().string().c_str());
        for (size_t i = 1; i < normal_paths.size(); ++i) {
            snapshot_label += ", ";
            snapshot_label += encode_path(normal_paths[i].filename().string().c_str());
        }
    }

    //Plater::TakeSnapshot snapshot(this, snapshot_label);
    //load_files(normal_paths, LoadStrategy::LoadModel);

    // BBS: check file types
    std::sort(normal_paths.begin(), normal_paths.end(), [](fs::path obj1, fs::path obj2) { return obj1.filename().string() < obj2.filename().string(); });

    auto loadfiles_type  = LoadFilesType::NoFile;
    auto amf_files_count = get_3mf_file_count(normal_paths);

    if (normal_paths.size() > 1 && amf_files_count < normal_paths.size()) { loadfiles_type = LoadFilesType::Multiple3MFOther; }
    if (normal_paths.size() > 1 && amf_files_count == normal_paths.size()) { loadfiles_type = LoadFilesType::Multiple3MF; }
    if (normal_paths.size() > 1 && amf_files_count == 0) { loadfiles_type = LoadFilesType::MultipleOther; }
    if (normal_paths.size() == 1 && amf_files_count == 1) { loadfiles_type = LoadFilesType::Single3MF; };
    if (normal_paths.size() == 1 && amf_files_count == 0) { loadfiles_type = LoadFilesType::SingleOther; };

    auto res        = true;

    if (this->m_only_gcode || this->m_exported_file) {
        if ((loadfiles_type == LoadFilesType::SingleOther)
            || (loadfiles_type == LoadFilesType::MultipleOther)) {
            show_info(this, _L("Unable to add models in preview mode"), _L("Add Models"));
            return false;
        }
    }

    // Orca: Iters through given paths and imports files from zip then remove zip from paths
    // returns true if zip files were found
    auto handle_zips = [this](std::vector<fs::path>& paths) { // NOLINT(*-no-recursion) - Recursion is intended and should be managed properly
        bool res = false;
        for (auto it = paths.begin(); it != paths.end();) {
            if (boost::algorithm::iends_with(it->string(), ".zip")) {
                res = true;
                preview_zip_archive(*it);
                it = paths.erase(it);
            } else
                it++;
        }
        return res;
    };

    if (amf_files_count != 0)
        return open_desktop_files_with_3mf(normal_paths);

    switch (loadfiles_type) {
    case LoadFilesType::SingleOther: {
        Plater::TakeSnapshot snapshot(this, snapshot_label);
        if (handle_zips(normal_paths)) return true;
        if (load_files(normal_paths, LoadStrategy::LoadModel, false).empty()) { res = false; }
        break;
    }
    case LoadFilesType::MultipleOther: {
        Plater::TakeSnapshot snapshot(this, snapshot_label);
        if (handle_zips(normal_paths)) {
            if (normal_paths.empty()) return true;
        }
        if (load_files(normal_paths, LoadStrategy::LoadModel, true).empty()) { res = false; }
        break;
    }

    default: break;
    }

    return res;
}

LoadType determine_load_type(std::string filename, std::string override_setting)
{
    std::string setting;

    if (override_setting != "") {
        setting = override_setting;
    } else {
        setting = wxGetApp().app_config->get(SETTING_PROJECT_LOAD_BEHAVIOUR);
    }

    if (setting == OPTION_PROJECT_LOAD_BEHAVIOUR_LOAD_GEOMETRY) {
        return LoadType::LoadGeometry;
    } else if (setting == OPTION_PROJECT_LOAD_BEHAVIOUR_ALWAYS_ASK) {
        ProjectDropDialog dlg(filename);
        if (dlg.ShowModal() == wxID_OK) {
            int      choice    = dlg.get_action();
            LoadType load_type = static_cast<LoadType>(choice);
            wxGetApp().app_config->set("import_project_action", std::to_string(choice));

            // BBS: jump to plater panel
            wxGetApp().mainframe->select_tab(TAB_ID_PREPARE);
            return load_type;
        }

        return LoadType::Unknown; // Cancel
    } else {
        return LoadType::OpenProject;
    }
}

bool Plater::open_3mf_file(const fs::path& path)
{
    if (!boost::iends_with(path.string(), ".3mf")) return false;
    return open_desktop_files_with_3mf({path});
}

bool Plater::open_desktop_files_with_3mf(const std::vector<fs::path>& paths)
{
    std::vector<std::pair<fs::path, Desktop3mfIdentity>> projects;
    std::vector<fs::path> models;
    for (const auto& path : paths) {
        const auto identity = boost::iends_with(path.string(), ".3mf") ?
            probe_desktop_3mf_identity(path.string()) : Desktop3mfIdentity::External;
        if (identity == Desktop3mfIdentity::External) models.push_back(path);
        else projects.emplace_back(path, identity);
    }
    bool any_import = false;
    bool any_color = false;
    auto external = [&](const fs::path& path) {
        bool has_color = false;
        if (!p->import_external_3mf(path, false, &has_color)) return false;
        any_import = true;
        any_color = any_color || has_color;
        return true;
    };
    ScopeGuard notify([&] {
        if (any_import)
            get_notification_manager()->push_notification(into_u8(any_color ?
                _L("Imported external 3MF geometry and colors. Slicing will use the current printer, filament, and process presets.") :
                _L("Imported external 3MF")));
    });
    for (const auto& [path, identity] : projects) {
        wxString reason;
        if (identity == Desktop3mfIdentity::Supported) {
            if (!wxGetApp().can_load_project()) return false;
            if (load_project(from_path(path), "<desktop>", &reason)) continue;
            if (reason.empty()) return false;
        } else {
            reason = identity == Desktop3mfIdentity::Unsupported ? _L("This Honor Forge project uses an unsupported 3MF project version.") :
                _L("This Honor Forge project contains conflicting 3MF project versions.");
        }
        MessageDialog choice(this, reason, _L("Load 3MF"), wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);
        choice.SetButtonLabel(wxID_YES, _L("Import geometry only"));
        choice.SetButtonLabel(wxID_NO, _L("Cancel"));
        if (choice.ShowModal() != wxID_YES || !external(path)) return false;
    }
    bool success = true;
    for (const auto& path : models) {
        if (boost::iends_with(path.string(), ".3mf")) {
            if (!external(path)) success = false;
        } else if (boost::iends_with(path.string(), ".zip")) {
            if (!preview_zip_archive(path)) success = false;
        } else {
            Plater::TakeSnapshot snapshot(this, "Import Object");
            if (load_files({path}, LoadStrategy::LoadModel).empty()) success = false;
        }
    }
    return success;
}

int Plater::get_3mf_file_count(std::vector<fs::path> paths)
{
    auto count = 0;
    for (const auto &path : paths) {
        if (boost::iends_with(path.filename().string(), ".3mf")) {
            count++;
        }
    }
    return count;
}

void Plater::add_file()
{
#ifdef __WXMSW__
    wxGetApp().mainframe->request_external_model_import({});
#else
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << __LINE__ << " entry";
    wxArrayString input_files;
    wxGetApp().import_model(this, input_files);
    if (input_files.empty()) return;

    std::vector<fs::path> paths;
    for (const auto &file : input_files) paths.emplace_back(into_path(file));

    std::string snapshot_label;
    assert(!paths.empty());

    snapshot_label = "Import Objects";
    snapshot_label += ": ";
    snapshot_label += encode_path(paths.front().filename().string().c_str());
    for (size_t i = 1; i < paths.size(); ++i) {
        snapshot_label += ", ";
        snapshot_label += encode_path(paths[i].filename().string().c_str());
    }

    if (get_3mf_file_count(paths) > 0) {
        open_desktop_files_with_3mf(paths);
        return;
    }

    const auto loadfiles_type = paths.size() == 1 ? LoadFilesType::SingleOther : LoadFilesType::MultipleOther;
    switch (loadfiles_type)
    {
    case LoadFilesType::SingleOther: {
        Plater::TakeSnapshot snapshot(this, snapshot_label);
        if (!load_files(paths, LoadStrategy::LoadModel, false).empty()) {
            if (get_project_name() == _L("Untitled") && paths.size() > 0) {
                boost::filesystem::path full_path(paths[0].string());
                p->set_project_name(from_u8(full_path.stem().string()));
            }
            wxGetApp().mainframe->update_title();
            if (wxGetApp().app_config->get("recent_models") == "true")
                wxGetApp().mainframe->add_to_recent_projects(paths[0].wstring());
        }
        break;
    }
    case LoadFilesType::MultipleOther: {
        Plater::TakeSnapshot snapshot(this, snapshot_label);
        if (!load_files(paths, LoadStrategy::LoadModel, true).empty()) {
            if (get_project_name() == _L("Untitled") && paths.size() > 0) {
                boost::filesystem::path full_path(paths[0].string());
                p->set_project_name(from_u8(full_path.stem().string()));
            }
            wxGetApp().mainframe->update_title();
            if (wxGetApp().app_config->get("recent_models") == "true")
                for (auto &path : paths)
                    wxGetApp().mainframe->add_to_recent_projects(path.wstring());
        }
        break;
    }
    default:break;
    }
#endif
}

void Plater::open_files_from_other_instance(const std::vector<fs::path>& paths)
{
    auto* frame = wxGetApp().mainframe;
    frame->Show();
    if (frame->IsIconized()) frame->Iconize(false);
    frame->Raise();
#ifdef __WXMSW__
    frame->request_external_model_import(paths);
#else
    wxArrayString input_files;
    for (const auto& path : paths) input_files.push_back(from_path(path));
    load_files(input_files);
#endif
}
