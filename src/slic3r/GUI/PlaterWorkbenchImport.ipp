// Included by Plater.cpp after the private loader and native color helpers.
WorkbenchImportSession::ProjectCompletion Plater::capture_workbench_project_import(bool replaces_project,
    std::shared_ptr<UndoRedo::ActionSnapshotIdentity> import_snapshot, const std::shared_ptr<WorkbenchImportSession>& session)
{
    const auto filename = get_project_filename();
    const auto name = get_project_name();
    const bool dirty = is_project_dirty();
    const bool only_gcode = m_only_gcode;
    const bool exported = m_exported_file;
    const auto source_time = undo_redo_stack_main().active_snapshot_time();
    const auto saved_time = p->project_saved_timestamp();
    auto presets = replaces_project ? std::make_shared<PresetBundle>(*wxGetApp().preset_bundle) : nullptr;
    std::set<std::size_t> existing_objects;
    if (!replaces_project)
        for (const auto* object : model().objects)
            existing_objects.insert(object->id().id);
    return [this, filename, name, dirty, only_gcode, exported, source_time, saved_time,
            presets = std::move(presets), import_snapshot = std::move(import_snapshot),
            existing_objects = std::move(existing_objects), owner = std::weak_ptr<WorkbenchImportSession>(session)](
                WorkbenchProjectImportResolution resolution, std::string& error) {
        const bool accept = resolution == WorkbenchProjectImportResolution::Accept;
        if (!import_snapshot || !import_snapshot->valid()) {
            if (accept) error = "The import has no project history entry.";
            return !accept;
        }
        if (!main_snapshot_identity_is_current(*import_snapshot)) {
            error = "The active project no longer matches the import transaction.";
            return false;
        }
        if (accept) {
            std::set<std::size_t> accepted_objects;
            for (const auto* object : model().objects)
                if (existing_objects.count(object->id().id) == 0)
                    accepted_objects.insert(object->id().id);
            if (presets) {
                take_snapshot("Load Project", UndoRedo::SnapshotType::ProjectSeparator);
                up_to_date(true, false);
                up_to_date(true, true);
                reset_project_dirty_after_save();
            }
            if (const auto import_session = owner.lock())
                import_session->set_accepted_objects(std::move(accepted_objects));
            return true;
        }
        ProjectDirtyStateManager::NotificationSuppressor dirty_notifications(p->dirty_state);
        SuppressSnapshots suppress(this);
        if (presets) {
            auto& bundle = *wxGetApp().preset_bundle;
            p->sidebar->obj_list()->unselect_objects();
            bundle = *presets;
            bundle.export_selections(*wxGetApp().app_config);
            wxGetApp().load_current_presets();
            m_only_gcode = only_gcode;
            m_exported_file = exported;
        }
        if (!rollback_main_snapshot_exact(*import_snapshot, error)) return false;
        if (presets) {
            if (filename.empty()) p->set_project_name(name);
            else set_project_filename(filename);
            p->set_project_saved_timestamp(saved_time == source_time ? import_snapshot->action_snapshot_time : saved_time);
            enable_sidebar(!m_only_gcode);
            wxGetApp().app_config->update_last_backup_dir(model().get_backup_path());
        }
        *import_snapshot = {};
        if (!dirty) reset_project_dirty_after_save();
        else if (!is_project_dirty()) set_plater_dirty(true);
        update_project_dirty_from_presets();
        return true;
    };
}

namespace {
struct ProjectOpenCancelled {};
}

struct Plater::priv::ExternalWorkbenchSource {
    fs::path path;
    std::unique_ptr<StagedGeometryFile> file;
    bool is_3mf = false;
    bool restore_project = false;
};

Plater::priv::Workbench3mfChoice Plater::priv::choose_workbench_3mf(
    Desktop3mfIdentity identity, const StagedGeometryFile* file, const std::string& read_error)
{
    wxString reason = desktop_3mf_version_error(identity);
    if (identity == Desktop3mfIdentity::Supported) {
        if (file) {
            reason = desktop_3mf_restore_error(*file, *wxGetApp().preset_bundle);
            if (reason.empty()) return Workbench3mfChoice::Restore;
        } else {
            reason = from_u8(read_error);
            if (reason.empty()) return Workbench3mfChoice::Cancel;
        }
    }
    if (reason.empty() || confirm_external_3mf_geometry(find_toplevel_parent(q), reason))
        return Workbench3mfChoice::Geometry;
    return Workbench3mfChoice::Cancel;
}

std::unique_ptr<Plater::priv::ExternalWorkbenchSource> Plater::priv::prepare_external_workbench_source(
    const AI::ModelImportRequest& request, const fs::path& root, const std::vector<std::string>& colors,
    const Vec2d& position, const std::function<bool()>& canceled,
    const std::function<Workbench3mfChoice(Desktop3mfIdentity, const StagedGeometryFile*, const std::string&)>& choose)
{
    const auto& document = request.external_workbench_source;
    if (!external_workbench_model(document))
        throw std::runtime_error("The archived model reference is invalid.");
    auto prepared = std::make_unique<ExternalWorkbenchSource>();
    prepared->path = external_workbench_path(root, document.at("source").get<std::string>());
    prepared->is_3mf = external_workbench_is_3mf(document);
    const auto source_hash = document.at("sha256").get<std::string>();
    const auto verify_source = [&] {
        const auto hash = AI::model_artifact_sha256(prepared->path, canceled);
        if (canceled()) throw ProjectOpenCancelled{};
        if (source_hash.empty() || hash != source_hash)
            throw std::runtime_error("The archived model changed or could not be read.");
    };
    verify_source();

    const auto reading = [&](int) { return !canceled(); };
    const auto base_plate = request.apply_round_base_preparation
        ? std::optional<size_t>(document.value("selected_plate", size_t(0))) : std::nullopt;
    const auto& recorded_plates = document.at("plates");
    const bool edited = std::any_of(recorded_plates.begin(), recorded_plates.end(), [](const auto& plate) {
        return !plate.value("edited", std::string{}).empty();
    });

    if (prepared->is_3mf) {
        // Reidentify old history from the archived original, including entries saved as projects.
        const auto identity = probe_desktop_3mf_identity(AI::model_io_string(prepared->path));
        if (canceled()) return {};
        if (identity == Desktop3mfIdentity::Supported) {
            prepared->file = std::make_unique<StagedGeometryFile>();
            try {
                prepared->file->read_preserved(prepared->path, LoadStrategy::LoadConfig | LoadStrategy::DesktopProject, reading);
            } catch (const std::exception& error) {
                prepared->file.reset();
                if (canceled() || choose(identity, nullptr, error.what()) == Workbench3mfChoice::Cancel)
                    return {};
            }
            if (prepared->file) {
                if (canceled()) return {};
                const auto choice = choose(identity, prepared->file.get(), {});
                if (choice == Workbench3mfChoice::Cancel) return {};
                prepared->restore_project = choice == Workbench3mfChoice::Restore;
            }
        } else if (!document.value("geometry_fallback_confirmed", false) &&
            choose(identity, nullptr, {}) == Workbench3mfChoice::Cancel) {
            return {};
        }
        if (!prepared->restore_project) {
            if (canceled()) return {};
            prepared->file = std::make_unique<StagedGeometryFile>();
            auto& file = *prepared->file;
            file.file_type = En3mfType::From_Other;
            file.substitutions = ConfigSubstitutionContext{ForwardCompatibilitySubstitutionRule::Disable};
            file.read_preserved(prepared->path, LoadStrategy::External3mfGeometry, reading);
            if (canceled()) return {};
            keep_external_3mf_geometry(file.model);
            if (edited) {
                auto geometry = document;
                geometry["project"] = false;
                apply_external_workbench_edits(file.model, geometry, root, colors, canceled, file.plates, base_plate);
            } else {
                prepare_external_3mf_colors(file, colors, canceled);
                if (!canceled() && base_plate)
                    apply_external_workbench_base(file.model, document, *base_plate, file.plates, canceled);
            }
            prepare_external_3mf_groups(file, true, canceled);
        } else if (edited || base_plate) {
            auto& file = *prepared->file;
            auto project = document;
            project["project"] = true;
            const auto* palette = file.config.option<ConfigOptionStrings>("filament_colour");
            apply_external_workbench_edits(file.model, project, root,
                palette ? palette->values : std::vector<std::string>{}, canceled, file.plates, base_plate);
        }
    } else {
        prepared->file = std::make_unique<StagedGeometryFile>();
        auto& file = *prepared->file;
        file.read_preserved(prepared->path, LoadStrategy::Silence, reading);
        if (canceled()) return {};
        apply_external_workbench_edits(file.model, document, root, colors, canceled, file.plates, base_plate);
        file.model.center_instances_around_point(position);
    }
    verify_source();
    return prepared;
}

AI::ModelImportResult Plater::priv::commit_external_workbench_source(ExternalWorkbenchSource& prepared,
    const std::function<bool(int)>& progress, UndoRedo::ActionSnapshotIdentity* import_snapshot)
{
    AI::ModelImportResult result;
    try {
        auto& file = *prepared.file;
        if (prepared.restore_project) {
            wxString error;
            if (q->load_project_impl(from_path(prepared.path), "<desktop>", &file, progress, &error, import_snapshot))
                result.outcome = AI::ModelImportOutcome::Imported;
            else if (!error.empty())
                result.error = into_u8(error);
            else
                result.outcome = AI::ModelImportOutcome::Cancelled;
        } else if (prepared.is_3mf) {
            wxString error;
            if (commit_external_3mf(file, progress, &error, import_snapshot))
                result.outcome = AI::ModelImportOutcome::Imported;
            else if (!error.empty())
                result.error = into_u8(error);
            else
                result.outcome = AI::ModelImportOutcome::Cancelled;
        } else {
            std::optional<Plater::TakeSnapshot> snapshot;
            const auto publish = [&] {
                const auto before = undo_redo_stack_main().active_snapshot_time();
                snapshot.emplace(q, "Import Objects");
                if (import_snapshot && (undo_redo_stack_main().active_snapshot_time() == before ||
                    !q->latest_main_snapshot_identity("Import Objects", *import_snapshot)))
                    throw std::runtime_error("Unable to identify the model import history entry.");
            };
            if (!load_files({prepared.path}, LoadStrategy::LoadModel | LoadStrategy::PreserveMesh | LoadStrategy::Silence,
                false, {}, nullptr, nullptr, nullptr, nullptr, publish, progress, nullptr, &file).empty())
                result.outcome = AI::ModelImportOutcome::Imported;
            else if (progress && !progress(98))
                result.outcome = AI::ModelImportOutcome::Cancelled;
            else
                result.error = "模型未导入切片页。请检查源文件、工程设置和耗材配置。";
        }
    } catch (const std::exception& error) {
        result.error = error.what();
    }
    return result;
}

AI::ModelImportResult Plater::import_workbench_model(const AI::ModelImportRequest& request)
{
    if (request.external_workbench_source.is_object()) {
        AI::ModelImportResult result;
        if (!wxGetApp().preset_bundle || !p->can_begin_project_config_change() || is_background_process_slicing()) {
            result.error = "Finish the active operation before importing the working copy.";
            return result;
        }
        try {
            const auto full = wxGetApp().preset_bundle->full_config();
            const auto* colors = full.option<ConfigOptionStrings>("filament_colour");
            auto prepared = p->prepare_external_workbench_source(request,
                ModelGenerationPresentation::generated_models_root(),
                colors ? colors->values : std::vector<std::string>{}, p->model_import_target().preferred_position,
                [] { return false; }, [&](auto identity, const auto* file, const auto& error) {
                    return p->choose_workbench_3mf(identity, file, error);
                });
            if (prepared) return p->commit_external_workbench_source(*prepared, [](int) { return true; });
            result.outcome = AI::ModelImportOutcome::Cancelled;
        } catch (const std::exception& error) {
            result.error = error.what();
        }
        return result;
    }
    AI::ModelImportResult result;
    result.color_mode = request.color_mode;
    auto fail = [&](const std::string& error, AI::ModelImportOutcome outcome = AI::ModelImportOutcome::ImportFailed) {
        result.error = error; result.outcome = outcome; return result;
    };
    try {
        if (!wxGetApp().preset_bundle || !p->can_begin_project_config_change() || is_background_process_slicing())
            return fail("Finish the active operation before importing the working copy.");
        const fs::path path(request.artifact.local_path);
        const auto source_hash = AI::model_artifact_sha256(path);
        if (source_hash.empty()) return fail("The working model is missing or invalid.", AI::ModelImportOutcome::InvalidArtifact);
        if (!request.topology_check_sha256.empty() && request.topology_check_sha256 != source_hash)
            return fail("模型与最近一次拓扑检查不一致，请重新检查后导入。", AI::ModelImportOutcome::InvalidArtifact);
        const auto workspace_unchanged = OrcaWorkspaceAdapter(this, {}).capture_import_guard();
        TriangleMesh source;
        ObjInfo source_colors;
        if (!AI::load_model_artifact(path, source, source_colors, result.error))
            return fail(result.error, AI::ModelImportOutcome::InvalidArtifact);
        const bool local_colors = !request.face_color_overrides.empty() || !request.subface_color_overrides.empty();
        if (local_colors && request.face_color_geometry_id != AI::SurfaceSelectionPersistence::geometry_fingerprint(source.its))
            return fail("The local colors belong to another geometry version.", AI::ModelImportOutcome::InvalidArtifact);
        if (local_colors && request.color_mode != AI::ImportColorMode::NativeMatch &&
            show_redesign_confirmation(this, _L("此匹配方式将重新分配局部改色的耗材。继续？"), _L("配色确认"),
                {wxYES_NO | wxNO_DEFAULT}) != wxID_YES)
            return fail({}, AI::ModelImportOutcome::Cancelled);
        TextureImportOptions options = model_import_color_options(request);
        options.workbench_review = true;
        configure_workbench_filament_capacity(options, wxGetApp().preset_bundle->printers.get_edited_preset().config);
        if (request.matched_colors && request.color_mode == AI::ImportColorMode::NativeMatch) {
            const auto& matched = *request.matched_colors;
            if (!matched.valid() || matched.source_sha256 != source_hash ||
                matched.geometry_id != AI::SurfaceSelectionPersistence::geometry_fingerprint(source.its))
                return fail("The saved material assignment belongs to another model version.", AI::ModelImportOutcome::InvalidArtifact);
            options.matched_source = std::make_shared<indexed_triangle_set>(source.its);
        }
        const bool obj_match = request.color_mode == AI::ImportColorMode::AutoMap || request.color_mode == AI::ImportColorMode::ManualMatch;
        auto import_path = path;
        bool cancelled = false;
        ObjImportColorFn obj_mapper;
        if (obj_match) {
            const auto cache = fs::path(Slic3r::temporary_dir()) / "ai-import";
            import_path = cache / ("orcaslicer-ai-glb-" + source_hash + ".obj");
            if (!AI::write_model_artifact(import_path, source.its, source_colors.vertex_colors, result.error)) return fail(result.error);
            options.source_units_in_meters = false;
            obj_mapper = workbench_obj_color_mapper(this, request.color_mode,
                OrcaWorkspaceAdapter(this, {}).printable_palette(), result, cancelled);
        }
        DecodedWorkbenchModel decoded;
        if (!decode_workbench_model(import_path, decoded, result.error, {}, obj_match)) return fail(result.error);
        auto detached_storage = assemble_workbench_model(decoded, import_path, options.source_units_in_meters);
        auto& detached = *detached_storage;
        if (obj_match && (!decoded.colors.vertex_colors.empty() ||
            (!decoded.colors.face_colors.empty() && !decoded.colors.has_uv_png))) {
            ObjDialogInOut input {};
            input.model = &detached;
            input.first_extruder_id = 1;
            input.deal_vertex_color = !decoded.colors.vertex_colors.empty();
            input.is_single_color = !input.deal_vertex_color && decoded.colors.is_single_mtl;
            input.lost_material_name = decoded.colors.lost_material_name;
            input.input_colors = input.deal_vertex_color ? std::move(decoded.colors.vertex_colors) : std::move(decoded.colors.face_colors);
            obj_mapper(input);
            cancelled = cancelled || input.cancelled;
            if (!cancelled && !result.colors_applied) return fail("The selected material mapping could not be applied.");
        }
        if (cancelled) return fail({}, AI::ModelImportOutcome::Cancelled);
        if (detached.objects.size() != 1 || detached.objects.front()->volumes.size() != 1)
            return fail("This working copy requires one model-part volume.");
        auto& object = *detached.objects.front();
        auto staged = std::make_unique<PresetBundle>(*wxGetApp().preset_bundle);
        if (request.color_mode == AI::ImportColorMode::SingleColor) {
            object.config.set("extruder", 1);
            object.volumes.front()->config.set("extruder", 1);
        } else if (!obj_match) {
            priv::TextureImportResult mapping;
            if (!p->run_textured_mesh_import_dialog(detached, mapping, {}, {}, &options))
                return fail({}, AI::ModelImportOutcome::Cancelled);
            if (mapping.fallback_to_geometry_only)
                return fail("Color preparation failed. The working copy is retained; choose single color explicitly to continue.");
            if (mapping.skipped) result.color_mode = AI::ImportColorMode::SingleColor;
            else if (mapping.matched_colors) result.colors_applied = true;
            else {
                if (!stage_workbench_texture_import(object, mapping.painted, mapping.matches,
                        mapping.filament_entries, mapping.new_mixed_filaments, *staged, result.error,
                        options.physical_filament_limit)) return fail(result.error);
                result.colors_applied = true;
                result.source_color_count = mapping.painted.cluster_colors.size();
                std::set<int> used;
                for (const auto& match : mapping.matches) used.insert(match.filament_index);
                result.mapped_color_count = used.size();
            }
            if (result.colors_applied && !request.subface_color_overrides.empty()) {
                auto* volume = object.volumes.front();
                if (!LocalPrintColorApplication::same_surface_partition(source.its, volume->mesh().its, false))
                    return fail("The native loader changed the local color topology.");
                auto painting = volume->mmu_segmentation_facets.get_data();
                if (!apply_subface_color_overrides(volume->mesh().its, volume->mesh().its, painting,
                        request.face_color_overrides, request.subface_color_overrides, result.error)) return fail(result.error);
                volume->mmu_segmentation_facets.set_data(std::move(painting));
                result.subface_colors_applied = true;
                result.subface_color_count = request.subface_color_overrides.size();
            }
        }
        TriangleMesh final_mesh = object.volumes.front()->mesh();
        if (!prepare_workbench_import_topology(
                final_mesh, request.topology_risk_confirmed, result, result.error, {}, &request))
            return fail(result.error, AI::ModelImportOutcome::RepairFailed);
        object.volumes.front()->set_mesh(std::move(final_mesh));
        object.volumes.front()->set_new_unique_id();
        object.invalidate_bounding_box();
        detached.texture_mesh.reset();
        if (source_hash != AI::model_artifact_sha256(path) || !workspace_unchanged())
            return fail("The model, materials or project changed during confirmation. Reopen color matching.");
        ModelImportPlacement::Target placement;
        std::unique_ptr<Model> prepared;
        size_t index = 0;
        if (!capture_local_print_placement(placement, result.error) ||
            !LocalPrintModelImport::prepare_model(object, placement, prepared, result.error,
                request.apply_round_base_preparation, LocalPrintModelImport::workbench_front_yaw) ||
            !commit_local_print_model(*prepared->objects.front(), staged.get(), index, result.error))
            return fail(result.error);
        result.outcome = AI::ModelImportOutcome::Imported;
        return result;
    } catch (const std::exception& exception) { return fail(exception.what()); }
}
