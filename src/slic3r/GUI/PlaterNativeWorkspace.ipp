// Native workspace setup, appearance and slice cancellation.
wxWindow* Sidebar::process_controls() const { return p->process_controls; }

void Sidebar::use_workbench_process_layout(bool mounted)
{
    auto* sizer = p->process_controls->GetSizer();
    auto* objects = sizer->GetItem(p->sizer_params);
    if (mounted) {
        if (!p->native_object_list_min_size) p->native_object_list_min_size = p->m_object_list->GetMinSize();
        p->m_object_list->SetMinSize(wxSize(-1, p->m_object_list->FromDIP(92)));
        // The outer workbench scrolls the process page. Keep the independently
        // scrollable tree from growing in proportion to a long process category.
        objects->SetProportion(0);
    } else if (p->native_object_list_min_size) {
        p->m_object_list->SetMinSize(*p->native_object_list_min_size);
        p->native_object_list_min_size.reset();
        objects->SetProportion(2);
    }
    p->process_controls->InvalidateBestSize();
    p->process_controls->Layout();
}

void Sidebar::dismiss_object_search()
{
    if (p->dia && p->dia->IsShown()) p->dia->Die();
}

bool Sidebar::show_object_list(bool show) const
{
    p->m_search_bar->Show(show);
    if (!p->m_object_list->Show(show))
        return false;
    if (!show)
        p->object_layers->Show(false);
    else
        p->m_object_list->part_selection_changed();
    p->process_controls->Layout();
    p->scrolled->Layout();
    return true;
}

void Plater::priv::schedule_auto_reslice_if_needed()
{
    if (smart_slicing_host && smart_slicing_host->workbench_active()) return;
    AppConfig* cfg = wxGetApp().app_config;
    if (cfg == nullptr || !cfg->get_bool("auto_slice_after_change"))
        return;

    if (!is_preview_shown())
        return;

    if (model.objects.empty())
        return;

    PartPlate* plate = partplate_list.get_curr_plate();
    if (plate == nullptr || !plate->has_printable_instances())
        return;

    if (background_process.running() || m_is_slicing) {
        // Remember to restart once the current slice stops and cancel it now.
        auto_reslice_after_cancel = true;
        background_process.stop();
        return;
    }

    const int delay_seconds = auto_slice_delay_seconds();
    if (delay_seconds > 0) {
        auto_reslice_pending = true;
        auto_reslice_timer.Stop();
        auto_reslice_timer.Start(delay_seconds * 1000, wxTIMER_ONE_SHOT);
        return;
    }

    if (auto_reslice_pending)
        return;

    auto_reslice_pending = true;
    auto_reslice_timer.Stop();
    wxGetApp().CallAfter([this]() { this->trigger_auto_reslice_now(); });
}

void Plater::priv::trigger_auto_reslice_now()
{
    this->auto_reslice_pending = false;
    if (smart_slicing_host && smart_slicing_host->workbench_active()) return;

    AppConfig* cfg = wxGetApp().app_config;
    if (cfg == nullptr || !cfg->get_bool("auto_slice_after_change"))
        return;

    if (!is_preview_shown())
        return;

    if (this->model.objects.empty())
        return;

    if (this->background_process.running() || this->m_is_slicing)
        return;

    PartPlate* plate = this->partplate_list.get_curr_plate();
    if (plate == nullptr || !plate->has_printable_instances())
        return;

    this->q->reslice();
}

bool Plater::priv::finish_workbench_slice_attempt(SlicingProcessCompletedEvent& evt, bool is_finished)
{
    background_process.stop();
    background_process.set_workbench_placement_check(false);
    if (!is_finished || !evt.error() || !smart_slicing_host || !smart_slicing_host->can_retry_custom_tower())
        return false;

    try {
        evt.rethrow_exception();
    } catch (const WipeTowerPlacementError&) {
        try {
            if (const auto position = background_process.fff_print()->find_wipe_tower_position()) {
                m_is_slicing = false;
                return smart_slicing_host->retry_custom_tower(*position);
            }
        } catch (const std::exception& error) {
            BOOST_LOG_TRIVIAL(warning) << "Could not recover the automatic wipe tower: " << error.what();
        }
    } catch (...) {
        // The existing completion path reports other failures.
    }
    return false;
}

void Plater::priv::publish_workbench_slice_completion(SlicingProcessCompletedEvent& evt, bool publish, bool has_error)
{
    if (publish && smart_slicing_host) {
        const bool success = evt.success() && !has_error && !evt.cancelled();
        smart_slicing_host->notify_slice_completed(
            success, evt.cancelled() ? "official_slice_canceled" : "official_slice_failed");
    }
}

void Plater::priv::fix_loaded_wipe_tower_positions()
{
    for (PartPlate* plate : partplate_list.get_plate_list())
        if (!plate->has_saved_tower_source())
            plate->set_automatic_wipe_tower_position(false);
}

static bool resolve_automatic_wipe_tower(PartPlateList& plates, PartPlate& plate,
    const Print& print, StringObjectException& error)
{
    if (!plate.automatic_wipe_tower_position() || plate.get_shape().size() < 3) return false;
    // Resolve the default against the model and effective filament mapping
    // already applied to Print, before native validation or scene refresh.
    const int index = plate.get_index();
    const Vec2d previous(print.config().wipe_tower_x.get_at(index), print.config().wipe_tower_y.get_at(index));
    const auto status = print.check_wipe_tower_position(previous);
    if (status == WipeTowerPositionStatus::NotRequired || status == WipeTowerPositionStatus::Valid ||
        status == WipeTowerPositionStatus::Unavailable) return false;
    if (const auto position = print.find_wipe_tower_position()) {
        plates.set_wipe_tower_position_for_plate(index, *position, true);
        BOOST_LOG_TRIVIAL(info) << "[WipeTowerPlacement] automatic plate=" << index
            << " old=" << previous.transpose() << " new=" << position->transpose();
        return true;
    }
    error = {_u8L("当前打印盘没有可用的擦料塔位置。"), nullptr, "wipe_tower_x"};
    return false;
}

Print::ApplyStatus Plater::priv::apply_native_plate_settings(bool was_running, bool force_validation,
    unsigned int& state, StringObjectException& error)
{
    auto& plate = *background_process.get_current_plate();
    auto& bundle = *wxGetApp().preset_bundle;
    if (bundle.get_printer_extruder_count() > 1)
        background_process.fff_print()->set_extruder_filament_info(get_extruder_filament_info());
    auto invalidated = background_process.apply(model, plate.slice_preset_config(bundle));
    if (printer_technology == ptFFF && !was_running && (invalidated != Print::APPLY_STATUS_UNCHANGED || force_validation) &&
        !(smart_slicing_host && smart_slicing_host->workbench_tower_pinned()) &&
        resolve_automatic_wipe_tower(partplate_list, plate, *background_process.fff_print(), error)) {
        if (smart_slicing_host) smart_slicing_host->rebind_custom_tower_position();
        invalidated = std::max(invalidated, background_process.apply(model, plate.slice_preset_config(bundle)));
        state |= UPDATE_BACKGROUND_PROCESS_REFRESH_SCENE;
    }
    return invalidated;
}

void Plater::priv::apply_color_mode()
{
    const bool is_dark         = wxGetApp().dark_mode();
    const bool redesign = main_frame && main_frame->is_redesign_shell_active();
    wxColour   orca_color      = wxColour(59, 68, 70);//wxColour(ColorRGBA::ORCA().r_uchar(), ColorRGBA::ORCA().g_uchar(), ColorRGBA::ORCA().b_uchar());
    orca_color                 = is_dark ? StateColor::darkModeColorFor(orca_color) : StateColor::lightModeColorFor(orca_color);
    wxColour sash_color = redesign ? wxColour(35, 35, 38)
        : is_dark ? wxColour(38, 46, 48) : wxColour(206, 206, 206);
    m_aui_mgr.GetArtProvider()->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_COLOUR, sash_color);
    m_aui_mgr.GetArtProvider()->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_TEXT_COLOUR, *wxWHITE);
    m_aui_mgr.GetArtProvider()->SetColour(wxAUI_DOCKART_SASH_COLOUR, sash_color);
    m_aui_mgr.GetArtProvider()->SetColour(wxAUI_DOCKART_BORDER_COLOUR,
        redesign ? wxColour(49, 49, 54) : is_dark ? *wxBLACK : wxColour(165, 165, 165));
}

bool Plater::cancel_current_slice()
{
    if (p->background_process.idle()) return false;
    p->background_process.stop();
    return true;
}

// Update background processing thread from the current config and Model.
// Returns a bitmask of UpdateBackgroundProcessReturnState.
unsigned int Plater::priv::update_background_process(bool force_validation, bool postpone_error_messages, bool switch_print)
{
    // bitmap of enum UpdateBackgroundProcessReturnState
    unsigned int return_state = 0;

    // If the update_background_process() was not called by the timer, kill the timer,
    // so the update_restart_background_process() will not be called again in vain.
    background_process_timer.Stop();
    // ORCA-Belt: sync the auto-managed belt purge prism before the model is
    // applied to the Print below, so the prism change rides this same apply.
    if (printer_technology == ptFFF && this->ensure_belt_purge_tower())
        return_state |= UPDATE_BACKGROUND_PROCESS_REFRESH_SCENE;
    // Update the "out of print bed" state of ModelInstances.
    update_print_volume_state();
    // Apply new config to the possibly running background task.
    bool               was_running = background_process.running();
    //BBS: add the switch print logic before Print::Apply
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": enter, force_validation=%1% postpone_error_messages=%2%, switch_print=%3%, was_running=%4%")%force_validation %postpone_error_messages %switch_print %was_running;
    if (switch_print)
    {
        //BBS: update the current print to the current plate
        this->partplate_list.update_slice_context_to_current_plate(background_process);
        this->preview->update_gcode_result(partplate_list.get_current_slice_result());
    }

    background_process.fff_print()->set_check_multi_filaments_compatibility(wxGetApp().app_config->get("enable_high_low_temp_mixed_printing") == "false");

    // Painted modifiers have no geometry in the scene, the parts they are painted on were moved without them.
    for (ModelObject *model_object : this->model.objects)
        model_object->sync_painted_modifiers();

    StringObjectException automatic_tower_error;
    const auto invalidated = apply_native_plate_settings(was_running, force_validation, return_state, automatic_tower_error);

    if ((invalidated == Print::APPLY_STATUS_CHANGED) || (invalidated == Print::APPLY_STATUS_INVALIDATED))
        // BBS: add only gcode mode
        q->set_only_gcode(false);

    //BBS: add slicing related logs
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": background process apply result=%1%")%invalidated;
    if (background_process.empty())
        view3D->get_canvas3d()->reset_sequential_print_clearance();

    if (invalidated == Print::APPLY_STATUS_INVALIDATED) {
        //BBS: update current plater's slicer result to invalid
        this->background_process.get_current_plate()->update_slice_result_valid_state(false);

        //no need, should be done in background_process.apply
        //this->background_process.get_current_gcode_result()->reset();
        // Reset preview canvases. If the print has been invalidated, the preview canvases will be cleared.
        // Otherwise they will be just refreshed.
        if (preview != nullptr) {
            // If the preview is not visible, the following line just invalidates the preview,
            // but the G-code paths or SLA preview are calculated first once the preview is made visible.
            reset_gcode_toolpaths();
            preview->reload_print();
        }
        // In FDM mode, we need to reload the 3D scene because of the wipe tower preview box.
        // In SLA mode, we need to reload the 3D scene every time to show the support structures.
        if (printer_technology == ptSLA || (printer_technology == ptFFF && config->opt_bool("enable_prime_tower")))
            return_state |= UPDATE_BACKGROUND_PROCESS_REFRESH_SCENE;

        notification_manager->set_slicing_progress_hidden();
    }
    else {
        if (preview && preview->get_reload_paint_after_background_process_apply()) {
            preview->set_reload_paint_after_background_process_apply(false);
            preview->reload_print();
        }
    }

    PartPlate* plate = partplate_list.get_curr_plate();
    const bool model_outside = plate->has_printable_instances_outside();
    if (model_outside || (!background_process.empty() &&
            (invalidated != Print::APPLY_STATUS_UNCHANGED || force_validation || plate->is_apply_result_invalid()))) {
        // The delayed error message is no more valid.
        delayed_error_message.clear();
        // The state of the Print changed, and it is non-zero. Let's validate it and give the user feedback on errors.

        //BBS: add is_warning logic
        std::vector<StringObjectException> warnings;
        //BBS: refine seq-print logic
        Polygons polygons;
        std::vector<std::pair<Polygon, float>> height_polygons;
        StringObjectException err;
        if (model_outside)
            err.string = plate->slice_placement_error();
        else
            err = background_process.validate(&warnings, &polygons, &height_polygons);
        if (err.string.empty() && !automatic_tower_error.string.empty()) err = std::move(automatic_tower_error);
        // update string by type
        q->post_process_string_object_exception(err);
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": validate err=%1%, warnings=%2%")%err.string%warnings.size();

        if (err.string.empty())
            err.string = plate->slice_placement_error();

        if (err.string.empty()) {
            this->partplate_list.get_curr_plate()->update_apply_result_invalid(false);
            notification_manager->set_all_slicing_errors_gray(true);
            notification_manager->close_notification_of_type(NotificationType::ValidateError);
            notification_manager->bbl_close_3mf_warn_notification();

            if (invalidated != Print::APPLY_STATUS_UNCHANGED && background_processing_enabled())
                return_state |= UPDATE_BACKGROUND_PROCESS_RESTART;

            process_validation_warnings(warnings);
            if (printer_technology == ptFFF) {
                view3D->get_canvas3d()->reset_sequential_print_clearance();
                view3D->get_canvas3d()->set_as_dirty();
                view3D->get_canvas3d()->request_extra_frame();
            }
        }
        else {
            this->partplate_list.get_curr_plate()->update_apply_result_invalid(true);
            // The print is not valid.
            // Show error as notification.
            notification_manager->push_validate_error_notification(err);
            //also update the warnings
            process_validation_warnings(warnings);
            return_state |= UPDATE_BACKGROUND_PROCESS_INVALID;
            if (printer_technology == ptFFF) {
                const Print* print = background_process.fff_print();
                //Polygons polygons;
                //if (print->config().print_sequence == PrintSequence::ByObject)
                //    Print::sequential_print_clearance_valid(*print, &polygons);
                view3D->get_canvas3d()->set_sequential_print_clearance_visible(true);
                view3D->get_canvas3d()->set_sequential_print_clearance_render_fill(true);
                view3D->get_canvas3d()->set_sequential_print_clearance_polygons(polygons, height_polygons);
            }
        }
    }
    else if (background_process.empty() && plate->is_apply_result_invalid()) {
        plate->update_apply_result_invalid(false);
        notification_manager->close_notification_of_type(NotificationType::ValidateError);
    }
    else if (! this->delayed_error_message.empty()) {
        // Reusing the old state.
        return_state |= UPDATE_BACKGROUND_PROCESS_INVALID;
    }

    //actualizate warnings
    if (invalidated != Print::APPLY_STATUS_UNCHANGED || background_process.empty()) {
        if (background_process.empty())
            process_validation_warning({});
        actualize_slicing_warnings(*this->background_process.current_print());
        actualize_object_warnings(*this->background_process.current_print());
        show_warning_dialog = false;
        process_completed_with_error = -1;
    }

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: was_running = %2%, running %3%, invalidated=%4%, return_state=%5%, internal_cancel=%6%")
        % __LINE__ % was_running % this->background_process.running() % invalidated % return_state % this->background_process.is_internal_cancelled();
    if (was_running && ! this->background_process.running() && (return_state & UPDATE_BACKGROUND_PROCESS_RESTART) == 0) {
        if (invalidated != Print::APPLY_STATUS_UNCHANGED || this->background_process.is_internal_cancelled())
        {
            // The background processing was killed and it will not be restarted.
            // Post the "canceled" callback message, so that it will be processed after any possible pending status bar update messages.
            SlicingProcessCompletedEvent evt(EVT_PROCESS_COMPLETED, 0,
                SlicingProcessCompletedEvent::Cancelled, nullptr);
            BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(" %1%, post an EVT_PROCESS_COMPLETED to main, status %2%")%__LINE__ %evt.status();
            wxQueueEvent(q, evt.Clone());
        }
    }

    if ((return_state & UPDATE_BACKGROUND_PROCESS_INVALID) != 0)
    {
        // Validation of the background data failed.
        //BBS: add slice&&print status update logic
        this->main_frame->update_slice_print_status(MainFrame::eEventSliceUpdate, false);

        process_completed_with_error = partplate_list.get_curr_plate_index();
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: set to process_completed_with_error, return_state=%2%")%__LINE__%return_state;
    }
    else
    {
        // Background data is valid.
        if ((return_state & UPDATE_BACKGROUND_PROCESS_RESTART) != 0 ||
            (return_state & UPDATE_BACKGROUND_PROCESS_REFRESH_SCENE) != 0 )
            notification_manager->set_slicing_progress_hidden();

        //BBS: add slice&&print status update logic
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: background data valid, return_state=%2%")%__LINE__%return_state;
        PartPlate* cur_plate = background_process.get_current_plate();
        if (background_process.finished() && cur_plate && cur_plate->is_slice_result_valid())
        {
            //ready_to_slice = false;
            this->main_frame->update_slice_print_status(MainFrame::eEventSliceUpdate, false);
        }
        else if (!background_process.empty() &&
                 !background_process.running()) /* Do not update buttons if background process is running
                                                 * This condition is important for SLA mode especially,
                                                 * when this function is called several times during calculations
                                                 * */
        {
            if (cur_plate->can_slice()) {
                //ready_to_slice = true;
                this->main_frame->update_slice_print_status(MainFrame::eEventSliceUpdate, true);
                process_completed_with_error = -1;
            }
            else {
                //ready_to_slice = false;
                this->main_frame->update_slice_print_status(MainFrame::eEventSliceUpdate, false);
                process_completed_with_error = partplate_list.get_curr_plate_index();
            }
        }
#if 0
        //sidebar->set_btn_label(ActionButtonType::abExport, _(label_btn_export));
        //sidebar->set_btn_label(ActionButtonType::abSendGCode, _(label_btn_send));

        //const wxString slice_string = background_process.running() && wxGetApp().get_mode() == comSimple ?
        //                              _L("Slicing") + dots : _L("Slice now");
        //sidebar->set_btn_label(ActionButtonType::abReslice, slice_string);

        //if (background_process.finished())
        //    show_action_buttons(false);
        //else if (!background_process.empty() &&
        //         !background_process.running()) /* Do not update buttons if background process is running
        //                                         * This condition is important for SLA mode especially,
        //                                         * when this function is called several times during calculations
        //                                         * */
        //    show_action_buttons(true);
#endif
    }

    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: exit, return_state=%2%")%__LINE__%return_state;
    return return_state;
}

// Restart background processing thread based on a bitmask of UpdateBackgroundProcessReturnState.
bool Plater::priv::restart_background_process(unsigned int state)
{
    if (!m_worker.is_idle()) {
        // Avoid a race condition
        BOOST_LOG_TRIVIAL(warning) << __FUNCTION__ << boost::format(", Line %1%: ui jobs running, return false")%__LINE__;
        return false;
    }

    if ( ! this->background_process.empty() &&
         (state & priv::UPDATE_BACKGROUND_PROCESS_INVALID) == 0 &&
         ( ((state & UPDATE_BACKGROUND_PROCESS_FORCE_RESTART) != 0 && ! this->background_process.finished()) ||
           (state & UPDATE_BACKGROUND_PROCESS_FORCE_EXPORT) != 0 ||
           (state & UPDATE_BACKGROUND_PROCESS_RESTART) != 0 ) ) {
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: print is valid, try to start it now")%__LINE__;
        // The print is valid and it can be started.
        if (this->background_process.start()) {
            if (!show_warning_dialog)
                on_slicing_began();
            BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: start successfully")%__LINE__;
            return true;
        }
    }
    else if (this->background_process.empty() && (state & UPDATE_BACKGROUND_PROCESS_INVALID) == 0) {
        PartPlate* cur_plate = background_process.get_current_plate();
        if (cur_plate->is_slice_result_valid() && ((state & UPDATE_BACKGROUND_PROCESS_FORCE_RESTART) != 0)) {
            if (this->background_process.start()) {
                if (!show_warning_dialog)
                    on_slicing_began();
                BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: start successfully")%__LINE__;
                return true;
            }
        }
    }
    BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(", Line %1%: not started")%__LINE__;
    return false;
}

extern std::string& get_object_limited_text();
extern std::string& get_object_clashed_text();
extern std::string& get_left_extruder_unprintable_text();
extern std::string& get_right_extruder_unprintable_text();

void Plater::validate_current_plate(bool& model_fits, bool& validate_error)
{
    ObjectFilamentResults object_results;
    ModelInstanceEPrintVolumeState state = p->view3D->get_canvas3d()->check_volumes_outside_state(&object_results);
    PartPlate* cur_plate = p->partplate_list.get_curr_plate();
    const bool model_outside = cur_plate->has_printable_instances_outside();
    model_fits = state != ModelInstancePVS_Partly_Outside && !model_outside;
    if (model_fits) {  // TPU check
        bool  tpu_valid = cur_plate->check_tpu_printable_status(wxGetApp().preset_bundle->full_config(), wxGetApp().preset_bundle->get_used_tpu_filaments(cur_plate->get_extruders(true)));
        model_fits &= tpu_valid;
    }

    if (model_fits) { // Filament printable check
        wxString filament_printable_error_msg;
        bool filament_printable = cur_plate->check_filament_printable(wxGetApp().preset_bundle->full_config(), filament_printable_error_msg);
        model_fits &= filament_printable;
    }

    model_fits = model_fits && object_results.filaments.empty();
    validate_error = false;
    if (p->printer_technology == ptFFF) {
        //std::string plater_text = _u8L("An object is laid over the boundary of plate or exceeds the height limit.\n"
        //            "Please solve the problem by moving it totally on or off the plate, and confirming that the height is within the build volume.");;
        std::vector<StringObjectException> warnings;
        Polygons polygons;
        std::vector<std::pair<Polygon, float>> height_polygons;
        p->background_process.fff_print()->set_check_multi_filaments_compatibility(wxGetApp().app_config->get("enable_high_low_temp_mixed_printing") == "false");
        StringObjectException err;
        if (model_outside)
            err.string = cur_plate->slice_placement_error();
        else
            err = p->background_process.validate(&warnings, &polygons, &height_polygons);
        // update string by type
        post_process_string_object_exception(err);
        BOOST_LOG_TRIVIAL(info) << __FUNCTION__ << boost::format(": validate err=%1%, warnings=%2%, model_fits %3%")%err.string%warnings.size() %model_fits;

        // The same check update_background_process() applies. Without it this path clears
        // the invalid flag and closes the notification on a plate that is still unslicable.
        // model_fits is set too, mirroring the missing-plugin block further down: the slice
        // is already gated by m_apply_invalid, but leaving m_ready_for_slice true would be a
        // trap for any future consumer that reads it on its own.
        if (err.string.empty()) {
            err.string = cur_plate->slice_placement_error();
            if (!err.string.empty())
                model_fits = false;
        }

        if (err.string.empty()) {
            p->partplate_list.get_curr_plate()->update_apply_result_invalid(false);
            p->notification_manager->set_all_slicing_errors_gray(true);
            p->notification_manager->close_notification_of_type(NotificationType::ValidateError);
            p->notification_manager->bbl_close_3mf_warn_notification();

            p->process_validation_warnings(warnings);
            p->view3D->get_canvas3d()->reset_sequential_print_clearance();
            p->view3D->get_canvas3d()->set_as_dirty();
            p->view3D->get_canvas3d()->request_extra_frame();
        }
        else {
            // The print is not valid.
            p->partplate_list.get_curr_plate()->update_apply_result_invalid(true);
            // Show error as notification.
            p->notification_manager->push_validate_error_notification(err);
            p->process_validation_warnings(warnings);
            //model_fits = false;
            validate_error = true;
            p->view3D->get_canvas3d()->set_sequential_print_clearance_visible(true);
            p->view3D->get_canvas3d()->set_sequential_print_clearance_render_fill(true);
            p->view3D->get_canvas3d()->set_sequential_print_clearance_polygons(polygons, height_polygons);
        }

        std::string clashed_text = get_object_clashed_text();
        if (state == ModelInstancePVS_Partly_Outside && !model_outside) {
            p->notification_manager->push_plater_error_notification(clashed_text);
        }
        else {
            p->notification_manager->close_plater_error_notification(clashed_text);
        }
        std::string left_unprintable_text = get_left_extruder_unprintable_text(), right_unprintable_text = get_right_extruder_unprintable_text();
        if (!left_unprintable_text.empty())
        {
            p->notification_manager->bbl_show_filament_map_invalid_notification_before_slice(NotificationType::LeftExtruderUnprintableError, left_unprintable_text);
        }
        else {
            p->notification_manager->bbl_close_filament_map_invalid_notification_before_slice(NotificationType::LeftExtruderUnprintableError);
        }

        if (!right_unprintable_text.empty())
        {
            p->notification_manager->bbl_show_filament_map_invalid_notification_before_slice(NotificationType::RightExtruderUnprintableError,right_unprintable_text);
        }
        else {
            p->notification_manager->bbl_close_filament_map_invalid_notification_before_slice(NotificationType::RightExtruderUnprintableError);
        }

        /*if (state == ModelInstancePVS_Limited) {
            p->notification_manager->push_plater_warning_notification(get_object_limited_text());
        }
        else {
            p->notification_manager->close_plater_warning_notification(get_object_limited_text());
        }*/
    }

    // Missing-plugin validation (both technologies): block slicing while the active preset(s)
    // reference plugin capabilities that are not installed/loadable here. The helper rebuilds the
    // missing sets, manages the notifications, and reports whether slicing is blocked. plugins_block_changed
    // is set when the block toggled, so the Slice button can be refreshed below.
    bool plugins_block_changed = false;
    if (refresh_missing_plugin_block(&plugins_block_changed)) {
        model_fits     = false;
        validate_error = true;
    }

    PartPlate* part_plate = p->partplate_list.get_curr_plate();
    part_plate->update_slice_ready_status(model_fits);

    // The toolbar Slice button is normally refreshed only by the canvas
    // (EVT_GLCANVAS_ENABLE_ACTION_BUTTONS) on geometry updates. When the missing-plugin block toggles
    // without a geometry change (e.g. a plugin finishing loading, or a setting edit that drops the
    // last missing plugin), refresh it here — AFTER update_slice_ready_status set the plate's
    // can_slice() flag that get_enable_slice_status() reads — so the button doesn't lag until the
    // next bed click.
    if (plugins_block_changed && !p->background_process.running())
        p->main_frame->update_slice_print_status(MainFrame::eEventObjectUpdate, model_fits);

    return;
}
