# Android local slicing contract v1

## Complete-project extension (1.1 candidate)

The C ABI stays at 1.0 and execute envelopes stay at schema 2. The complete-project extension is being developed in task-20261112-tablet-pro-project; it is not an accepted Android artifact yet. An engine capability and a source manifest must identify the actual implementation before a consumer enables it.

`completeProject: true` requests the entire native model, plate records, embedded presets and global configuration from the original input. `selectedPlateId` chooses the plate on which preparation commands and slicing operate; it does not discard other plates from this snapshot. The project description includes `projectScope: "complete"` and `nativePlates`, whose members contain resolved native `objectIndex` and `instanceIndex`. These indices belong to that exact input/revision and must not be reused after a different import. A multi-plate operation requires an explicit selection. The client still owns the single durable command history and project revision; this extension does not create a second edit session.

`operation: "exportProject", exportMode: "complete"` requires the explicit complete snapshot. The native writer saves all model objects/instances, every plate membership, source embedded presets, root configuration and supported plate overrides. Source payloads that the native writer does not regenerate are preserved as archive bytes. Unknown required geometry/config semantics block complete output with an explicit error; preserving an uninterpreted ZIP entry alone does not establish that its semantics are supported. Cached slicing output is invalidated after edits. Output is written separately from the source, and source identity must still match before publication. Success reports `derivative: false`, `exportScope: "complete-native-project"`, plate/object counts and preserved/invalidated source entry lists. This response is an IO claim, not proof of desktop GUI or physical printing acceptance.

The existing default `exportMode: "derived"` continues to require `confirmDerivedProject: true` and continues to report `derivative: true`. Neither that path nor `save` is a complete 3MF round trip. Reopening through the same native importer, validating a matching desktop consumer, preserving unknown extensions or refusing them clearly, and Android consumer recovery are separate acceptance requirements. Contract documentation does not replace those tests.

The 2026-12-11 source candidate follows the upstream public version `orca-mobile-slicing-sdk/1.0.0` and adds the reconstructible sessions documented in PROJECT-SESSIONS-v1.md. The static C capability query and execute capability response use the same definition. `strictMeshRepair: false` distinguishes the mobile enhanced repair path from the shared Core's desktop CGAL strict workflow. The obsolete local split compilation unit is not built. Exact source/runtime manifests and independent approvals identify each candidate; a version string does not grant a previous artifact's qualification.

Complete saving invalidates cached slice statistics, G-code and viewport thumbnails. Regenerated component meshes replace consumed source mesh parts instead of storing both geometries; `omittedSupersededGeometryEntries` describes those omitted source entries. Embedded preset bytes and declared opaque auxiliary payloads remain source-owned. Unsupported OPC relationships, required model extensions, conflicting content types or ambiguous archive paths are rejected explicitly. Both intermediate and final output paths are checked against source aliases, including existing hard links.

Cancellation during the native writer or ZIP merge is checked before publication. It may leave a private partial file but must not replace a previously published artifact. An empty imported generic extruder enum column is inspectable and savable, but manufacturing returns `EMPTY_EXTRUDER_VARIANT` before `Print::apply`; callers must explicitly select an adequate printer profile. The SDK does not invent a nozzle or extruder configuration to make a source slice.

Host regression entry points are `tests/check_complete_project_roundtrip.py` (public multi-plate fixtures, opaque metadata and rejected extensions/source aliases) and `tests/check_complete_project_worker.py` (real writer cancellation, same-context recovery, real G-code and selected-plate toolpath isolation). These tests do not establish Android integration or desktop GUI acceptance.

Authoritative contract for P1 tasks task-20261020172216196-253d95 / task-20261020172248383-93d97f.

## Channels and operations
Flutter MethodChannel: com.orca.mobile/slicing. EventChannel: com.orca.mobile/slicing/events.
Methods: importProject({uri|path}), updateProject({projectId, changes}), startSlice({projectId, quality, options}), startRecommendation({projectId}), applyRecommendation({projectId,candidateId}), undoRecommendation({projectId}), getJob({jobId}), listJobs({}), cancelJob({jobId}), resumeJob({jobId}), getResult({jobId}), exportResult({jobId}), getProject({projectId}). Heavy calls return a durable {jobId,projectId} ticket. Read-only calls return persisted snapshots. Events are complete job snapshots, not deltas.
Job: jobId, attemptId, projectId, projectRevision, sequence, operation, state, phase, progress(nullable 0..1), elapsedMs, message, error(nullable), result(nullable). States: queued,running,cancel_requested,canceled,succeeded,failed,interrupted,paused. Terminal succeeded requires committed artifacts.
Project: projectId, revision, inputPath, inputSha256, name, model{vertices,triangles,bounds{min,max},colors,filamentMap}, config, transforms, scenePath.
Quality keys: standard,fine,fast,smart. Default 0.4mm heights: .20,.12,.28; smart performs local analysis and native trials. No remote/AI service.
Results: inputSha256, configSha256, engineVersion, sourceCommit, projectRevision, gcodePath,gcodeSha256,previewPath,layerCount,printTimeSeconds,filamentVolumeMm3,filamentGrams,warnings,candidates(optional),selectedCandidateId(optional).
Recommendation candidates: candidateId,quality,config,configDiff,reasons,metrics{printTimeSeconds,filamentGrams},warnings,artifact paths,validated. Max baseline+three serial trials. Apply/undo changes project revision and invalidates previous outputs.

## Native execute JSON
Synchronous worker-only C ABI. Request operation: import,update,validate,analyze,slice,recommend,save. Common: jobId,attemptId,projectId,projectRevision,inputPath,projectPath,outputDir,quality,config,transforms,maxThreads(default4),maxMemoryBytes, resumeManifest. Context owns one operation at a time; cancel is thread-safe. Callback JSON has type(progress/checkpoint/warning), jobId,attemptId,phase,progress nullable,message,checkpoint optional. Result JSON follows Project/Results above. No C++ exception/STL across ABI. Caller frees returned strings.

## Portable project module boundaries
Project/recommendation worker owns src/orca_mobile_slicing_sdk/project_support.hpp/.cpp and recommendation_support.hpp/.cpp only. Expose orca::mobile::slicing::load_project(inputPath,configOverrides,transforms,workspaceRoot), describe_project, write_scene, quality_config, recommendation_candidates. Native runtime coordinator owns engine.cpp/c_api.cpp/public C header; build worker owns mobile-slicing/**. Communicate any signature changes via coordinator before editing shared contracts.

## Scene binary ORCASC01
Little endian: magic8; uint32 vertexCount,triangleCount,paletteCount,flags; uint64 reserved => 32-byte header. Float32 positions[vertexCount*3]; UInt32 triangle indices[triangleCount*3]; UInt16 facePalette[triangleCount]; UInt8 paletteRGBA[paletteCount*4]. Coordinates in mm, transforms already applied. Scene reduction allowed only in renderer, native source model untouched.
## Toolpath binary ORCAPV01
Header32: magic8; uint32 layerCount,segmentCount; uint64 indexOffset,dataOffset. Layer index16: float32 z,uint32 firstSegment,count,reserved. Segment32: float32 x0,y0,z0,x1,y1,z1,width; uint16 paletteIndex,uint8 role,flags. Palette supplied in small result/project JSON. Render current layer/range only.

## Ownership/recovery
Kotlin foreground service in :slicing process owns native handle and SQLite. UI never owns the worker. Import streams to app-private files. Persist config/input identities before native execution. Native completed candidate artifacts checkpoint atomically; recreate context after process death, reuse validated completed candidate manifests, rerun interrupted current candidate. User cancel never auto-resumes. No printer connected means export enabled and send/start disabled with deferred reason.

## Frozen scopes
Coordinator owns pubspec/lock, MainActivity registration, AndroidManifest, Gradle root wiring, public headers/contracts, native runtime adapter, sdk/slicing locks. Each worker edits own independent worktree. No phone writes except coordinator/QA scheduled acceptance.

## Complete-project instance metadata safety

The settings writer supports only unqualified `object_id`, `instance_id` and `identify_id` metadata with `key`/`value` attributes inside `model_instance`. Unknown keys, child structure, namespaces, extra attributes or non-whitespace text are blocked before complete output publication; malformed references may instead fail with an explicit membership error during import. They are never silently discarded while returning `derivative: false`. Input files and prior published outputs remain unchanged. This rule does not add native persistent edit sessions or a second command history.
