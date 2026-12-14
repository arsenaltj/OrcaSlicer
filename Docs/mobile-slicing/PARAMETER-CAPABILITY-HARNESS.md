# Parameter capability Host A preflight

This harness consumes the existing public C ABI session gate and immutable Host23e producer (manifest `7aea30b9…`, DLL `7b4c2f89…`). It does not load a second SDK through ctypes or modify the SDK. Run the checker with `--bundle <immutable-package> --input tests/data/20mm_cube.obj --output <fresh-short-output>`; output must not exist. Use Python 3.12 and `-B`.

The fixed six cases are four project-scope effective value changes (`layer_height`, `seam_position`, `machine_start_gcode`, `filament_type`), the parseable `start_end_points` readonly rejection, and `post_process` nonempty policy rejection plus empty-to-empty acceptance. The latter is a no-op and does not prove clearing a previously nonempty imported value. Baselines and new values are frozen in the generator. Each case has its own session/process. Values are checked in candidate `project.config`, with unrelated config and object projections preserved. Positive cases exercise same-body replay, different-body rejection, discarded candidate preservation, adopt, caller-history restore/redo and fresh-context reopen. These are native component witnesses, not Android SQLite transactions or a second native persistent undo history.

The total is 87 execute calls, below the A cap of 128 and existing consumer cap of 256. A whole case process has a 45-second timeout, stricter than a 45-second individual-call limit; total wall deadline is 900 seconds. Only the owned Popen child is terminated on timeout, then waited; stdout/stderr use regular files with context-managed handles. Unknown exit/join never yields PASS. Complete requests, responses, input/producer/harness hashes and child exit records remain under the fresh output directory. All 59 published bundle outputs are checked before/after; DLL search is restricted to the frozen executable directory and Windows System32 PATH.

The fixed Windows producer creates 64-character hash source-profile filenames through traditional filesystem APIs. Owned paths are checked before execution against the fixed profile path length budget (<260 characters); use short case directories `cN/w`. The first development run failed at open with SNAPSHOT_WRITE_FAILED in a longer path and is retained; the short-path successor is separate evidence. This harness constraint does not alter SDK path handling or system settings.

Run `check_project_parameter_capabilities.py --self-test --evidence <complete-run>` for real-response corruption checks, missing/reordered results, wrong producer/request/commit and owned-child timeout checks. These auxiliary checks do not replace actual ABI execution. Failure stops the run, retains originals and records the failed summary. No random value probing or automatic retry is performed.

The layer statuses remain separate. Six Host cases do not complete 881 keys / 1374 declared key-scope pairs. Object/part/plate scopes, nullable/percentage edge cases, escaped coStrings/multiline templates, genuine nonempty clear, full 3MF roundtrip, manufacturing oracles, Android and real App editor remain pending. SDK14/main App are unchanged. Independent review and QA must use the frozen harness and fresh outputs before finite acceptance.

## Repair1 publication identity closure

PROJ-PARAM-A-IDENTITY-01 initial independent review rejected candidate01. The checker now binds each successful authority's immutable workspace/project/input/activation to the frozen opening request; project input path/hash and sessionAuthority agree with that publication. Revisions are checked per stage. Normal publications retain the original session; cold reopen requires a new nonempty session, with its own matching authority. File/scene paths are not compared byte-for-byte across publications. Candidate native requestId/body hash and normalized full command history/config/dependencies join the actual request and project history hash; adopt joins its committedAuthority. All config-only publications, including restore candidate/adopt/afterRestore, preserve the nested objects/parts/instances projection.

Original reviewer mutations (foreign afterAdopt projectId, committing zero inputSha, empty afterRestore objects) must reject. The sixth checker method expands these to authority and project/normalized identities/history across affected stages. Repair1 dev verification is not independent review/QA acceptance, and original candidate01/review evidence remains immutable.

## Explicit Host B suite

`--suite b` selects exactly eight frozen project-scope recipes; omitting it retains suite A (6 cases/87 calls/cap128). B has 8 cases, each original 19-call publication/restore sequence plus three bad prepare requests and three full baseline readbacks: exactly 200 calls, cap224, unchanged gate256/receipt128. B accepts only the frozen public cube SHA eb07cc08 and does not accept arbitrary runtime key/value/scope recipes. Literal provenance is SE recipes d156b090b1d6769c296c4c26b6aba033697531c594fa080955629bc6c48b0c6c.

B keys: enable_support, sparse_infill_density, wall_loops, nozzle_temperature, retraction_length, line_width, bridge_speed, bed_mesh_probe_distance. Each actual native B0 is asserted against its frozen recipe before adopting V1; nozzle_diameter remains0.4. Every null/invalid-scope/typed-edge rejection requires nonzero code, ok=false and exact frozen error code/message fragment; its complete prior project and authority are read back unchanged. IDENTITY01 source/authority/native body/history/adopt/session and nested object closure checks remain active. Whole-case45s and total900s deadlines and exact child/log handling are unchanged.

B self-tests additionally corrupt B0, intended error code/message, bad readback config, percent markers, vector slot counts, Point coordinates and nullable values falsely represented as nil. These are checker counterexamples, not additional manufacturing executions. Numeric bridge_speed acceptance does not prove nil adoption; nonnullable retraction_length nil rejection is separate. Point negative-coordinate ranges, actual multihead/cardinality, line_width manufacturing0.48mm, full3MF, Android and App remain unverified. No SDK/device/main App changes.

## Android parameter consumer offline implementation

DEC-P09 uses fixed A87/B200 plans and the unchanged single-active JNI context. Positive tail is explicitly close-old/destroy/create/cold-reopen/close-cold; counts remain87/200 and lifecycle10/16. Consumer records canonical private root and real UID/PID, strict UTF8 raw calls and lifecycle; independent raw oracle checks the fixed plan, effective config, all identity/history/candidate/restore joins and artifact bytes. POSIX owner checks are lexical and joined to the real canonical API observation, never a Windows inode claim.

Offline schema tests replay old Host captures into synthetic collected structures and reject original A identity/B86 plus UTF8/overflow/context/ownership/loader adversaries; these do not represent Android execution. Old H104 pure oracle regression remains. Offline Debug APK build uses only the unchanged O3 SDK, fresh source closure explicitly SDK49 + fixed Host2 +3 new docs + harness. Source51/old Host5 are provenance. Foreground Gradle budget600s, whole build900; controller helpers45s. Unknown descendant cleanup blocks completion, no broad kill/cache reset. Future device controller has strict UID LF/CRLF, same-handle revocable lease CAS, full install identities, one UUID/subrun list, bounded clients/logs/archive and exact owned cleanup. Default/validation is zero ADB; this batch has no grant. Full881/Android actual/App remains pending.


### 最新现场与固定构建依赖恢复

2026-11-16工作树快进19400ff9ad，旧49项来源中的48项编译/运行输入与原23e逐字节相同，review-map元数据更新按独立before/after摘要绑定，不声称49项全同。消费原O3 Android SDK保留其manifest和编译来源；harness本轮源码、三份维护文档及当前HEAD单独绑定，不能将旧producer51来源冒充新HEAD构建。

参数模式的Maven仓库严格采用recovery-plan SHA787127e4e682f5dec210a4e7821e1e065ffc11cd44b6319e5aa40bc7a1e1ea1a的1633项白名单。每项需同时符合旧lineage及build-proof before/after摘要、当前选定源摘要和复制后摘要；新空nonce仓库的全文件集合须精确相等。不存在未列出的cache union、远端fallback或共享缓存改写。原默认H104构建行为保持；新构建成功不等同Android参数运行通过。


### 参数设备UID门禁修复1（2026-11-16，待独立检视）

PROJ-PARAM-ANDROID-UID-01 initial0/repair1：严格ASCII LF/CRLF解析；target/test独立唯一且不同UID，各自--uid仅精确一包。每case在Loader/SDK之前写固定run/suite/ordinal/nonce/UID/PID/startTicks ready，外部在instrument client活态读取同PID的stat/status四UID，再写固定nonce释放；summary回连同一episode，不能用退出后的陈旧PID证明。

DEC-P11-H1预算80普通/96总：A62+11=73/B78+11=89；990=900+90与case45原起点不变，ready8/proc3/release2、Java等候15，无额外探测/重试。未知join保占用；客户端退出不单独证明native停。新Java必须新target/test包及审计/冻结；旧候选/问题初次失败和原历史保留。当前仅离线开发，无ADB/SDK执行或主App摄入，实际运行仍须独立review/QA和root fresh grant。
