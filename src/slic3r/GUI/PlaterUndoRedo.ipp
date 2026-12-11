// Included once by Plater.cpp inside Slic3r::GUI after Plater::priv.
// Keep native history jumps and project-configuration commits together.

bool Plater::priv::can_begin_project_config_change() const
{
    return m_prevent_snapshots == 0 && m_single == nullptr && m_undo_redo_stack_active == &m_undo_redo_stack_main;
}

bool Plater::apply_project_config(DynamicPrintConfig config, std::vector<std::string> presets,
    const std::string& action, std::string& error)
{
    auto& bundle = *wxGetApp().preset_bundle;
    error.clear();
    if (!p->can_begin_project_config_change()) {
        error = "Finish the current editing operation before changing materials.";
        return false;
    }
    if (!ProjectConfigRestore::validate(config, presets, bundle, error)) return false;
    auto change = UndoRedo::ProjectConfigUndo::Change::capture(bundle.project_config, bundle.filament_presets, config, presets);
    if (!change) return true;
    UndoRedo::ProjectConfigUndo::Prepared prepared {std::move(config), std::move(presets), true};
    auto cache = ProjectConfigRestore::prepare_cache(prepared.config, prepared.filament_presets.size());
    const size_t before = p->undo_redo_stack().active_snapshot_time();
    TakeSnapshot snapshot(this, action);
    if (p->undo_redo_stack().active_snapshot_time() == before || !p->undo_redo_stack().record_project_config_change(std::move(change))) {
        error = "Unable to record material settings in the project history.";
        return false;
    }
    ProjectConfigRestore::commit(prepared, cache, bundle);
    return true;
}


bool Plater::apply_printer_filament_config(const PresetBundle& staged, const std::vector<size_t>& inserted,
    int removed, int replacement, std::string& error)
{
    return apply_printer_filament_config(staged,
        std::vector<PrinterFilamentSlotRemap::Change>{{inserted, removed, replacement}}, error);
}

bool Plater::apply_printer_filament_config(const PresetBundle& staged,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes, std::string& error)
{
    return commit_printer_filament_config(staged, changes, error, false);
}

bool Plater::commit_printer_filament_config(const PresetBundle& staged,
    const std::vector<PrinterFilamentSlotRemap::Change>& changes, std::string& error, bool use_import_snapshot)
{
    if (!use_import_snapshot && !p->can_begin_project_config_change()) {
        error = "Finish the current editing operation before applying colors.";
        return false;
    }
    auto& bundle = *wxGetApp().preset_bundle;
    if (!ProjectConfigRestore::validate(staged.project_config, staged.filament_presets, bundle, error)) return false;
    const size_t old_count = bundle.filament_presets.size(), count = staged.filament_presets.size();
    if (!PrinterFilamentSlotRemap::validate(changes, old_count, count)) {
        error = "The material slot transition is invalid."; return false;
    }
    const auto* mixed = bundle.project_config.option<ConfigOptionBools>("filament_is_mixed");
    Model prepared(model());
    PrinterFilamentSlotRemap::prepare(prepared, changes, old_count, mixed ? mixed->values : std::vector<unsigned char>{});
    std::vector<DynamicPrintConfig> plates;
    for (int i = 0; i < get_partplate_list().get_plate_count(); ++i) {
        plates.push_back(*get_partplate_list().get_plate(i)->config());
        for (const auto& change : changes) PrinterFilamentSlotRemap::plate_config(plates.back(), change);
    }
    const bool structural_edit = std::any_of(changes.begin(), changes.end(), [](const auto& change) {
        return !change.inserted.empty() || change.removed >= 0;
    });
    auto change = UndoRedo::ProjectConfigUndo::Change::capture(bundle.project_config, bundle.filament_presets,
        staged.project_config, staged.filament_presets);
    UndoRedo::ProjectConfigUndo::Prepared config;
    ProjectConfigRestore::ColorCache cache;
    if (change) {
        config = {staged.project_config, staged.filament_presets, true};
        cache = ProjectConfigRestore::prepare_cache(config.config, count);
    }
    // Workbench imports already own an Action that captures the previous model
    // and plates. Attach the config delta to it before publishing the remap.
    std::optional<TakeSnapshot> snapshot;
    if (!use_import_snapshot && (change || structural_edit)) {
        const size_t before = p->undo_redo_stack_main().active_snapshot_time();
        snapshot.emplace(this, "Configure printer filaments");
        if (p->undo_redo_stack_main().active_snapshot_time() == before) {
            error = "Unable to record material references in the project history.";
            return false;
        }
    }
    if (change && !p->undo_redo_stack_main().record_project_config_change(std::move(change))) {
        error = "Unable to record material settings in the project history.";
        return false;
    }
    ProjectConfigRestore::commit(config, cache, bundle);
    PrinterFilamentSlotRemap::commit(model(), prepared);
    size_t current_count = old_count;
    for (const auto& change : changes) {
        for (size_t at : change.inserted) get_partplate_list().on_filament_added(int(++current_count));
        if (change.removed >= 0) get_partplate_list().on_filament_deleted(int(--current_count), change.removed);
    }
    for (size_t i = 0; i < plates.size(); ++i) get_partplate_list().get_plate(int(i))->config()->swap(plates[i]);
    // PrinterFilamentSlotRemap::prepare/commit has already rewritten model
    // object assignments and painted facets for structural changes.  Running
    // the generic count-change path afterwards would deserialize the already
    // remapped facet annotations a second time.  That is unsafe for legacy
    // workpieces with painted mixed slots and was the source of a crash when
    // deleting the last mixed recipe.  Keep the UI/table refresh, but leave
    // the model topology pass to the transaction that prepared the copy.
    const bool removed_slot = std::any_of(changes.begin(), changes.end(), [](const auto& change) {
        return change.removed >= 0;
    });
    if (removed_slot) {
        // A legacy painted workpiece can contain facet annotations that the
        // normal Plater config notification path tries to deserialize again.
        // The transaction above already committed the complete remap.  Keep
        // this narrow delete path to the data that must be synchronized and
        // let the workbench refresh its own controls; native sidebar rebuilds
        // are deferred until the next normal Plater refresh.
        update_filament_colors_in_full_config();
        get_partplate_list().set_filament_count(int(count));
        get_partplate_list().invalid_all_slice_result();
    } else {
        on_config_change(bundle.full_config());
        on_filament_count_change(count);
    }
    if (!removed_slot) {
        sidebar().update_dynamic_filament_list();
        sidebar().update_mixed_filament_list();
        sidebar().obj_list()->update_objects_list_filament_column(count);
        get_partplate_list().invalid_all_slice_result();
    }
    bundle.export_selections(*wxGetApp().app_config);
    update_project_dirty_from_presets();
    update();
    return true;
}

bool Plater::replay_printer_filament_action(const UndoRedo::ActionSnapshotIdentity& action, bool redo, std::string& error)
{
    const auto& stack = undo_redo_stack_main();
    const auto& snapshots = stack.snapshots();
    const auto before = std::lower_bound(snapshots.begin(), snapshots.end(), UndoRedo::Snapshot(action.action_snapshot_time));
    const size_t source = redo ? action.action_snapshot_time : action.active_snapshot_time;
    const size_t target = redo ? action.active_snapshot_time : action.action_snapshot_time;
    if (!action.valid() || !p->can_begin_project_config_change() || p->undo_redo_blocked_by_job() ||
        get_view3D_canvas3D()->get_gizmos_manager().is_running() ||
        stack.active_snapshot_time() != source || before == snapshots.end() ||
        before->timestamp != action.action_snapshot_time || before->name != action.action_name ||
        std::next(before) == snapshots.end() || std::next(before)->timestamp != action.active_snapshot_time) {
        error = "准备页历史已变化，请先处理后续操作，再恢复此配色。";
        return false;
    }
    if (!p->undo_redo_to(target) || stack.active_snapshot_time() != target) {
        error = "无法恢复此次配色的工程耗材及槽位引用。";
        return false;
    }
    return true;
}

bool Plater::apply_local_print_colors(ModelVolume& volume, LocalPrintColorCommit::Prepared& painting,
    const PresetBundle* staged, std::string& error)
{
    error.clear();
    if (!p->can_begin_project_config_change()) {
        error = "Finish the current editing operation before applying colors.";
        return false;
    }
    bool owned = false;
    for (const auto* object : model().objects)
        for (const auto* item : object->volumes) if (item == &volume) owned = true;
    if (!owned) { error = "The prepared model is no longer in this project."; return false; }
    if (!LocalPrintColorCommit::validate(volume, painting, error)) return false;
    auto& bundle = *wxGetApp().preset_bundle;
    UndoRedo::ProjectConfigUndo::Prepared config;
    std::shared_ptr<const UndoRedo::ProjectConfigUndo::Change> change;
    ProjectConfigRestore::ColorCache cache;
    if (staged) {
        if (!ProjectConfigRestore::validate(staged->project_config, staged->filament_presets, bundle, error)) return false;
        change = UndoRedo::ProjectConfigUndo::Change::capture(bundle.project_config, bundle.filament_presets,
            staged->project_config, staged->filament_presets);
        if (change) {
            config = {staged->project_config, staged->filament_presets, true};
            cache = ProjectConfigRestore::prepare_cache(config.config, config.filament_presets.size());
        }
    }
    const size_t before = p->undo_redo_stack().active_snapshot_time();
    TakeSnapshot snapshot(this, "Apply local print colors");
    if (p->undo_redo_stack().active_snapshot_time() == before ||
        (change && !p->undo_redo_stack().record_project_config_change(std::move(change)))) {
        error = "Unable to record the color operation in project history.";
        return false;
    }
    // No callbacks or allocations between these commits. Observers see both
    // the new slot table and painting together; normal rejection is above.
    LocalPrintColorCommit::commit(volume, painting, config, cache, bundle);
    return true;
}

bool Plater::priv::undo_redo_to(std::vector<UndoRedo::Snapshot>::const_iterator it_snapshot)
{
    UndoRedo::ProjectConfigUndo::Prepared restored_config;
    std::string config_error;
    auto& bundle = *wxGetApp().preset_bundle;
    if (!undo_redo_stack().prepare_project_config_jump(it_snapshot->timestamp, bundle.project_config,
            bundle.filament_presets, restored_config, config_error) ||
        (restored_config.changed && !ProjectConfigRestore::validate(restored_config.config, restored_config.filament_presets, bundle, config_error, true))) {
        GUI::show_error(q, wxString::FromUTF8(config_error.c_str()));
        return false;
    }
    if (restored_config.changed && printer_technology != it_snapshot->snapshot_data.printer_technology) {
        GUI::show_error(q, _L("Cannot restore material settings across printer technologies."));
        return false;
    }
    auto restored_cache = restored_config.changed ? ProjectConfigRestore::prepare_cache(restored_config.config, restored_config.filament_presets.size()) : ProjectConfigRestore::ColorCache{};
    // Make sure that no updating function calls take_snapshot until we are done.
    SuppressSnapshots snapshot_supressor(q);

    bool 				temp_snapshot_was_taken 	= this->undo_redo_stack().temp_snapshot_active();
    PrinterTechnology 	new_printer_technology 		= it_snapshot->snapshot_data.printer_technology;
    bool 				printer_technology_changed 	= this->printer_technology != new_printer_technology;
    if (printer_technology_changed) {
        //BBS do not support SLA
    }
    // Save the last active preset name of a particular printer technology.
    ((this->printer_technology == ptFFF) ? m_last_fff_printer_profile_name : m_last_sla_printer_profile_name) = wxGetApp().preset_bundle->printers.get_selected_preset_name();
    //FIXME updating the Wipe tower config values at the ModelWipeTower from the Print config.
    // This is a workaround until we refactor the Wipe Tower position / orientation to live solely inside the Model, not in the Print config.
    // BBS: add partplate logic
    if (this->printer_technology == ptFFF) {
        const DynamicPrintConfig& config = wxGetApp().preset_bundle->prints.get_edited_preset().config;
        const DynamicPrintConfig& proj_cfg = wxGetApp().preset_bundle->project_config;
        const ConfigOptionFloats* tower_x_opt = proj_cfg.option<ConfigOptionFloats>("wipe_tower_x");
        const ConfigOptionFloats* tower_y_opt = proj_cfg.option<ConfigOptionFloats>("wipe_tower_y");
        assert(tower_x_opt->values.size() == tower_y_opt->values.size());
        model.wipe_tower.positions.clear();
        model.wipe_tower.positions.resize(tower_x_opt->values.size());
        for (int plate_idx = 0; plate_idx < tower_x_opt->values.size(); plate_idx++) {
            ModelWipeTower& tower = model.wipe_tower;

            tower.positions[plate_idx] = Vec2d(tower_x_opt->get_at(plate_idx), tower_y_opt->get_at(plate_idx));
            tower.rotation = config.opt_float("wipe_tower_rotation_angle");
        }
    }
    const int layer_range_idx = it_snapshot->snapshot_data.layer_range_idx;
    // Flags made of Snapshot::Flags enum values.
    unsigned int new_flags = it_snapshot->snapshot_data.flags;
    UndoRedo::SnapshotData top_snapshot_data;
    top_snapshot_data.printer_technology = this->printer_technology;
    if (this->view3D->is_layers_editing_enabled())
        top_snapshot_data.flags |= UndoRedo::SnapshotData::VARIABLE_LAYER_EDITING_ACTIVE;
    if (this->sidebar->obj_list()->is_selected(itSettings)) {
        top_snapshot_data.flags |= UndoRedo::SnapshotData::SELECTED_SETTINGS_ON_SIDEBAR;
        top_snapshot_data.layer_range_idx = this->sidebar->obj_list()->get_selected_layers_range_idx();
    }
    else if (this->sidebar->obj_list()->is_selected(itLayer)) {
        top_snapshot_data.flags |= UndoRedo::SnapshotData::SELECTED_LAYER_ON_SIDEBAR;
        top_snapshot_data.layer_range_idx = this->sidebar->obj_list()->get_selected_layers_range_idx();
    }
    else if (this->sidebar->obj_list()->is_selected(itLayerRoot))
        top_snapshot_data.flags |= UndoRedo::SnapshotData::SELECTED_LAYERROOT_ON_SIDEBAR;
    bool   		 new_variable_layer_editing_active = (new_flags & UndoRedo::SnapshotData::VARIABLE_LAYER_EDITING_ACTIVE) != 0;
    bool         new_selected_settings_on_sidebar  = (new_flags & UndoRedo::SnapshotData::SELECTED_SETTINGS_ON_SIDEBAR) != 0;
    bool         new_selected_layer_on_sidebar     = (new_flags & UndoRedo::SnapshotData::SELECTED_LAYER_ON_SIDEBAR) != 0;
    bool         new_selected_layerroot_on_sidebar = (new_flags & UndoRedo::SnapshotData::SELECTED_LAYERROOT_ON_SIDEBAR) != 0;

    if (this->view3D->get_canvas3d()->get_gizmos_manager().wants_reslice_supports_on_undo())
        top_snapshot_data.flags |= UndoRedo::SnapshotData::RECALCULATE_SLA_SUPPORTS;

    // Disable layer editing before the Undo / Redo jump.
    if (!new_variable_layer_editing_active && view3D->is_layers_editing_enabled())
        view3D->get_canvas3d()->force_main_toolbar_left_action(view3D->get_canvas3d()->get_main_toolbar_item_id("layersediting"));

    // Make a copy of the snapshot, undo/redo could invalidate the iterator
    const UndoRedo::Snapshot snapshot_copy = *it_snapshot;
    // Do the jump in time.
    const bool jumped = it_snapshot->timestamp < this->undo_redo_stack().active_snapshot_time() ?
        this->undo_redo_stack().undo(model, get_current_canvas3D()->get_canvas_type() == GLCanvas3D::CanvasAssembleView ? assemble_view->get_canvas3d()->get_selection() : this->view3D->get_canvas3d()->get_selection(), get_current_canvas3D()->get_canvas_type() == GLCanvas3D::CanvasAssembleView ? assemble_view->get_canvas3d()->get_gizmos_manager() : this->view3D->get_canvas3d()->get_gizmos_manager(), this->partplate_list, top_snapshot_data, it_snapshot->timestamp) :
        this->undo_redo_stack().redo(model, get_current_canvas3D()->get_canvas_type() == GLCanvas3D::CanvasAssembleView ? assemble_view->get_canvas3d()->get_gizmos_manager() : this->view3D->get_canvas3d()->get_gizmos_manager(), this->partplate_list, it_snapshot->timestamp);
    if (jumped) {
        const bool materials_restored = restored_config.changed;
        ProjectConfigRestore::commit(restored_config, restored_cache, bundle);
        if (materials_restored) {
            partplate_list.set_filament_count(int(bundle.filament_presets.size()));
            q->on_config_change(bundle.full_config());
            sidebar->on_filament_count_change(bundle.filament_presets.size());
            // A color-only history jump keeps the slot count, so refresh existing icons too.
            for (auto* combo : sidebar->combos_filament())
                if (combo) combo->update();
            sidebar->obj_list()->update_objects_list_filament_column(bundle.filament_presets.size());
            partplate_list.invalid_all_slice_result();
            bundle.export_selections(*wxGetApp().app_config);
        }
        if (printer_technology_changed) {
            // Switch to the other printer technology. Switch to the last printer active for that particular technology.
            AppConfig *app_config = wxGetApp().app_config;
            app_config->set("presets", PRESET_PRINTER_NAME, (new_printer_technology == ptFFF) ? m_last_fff_printer_profile_name : m_last_sla_printer_profile_name);
            //FIXME Why are we reloading the whole preset bundle here? Please document. This is fishy and it is unnecessarily expensive.
            // Anyways, don't report any config value substitutions, they have been already reported to the user at application start up.
            wxGetApp().preset_bundle->load_presets(*app_config, ForwardCompatibilitySubstitutionRule::EnableSilent);
            // load_current_presets() calls Tab::load_current_preset() -> TabPrint::update() -> Object_list::update_and_show_object_settings_item(),
            // but the Object list still keeps pointer to the old Model. Avoid a crash by removing selection first.
            this->sidebar->obj_list()->unselect_objects();
            // Load the currently selected preset into the GUI, update the preset selection box.
            // This also switches the printer technology based on the printer technology of the active printer profile.
            wxGetApp().load_current_presets();
        }
        //FIXME updating the Print config from the Wipe tower config values at the ModelWipeTower.
        // This is a workaround until we refactor the Wipe Tower position / orientation to live solely inside the Model, not in the Print config.
        // BBS: add partplate logic
        if (this->printer_technology == ptFFF) {
            const DynamicPrintConfig& config = wxGetApp().preset_bundle->prints.get_edited_preset().config;
            const DynamicPrintConfig& proj_cfg = wxGetApp().preset_bundle->project_config;
            ConfigOptionFloats* tower_x_opt = const_cast<ConfigOptionFloats*>(proj_cfg.option<ConfigOptionFloats>("wipe_tower_x"));
            ConfigOptionFloats* tower_y_opt = const_cast<ConfigOptionFloats*>(proj_cfg.option<ConfigOptionFloats>("wipe_tower_y"));
            // BBS: don't support wipe tower rotation
            //double current_rotation = proj_cfg.opt_float("wipe_tower_rotation_angle");
            bool need_update = false;
            if (tower_x_opt->values.size() != model.wipe_tower.positions.size()) {
                tower_x_opt->clear();
                ConfigOptionFloat default_tower_x(40.f);
                tower_x_opt->resize(model.wipe_tower.positions.size(), &default_tower_x);
                need_update = true;
            }

            if (tower_y_opt->values.size() != model.wipe_tower.positions.size()) {
                tower_y_opt->clear();
                ConfigOptionFloat default_tower_y(200.f);
                tower_y_opt->resize(model.wipe_tower.positions.size(), &default_tower_y);
                need_update = true;
            }

            for (int plate_idx = 0; plate_idx < model.wipe_tower.positions.size(); plate_idx++) {
                if (Vec2d(tower_x_opt->get_at(plate_idx), tower_y_opt->get_at(plate_idx)) != model.wipe_tower.positions[plate_idx]) {
                    ConfigOptionFloat tower_x_new(model.wipe_tower.positions[plate_idx].x());
                    ConfigOptionFloat tower_y_new(model.wipe_tower.positions[plate_idx].y());
                    tower_x_opt->set_at(&tower_x_new, plate_idx, 0);
                    tower_y_opt->set_at(&tower_y_new, plate_idx, 0);
                    need_update = true;
                    break;
                }
            }

            if (need_update) {
                // update print to current plate (preview->m_process)
                this->partplate_list.update_slice_context_to_current_plate(this->background_process);
                this->preview->update_gcode_result(this->partplate_list.get_current_slice_result());
                this->update();
            }
        }
        // set selection mode for ObjectList on sidebar
        this->sidebar->obj_list()->set_selection_mode(new_selected_settings_on_sidebar  ? ObjectList::SELECTION_MODE::smSettings :
                                                      new_selected_layer_on_sidebar     ? ObjectList::SELECTION_MODE::smLayer :
                                                      new_selected_layerroot_on_sidebar ? ObjectList::SELECTION_MODE::smLayerRoot :
                                                                                          ObjectList::SELECTION_MODE::smUndef);
        if (new_selected_settings_on_sidebar || new_selected_layer_on_sidebar)
            this->sidebar->obj_list()->set_selected_layers_range_idx(layer_range_idx);

        this->update_after_undo_redo(snapshot_copy, temp_snapshot_was_taken);
        // Enable layer editing after the Undo / Redo jump.
        if (!view3D->is_layers_editing_enabled() && this->layers_height_allowed() && new_variable_layer_editing_active)
            view3D->get_canvas3d()->force_main_toolbar_left_action(view3D->get_canvas3d()->get_main_toolbar_item_id("layersediting"));
    }

    dirty_state.update_from_undo_redo_stack(m_undo_redo_stack_main.project_modified());
    update_title_dirty_status();
    return jumped;
}


bool Plater::adopt_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error, bool apply_round_base_preparation)
{
    ModelImportPlacement::Target placement;
    std::unique_ptr<Model> prepared;
    return capture_local_print_placement(placement, error) &&
        LocalPrintModelImport::prepare_model(object, placement, prepared, error, apply_round_base_preparation) &&
        commit_local_print_model(*prepared->objects.front(), staged, index, error);
}

bool Plater::capture_local_print_placement(ModelImportPlacement::Target& snapshot, std::string& error)
{
    error.clear();
    if (!p->can_begin_project_config_change()) {
        error = "Finish the current editing operation before importing colors."; return false;
    }
    if (p->undo_redo_stack_main().has_redo_snapshot()) {
        error = "Restore or finish the current redo history before importing a new working copy."; return false;
    }
    auto* plate = get_partplate_list().get_curr_plate();
    if (!plate || !wxGetApp().preset_bundle) { error = "The current plate or materials are unavailable."; return false; }
    if (plate->is_locked()) { error = "The current plate is locked."; return false; }
    snapshot = p->model_import_target();
    return true;
}

bool Plater::commit_local_print_model(const ModelObject& object, const PresetBundle* staged,
    size_t& index, std::string& error, UndoRedo::ActionSnapshotIdentity* import_snapshot,
    const HonorSuiteMix* honor_mix)
{
    if (!p->can_begin_project_config_change() || (!import_snapshot && p->undo_redo_stack_main().has_redo_snapshot()) ||
        is_background_process_slicing()) {
        error = "The project is busy or its undo history changed during import.";
        return false;
    }
    auto* plate = get_partplate_list().get_curr_plate();
    if (!plate || plate->is_locked() || !wxGetApp().preset_bundle || object.instances.size() != 1) {
        error = "The prepared model or target plate is no longer available.";
        return false;
    }
    auto& bundle = *wxGetApp().preset_bundle;
    UndoRedo::ProjectConfigUndo::Prepared config;
    std::shared_ptr<const UndoRedo::ProjectConfigUndo::Change> change;
    ProjectConfigRestore::ColorCache cache;
    if (staged && !honor_mix) {
        if (!ProjectConfigRestore::validate(staged->project_config, staged->filament_presets, bundle, error)) return false;
        change = UndoRedo::ProjectConfigUndo::Change::capture(bundle.project_config, bundle.filament_presets,
            staged->project_config, staged->filament_presets);
        if (change) {
            config = {staged->project_config, staged->filament_presets, true};
            cache = ProjectConfigRestore::prepare_cache(config.config, config.filament_presets.size());
        }
    }
    model().objects.reserve(model().objects.size() + 1);
    const size_t before = p->undo_redo_stack().active_snapshot_time();
    TakeSnapshot snapshot(this, "Apply local print colors");
    if (p->undo_redo_stack().active_snapshot_time() == before) {
        error = "Unable to create the color import history entry."; return false;
    }
    UndoRedo::ActionSnapshotIdentity identity;
    if (!latest_main_snapshot_identity("Apply local print colors", identity)) {
        error = "Unable to identify the color import history entry."; return false;
    }
    if (import_snapshot) *import_snapshot = identity;
    try {
        SuppressSnapshots suppress(this);
        if (honor_mix && !commit_printer_filament_config(*honor_mix->configuration, honor_mix->changes, error, true))
            throw std::runtime_error(error);
        if (LocalPrintModelImport::adopt(model(), object, config, cache, bundle,
            [&] { return !change || p->undo_redo_stack().record_project_config_change(std::move(change)); }, index, error,
            [&](size_t imported) {
                if (staged && !honor_mix) {
                    get_partplate_list().set_filament_count(int(bundle.filament_presets.size()));
                    on_config_change(bundle.full_config());
                    on_filament_count_change(bundle.filament_presets.size());
                    wxGetApp().obj_list()->update_objects_list_filament_column(bundle.filament_presets.size());
                    get_partplate_list().invalid_all_slice_result();
                    bundle.export_selections(*wxGetApp().app_config);
                }
                finish_local_print_model_import(imported);
                return true;
            })) return true;
    } catch (const std::exception& exception) { error = exception.what(); }
    std::string rollback;
    if (!rollback_main_snapshot_exact(identity, rollback)) error += " " + rollback;
    else if (import_snapshot) *import_snapshot = {};
    try {
        SuppressSnapshots suppress(this);
        get_partplate_list().set_filament_count(int(bundle.filament_presets.size()));
        on_config_change(bundle.full_config());
        on_filament_count_change(bundle.filament_presets.size());
        wxGetApp().obj_list()->update_objects_list_filament_column(bundle.filament_presets.size());
        bundle.export_selections(*wxGetApp().app_config);
    } catch (const std::exception& exception) {
        error += " Unable to refresh restored materials: ";
        error += exception.what();
    }
    return false;
}

void Plater::finish_local_print_model_import(size_t index)
{
    get_notification_manager()->close_notification_of_type(NotificationType::UpdatedItemsInfo);
    wxGetApp().obj_list()->add_objects_to_list({index});
    update();
    wxGetApp().obj_list()->update_info_items(index);
    object_list_changed();
    schedule_background_process();
}
