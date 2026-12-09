    bool is_redesign_shell_active() const { return m_redesign_shell_active; }
#ifdef __WXMSW__
    void request_external_model_import(const std::vector<boost::filesystem::path>& files);
#endif
    bool settings_printer_switch_blocked() const;
    void settings_printer_switch_applied();
    void SetTitle(const wxString& title) override;
    void show_redesign_shell(bool show);
    wxString selected_tab_id() const;
    // Focus the active navigation surface without exposing the legacy notebook.
    void focus_workspace_navigation();
    void set_workspace_enabled(bool enabled);
    void show_startup_loading(wxWindow& loading, const std::function<void()>& paint_loading);

    void        mount_native_workspace_tools(wxWindow* host);
    void        slice_native_workspace();
