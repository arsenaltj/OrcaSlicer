# Source material and textured source plans v1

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
