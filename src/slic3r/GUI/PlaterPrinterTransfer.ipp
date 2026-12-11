void Plater::priv::open_machine_select_dialog(int plate_idx, PrintFromType print_type,
                                              const PrinterTransferPresentationContext* presentation)
{
    const bool redesign = presentation && presentation->redesign();
    if (m_select_machine_dlg && (redesign || m_select_machine_dlg->is_redesign_presentation() != redesign)) {
        delete m_select_machine_dlg;
        m_select_machine_dlg = nullptr;
    }
    if (!m_select_machine_dlg)
        m_select_machine_dlg = new SelectMachineDialog(q, presentation ? *presentation : PrinterTransferPresentationContext{});
    m_select_machine_dlg->set_print_type(print_type);
    m_select_machine_dlg->prepare(plate_idx);
    m_select_machine_dlg->ShowModal();
}
int Plater::priv::update_print_required_data(Slic3r::DynamicPrintConfig config, Slic3r::Model model, Slic3r::PlateDataPtrs plate_data_list, std::string file_name, std::string file_path)
{
    if (m_select_machine_dlg && m_select_machine_dlg->is_redesign_presentation()) {
        delete m_select_machine_dlg;
        m_select_machine_dlg = nullptr;
    }
    if (!m_select_machine_dlg) m_select_machine_dlg = new SelectMachineDialog(q);
    return m_select_machine_dlg->update_print_required_data(config, model, plate_data_list, file_name, file_path);
}

void Plater::priv::on_action_send_to_printer(bool isall,
                                             const PrinterTransferPresentationContext* presentation)
{
    const bool redesign = presentation && presentation->redesign();
    if (m_send_to_sdcard_dlg && (redesign || m_send_to_sdcard_dlg->is_redesign_presentation() != redesign)) {
        delete m_send_to_sdcard_dlg;
        m_send_to_sdcard_dlg = nullptr;
    }
    if (!m_send_to_sdcard_dlg)
        m_send_to_sdcard_dlg = new SendToPrinterDialog(q, presentation ? *presentation : PrinterTransferPresentationContext{});
    if (isall) {
        m_send_to_sdcard_dlg->prepare(PLATE_ALL_IDX);
    }
    else {
        m_send_to_sdcard_dlg->prepare(partplate_list.get_curr_plate_index());
    }

	m_send_to_sdcard_dlg->ShowModal();
}


void Plater::priv::on_action_select_sliced_plate(wxCommandEvent &evt)
{
    if (q != nullptr) {
        BOOST_LOG_TRIVIAL(debug) << __FUNCTION__ << ":received select sliced plate event\n" ;
    }
    bool skip_zoom = evt.GetExtraLong() == 1;
    q->select_sliced_plate(evt.GetInt(), skip_zoom);
}

void Plater::priv::on_action_print_all(SimpleEvent&)
{
    if (q != nullptr) {
        BOOST_LOG_TRIVIAL(debug) << __FUNCTION__ << ":received print all event\n" ;
    }

    PresetBundle& preset_bundle = *wxGetApp().preset_bundle;
    if (preset_bundle.use_bbl_network() || wxGetApp().app_config->get_bool("use_printer_agents")) {
        open_machine_select_dialog(PLATE_ALL_IDX);
    } else {
        q->send_gcode_legacy(PLATE_ALL_IDX, nullptr);
    }
}
void Plater::send_to_printer(bool isall)
{
    p->on_action_send_to_printer(isall);
}

void Plater::show_send_to_printer_dialog_for_current_plate(const PrinterTransferPresentationContext& presentation)
{
    p->on_action_send_to_printer(false, &presentation);
}

bool Plater::request_printer_transfer_shutdown()
{
    return p->request_printer_transfer_shutdown();
}

bool Plater::poll_printer_transfer_shutdown()
{
    return p->poll_printer_transfer_shutdown();
}
void Plater::send_job_finished(wxCommandEvent& evt)
{
    if (wxGetApp().is_closing())
        return;

    Slic3r::DeviceManager* dev = Slic3r::GUI::wxGetApp().getDeviceManager();
    if (!dev) return;
    //dev->set_selected_machine(evt.GetString().ToStdString());

    send_gcode_finish(evt.GetString());
    p->hide_send_to_printer_dlg();
    //p->main_frame->request_select_tab(TAB_ID_MONITOR);
    ////jump to monitor and select device status panel
    //MonitorPanel* curr_monitor = p->main_frame->m_monitor;
    //if (curr_monitor)
    //    curr_monitor->get_tabpanel()->ChangeSelection(MonitorPanel::PrinterTab::PT_STATUS);
}
void Plater::show_select_machine_dialog_for_current_plate()
{
    p->open_machine_select_dialog(p->partplate_list.get_curr_plate_index());
}

void Plater::show_select_machine_dialog_for_current_plate(const PrinterTransferPresentationContext& presentation)
{
    p->open_machine_select_dialog(p->partplate_list.get_curr_plate_index(), PrintFromType::FROM_NORMAL, &presentation);
}
