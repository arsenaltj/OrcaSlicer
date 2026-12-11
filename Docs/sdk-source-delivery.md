# SDK source delivery

The source checkout contains SDK code, normal build recipes, fixed external-input declarations, small local patches and required legal notices. Complete third-party build inputs, prebuilt Windows dependency libraries and generated build trees are not source delivery content.

Resolve the original external inputs once, outside this checkout:

```
python scripts/resolve_sdk_dependencies.py --cache /path/outside/source/dependency-cache
```

The command prints a verified immutable input directory. Pass it to every supported build entry with `-DORCA_EXTERNAL_DEPS_ROOT=<printed-directory>` (or the same environment variable). The root desktop, `deps`, standalone Model SDK and `mobile-slicing` entries verify the exact inventory before configuration. Other existing FetchContent dependencies keep their declared versions and hashes. This is a prerequisite, not a change to SDK algorithms or ABI.

The default `core` component contains only the required third-party source inputs. Windows desktop builds select `--components core,windows`; localization and legacy Windows release helpers additionally select `tools` (for example `--components core,windows,tools`). Component caches have distinct immutable identities. An Android SDK build does not download the Windows libraries or executable tools. Set the printed root in `ORCA_EXTERNAL_DEPS_ROOT` for standalone localization/release helper scripts as well. The tools' original fixed Git bytes are verified, not replaced with a guessed latest installation.

The resolver uses the recorded official OrcaSlicer Git commit and subtree identities, verifies every canonical Git blob by SHA-256 and size, applies the six-file SDK patch with checkout newline conversion disabled, then verifies the complete final inventory. An optional `--git-database` points to an offline Git object cache containing that exact official commit; it never trusts checkout files. Default network retrieval fetches the fixed official Git object into an external bare cache without creating a full source checkout. Missing, extra, tampered or linked inputs fail closed. An existing invalid immutable cache is not silently repaired. Failed staging directories remain outside source for diagnosis.

Windows GMP/MPFR/WebView2 architecture-specific prebuilt inputs retain their exact original bytes from the pinned official snapshot. These are externally resolved build inputs; Windows runtime distribution may still include the necessary DLLs. Their actual recorded binary versions are not replaced with the different non-MSVC source-download versions.

`python scripts/check_sdk_source_delivery.py` checks the tracked source inventory. Do not place dependencies or build evidence in a renamed archive to bypass this boundary. Logs, CMake caches, compile databases, intermediate outputs and validation evidence belong in task artifact directories outside source. Actual compilation must be recorded for the exact source revision and platform; Android or a limited target does not establish a Windows GUI build or all-architecture qualification.

Mobile consumers receive only runtime artifacts, required runtime closure, public headers, legal texts and small provenance/approval receipts. Source build proof is separate from consumer runtime-byte checks; format changes require new manifest identities and independent approvals.
