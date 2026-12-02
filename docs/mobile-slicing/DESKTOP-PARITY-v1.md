# Desktop parity inventory and contract v1

Task: task-20261203-sdk-desktop-slicing-parity. Baseline: 317ef83891b21e8331fe6ec4651fbd7ee4afcdaf. Date: 2026-12-03 Asia/Shanghai.

This is a source inventory and incremental interface freeze, not a parity or platform acceptance certificate. Desktop scope is derived from GUI/CLI and shared Core entry points. Each row requires the same input/configuration on desktop and the new Android artifact. No row currently has new-artifact Android or iOS acceptance. Mobile integration is owned by task-20261203-mobile-full-slicing-sdk-integration; existing mobile SDK locks do not qualify this source.

| ID | Desktop entry / behavior | Current Native / SDK seam | Remaining evidence or implementation |
|---|---|---|---|
| P01 | GUI/Plater.cpp import STL/OBJ/3MF | project_support.cpp load_project | format fidelity, assemblies, negative fixtures |
| P02 | libslic3r/Model.hpp objects/volumes/instances | describe_project, transformed ORCASC01 | stable identity under structural edits; Model SDK composition |
| P03 | GUI/PartPlate.cpp multiple plates and membership | three_mf_inspection.hpp selectedPlateId | native editable plate journal absent in baseline |
| P04 | Format/bbs_3mf.cpp full project read/write | exportProject derived export | unknown OPC payloads, embedded presets, all plate identity; old B save hold remains |
| P05 | GUI/Tab.cpp / PresetBundle.cpp full preset selection | project_presets/apply_preset compiled catalog | inheritance, compatibility, source profile and unknown preservation |
| P06 | PrintConfig.cpp + Config.hpp all types | parameterScope=all metadata | count from current definitions at runtime; no old 881 credit |
| P07 | GUI_ObjectSettings.cpp object/part overrides | baseline global config only | scoped set/reset with inherited values and replay |
| P08 | PartPlate.cpp plate config overrides | selected plate only | plate scope set/reset and precedence |
| P09 | GUI_ObjectLayers.cpp height range/modifier settings | Model config retained on import | expose modifier/range editing and effective config |
| G01 | GLGizmoMove/Rotate/Scale | projectCommands transform | indexes, mirror and unit/coordinate conformance |
| G02 | GUI_ObjectList.cpp clone/delete/split/merge | duplicate only | Model SDK exact transaction composition |
| G03 | GLGizmoCut/AdvancedCut | no cut operation in Slicing ABI | neutral Core cut seam, connectors and annotation mapping |
| G04 | MeshRepair.cpp desktop enhanced and strict repair | repairMesh / geometry repair conditional CGAL | standalone extractor compiles enhanced body only (strictEntryCompiled=false); donor separate Strict.cpp not inherited; full strict Core/output acceptance remains open |
| G05 | GUI/Jobs/ArrangeJob.cpp and libslic3r Arrange | arrange_project row placement | true desktop arrangement/rotation/exclusions; no approximation credit |
| G06 | GLGizmoFlatten and OrientJob | cardinal orientationPreview / faceOrient | desktop optimizer support/overhang objective parity |
| G07 | GUI/AI/Orca/OrcaModelPreparation.cpp base/preparation | prepareModel bridge | cross-platform source ownership and actual result fixtures |
| G08 | GLGizmoFdmSupports and seam painting | retained annotations | editable support/seam facet transaction and source identity |
| G09 | GLGizmoMmuSegmentation / TriangleSelector | applyAppearance and Model print colors | region identity/remap; old F GLB hold remains |
| G10 | GLGizmoEmboss / SVG / text | no public Slicing operation | font/SVG resources and neutral geometry generation |
| G11 | variable layer height editor / SlicingAdaptive | core slicing consumes native profiles | editing/validation of layer_height_profile |
| S01 | BackgroundSlicingProcess + Print::apply/process | slice_one same Print Core | compare actual same config; default quality changes must be explicit |
| S02 | PrintObject slice/perimeters/infill/support | same libslic3r Core build | walls/infill/top-bottom/bridge/overhang fixtures |
| S03 | Print.cpp validation and sequential clearance | validate_project_bounds + Print::validate | warnings/errors, sequence, height/XY/exclusion fixtures |
| S04 | Print wipe tower / GCode tool routing | CGAL ON material-plan version2 | mixed logical/physical heads, support tools, flush matrices |
| S05 | cooling/speed/temperature/pressure/flow | native config + GCode | exact effective config and emitted commands per key family |
| S06 | spiral / ironing / fuzzy skin / scarf seams | Core config paths | geometry/GCode feature fixtures required |
| S07 | custom GCode / pause / layer change | Core templates | source retention, parser diagnostics and actual emitted output |
| S08 | external scripts/plugins | explicitly rejected by portable SDK | platform restriction remains; cannot silently clear on import |
| S09 | progress/cancel/thread scheduling | C ABI callback, Budget, global worker | lifecycle/race/cancel/resource tests on new artifact |
| S10 | PrintConfig printer_technology and SLAPrint.cpp retained Core | FFF-only standalone build | establish actual exposed desktop technology first; retained SLA Core alone does not establish a product parity requirement |
| O01 | GCodeProcessor statistics/time/material/cost | native metrics + filament_cost | per-filament and physical tool mapping, actual output comparison |
| O02 | GCodeViewer paths/layers/roles | ORCAPV01 write_preview | source mapping, colors, role coverage, bounded mobile reads |
| O03 | export GCode and project archive | hashed file artifacts and rename | failure atomicity, large files, output-source alias checks |
| O04 | undo/redo and crash recovery | immutable input + projectCommands/snapshot | ProjectSessions overlay integration and authority CAS |
| O05 | headless CLI versus desktop processing | mobile-slicing standalone Core | exact build/dependency/tool/resource manifest and ELF linkage |
| O06 | Android / iOS consumers | C ABI compatible execute JSON v2 | Android arm64 first; iOS shared interface with macOS build blocked |

## Incremental native preflight and resource inputs v1

Additive `operation=validateProject` uses the same native preparation as slicing: output/material/bounds checks, logical-material integrity, `Print::apply`, actual normalized config, material-plan checks and `Print::validate`. It returns `nativePrintValidationVersion=1`, `validationPassed=true`, `validationScope=selected-plate-print-apply-and-validate`, `manufacturingExecuted=false`, requested/effective configs and hashes, structured warnings, input hash and source revision. Failures use the existing error envelope. It does not call `Print::process`, export G-code, or create an output directory/scene/snapshot. Import may create its normal workspace intermediates. No durable journal is adopted. Actual G-code manufacturing validation and all-plate validation remain separate. The historic `operation=validate` retains its slice behavior for compatibility; callers wanting this preflight must use `validateProject`.

`resourceLimitsVersion=1` requires positive JSON integers for `maxThreads`, `maxRecommendationMs`, and `maxMemoryBytes`. Missing values default to 4, 600000ms and 2147483648 bytes, respectively. Positive values above those limits are capped before narrowing; negative, zero, float (including `1.0`), boolean, string, null, array and object values are rejected as `INVALID_RESOURCE_LIMIT` (C ABI INVALID return). This deliberately closes legacy negative wrapping and fractional truncation. Recommendation timeout applies to `recommend`; memory and cancellation retain the existing worker monitor. An unavailable resident-memory measurement maps to a RESOURCE failure. These input checks do not establish peak memory or cancellation behavior on a platform.

Source integration and standalone boundary checks are separate from Core/API QA. The new preflight tests must run against the matching linked SDK before this operation has functional acceptance; capability metadata alone is insufficient.

## Frozen incremental contract

Keep ABI 1.0 symbols and execute/result schemaVersion=2. Additive parameter command version 1 uses existing `operation=projectCommand` (or `update`), complete `projectCommands` replay and optional `command`. No alternate configuration database is introduced.

The exact shared support signal in C ABI capabilities, Engine capabilities and `parameterMetadata` is `parameterCommandVersion=1`, `parameterCommandTypes=["setParameters","resetParameters"]`, `parameterSetScopes=["project","object","part"]`, `parameterResetScopes=["object","part"]`, `parameterScopeMetadata="sdkWriteScopes"`, `parameterJournalOwner="caller"`. Mobile may enable these commands only after the installed, independently reviewed artifact's manifest/source identity matches the actual Native response and this version. Missing/unknown version must fail at the consumer before editing/journaling; it must not infer support from `fullParameterSchema`, Core `scopes`, source branch names or source-only reports. Key eligibility is still the actual per-key `sdkWriteScopes`. The signal identifies implemented syntax and scopes, not complete desktop/Android/iOS acceptance. Unsupported scope fails with `PARAMETER_SCOPE_INVALID`; unknown/read-only/key/type/index/restricted control errors preserve the existing error envelope and leave the patch uncommitted. A stale durable revision must fail in the caller's single journal before replay/adoption. Native does not own that CAS.

`{"type":"setParameters","scope":"project|object|part","objectIndex":0,"volumeIndex":0,"values":{"wall_loops":3}}`

`{"type":"resetParameters","scope":"object|part","objectIndex":0,"volumeIndex":0,"keys":["wall_loops"]}`

Project means global effective configuration. Object/part means sparse native overrides, not defaults. Reset removes an override so native Print inheritance applies. Index fields are required for their corresponding scope, are JSON integers and must be in range before narrowing. No instance index is needed for config editing. Values use native serialization or existing JSON scalar/vector syntax; `nil` is the native nullable token. JSON null is not an implicit reset. Readonly, unknown keys, illegal scope, active external-processing configuration and invalid native range must fail before committing a patch. Import/replay of original config is separate from user edits and must preserve original restricted values.

Snapshots expose `objects[].config` and `objects[].parts[].config` as sparse serialized overrides. Top-level config remains the project config. Schema `scopes` describes Core eligibility; `sdkWriteScopes` lists implemented command scopes separately. Plate eligibility must not advertise executable plate writes. Metadata dependencies currently cover ratio_over only and do not claim the full desktop enable/disable graph.

Errors retain the existing envelope and `SLICING_FAILED` message compatibility for this first batch. An error-code overhaul requires a separate contract revision and consumer coordination. Commands do not certify full parameter manufacturing validation: native deserialize/range validation precedes later Print validation and actual slicing.

## Implementation batches and gates

1. Scoped parameter metadata/edit/reset and sparse snapshot projection; compile and directed tests, independent review, then distinct QA. This is a subset of P06/P07.
2. Integrate only proven Project/Model source seams with byte identity and dependencies: sessions, exact plate journal, geometry tool context. Preserve old platform/hold limits; never execute old held chains.
3. Desktop neutral arrangement/cut/repair/annotation/layer-profile seams and fixture comparisons.
4. Full Print feature, multilateral routing, output/preview/statistics, resource and cancellation comparisons; Android artifact and matching mobile commit.
5. Source/dependency/resource/license closure and immutable packaging under explicit heavy build lease; platform gaps remain visible until verified.

Historical references read: analysis-parameter-capability-matrix23e-v1.md; acceptance-parameter-host-b-v1.md; acceptance-project-parameter-android-uid01-r1-offline-v1.md in task-20261112-tablet-pro-project. They demonstrate limited older candidates, not this baseline or all parameter/Android/App behavior. Current source has none of project_sessions.cpp, complete_project_support.cpp or project_tool_context.cpp. No Windows Native SDK DLL, held B save/F GLB flow or device command was executed for this inventory.

## Shared Core preparation seam (batch 2)

ModelPreparation.hpp/.cpp now belongs to libslic3r's shared source manifest. Desktop and Android compile the same implementation once in Core. The old OrcaModelPreparation.hpp remains a forwarding include for desktop call sites; its implementation translation unit is an empty compatibility shim. The existing Slic3r::GUI namespace is retained to preserve C++ types and symbol names, but the Core implementation includes only its Core header and standard headers. The Slicing SDK includes libslic3r/ModelPreparation.hpp and no longer builds a source from the GUI tree. Declaration bytes and the complete algorithm body are preserved; only the implementation's include basename changes. This is a dependency seam extraction, not additional geometry functionality or runtime qualification. Single-instance/base restrictions remain pending parity gaps.
