# Source material and textured source plans v1/v2

## Confirmed physical inventory and source recipes (v2, 2026-12-11)

Capability now advertises `version:2`, `evidenceVersion:2`,
`supportedPlanVersions:[1,2]`, `executionMaterialDomain:source-plus-support-v2`.
The domain includes **all confirmed physical spools**, including unused model
spools and duplicate white spools, as well as original virtual mixed recipes.
Existing v1 requests remain supported for the original source-only layout.
Extras and explicit support routes require v2; old plan hashes/approvals cannot
approve new SDK bytes or an expanded plan.

An explicitly supplied `sourceMaterialPlanVersion` must be a JSON signed or
unsigned integer with value 1 or 2. Floating point values (including `1.0` and
`2.0`), fractions, booleans, strings, null and unsupported integers are rejected
with `SOURCE_MATERIAL_PLAN_VERSION_REQUIRED` before source import/manufacturing.
An ordinary request without the field remains outside the source-plan path;
`prepareSourceMaterialPlan` still requires an explicit supported version.
Preparation, replay, actual readback domain, evidence schema and preview domain
all use that same validated integer.

V1 retains its existing original-source direct `purpose:model|support`
bindings. A support-purpose binding sets **both** Native support selectors to
the original source `materialId + 1`, independently of binding array position,
physical slot or tool. If several support rows are explicit, the last one
retains the legacy choice. With no support row, existing selectors remain.
V1 still rejects mixed physical bindings, extras and explicit supportRoutes;
v2 keeps original direct bindings at purpose:model and routes independently.
`source_plan_v1_support_public_fixtures.py` emits synthetic public-CABI cases for
the legacy prepare/replay/validate/slice/tool regression; fixture generation or
host helper checks are not a public SDK manufacturing result.

Desktop semantics are authoritative: `WorkbenchPrinterFilaments.hpp` capture
counts direct slots separately from mixed recipes; `stage_honor_physical_suite_import`
retains all six suite physical nozzle identities, including duplicate white,
and sets support selectors from `bindings[support]+1`. `Plater.cpp` registers
support selectors against the dynamic physical material list. `Print.cpp`
`extruders` and `GCode/ToolOrdering.cpp` read these as one-based material IDs;
`GCode.cpp` resolves support paths through filament mapping. `HonorForgeToolRouting::Routing`
requires injective direct tool mappings, permits mixed slots to map to their
first component, and expands mixed components before physical tool emission.
`CoolingBuffer.cpp` and `GCodeProcessor.cpp` map emitted physical tools back to
those direct material IDs. A material ID is never a physical nozzle number.

V2 requests use `sourceMaterialPlanVersion:2`. `physicalBindings` preserves every
original direct `materialId` and appends any additional confirmed physical
materials using contiguous IDs starting at the original logical count. Existing
source mixed IDs cannot have physical bindings. Binding array order need not
match material ID, physical `slot` or `tool`; all are explicit. Direct IDs,
slots and tools are unique; at most six physical tools (zero-based 0..5) and 32
execution materials are admitted. Extra `purpose:model|support` rows are retained
even when unused. Original direct bindings retain `purpose:model`.

`supportRoutes:{bodyMaterialId,interfaceMaterialId}` selects zero-based **execution
direct** IDs independently, including explicit reuse of an existing model spool.
Each field may explicitly be `null` to retain desktop current-material behavior
(Native selector 0); direct ID0 maps to Native selector 1. Body and interface
inherit independently, including when support is disabled. The complete object
with both fields is required for appended inventory even for current/current;
an absent/null whole object is not explicit confirmation. V1 rejects explicit
routes and appended inventory. Null fields remain in plan/fingerprint identity
and independently recomputed configuration/replay checks.
Mixed IDs, missing IDs, malformed routes and unsupported purposes are rejected.
Any appended inventory requires explicit routes. Thus a legacy source selector
6 does not silently acquire the identity of the newly appended material ID 5.
Without extra inventory/routes, existing zero/inherit behavior remains. Local
object/part/height-range IDs stay within the original source domain; invalid
local IDs require explicit source reconstruction rather than accidental admission
by palette growth. Global explicit routes do not overwrite local settings.

Before expansion, the same canonical selector list used by ordinary execution
is checked against the original source count: `extruder`, `support_filament`,
`support_interface_filament`, `sparse_infill_filament_id`,
`internal_solid_filament_id`, `top_surface_filament_id`,
`bottom_surface_filament_id`, `outer_wall_filament_id`,
`inner_wall_filament_id`. This applies separately to immutable source globals,
replayed current globals, globals after processOverrides, and every object,
part and height range. Ordinary overrides/commands cannot select appended
execution materials. Invalid original model/feature IDs require source
reconstruction; an ordinary override cannot hide them. Explicit per-part
assignMaterial IDs also stay source-bound. Actual MMU paint state storage from
Native import is checked against the source count even if a later per-part
assignment would override the slicing copy. Source mixed paint remains valid.
No expanded count is used to admit these source references.

Only the **global two support selectors** may be replaced by valid explicit v2
supportRoutes. The read-only source descriptor defers these two globals when
necessary and returns `supportRouteConfirmationRequired:true`, allowing the
operator to inspect/map the original direct materials and confirm new support
routes. The descriptor grants no manufacturing/routing approval. Its model,
feature/local and paint checks remain strict. A formal prepare without explicit
replacement still rejects invalid original global support selectors; malformed
routes are rejected before any plan can be returned. Thus old global support6
with five source materials can be repaired through explicit routes, while old
wall6/paint6 cannot silently become execution material5.

R-SDK-SOURCE-SELECTOR-DOMAIN-001 round1 adds production ConfigOption and Native
TriangleSplittingData source domain tests, and public C ABI fixtures for all nine
selectors/four scopes, process/command/assignment and encoded paint5/paint6.
The optional ORCA_SOURCE_DOMAIN_NATIVE_PAINT test branch needs full Core linkage;
its presence is not a run result. Exact executed scopes and remaining runtime
linkage limitations are recorded in the task's dev report.

The result has `schemaVersion:2`, `kind:source-material-plan-v2` and adds:

- `logicalMaterials`: original source materials, recipes, strings and paint IDs.
- `executionMaterials`: the exact source prefix plus appended direct materials.
- `sourceLogicalMaterialCount` and `sourceToExecutionIds`: explicit identity
  mapping from source paint IDs to execution IDs; no source repaint/remapping.
- `supportRoutes`: confirmed two-field routes (each direct ID or null/current),
  or a whole null only for unchanged source routes without appended inventory.

For source 3 direct + 2 mixed and a confirmed six-spool suite, the execution
palette has **8** entries, not six: original IDs 0..4 plus direct IDs 5..7.
`filament_map` maps direct execution IDs to physical nozzle+1 and mixed IDs to
their original first component. Material presets, physical overrides (including
temperatures), densities, colors and flush matrix/vector dimensions all use the
execution palette. Original recipe rows are byte-preserved; added recipe rows
use native direct defaults. Model `recipeSha256` remains source-only;
`planSha256` binds the execution domain, routes, bindings, presets and full config.

Complete configuration replay, inspect/update/analyze/validate/slice and all
stale/config/cancellation gates use the same version. V2 actual source evidence
has `schemaVersion:2`; `logicalUsedIds` is the validated Print **execution** set.
Consumers compute physical closure from `executionMaterials`; inactive inventory
is retained but is not an extrusion claim. `actualPhysicalUsage`/routes and
ORCAPV material indices use direct execution IDs, while final G-code uses physical
tools. `previewMaterialIdDomain:source-execution-logical` declares this domain.
Recipe-only/source descriptors continue to describe the immutable source domain.

The public C ABI regression accepts `--support-execution` to construct an actual
overhang fixture with source support selector 6, six physical bindings and two
mixed recipes, prepare an eight-entry plan, then replay/update/analyze/validate/
slice and require positive actual support usage at execution ID7/tool5. It must
be run with a source-matched local CPU library; `--fixtures-only` is only fixture
generation. `source_execution_config_test.cpp` exercises the production assembly
function with real Native option types, flush/routing and full typed restoration;
it does not replace full SDK linkage, actual slicing or user device acceptance.

## Original source-only contract (v1)

This is a new Slicing SDK producer capability. It preserves native source logical
materials and existing Print/ToolOrdering mixed recipes, separately from physical
spools and tools. It does not assert that a printer is connected or loaded.

`sourceMaterialPlan` is advertised only by real-triangulation builds. The C ABI
capability and execute capability return the same immutable descriptor: `version:1`,
`prepareOperation:prepareSourceMaterialPlan`, `inspectOperation:inspectSourceMaterials`,
`evidenceVersion:1`, supported source formats and Native-generated
`processOverrideKeys`, `machineOverrideKeys`, `physicalOverrideKeys`.

`inspectSourceMaterials` takes the ordinary original input/plate/transforms/command
request and returns `schemaVersion:1`, `kind:source-material-descriptor-v1`,
`sourceIdentity`, `logicalMaterials`, `requiredPhysicalLogicalIds`. These IDs are
original zero-based direct logical IDs. The client explicitly maps physical
inventory to these IDs; inventory position is not a mapping. Extra bindings and
bindings to virtual/mixed IDs are rejected.

`prepareSourceMaterialPlan` additionally takes `sourceMaterialPlanVersion:1`,
`devicePresetId`, `physicalBindings`, `processOverrides:{}`, `machineOverrides:{}`,
`physicalOverrides:[]`, `globalSnapshot:{}`. Each physical binding has
`materialId`, `slot`, `tool`, `materialPresetId`, optional `materialPresetVersion`,
`color:#RRGGBB`, `purpose:model|support`. Each physical override has `materialId`
and `values:{option:[oneNativeValue]}`. Only the advertised domains are accepted;
native parameter type/range/read-only policies apply. Machine overrides are limited
to printable area/height and nozzle diameter/type/volume. Source palette and all
mixed/gradient component strings, ratios and paint indices remain authoritative.

The result is `schemaVersion:1`, `kind:source-material-plan-v1`:

- `sourceIdentity`: input/config/selected-plate identity, `geometryCommandSha256`
  of exact transforms and command history, plus textured candidate identity for GLB.
  `geometryCommandCanonicalJson` is the exact Native dump string hashed by the
  geometry digest. Consumers hash its UTF-8 bytes, then parse and compare its
  numeric semantics with their current commands; they do not recreate a C++
  floating-point serialization in Dart/Java. Execution still recomputes the plan.
- `logicalMaterials`: original ID, design color, mixed flag, zero-based ordered
  components, positive finite ratios summing to one (tolerance 1e-5), untouched
  source component/ratio strings. Mixed-to-mixed references are rejected.
- `physicalBindings`, `resolvedMaterialPresets`, full `manufacturingConfig`,
  `configSha256`, `recipeSha256`, deterministic `planSha256`.
- `globalSnapshotSha256`: separate canonical hash of the original client snapshot;
  a revision-only snapshot change does not change identical plan semantics.
- `routingVerified:false`, `actualFilamentLoadingVerified:false`,
  `nativeMaterialConfigurationVerified:true`.

`slice`/`validateProject` resubmit the same producer inputs,
`config:manufacturingConfig`, `expectedPlanSha256`, `executeEffectiveConfig:true`,
and explicit material mapping confirmations. Native recomputes and compares the
plan and the full requested configuration before Print. Existing source feature,
bounds, material, resource, cancellation and actual Print checks remain active.

Result `actualSourceMaterialEvidence` v1 binds plan/source/recipe/global/requested
and effective config hashes. `logicalUsedIds` has
`logicalUsageEvidenceSource:validated-print-plan`, not an extrusion claim.
`actualPhysicalUsage` contains routes and actual `volumeMm3`; Honor physical Tn is
reparsed from final G-code. `activeMaterialIds` and ORCAPV material indices are
source direct logical IDs; the emitted file remains physical tool G-code.
`previewMaterialIdDomain:source-direct-logical` states that distinction. The
consumer checks requested and normalized effective hashes separately.

## Ordinary GLB preparation

`ORCA_MOBILE_TEXTURE_IMPORT=ON` additionally requires real triangulation and builds
the desktop Assimp/TexturePainting/Core sampling path without GUI dependencies.
The pinned libjpeg-turbo source is built as a separate CMake ExternalProject
because its upstream build rejects `add_subdirectory()`; the SDK links the
static codec output from the same Android toolchain and build configuration.
OpenCV core and imgcodecs use the pinned zlib/libpng static archives from the
same SDK build, with explicit target dependencies so its generated export does
not capture another dependency's CMake target set.
`texturedSourceModel` capability v1 advertises `prepareTexturedSourceModel`, GLB,
embedded PNG/JPEG only, no external resources, and exact image/file limits.

Every GLB request supplies `texturedSource`:

```json
{"schemaVersion":1,"mode":"base-color-face-palette-v1",
 "unitPolicy":"source-units-as-mm",
 "palette":[{"logicalId":0,"color":"#282629"},{"logicalId":1,"color":"#F6F7F9"}]}
```

Unit policy is explicitly chosen: source values as mm, or glTF meters multiplied
by 1000. Assimp applies node world transforms, then Y-up becomes Z-up. There is no
automatic bed fit, repair, subdivision or geometry-only fallback. The original
file/UV/textures remain available. Per-source-face UV base color is matched to the
explicit manufacturing palette using desktop CIEDE2000. This approximates printed
appearance; PBR lighting, roughness, metallic and alpha are not extrusion materials.

`prepareTexturedSourceModel` returns `kind:textured-source-candidate-v1`, schema 1,
`candidate` and a normal real scene/project description backed by the original GLB.
Candidate includes source/JSON/UV/texture/palette/face-material hashes, explicit
unit scale, world transform policy, original `sourceBoundsMm`, actual final
`boundsMm`, per-face unweighted color-error mean/P95/max, warnings and
`candidateSha256`. Native assembles `placementContextSha256` from request transforms
and command history. After showing color approximation and final dimensions,
resubmit the same policy with `acceptedCandidateSha256`; native recomputes it.
Placement/scale changes require confirmation of the new final dimensions.
Import/update/preview can present an unaccepted candidate; validate/slice cannot.

Preflight admits at most 256 MiB GLB, embedded PNG/JPEG, eight images, 8192 pixels
per dimension, 32 MiPixels per image and 64 MiPixels aggregate. Headers are checked
before decoder allocation, decode failures never become a solid-color fallback,
and cancellation is checked between image and face-sampling batches. Other codecs,
external buffers/images and unsupported oversized inputs return explicit errors.
Admission additionally validates real UV accessor coverage for each textured
primitive (authored zero UV remains valid), supported channel zero, and bounded
accessor storage. Pixel/encoded budgets count every material reference, including
unused materials that Assimp copies. Five materials sharing a 4096 image are
explicitly rejected before Assimp rather than decoded five times. Source mesh and
node-instance aggregate geometry are bounded before import; node cycles and shared
parents are rejected. This is conservative admission, not a texture deduplication
claim. OpenCV Android project/example/install-example targets are disabled.

New Assimp/OpenCV/JPEG dependency sources use the desktop fixed source pins.
Formal Android intake may use the existing derived composition profile, keeping
the approved unchanged Model component and new Slicing component with distinct
source/strip/dependency/approval identities. Compilation, static artifact checks
and real device G-code qualification remain separate evidence; capabilities do
not certify either original model has sliced successfully.

## Complete effective configuration replay

A source-plan execution (`sourceMaterialPlanVersion:1`, complete `config`,
`executeEffectiveConfig:true`, and the existing `expectedPlanSha256`) restores
the producer's serialized options as concrete Native types. It does not merge
that complete image over the original profile. Original sourceConfig, paint,
recipes and geometry/object/part command replay remain independent. Native
recomputes the plan from the unchanged source and explicit bindings/overrides;
both plan identity and complete typed config must match before update, analysis,
validation or slicing may use it. Missing, unknown, malformed or noncanonical
effective fields are rejected. Ordinary imports and partial updates retain their
existing legacy/merge semantics. Descriptor and prepare operations do not enter
this execution-only path.

The public ABI regression is
`mobile-slicing/tests/source_plan_config_replay_test.py OUTPUT --library LIBRARY`.
Use a source-matched local-CPU library with its actual runtime dependencies.
`--fixtures-only` emits a bounded synthetic 3MF and prepare JSON with five logical
colors/two mixtures and eight source-only dynamic options; it is not execution.
On an independently qualified target the existing
`orca_mobile_slicing_json_gate WORKSPACE REQUEST_JSON RESULT_JSON` uses the same
shipping C ABI. Use the actual prepare result's complete config and plan SHA for
subsequent execution requests. Consumers must not replace actual Native readback
with plan bytes or ignore difference keys. Host type tests, translation-unit
checks, exact target artifact execution and original-model G-code qualification
are separate evidence.

### Native G-code readback material identity

Final Honor Forge G-code retains physical `Tn` commands. The Native
`GCodeProcessor` decodes those commands through Core routing before it records
usage or preview moves. Its historical `total_volumes_per_extruder` keys and
`MoveVertex::extruder_id` therefore contain logical filament IDs, including
v2 direct execution IDs such as material7 on physical tool5. SDK consumers must
not invert either result a second time using `physicalBindings.tool`.

The SDK uses one readback-domain validator for statistics and extrusion moves:
the logical ID must have a unique direct physical binding and belong to the
validated Print plan's physical component closure. Honor routing must agree
with that binding in both directions. Virtual mixtures cannot appear as direct
readback outputs; their actual components retain their own IDs. Present but
unused inventory cannot become a planned output merely because it is bound.
Unknown IDs, invalid bindings and nonfinite/negative volumes remain errors.
The preview keeps the Native logical ID, while route evidence obtains the
physical tool from its checked binding. The evidence-source label describing
physical-tool readback refers to the G-code input, not a second physical ID
domain in the resulting statistics. Ordinary non-source behavior is preserved.
