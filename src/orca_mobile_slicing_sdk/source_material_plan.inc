// Included inside the engine's private namespace, after prepare_color_config.
Json source_plan_capabilities()
{
    std::set<std::string> filament(Slic3r::Preset::filament_options().begin(),Slic3r::Preset::filament_options().end());
    Json process=Json::array();
    for(const auto& key:Slic3r::Preset::print_options())
        if(!filament.count(key) && !detail::source_recipe_key(key) && key.rfind("filament_",0)!=0)
            process.push_back(key);
    Json physical=Json::array();const auto defaults=Slic3r::DynamicPrintConfig::full_print_config();
    for(const auto& key:filament){
        if(detail::source_recipe_key(key) || key=="filament_settings_id" || key=="filament_self_index" || key=="filament_extruder_variant" ||
           key=="filament_colour" || key=="filament_type" || key=="compatible_printers" || key=="compatible_prints")continue;
        if(dynamic_cast<const Slic3r::ConfigOptionVectorBase*>(defaults.option(key)))physical.push_back(key);
    }
    Json formats=Json::array({"3mf"});
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
    formats.push_back("glb");
#endif
    return Json{{"version",2},{"supportedPlanVersions",Json::array({1,2})},{"executionMaterialDomain","source-plus-support-v2"},{"prepareOperation","prepareSourceMaterialPlan"},{"inspectOperation","inspectSourceMaterials"},{"supportedSourceFormats",formats},
        {"evidenceVersion",2},{"processOverrideKeys",process},
        {"physicalOverrideKeys",physical},
        {"machineOverrideKeys",Json::array({"printable_area","printable_height","nozzle_diameter","extruder_type","nozzle_volume_type"})}};
}

Json prepare_source_material_plan(const LoadedProject& source,const Json& request)
{
    using namespace Slic3r;
#ifndef ORCA_MOBILE_REAL_TRIANGULATION
    throw std::runtime_error("SOURCE_MATERIAL_PLAN_REAL_TRIANGULATION_REQUIRED");
#endif
    if(!detail::source_plan_execution(request))
        throw std::runtime_error("SOURCE_MATERIAL_PLAN_VERSION_REQUIRED");
    const int version=request.at("sourceMaterialPlanVersion").get<int>();
    const auto format=source.metadata.value("sourceFormat",std::string());
    if(format!=".3mf"
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
       && format!=".glb"
#endif
    )throw std::runtime_error("SOURCE_MATERIAL_PLAN_FORMAT_UNSUPPORTED");
    DynamicPrintConfig original=DynamicPrintConfig::full_print_config();apply_config_overrides(original,source.sourceConfig);
    const auto* colors=original.option<ConfigOptionStrings>("filament_colour");
    if(!colors || colors->empty())throw std::runtime_error("SOURCE_MATERIAL_PALETTE_REQUIRED");
    const size_t count=colors->size();
    auto mixed=original.option<ConfigOptionBools>("filament_is_mixed")->values;
    auto components=original.option<ConfigOptionStrings>("filament_mixed_components")->values;
    auto ratios=original.option<ConfigOptionStrings>("filament_mixed_sublayer_ratios")->values;
    // A native default singleton means all-direct; it cannot manufacture missing
    // mixed metadata. Full mixed profiles must already have one record per slot.
    if(mixed.size()==1 && !mixed.front())mixed.resize(count,0);
    if(std::none_of(mixed.begin(),mixed.end(),[](auto v){return v!=0;})){
        if(components.size()==1)components.resize(count,components.front());
        if(ratios.size()==1)ratios.resize(count,ratios.front());
    }
    const Json logical=detail::source_logical_materials(colors->values,mixed,components,ratios);
    const bool descriptorOnly=request.value("descriptorOnly",false);
    const bool explicitSupportReplacement=version==2 && !descriptorOnly &&
        request.contains("supportRoutes") && !request.at("supportRoutes").is_null();
    const auto checkSourceConfig=[&](const DynamicPrintConfig& config,const char* scope){
        for(const auto* key:detail::material_selector_keys){
            detail::validate_source_material_selector(config.option(key),key,count,scope,
                explicitSupportReplacement || descriptorOnly);
            if(std::string_view(scope)!="global" && detail::support_selector(key)){
                const auto* selector=config.option<ConfigOptionInt>(key);
                if(selector && selector->value>0 && mixed[size_t(selector->value)-1])
                    throw std::runtime_error("SOURCE_PLAN_SUPPORT_ROUTES_INVALID");
            }
        }
    };
    // Check immutable source plus replayed commands before adding any physical
    // row. A later override must not legalize an invalid original model ID.
    checkSourceConfig(original,"global");
    checkSourceConfig(source.config,"global");
    for(const auto* object:source.model.objects){
        checkSourceConfig(object->config.get(),"object");
        for(const auto* volume:object->volumes){
            checkSourceConfig(volume->config.get(),"part");
            detail::validate_source_paint_data(volume->mmu_segmentation_facets.get_data(),count);
        }
        for(const auto& range:object->layer_config_ranges)checkSourceConfig(range.second.get(),"height-range");
    }
    for(const auto& assignment:source.metadata.value("materialAssignments",Json::array())){
        const auto id=detail::source_plan_index(assignment.at("filamentIndex"),"SOURCE_PLAN_SOURCE_MATERIAL_REBUILD_REQUIRED");
        if(id>=count)throw std::runtime_error("SOURCE_PLAN_SOURCE_MATERIAL_REBUILD_REQUIRED:assignment");
    }
    if(descriptorOnly){
        // Inspection cannot manufacture. Preserve the UI's ability to discover
        // source direct IDs and obtain explicit support confirmation for an old
        // global selector; all model/local/paint references were checked above.
        bool supportConfirmation=false;
        for(const DynamicPrintConfig* config:std::array<const DynamicPrintConfig*,2>{{&original,&source.config}})
          for(const auto* key:{"support_filament","support_interface_filament"}){
            const auto* selector=config->option<ConfigOptionInt>(key);
            if(selector && (selector->value<0 || size_t(selector->value)>count ||
                (selector->value>0 && size_t(selector->value)<=count && mixed[size_t(selector->value)-1])))supportConfirmation=true;
        }
        Json required=Json::array();for(const auto& material:logical)if(!material.at("isMixed").get<bool>())required.push_back(material.at("logicalId"));
        return Json{{"schemaVersion",1},{"kind","source-material-descriptor-v1"},
            {"sourceIdentity",{{"inputSha256",source.inputSha256},{"sourceConfigSha256",json_sha256(source.sourceConfig)},
                {"selectedPlateId",source.metadata.value("selectedPlateId",Json())}}},
            {"logicalMaterials",logical},{"requiredPhysicalLogicalIds",required},
            {"supportRouteConfirmationRequired",supportConfirmation}};
    }
    const Json capabilities=source_plan_capabilities();
    detail::validate_source_plan_overrides(request,capabilities);
    LoadedProject staged;staged.config=original;staged.sourceConfig=source.sourceConfig;staged.metadata=source.metadata;
    // Current process changes are explicit and bounded; an arbitrary full
    // physical/global config is never applied over the source palette.
    if(!request.value("processOverrides",Json::object()).empty())
        apply_parameter_patch(staged.config,request.at("processOverrides"),"project");
    checkSourceConfig(staged.config,"global");
    if(!request.value("machineOverrides",Json::object()).empty()){
        auto checked=staged.config;
        apply_parameter_patch(checked,request.at("machineOverrides"),"project");
    }
    const auto& bindings=request.at("physicalBindings");
    if(!bindings.is_array() || bindings.empty())throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDINGS_REQUIRED");
    const Json execution=detail::source_execution_materials(logical,bindings,version);
    const size_t executionCount=execution.size();
    Json dense=Json::array();std::map<size_t,size_t> physicalRows;
    for(const auto& binding:bindings){
        const auto id=detail::source_plan_index(binding.at("materialId"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        (void)detail::source_plan_index(binding.at("slot"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        (void)detail::source_plan_index(binding.at("tool"),"SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        if(!physicalRows.emplace(id,dense.size()).second)
            throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_INVALID");
        auto row=binding;row["materialId"]=dense.size();dense.push_back(row);
    }
    for(size_t id=0;id<count;++id)if(!mixed[id] && !physicalRows.count(id))
        throw std::runtime_error("SOURCE_PLAN_PHYSICAL_BINDING_MISSING");
    Json directRequest=request;directRequest["bindings"]=dense;
    auto physical=prepare_color_config(staged,directRequest,request.value("machineOverrides",Json::object()));
    DynamicPrintConfig physicalConfig=DynamicPrintConfig::full_print_config();apply_config_overrides(physicalConfig,physical.at("manufacturingConfig"));
    const auto overrides=request.value("physicalOverrides",Json::array());
    if(!overrides.is_array())throw std::runtime_error("SOURCE_PLAN_PHYSICAL_OVERRIDES_INVALID");
    std::set<size_t> overridden;
    for(const auto& overrideRow:overrides){
        const auto id=detail::source_plan_index(overrideRow.at("materialId"),"SOURCE_PLAN_PHYSICAL_OVERRIDE_ID_INVALID");
        if(!physicalRows.count(id) || !overridden.insert(id).second)throw std::runtime_error("SOURCE_PLAN_PHYSICAL_OVERRIDE_ID_INVALID");
        const auto& values=overrideRow.at("values");
        if(!values.is_object() || values.empty())throw std::runtime_error("SOURCE_PLAN_PHYSICAL_OVERRIDES_INVALID");
        for(auto it=values.begin();it!=values.end();++it){
            const auto& allowed=capabilities.at("physicalOverrideKeys");
            if(std::find(allowed.begin(),allowed.end(),Json(it.key()))==allowed.end() || !it.value().is_array() || it.value().size()!=1)
                throw std::runtime_error("SOURCE_PLAN_PHYSICAL_OVERRIDE_FORBIDDEN:"+it.key());
        }
        auto candidate=physicalConfig;
        apply_parameter_patch(candidate,values,"project");
        for(auto it=values.begin();it!=values.end();++it){
            auto* target=dynamic_cast<ConfigOptionVectorBase*>(physicalConfig.option(it.key()));
            const auto* value=dynamic_cast<const ConfigOptionVectorBase*>(candidate.option(it.key()));
            if(!target || !value || value->size()!=1)throw std::runtime_error("SOURCE_PLAN_PHYSICAL_OVERRIDE_LAYOUT_INVALID");
            target->set_at(value,physicalRows.at(id),0);
        }
    }
    const auto output=detail::source_execution_config(original,physicalConfig,logical,execution,physicalRows,
        Preset::filament_options(),request.value("supportRoutes",Json()),version);
    auto resolved=physical.at("resolvedMaterialPresets");
    for(auto& row:resolved)row["materialId"]=bindings.at(row.at("materialId").get<size_t>()).at("materialId");
    const Json global=request.value("globalSnapshot",Json::object());
    if(!global.is_object())throw std::runtime_error("SOURCE_PLAN_GLOBAL_SNAPSHOT_INVALID");
    const Json config=config_json(output);
    Json recipes=Json::object();
    for(const auto& key:source.sourceConfig.items())if(detail::source_recipe_key(key.key()))recipes[key.key()]=key.value();
    Json identity{{"inputSha256",source.inputSha256},{"sourceConfigSha256",json_sha256(source.sourceConfig)},
        {"selectedPlateId",source.metadata.value("selectedPlateId",Json())},
        {"geometryCommandSha256",json_sha256(Json{{"transforms",request.value("transforms",Json::array())},
            {"projectCommands",request.value("projectCommands",Json::array())}})}};
    identity["geometryCommandCanonicalJson"]=Json{{"transforms",request.value("transforms",Json::array())},
        {"projectCommands",request.value("projectCommands",Json::array())}}.dump();
    if(source.metadata.contains("texturedSourceCandidate"))identity["texturedSourceCandidateSha256"]=source.metadata.at("texturedSourceCandidate").at("candidateSha256");
    Json plan{{"schemaVersion",version},{"kind",version==2?"source-material-plan-v2":"source-material-plan-v1"},{"sourceIdentity",identity},
        {"logicalMaterials",logical},{"physicalBindings",bindings},{"resolvedMaterialPresets",resolved},
        {"manufacturingConfig",config},{"configSha256",json_sha256(config)},{"recipeSha256",json_sha256(Json{{"logicalMaterials",logical},{"nativeRecipeOptions",recipes}})},
        {"globalSnapshotSha256",json_sha256(global)},{"routingVerified",false},{"actualFilamentLoadingVerified",false},
        {"nativeMaterialConfigurationVerified",true},{"toolRoutingAdapter",physical.at("toolRoutingAdapter")}};
    if(version==2){
        plan["executionMaterials"]=execution;plan["sourceLogicalMaterialCount"]=count;
        Json mapping=Json::array();for(size_t id=0;id<count;++id)mapping.push_back(id);
        plan["sourceToExecutionIds"]=mapping;
        plan["supportRoutes"]=request.value("supportRoutes",Json());
    }
    Json deterministic=plan;deterministic.erase("globalSnapshotSha256");
    plan["planSha256"]=json_sha256(deterministic);
    plan["bindings"]=bindings; // Internal existing route verifier compatibility.
    plan["materialFingerprint"]=json_sha256(Json{{"recipe",logical},{"bindings",bindings},{"presets",resolved}});
    if(version==2)plan["materialFingerprint"]=json_sha256(Json{{"recipe",logical},{"executionMaterials",execution},
        {"bindings",bindings},{"presets",resolved},{"supportRoutes",request.value("supportRoutes",Json())}});
    plan["processFingerprint"]=json_sha256(config);
    return plan;
}
