# Instance tool context and canonical replay, version 1

This is a limited Host development candidate. C ABI 1.0 and execute schema 2 remain unchanged. Android, App adoption, full T08 and full M3 qualification remain pending. SQLite and the caller's projectCommands remain the only durable history.

## Qualified source and history

The initial capability requires a lower-case .stl source containing one actual native object and one instance, only manufacturing volumes, and at most 200,000 source triangles. Native derives stable aliases from the actual input SHA, unique STL aggregate occurrence, topology, base instance matrix and initial effective configuration. Object and instance ordinal zero are hints, not stable identities. Unknown occurrences, duplicate instances and untracked topology disable this tool capability while preserving existing project operations.

The alias-preserving logical prefix accepts setParameters, applyPreset, assignMaterial/material, createPlate, selectPlate, updatePlate, assignPlateMembers and this version's canonical matrix commands. Other commands do not yet prove source occurrence preservation. This is a capability limit, not a claim that ordinary project commands are invalid.

## Read and prepare

getProjectToolContext accepts a live sessionId, instance selection with actual stable aliases and integer index hints, and callerBinding. Native verifies the actual source, dependency files, current scene, face map and alias publication bytes. It returns full precision column-major object-local to scene-world matrix, native world AABB and pivot from all manufacturing vertices including volume transforms, source identity, actual alias table, prefix evidence and a process-local context ID/hash. The query does not change the project.

The first raw transformMatrix requires that same live context, world space, columnMajor layout, mm units, matching stable selection and native pivot. The candidate matrix is Dworld multiplied by the actual committed matrix. Preparation returns a separate candidate and normalizationBinding through the existing normalizedRequest/normalizedCommands transaction chain. The original caller request ID/body hash and native request hash remain distinct. The caller validates and seals artifacts and commits its CAS before adopting the native cache. Native context hashes are integrity evidence, not signatures or authorization receipts.

Matrices have 16 finite numbers of absolute value at most 1e6, exact affine last row 0,0,0,1 and determinant magnitude above 1e-12. Pivot components have the same finite bound. Before-matrix comparison tolerance is 1e-9. Direct Transform3d storage preserves full precision. This first capability explicitly rejects shear with TOOL_SHEAR_UNSUPPORTED_POLICY; it does not approximate Euler angles or claim shear is intrinsically unrepresentable. Mirrors and nonuniform orthogonal scale remain eligible.

## Independent numerical encoding

The new tool contract names semantic-json-numbers-v1. It recursively encodes the entire logical prefix, including allowed configuration and plate commands. Finite JSON numbers are limited to absolute value 2^53-1. Mathematically integral floating values and integral values encode identically; negative zero encodes as zero. Object key order follows the existing canonical JSON writer; array order is preserved. Strings and booleans never become numbers. Nonfinite and out-of-range values are rejected.

Only histories containing applyInstanceMatrixCanonicalV1 use this encoding for their commandPrefixHash, and require commandPrefixHashVersion to name it. Old histories, raw request idempotency hashes, SlicingIdentity and caller body hashes retain their existing algorithms. The versioned replay loader uses a semantic execution copy for transported numeric history data while retaining the original audit prefix. Newly submitted selector slots still require actual JSON integers; a floating selector 0.0 is rejected.

## Session-independent reconstruction

applyInstanceMatrixCanonicalV1 records absolute before and after matrices, source and topology identity, stable aliases, logical prefix hash, origin request identity and its own canonical payload hash. Replaying checks all of these against the freshly loaded source and sets the absolute after matrix. It does not apply the original delta again and does not require an old session ID, native private key or native undo stack. The normalized request carries entityAliasTableV1 and the encoding version; missing or altered aliases are rejected. Published alias sidecars join candidate artifact references for the caller's dependency closure.

External raw commands cannot submit canonical payloads or replayMode. Loading a stored canonical prefix validates its integrity; the App service still authorizes the receipt and committed prefix. Scene/map publication tokens are current-view evidence and are not permanent history preconditions. Fresh replay, undo and redo create current publications independently.

Host ABI tests exercise this limited contract. They do not qualify an Android producer or integration into the fixed SDK14 App composition.
