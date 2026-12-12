# Geometry candidates contract v1

Task task-20261203-sdk-desktop-slicing-parity. Additive execute JSON schema2 operation, existing C ABI1.0. A new matching artifact must be built and accepted before consumers enable this interface; source presence and capability flags are not platform qualification.

`geometryCandidate` loads the original input/snapshot and complete projectCommands history. Required identity fields are requestId, projectId, inputSha256, expectedRevision, expectedGeometryRevision and geometryRevision. expectedRevision must match the loaded project revision; expectedGeometryRevision must match the caller's geometryRevision. The Native seam does not own the mobile journal and does not provide a persistent session authority or compare-and-swap. The mobile caller must bind the prepared result to its authoritative input/history/revision and reject stale adoption.

Example request (all paths are UTF-8 and inputSha256 is the actual source digest):

```json
{
  "schemaVersion": 2,
  "operation": "geometryCandidate",
  "inputPath": "/private/project/model.stl",
  "inputSha256": "<64 lowercase hex digest>",
  "projectId": "p1",
  "projectRevision": 1,
  "expectedRevision": 1,
  "geometryRevision": 0,
  "expectedGeometryRevision": 0,
  "requestId": "split-1",
  "projectCommands": [],
  "command": {
    "tool": "split",
    "objectIndex": 0,
    "instanceIndex": 0,
    "volumeIndex": 0,
    "acceptTopologyChange": true,
    "acceptAppearanceLoss": true
  }
}
```

Tools reuse native Core geometry:

| tool | Additional inputs and restrictions |
|---|---|
| support | supportScope=`object` (default) or `project`; optional supportType and thresholdAngle use the same strict parameter edit/type/scope/range validation as setParameters. This configures support; actual support generation occurs in native slicing. |
| base | totalHeightMm and baseHeightMm finite positive; baseTemplate=round/oval/rectangle; exactly one instance, using shared Core model preparation. |
| split | acceptTopologyChange=true; explicit acceptAppearanceLoss for painted/support annotations; disconnected components become volumes. Already-connected input fails. |
| repair | Compiled with real triangulation; same topology/annotation permission; original native repair reports whether it modified geometry. No unsupported result is converted to success. |
| cut | Compiled with real triangulation; coordinateSpace=`volume-local`, units=`mm`, normal=[x,y,z] finite nonzero direction, offsetMm finite plane distance; same topology/annotation permission. Both halves must contain faces. |

For shared meshes, a model with multiple instances additionally requires sharedGeometryPolicy=`allInstances`; base keeps its single-instance restriction. The source input file is never overwritten. The prepared result carries state=`prepared`, committed=false, requiresJournalCAS=true, sourceRevision/sourceGeometryRevision, command, project, artifact paths/digests and an SDK-private receipt seal. Project/scene publication uses a detached candidate directory; the caller's authoritative project is not adopted by this call. Reusing a requestId with different request/dependency identity fails. Do not treat the candidate directory as a trusted source of its own receipt.

Topology loss consent covers all current native face families (support, seam, MMU, fuzzy skin, painted-modifier and all eight texture masks), triangle UV, text/emboss edit metadata and connector metadata. It also covers masks on modifiers attached to the changed host. Accepted topology edits invalidate those fields through Core's complete reset API and synchronize only that host's modifier links, preserving their IDs/configuration and unrelated hosts. A painted modifier's derived mesh must be edited through its host, because native synchronization owns that relationship. Unmodified repair preserves all original annotations/UV and does not report a topology change.

Cut/split pieces receive fresh native volume/config/facet identities and retain the source volume-local frame and transformation. The source part identity and its existing modifier host links remain stable. The new Core overload explicitly disables automatic centering; existing two-argument callers retain their previous behavior.

`geometryRevision` advances only for an actual geometry outcome: support is configuration-only, and unmodified repair keeps the original geometry revision and topologyChanged=false. Project revision still advances for the prepared journal command, independently of geometry revision. The candidate input seal also binds the compiled sourceCommit and geometryAlgorithmVersion (currently 2). Cached requests from a different SDK source/algorithm fail identity comparison; consumers must use a fresh requestId rather than trusting or overwriting an old candidate.

Only after the mobile journal successfully commits the returned command and exact source authority may subsequent load/slice requests replay the extended projectCommands history. The replay command type is `geometryTool`. Discarding the candidate does not change source authority. The caller owns undo/redo and durable journal transactions; these are not fabricated as Native session support.

Cancellation/budget checks are forwarded through loading, command replay and tool checkpoints. Core cut/base algorithms currently expose boundary checks, not a proven mid-algorithm cooperative cancel guarantee. `midCutCooperativeCancellation=false` and `baseRequiresSingleInstance=true` preserve those limits. Canonical face mapping, complete ProjectSessions authority and full desktop geometry parity remain subsequent work. Geometry candidate publication does not authorize any old held project-save or GLB operation.
