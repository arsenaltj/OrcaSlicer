# Reconstructible project sessions (SDK 1.2 candidate)

The limited Host instance-tool extension is documented in [Instance tools v1](INSTANCE-TOOLS-v1.md), including stable source aliases, full precision matrix context, versioned numeric history encoding and session-independent absolute replay. It retains this caller-owned transaction chain.

Task task-20261112-tablet-pro-project. ABI 1.0 and execute schema 2 remain compatible. This document describes the new source candidate; installing an Android artifact requires its actual producer manifest and independent gates. The Android SQLite journal remains the only durable authority. No native operation below commits durable edit history or creates a second undo stack.

## Open and reconstruct

```json
{"schemaVersion":2,"operation":"openProjectSession","workspaceId":"private-workspace","projectId":"p","inputPath":"/private/input.3mf","inputSha256":"<actual SHA256>","revision":7,"geometryRevision":3,"activationGeneration":4,"completeProject":true,"projectCommands":[],"config":{},"selectedPlateId":"1"}
```

The successful C envelope contains `result.authority`, `result.project`, and `durableHistoryOwner: "caller"`. Authority contains an opaque `sessionId`, workspace/project/input identity, revision, geometryRevision, activationGeneration and a SHA256 of the complete command prefix. An optional caller `commandPrefixHash` must match. `project` describes the complete native project, not only the selected plate. The selected plate only scopes manufacturing/preparation operations.

Session IDs are process/context-local. A new Engine has no access to another Engine's sessions. Destroying the Engine discards its entire cache. Open again with the exact private original source, committed configuration and full committed command prefix to reconstruct. This does not mutate the original. A cache accepts at most two sessions; explicitly close replaced projects. Missing session IDs are a recovery signal, not proof the durable project disappeared.

Open always enables `explicitPlateJournal: true` for sessions. A source without real plates remains unassigned; reading/opening never creates a persistent working plate. Initialize a bare import with one transaction containing `[{"type":"createPlate","plateId":"1","name":"Workspace"},{"type":"assignImportedMembers","plateId":"1"},{"type":"selectPlate","plateId":"1"}]`. Plate IDs are canonical positive integer strings. Newly journal-created plates have `origin: "workspace-default"`; real imported plates have `origin: "source"`. `assignImportedMembers` rejects flattening members already assigned to another real plate. `assignPlateMembers` moves explicit `{objectIndex,instanceIndex}` members, preserving locked plates. `deletePlate` permits only empty unlocked plates. `updatePlate` changes name/lock metadata. Manufacturing commands validate the selected real plate after journal replay. Legacy requests outside sessions retain their prior implicit single-plate behavior.

Optional `dependencyRefs` contains immutable input dependencies as `{path,sha256,sizeBytes,kind?}`. The caller supplies all mesh/appearance/texture dependencies; self-contained 3MF may use an empty list. Native verifies supplied references when opening and on subsequent execution, preserves them in `normalizedRequest`, and includes them plus `sourceInput` in candidate artifact references. A reference is an actual file identity, not a network URL. The caller retains these files with its durable revision.

## Prepare and publish

All subsequent calls carry `sessionId`, `workspaceId`, `projectId`, `inputSha256` and `activationGeneration`. The current source bytes are checked against the session input hash.

`getProjectSnapshot` returns the current committed cached authority and project. `prepareProjectTransaction` additionally requires `requestId`, `expectedRevision`, `expectedGeometryRevision`; it accepts appended `commands` and/or a configuration patch:

```json
{"operation":"prepareProjectTransaction","sessionId":"<opened>","workspaceId":"private-workspace","projectId":"p","inputSha256":"<actual SHA256>","activationGeneration":4,"requestId":"edit-42","expectedRevision":7,"expectedGeometryRevision":3,"commands":[{"type":"arrange"}],"config":{"layer_height":0.24}}
```

Preparation clones/replays the source into a separate candidate and returns `state: "prepared"`, `candidateId`, `requestId`, `requestHash`, proposed `authority`, full `project`, `normalizedRequest`, the complete `normalizedCommands`, and immutable `artifacts` with path/SHA/size. `requiresCallerCommit` is true. A failed or canceled preparation cannot replace the cached committed snapshot. One pending candidate per session is permitted; a second is rejected as busy. Repeating the same request and body returns its original candidate; a changed body with the same request ID is rejected. Geometry revision is conservatively invalidated for command edits.

Fields are directly under the C ABI envelope's `result`, without a `candidate` wrapper. Proposed `authority.revision`, `project.revision` and `project.projectRevision` are `expectedRevision+1`. Any appended command conservatively increments `geometryRevision`; a top-level configuration-only patch preserves it. `normalizedRequest.projectCommands` and `normalizedCommands` both contain the complete history. Persist the entire normalized request for reconstruction, including its original source selection and the explicit selection commands. `requestHash` is native canonical JSON SHA256: persist and echo it, separately from any caller HTTP/body hash.

Top-level configuration patches normalize to appended `setParameters` commands so a later edit follows preceding preset resets in the correct order. `normalizedRequest.config` retains the initial base configuration. Sessions normalize `executeEffectiveConfig:true` and `applyQualityPreset:false`; manufacturing from the normalized request therefore executes the committed effective settings instead of silently applying a new quality preset. Revision overflow beyond SQLite's signed 64-bit range is rejected before preparation.

The caller validates/seals candidate files and atomically CAS-commits its journal, snapshot, dependency references and request receipt. Only after the SQLite commit succeeds may it call:

```json
{"operation":"adoptProjectRevision","sessionId":"<opened>","workspaceId":"private-workspace","projectId":"p","inputSha256":"<actual SHA256>","activationGeneration":4,"requestId":"edit-42","expectedRevision":7,"expectedGeometryRevision":3,"candidateId":"<prepared>","requestHash":"<prepared>","committedAuthority":{"sessionId":"<opened>","workspaceId":"private-workspace","projectId":"p","inputSha256":"<actual SHA256>","activationGeneration":4,"revision":8,"geometryRevision":4,"commandPrefixHash":"<prepared>"}}
```

`committedAuthority` must equal the complete candidate authority. Adoption only replaces the execution cache; it is not a native durable commit acknowledgment. Repeating an adopted request is idempotent while that exact revision is current. A DB commit followed by a dead/missing cache is recovered from the durable SQLite receipt and journal, never by repeating the edit. Native receipt memory is bounded to 128 requests; reopen from committed state when the cache limit is reached. The caller's durable request receipts remain authoritative across reopen/process death.

Adoption verifies every candidate file against its prepared SHA and byte count. Keep the original prepared files until adoption completes even when the caller copies them into its immutable revision storage. Missing/replaced dependencies or artifacts reject adoption and preserve the old cache; a committed caller revision remains recoverable through its retained immutable normalized request and files. Closing an identity-bound cache still succeeds when a source/dependency has disappeared, enabling cleanup and reopening.

Before DB publication, `discardProjectTransaction` with the same binding/requestId/candidateId/requestHash drops the candidate and keeps the committed snapshot. Repeating discard is harmless; a discarded request cannot later adopt. A committed request cannot be discarded. `closeProjectSession` drops the cache only. Candidate artifact cleanup belongs to the caller lease owner; native close does not delete paths that SQLite may already own.

## Parameter commands

`presets` with `parameterScope: "all"` emits the real native catalog. Descriptors include scalar/vector type, default native serialization, nullable/min/max, enum values, units, native readonly, category/tooltip, ratio dependencies and legal `scopes`. Object/part scopes come from actual PrintObjectConfig/PrintRegionConfig keys; plate keys are the source-supported plate options.

The journal command `setParameters` accepts `{scope,values,objectIndex?,volumeIndex?}`. Project and object/part edits use the current shared `apply_parameter_patch` boundary. `resetParameters` removes object/part overrides to restore inheritance. Writable scopes are exactly those declared by `sdkWriteScopes` and `parameter_command_capabilities`; an inspected plate scope is not a write grant. Plate parameter writes are currently rejected. Wrong scopes/read-only options/type/number/literal limits are rejected. Ordinary G-code has `isCode/multiline` and remains explicitly editable. Full context-dependent template validation occurs in real native slicing (`validationPhase: "native-slice"`), not with fabricated placeholder values during editing. Portable external post-process/plugin fields carry `platformWritePolicy: "clear-only"`; explicit clearing is allowed, non-empty executable processing is rejected, and original source bytes remain untouched.

## Latest upstream migration, 2026-12-11

C ABI remains 1.0 and execute schema remains 2. Both public capability entry points share the current upstream resource, geometry, parameter, source-material and textured-source descriptions. The public SDK version follows upstream `1.0.0`; this source candidate is not an existing runtime approval.

`ProjectSessions` is a disposable candidate cache. The caller owns durable history, active selection and revision CAS. `geometryCandidate` continues to use the upstream caller-journal contract; this adapter does not create another durable model authority. Source material plan and textured-source session restore are not implemented: `projectSessionSourceMaterialPlan` is false and open/restore requests carrying those fields fail with `SOURCE_MATERIAL_SESSION_UNSUPPORTED`. The existing direct upstream operations remain available according to their build capabilities. This restriction is an explicit incomplete item, not a completed tablet acceptance.

## Root and plate ownership repair, 2026-12-12

Complete-project candidates retain independent canonical root configuration and sparse per-plate source overrides. The selected effective configuration is rebuilt from those two scopes on every plate change. Selecting or saving a plate never becomes a root edit. Explicit `setParameters scope=project` edits the root even when the selected plate overrides the same key; that override continues to win on its plate while other inherited plates see the new root. Object/part edits remain isolated. Preset and geometry commands record only their explicit configuration effects in the root owner.

Complete saving serializes the root and each sparse plate owner directly, without deriving scope from the selected effective view. Direct changes to an effective view with no matching scoped owner fail with `COMPLETE_PROJECT_UNSCOPED_CONFIG_CHANGE`. The internal scope helper obtains its writable plate-key registry from current `PlateProcess::keys`; helper plate mutation/reset tests do not enable public `setParameters scope=plate`, which remains rejected. The production-helper unit proves ownership/serialization isolation only; typed native validation, real 3MF round trips and SDK/Core runtime acceptance require the later same-source build.

`applyPreset` is a journal command with `kind:"device"|"material"` and a real native catalog `presetId` (including `source/current`). Device resets clear obsolete material/process identities. `kind:"process"` accepts `presetId:"standard"|"fine"|"fast"` and consumes the same native SmartSlicingEngine plans used by quality selection; optional `smartSliceContext` is retained in the derivation. No caller-supplied effective preset config is trusted. Snapshots provide native source references/catalog versions, effective config SHA, `presetBaselines`, `presetUserDifferences`, and process algorithm/input-config/command-prefix derivation. Restore replays those identities and settings through the same journal. The presets catalog exposes the three native-derived process choices.

An explicit project-scope clear of an original global post-process option resolves that specific source feature; unknown object/part processors remain blocked. The source profile/file remains untouched, the clear is reversible, and complete saving writes the cleared current profile. Detached native export configurations bind their actual enum definitions before writer serialization so enum vectors such as `extruder_type` survive saving/reopening rather than becoming empty tokens.

## Rendering sidecar

ORCASC01 remains unchanged. `sceneMetadataPath` is schema2 JSON with project/revision/geometry/input/scene identity and `entityMapVersion`. Ranges preserve old native indexes and add objectId/partId/instanceId/entityId/plateId plus `canonicalTriangleCount`. `canonicalFaceMapping` binds an ORCAFM01 file (8-byte magic, little-endian uint64 entry count, then one little-endian uint32 original face index per scene triangle).

Assigned ranges contain a non-empty real `plateId` and `plateAssignment: "assigned"`. Unassigned ranges use JSON `null` and `plateAssignment: "unassigned"`. No empty string or fabricated source plate is emitted. Unassigned geometry can be displayed/edited but requires explicit plate assignment before manufacturing in a session.

Unpainted triangles map directly; painted split leaves and T-joint triangles use the existing TriangleSelector strict extraction's actual source index. The original source mesh and paint are not renumbered. Mapping is per entity/range and exact geometry revision; stale IDs must be rejected. Source/scene/map hashes bind the metadata. A public painted multi-instance fixture and actual 54-triangle mapping are recorded in task evidence, distinct from private user models.

`orca_mobile_slicing_session_gate WORKSPACE SCRIPT_JSON RESULT_JSON` is a portable public-ABI consumer for host and Android. `tests/write_project_session_batch.py` generates an executable scenario; `--runtime-input` changes only the device path while binding the same actual public source hash. The gate uses separate contexts and typed previous-response references, and records actual requests/responses. It does not add SDK test operations. Machine-readable session schemas are in `src/orca_mobile_slicing_sdk/schemas/`.

## Caller-owned undo and redo

`prepareProjectTransaction` alternatively accepts `restoreRequest`, the full earlier `normalizedRequest` retained by the caller's history. It is exclusive with `commands` and `config`. The outer binding/request/expected revision remains current. Restore validates the same workspace/project/source hash and original source path, the complete command prefix and every dependency. It reconstructs the historical source, complete commands, configuration and preset context in a new candidate. It never trusts a historical session or authority: `sessionId`, `authority`, `sessionAuthority`, `committedAuthority` and `snapshotPath` in a restore body are rejected. The proposed project and geometry revisions both increment from the current authority. Caller SQLite alone chooses history/redo targets and atomically publishes the new revision; adoption follows the same flow as an ordinary edit.

## Adopt a prepared manufacturing copy

Append this journal command to merge a prepared model into the same project:

```json
{"type":"importPreparedModel","inputPath":"/private/prepared.obj","inputSha256":"<actual SHA256>","units":"mm","upAxis":"Z","inputRole":"manufacturing-copy","targetPlateId":"1","dependencyRefs":[{"path":"/private/appearance.json","sha256":"<actual SHA256>","sizeBytes":123,"kind":"appearance"}],"appearancePath":"/private/appearance.json","appearanceSha256":"<actual SHA256>"}
```

The units/axis/role fields describe the already-confirmed manufacturing copy; they do not request a second UI confirmation. The target must be a real existing unlocked plate. Native verifies source and supplied dependencies, then uses the same native loader and appends objects/parts/instances to the candidate. Existing entity indexes, plates and global process/printer configuration remain intact. Imported materials are namespaced, instance save labels are fresh, and all imported members join the explicit target plate. `normalizedRequest.dependencyRefs` additionally retains the imported input and appearance, deduplicated by canonical path and verified hash/size.

An optional appearance is the existing schema1 `units:mm/upAxis:Z/geometrySha256/materialIds` mapping, bound to the exact imported mesh and current project material slots. This path requires a single object/part so the source face indexes are unambiguous. Plain STL/OBJ uses the existing current material. A 3MF manufacturing copy retains object/part/instance settings and geometry; incompatible material colors require an explicit mapping/appearance. Multi-plate manufacturing copies and unknown or blocked 3MF semantics are rejected. Supplier printer/global process configuration is never applied to the destination. `importedManufacturingCopies` in the snapshot records actual imported source/dependencies and resulting object identities. Only successful adoption replaces the cached project; all failed imports leave it intact.

For 3MF, optional `materialSlotMap` is a complete array mapping each source logical slot (1-based position) to a current target logical slot (1-based value). Native remaps object/part/height-range routing and the existing TriangleSelector paint tree, preserving split faces and canonical source mapping. It is exclusive with the already-targeted appearance mapping. Missing/incomplete/out-of-range maps reject the candidate. Without a map, a 3MF's source and target palettes must match exactly.

PROJ-R02: Material slots and command/member indexes validate the original JSON integer domain before narrowing. Unsigned 64-bit values are checked as unsigned; signed values retain signed bounds. Floats, booleans and numeric strings are rejected for these identities. Native target slot/entity bounds remain authoritative even when request schemas pass. A materialSlotMap uses validated native slots for both paint and configuration routing. Illegal candidates preserve the committed snapshot, source files and published artifacts. The explicit -1 sentinel remains available only where the existing volume/all-instance command supports it.
