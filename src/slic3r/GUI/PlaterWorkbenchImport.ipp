// Included by Plater.cpp after the private loader and native color helpers.
std::function<bool(std::string&)> Plater::capture_workbench_import_rollback(const AI::ModelImportRequest& request)
{
    const bool external = request.external_workbench_source.is_object();
    const bool source_3mf = external_workbench_is_3mf(request.external_workbench_source);
    const auto& stack = undo_redo_stack_main();
    const auto before = stack.active_snapshot_time();
    const auto& snapshots = stack.snapshots();
    const auto source = snapshots.empty() ? before : snapshots.back().timestamp;
    const auto filename = get_project_filename();
    const auto name = get_project_name();
    const bool dirty = is_project_dirty();
    const bool only_gcode = m_only_gcode;
    const bool exported = m_exported_file;
    auto presets = source_3mf ? std::make_shared<PresetBundle>(*wxGetApp().preset_bundle) : nullptr;
    const std::string action = source_3mf ? "Import 3MF models" : external ? "Import Objects" : "Apply local print colors";
    return [this, before, source, filename, name, dirty, only_gcode, exported, source_3mf,
            presets = std::move(presets), action](std::string& error) {
        if (undo_redo_stack_main().active_snapshot_time() == before) return true;
        UndoRedo::ActionSnapshotIdentity identity;
        const auto matches = [&](const std::string& name) {
            return latest_main_snapshot_identity(name, identity) && identity.action_snapshot_time == source &&
                main_snapshot_identity_is_current(identity);
        };
        // A supported archive can still be imported as models if restoration is declined.
        const bool replaced = source_3mf && matches("Load Project");
        if (!replaced && !matches(action)) {
            error = "The active project no longer matches the import transaction.";
            return false;
        }
        SuppressSnapshots suppress(this);
        if (replaced) {
            auto& bundle = *wxGetApp().preset_bundle;
            p->sidebar->obj_list()->unselect_objects();
            bundle = *presets;
            bundle.export_selections(*wxGetApp().app_config);
            wxGetApp().load_current_presets();
            m_only_gcode = only_gcode;
            m_exported_file = exported;
        }
        if (!rollback_main_snapshot_exact(identity, error)) return false;
        if (replaced) {
            if (filename.empty()) p->set_project_name(name);
            else set_project_filename(filename);
            enable_sidebar(!m_only_gcode);
            wxGetApp().app_config->update_last_backup_dir(model().get_backup_path());
        }
        if (!dirty) reset_project_dirty_after_save();
        update_project_dirty_from_presets();
        return true;
    };
}

AI::ModelImportResult Plater::import_external_workbench_source(const AI::ModelImportRequest& request,
    const std::function<bool(int)>& progress)
{
    AI::ModelImportResult result;
    try {
        const auto& document = request.external_workbench_source;
        if (!external_workbench_model(document) || !wxGetApp().preset_bundle)
            throw std::runtime_error("The archived model reference is invalid.");
        const auto root = ModelGenerationPresentation::generated_models_root();
        const auto path = external_workbench_path(root, document.at("source").get<std::string>());
        const auto source_hash = document.at("sha256").get<std::string>();
        const auto verify_source = [&] {
            if (source_hash.empty() || AI::model_artifact_sha256(path) != source_hash)
                throw std::runtime_error("The archived model changed or could not be read.");
        };
        verify_source();
        const auto working = [&](int percent) { return !progress || progress(percent); };
        const auto stop_requested = [&] { return !working(88); };
        const auto local_colors = [&] {
            const auto full = wxGetApp().preset_bundle->full_config();
            const auto* colors = full.option<ConfigOptionStrings>("filament_colour");
            return colors ? colors->values : std::vector<std::string>{};
        };
        const auto parent = find_toplevel_parent(this);
        if (external_workbench_is_3mf(document)) {
            // Legacy history used "project" for any 3MF containing common print metadata.
            const auto identity = probe_desktop_3mf_identity(AI::model_io_string(path));
            wxString reason = desktop_3mf_version_error(identity);
            if (identity == Desktop3mfIdentity::Supported) {
                std::exception_ptr edit_error;
                const auto restore_edits = [&](Model& model, const DynamicPrintConfig& config) {
                    try {
                        verify_source();
                        auto project = document;
                        project["project"] = true;
                        const auto* colors = config.option<ConfigOptionStrings>("filament_colour");
                        apply_external_workbench_edits(model, project, root,
                            colors ? colors->values : std::vector<std::string>{}, stop_requested);
                    } catch (...) {
                        edit_error = std::current_exception();
                        throw;
                    }
                };
                if (load_project_impl(from_path(path), "<desktop>", restore_edits, working, &reason)) {
                    result.outcome = AI::ModelImportOutcome::Imported;
                    return result;
                }
                if (edit_error) std::rethrow_exception(edit_error);
                if (reason.empty() || !working(88)) throw ProjectOpenCancelled{};
            }
            if (!reason.empty() && (identity == Desktop3mfIdentity::Supported ||
                    !document.value("geometry_fallback_confirmed", false))) {
                if (!confirm_external_3mf_geometry(parent, reason) || !working(88))
                    throw ProjectOpenCancelled{};
                verify_source();
            }
            std::function<void(Model&)> apply_colors;
            const auto& plates = document.at("plates");
            if (std::any_of(plates.begin(), plates.end(), [](const auto& plate) {
                    return !plate.value("edited", std::string{}).empty();
                })) {
                apply_colors = [&](Model& model) {
                    auto geometry = document;
                    geometry["project"] = false;
                    apply_external_workbench_edits(model, geometry, root, local_colors(), stop_requested);
                    verify_source();
                };
            }
            wxString import_error;
            const auto prepare = [&](int percent) {
                if (percent == 99) verify_source();
                return working(percent);
            };
            if (p->import_external_3mf(path, prepare, apply_colors, &import_error))
                result.outcome = AI::ModelImportOutcome::Imported;
            else if (import_error.empty())
                result.outcome = AI::ModelImportOutcome::Cancelled;
            else
                result.error = into_u8(import_error);
            return result;
        }
        const auto staged = [&](Model& model, const DynamicPrintConfig&) {
            verify_source();
            apply_external_workbench_edits(model, document, root, local_colors(), stop_requested);
            model.center_instances_around_point(p->model_import_target().preferred_position);
        };
        std::optional<TakeSnapshot> snapshot;
        const auto publish = [&] { snapshot.emplace(this, "Import Objects"); };
        const bool imported = !p->load_files({path}, LoadStrategy::LoadModel | LoadStrategy::PreserveMesh | LoadStrategy::Silence,
            false, {}, nullptr, nullptr, nullptr, nullptr, publish, progress, nullptr, staged).empty();
        if (imported)
            result.outcome = AI::ModelImportOutcome::Imported;
        else
            result.error = "模型未导入切片页。请检查源文件、工程设置和耗材配置。";
    } catch (const ProjectOpenCancelled&) {
        result.outcome = AI::ModelImportOutcome::Cancelled;
    } catch (const std::exception& error) {
        result.error = error.what();
    }
    return result;
}

AI::ModelImportResult Plater::import_workbench_model(const AI::ModelImportRequest& request)
{
    if (request.external_workbench_source.is_object()) return import_external_workbench_source(request);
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
