# Geometry inside reconstructible project sessions

`projectGeometryTools` lists the tools compiled into this producer. Send a
`geometryTool` entry in `prepareProjectTransaction.commands`, using the existing
session authority, expected revisions and request identity. Example:

```json
{"type":"geometryTool","tool":"cut","objectIndex":0,"instanceIndex":0,"volumeIndex":0,"normal":[0,0,1],"offsetMm":10,"units":"mm","coordinateSpace":"volume-local","acceptTopologyChange":true}
```

Tool algorithms are shared with the independently validated geometry host helper.
The project loader replays the command against the unchanged original together
with the existing ordered journal. Prepared geometry does not change the session
snapshot. The caller seals the normal Project artifacts and publishes its SQLite
CAS/receipt before `adoptProjectRevision`. Restore and cold reopen replay the same
commands; native sessions do not become a second persistent undo history.

This integration does not expose standalone `geometryCandidate` as a public
operation or trust unverified external geometry candidate descriptors. The
standalone helper's SDK-owned receipt logic remains unmodified; the session path
uses its existing prepared-request identity and artifact checks.

Repair/cut require the real triangulation build. Cut coordinates are volume local
millimetres. Topology changes require explicit consent, and existing annotations
require explicit appearance-loss consent. Shared geometry requires all-instance
consent; base generation retains the single-instance restriction. Support scope
is explicit object/project configuration executed by native slicing.

Cancellation reaches replay boundaries and the helper's existing callbacks.
This does not claim interruptibility inside every cut/base operation. Host tests
cover candidate isolation, all five tools, bad requests, idempotency, artifact
identity, adopt, restore and reopen. Android producer/JNI/App adoption and complete
professional-tool coverage require separate fixed-candidate validation.

Producer publication requires schema3 frozen inputs validated against the current
CMake configuration: complete source/dependency/NDK/tool path sets, before/after
digests and current bytes, plus exact outputs. The reusable packager validates
before creating its bundle and again before completing the manifest. This is a
local build-provenance check, not cryptographic attestation against an OS owner
rewriting both the complete proof and toolchain. Old schema2 proofs cannot publish
a new geometry producer.
