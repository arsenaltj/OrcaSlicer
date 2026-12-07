    using AIWorkflowStatus = Slic3r::GUI::AIWorkflowStatus;

    enum AIWorkflowStep : size_t
    {
        AIImportModel = 0,
        AICheckMesh,
        AIProcessColors,
        AIArrange,
        AISlice,
        AIGCode,
        AIWorkflowStepCount
    };

    void                            start_ai_workflow(const wxString& summary);
    void                            update_ai_workflow_step(AIWorkflowStep step, AIWorkflowStatus status,
                                                            const wxString& detail = wxString());
    void                            finish_ai_workflow(bool success, const wxString& summary, bool cancelled = false);
    bool                            ai_workflow_active() const;
