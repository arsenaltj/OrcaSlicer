bool Plater::has_pending_external_3mf_colors() const
{
    return p->has_pending_3mf_colors(false);
}

bool Plater::resolve_external_3mf_colors()
{
    return p->resolve_pending_3mf_colors();
}

void Plater::open_filament_map_setting_dialog(wxCommandEvent &evt)
{
    if (p->has_pending_3mf_colors(true)) {
        p->resolve_pending_3mf_colors();
        return;
    }
    PartPlate* curr_plate = p->partplate_list.get_curr_plate();
    int value = evt.GetInt(); //1 means from gcode view
    bool need_slice = value ==1;  // If from gcode view, should slice

    const auto& project_config = wxGetApp().preset_bundle->project_config;
    auto filament_colors = config()->option<ConfigOptionStrings>("filament_colour")->values;
    auto filament_types = config()->option<ConfigOptionStrings>("filament_type")->values;

    auto plate_filament_maps = curr_plate->get_real_filament_maps(project_config);
    auto plate_filament_map_mode = curr_plate->get_filament_map_mode();
    auto plate_filament_volume_maps = curr_plate->get_real_filament_volume_maps(project_config);
    if (plate_filament_maps.size() != filament_colors.size())  // refine it later, save filament map to app config
        plate_filament_maps.resize(filament_colors.size(), 1);
    if (plate_filament_volume_maps.size() != filament_colors.size())
        plate_filament_volume_maps.resize(filament_colors.size(), 0);

    FilamentMapDialog filament_dlg(this,
        filament_colors,
        filament_types,
        plate_filament_maps,
        plate_filament_volume_maps,
        curr_plate->get_extruders(true),
        plate_filament_map_mode,
        this->get_machine_sync_status(),
        false
    );

    if (filament_dlg.ShowModal() == wxID_OK) {
        std::vector<int> new_filament_maps = filament_dlg.get_filament_maps();
        std::vector<int> old_filament_maps = curr_plate->get_real_filament_maps(project_config);

        FilamentMapMode  old_map_mode = curr_plate->get_filament_map_mode();
        FilamentMapMode  new_map_mode = filament_dlg.get_mode();

        std::vector<int> new_filament_volume_maps = filament_dlg.get_filament_volume_maps();
        std::vector<int> old_filament_volume_maps = curr_plate->get_real_filament_volume_maps(project_config);

        if (new_map_mode != old_map_mode) {
            curr_plate->set_filament_map_mode(new_map_mode);
        }

        if (new_map_mode == fmmManual){
            curr_plate->set_filament_maps(new_filament_maps);
            curr_plate->set_filament_volume_maps(new_filament_volume_maps);
        }

        bool need_invalidate = (old_map_mode != new_map_mode ||
                                old_filament_maps != new_filament_maps ||
                                old_filament_volume_maps != new_filament_volume_maps);

        if (need_invalidate) {
            if (need_slice) {
                wxPostEvent(this, SimpleEvent(EVT_GLTOOLBAR_SLICE_PLATE));
            }
            else {
                curr_plate->update_slice_result_valid_state(false);
                set_plater_dirty(true);
                update();
            }
        }
    }
    return;
}
