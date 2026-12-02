# 快速开发与跨电脑同步

移动Model来源凭据回归使用独立SDK构建目录的`ctest -C Release -R glb_repair_v2_native --output-on-failure`，或`python src/orca_model_sdk/tests/glb_repair_v2_test.py <本次真实SDK库>`；它执行真实CABI并核候选/receipt/source面数与NORMAL来源，不能以toy替代2M资源/Android运行验收。只改来源元数据时仍重编Host/NDK和封新包，不必重复未改算法大件。

默认单 Agent 完成“定位 → 改动 → 最小充分验证 → 检查 diff → 结束”。逻辑优先自动测试，界面行为检查受影响的真实主窗口；跨模块、共享接口、凭据、付费、上传、删除等按风险升级，不按文件数量判断。完整规则见[根 AGENTS](../../AGENTS.md)。

## 日常入口

在当前 Windows checkout 的 PowerShell 中执行：

| 需要做什么 | 命令 |
| --- | --- |
| 首次配置独立开发构建目录 | `./dev.ps1 Setup` |
| Python 小改，只跑对应离线测试 | `./dev.ps1 Test -TestPattern test_<模块>.py` |
| C++ 小改，编译相关组并筛选标签 | `./dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel ModelPreviewPalette` |
| 无原生构建环境，只跑离线测试 | `python scripts/run_ai_offline_tests.py --pattern test_smoke_model_generation.py` |
| 增量编译 | `./dev.ps1 Build` |
| 编译并打开软件 | `./dev.ps1` |
| 只改 Python，刷新并打开 | `./dev.ps1 Sidecar` |
| 准备运行文件，暂不启动 | `./dev.ps1 -NoLaunch` |
| 只读检查源码归属、工具链和配置 | `./dev.ps1 Check` |

默认固定使用 `.tmp/dev/build` 的 Release 配置，运行和测试配置分别为 `.tmp/dev/run`、`.tmp/dev/data`。其他已有目录用 `-BuildDir <目录>`，必要时用 `-Configure`，并行度用 `-Jobs 2`。每台电脑使用自己的源码、依赖和构建目录，不复制 CMakeCache、对象文件、PDB 或运行记录。

每台电脑可在忽略的`.tmp/dev/settings.json`保存`python`、`cmake`、`deps_prefix`工具路径，不进入Git、不放凭据；也可首次显式执行`./dev.ps1 Setup -PythonPath <Python3.12+路径> -CMakePath <cmake.exe路径> -DepsPrefix <已安装依赖前缀>`。Setup使用Visual Studio 2022 x64，开启测试和内部运行文件安装，只配置不编译；已有cache会核对源码归属并重新配置，也可恢复未完成的配置。第三方C++依赖使用该电脑已有前缀；CMake若缺少固定Pillow wheel会尝试从官方PyPI文件站下载。依赖和缓存是否可用以本次检查为准。旧[构建存储说明](local-build-storage.md)保留历史配置，不直接照抄路径。

首次构建 Windows `dep_FFMPEG` 需要 MSVC、MSYS2 的 `make` 与 `perl`，x64 还需要 PATH 中的 `nasm`。可用 `ORCA_FFMPEG_MAKE` 指定 MSYS2 的 `usr/bin/make.exe`。依赖从固定的 FFmpeg 7.0.3 源码构建，生成支持 HTTP(S)、MJPEG、RTSP 和 HLS 的共享库。更新已有依赖时，DLL、头文件、导入库须处于同一前缀并重新配置应用，让安装过程带入本次构建的 DLL。

`Test` 必须指定文件名或 glob，复用现有离线测试器的凭据清理与 Python 外网防护；只需要 Python，不要求 CMake cache，不编译、不复制运行环境、不启动 GUI。测试失败或未匹配均失败。此防护不是 OS 沙箱，测试仍须实际隔离提供商。

C++ 逻辑修改增量构建对应 `<suite>_tests`，再按 CTest 标签或名称选择测试，见 [tests/AGENTS.md](../../tests/AGENTS.md)。纯文档检查内容、链接和 diff。检查通过后，只有相关源码、配置、依赖、测试条件变化或新失败证据才重验。

`Run` 增量编译有变化的翻译目录，构建 `OrcaSlicer_app_gui` 及依赖，通过 CMake install 准备完整运行文件，不生成安装包。复用 `.tmp/dev/run` 和独立配置 `.tmp/dev/data`；更新前正常关闭该试用实例，保留其他实例和用户工程。构建期间不要改源码。`Sidecar` 刷新安装清单中的 Python 模块（包括当前语义处理组件）；原生源码、翻译、资源、安装清单、配置或二进制变化时要求先运行 `Run`。安装资源及依赖 DLL 哈希变化也会拒绝快捷刷新。首次完整原生构建较慢，此后复用自己的增量构建。

运行目录被应用或侧车占用时，可先用`Build`完成编译，等使用者正常关闭后再刷新；不终止用户进程。确需另备独立目录时，从同一受检构建安装完整文件，用`dev_runtime.verify_runtime`的独立runtime参数核对源文件/二进制/资源，并执行相同的Python运行环境检查；保留原目录的运行记录。

入口核对构建目录的源码归属，以本地锁防止并发写入，并在构建/安装后核对源码和运行文件。手工构建也须遵守同一目录单写者约定。启动前检查本机 18764 端口；`Build` 和 `-NoLaunch` 不启动实例。端口占用、缺少运行文件和 SDK 访问错误须按原始输出诊断，脚本失败本身不等于平台审批拒绝。

完整日志保存在 `.tmp/dev/logs/<时间>/`，`result.json` 记录步骤、耗时和退出码；正常返回摘要，失败显示相关日志片段。运行身份保存在 `.tmp/dev/runtime-state.json`。`Check` 只证明前置条件，`STARTED` 只证明进程启动，都不代表功能验收通过。

实际验收走真实主窗口及真实服务，不准备独立 mock 服务。离线测试中的 fixture 保留。查看、编辑、导入和恢复复用软件历史中的已有真实资产；新生成沿用明确的输入、接收服务和剩余预算，不能因重试或换电脑重置额度。明确的平台拒绝保留原始理由并走正式复核，不能换脚本或任务执行同一动作。

## Windows 实窗回归用例

团队可用 `$windows-gui-regression` 从[飞书分享链接](../../tests/gui/README.md#使用飞书分享链接)读取本轮用例，按模块和优先级筛选后生成实窗报告。仓库试点用例保存在 JSON 中，`python tests/gui/qa.py validate` 检查引用，`python tests/gui/qa.py export` 生成[用例表](../../tests/gui/CASE_INDEX.md)。[实窗入口](../../tests/gui/README.md#一键实窗和夜跑)说明样本准备、`qa.py run` 和仓库用例夜跑。

## 两台电脑使用同一套规则

先保存另一台电脑的未提交工作，再拉取包含本次改动的分支。PR 合入前需拉取 PR 分支；合入后按[团队 SOP](team-integration-sop.md)同步集成。不要用 reset/clean 覆盖本机未完成工作。

项目级 Skill 随 Git 一起同步：

- [code](../../.agents/skills/code/SKILL.md)：日常实现和相关验证。
- 聊到代码修改和提交 AI 辅助代码时，用仓库技能留存原话并核对实际改动。[ai-commit-report](../../.agents/skills/ai-commit-report/SKILL.md) · [本机启用与补核对](../../.agents/skills/ai-commit-report/references/workflow.md)
- [planning-with-files-zh](../../.agents/skills/planning-with-files-zh/SKILL.md)：跨阶段、需恢复上下文的复杂任务；小改不触发。
- [model-generation-evaluation](../../.agents/skills/model-generation-evaluation/SKILL.md)：已有模型或冻结批次的质量评估。

同名个人 Skill 不叠加使用，优先本项目版本。同步 Skill 不会同步聊天、未提交任务进度、密钥、模型配置、插件安装状态或编译缓存；需要交接的非敏感任务记录应单独纳入明确提交范围。个人 Skill 的删除、Ponytail 卸载等需在每台电脑分别处理，不通过仓库脚本修改用户目录。

独立验收按[交接流程](validation-handoff.md)执行；内部打包使用 `release/build_internal.ps1 -SourceManifest <manifest.json>`，远程提交按团队 SOP。只有明确要求这些动作时才执行。

## 每轮只解决一个可见问题

从[当前状态](../../docs/coordination/current-development.md)恢复上下文，指定当前用例、预期效果和相关验证范围；几何/颜色变化再选固定样本。默认单Agent，模型与推理档位沿用用户/客户端设置，项目说明不指定固定模型或自动切换档位。

完成当前已授权用例及必要的稳定性收尾。需要探索时先形成可判断的结果，再按已明确的方向完成实现；导入、保存、撤销、切片变化验证对应行为。额外代理仅在用户明确要求或适用规则明确授权时使用，仍不同时写同一构建目录或操作同一窗口。固定样本与对照资产由本任务记录指定，不把历史批次写成所有任务的默认要求；只在需要的阶段冻结快照。

每次运行的`result.json`自动记录步骤耗时和退出码。当前状态只保留焦点、返回点、缺口与证据入口；完整进度维护于主计划当前项，旧记录按索引读取。本地提交、推送或PR沿用用户明确授权，测试通过或阶段完成本身不触发Git提交。

## PR前同步文档

按[文档同步机制](documentation-sync.md)判断使用方式、业务状态、架构边界或开发命令是否改变，在同一PR更新相关维护文档。`python scripts/check_documentation_sync.py --base HEAD --worktree`列出候选与已变更文档；实际PR需填写模板中的文档同步段落，CI核对声明与Git差异。仅更新主计划、短状态或历史记录不代替使用/接口/架构说明。

## 已有 3D 模型离线回归（B.1）

`python scripts/run_beauty_model_regression.py --manifest <私有清单.json> --executable <slic3rutils_tests.exe> --output <全新结果目录>`。清单格式见脚本说明；仅支持 GLB 与自包含顶点色 OBJ，模型路径和真实资产留在忽略目录。记录程序指纹，不自动认证源码版本；固定色板来自原生 BeautyTargetModelProbe，清单条件是证据说明而非修改算法参数。失败、缺报告、哈希不符均非通过，已有目录不覆盖。

脚本回归：`python -m unittest discover -s scripts -p test_beauty_model_regression.py -v`。真实模型结果只证明两条配色路径一致，不证明未见泛化、视觉或实物颜色；任务状态只更新主计划 B.1。

性能基线在同一命令追加 `--repeats 5 --timeout 300`：每个模型独立进程内运行首轮、一次预热、五次热运行，汇总十个原生阶段的中位数和范围，并检查输出签名稳定。先增量构建当前探针；旧测试程序缺少测量报告会失败。输入哈希/复制会预热文件缓存，首轮不叫磁盘冷启动；JSON 往返不含磁盘保存，Windows 峰值工作集覆盖整个测试进程及验证开销，不是单阶段内存。程序/输入指纹和机器条件写入结果，其他平台未取得内存则记为空。

加载优化的同机对照还应比较探针 `loaded_mesh_colors_sha256`（顶点、面和逐顶点 RGBA 的有序字节签名）与最终 `output_sha256`，不能仅凭量化后槽位相同判定原色无变化；字节签名限定同平台/工具链，峰值包含计时外的签名验证内存。

质量诊断在模型回归命令追加 `--quality`（不能同时使用 `--repeats`），生成绑定输入哈希的原生几何/面均色/工作台无识别回退配色数组；不是性能探针的 180 区效果。然后运行 `python scripts/beauty_color_quality.py --manifest <quality/manifest.json> --output <新目录>`，可选 `--renderer-module <与仓库一致的 local_semantic_render.py 副本>`；渲染使用保留的可移植离线实现，旧 raster DLL 加载已退役。生成固定四视图、面积加权 CIEDE2000 和逐面最近色下界；目标/人工修正及语义标注缺失保留为空，不输出合格判定。测试：`python -m unittest discover -s scripts -p 'test_beauty*.py' -v`。依赖现有 NumPy/Pillow，模型/渲染副本留忽略目录，勿上传私人资产。

同条件分阶段定位可追加 `--quality --quality-stages`：导出 `01-create28`、`02-regularize`、`03-smooth`，每步使用相同配色，并断言末步与工作台回退完整状态一致；`04-ablation-no-regularize` 仅为跳过边界整理、保留初始预算/平滑/配色的测试对照，不是生产开关。各目录的 `manifest.json` 复用同一质量评估命令；另有带哈希的 `components.u32` / `topology.json` 记录表面邻接连通分量。测试访问仅限测试翻译单元，不改变生产头文件可见性。

测试保色候选也随 `--quality-stages` 导出：`05-guard-regularize` 为局部保色后/平滑前，`06-guard-smooth` 为最终候选；`guard.json` 区分撤回、保留与未恢复风险面。用 `BeautyColorGuard` 标签验证候选拓扑/取消行为，现有 `BeautyPuzzle` 均色锯齿用例验证规整保留；这些测试路径不进入生产。未恢复计数包含搜索/迭代预算限制，单次计时不能代替配对性能验收。

`--quality-stages` 的 `07-joint-palette` 为固定色板自动路径的原生联合约束候选；`joint.json` 报告变色区与“所有面不退化”无单色可行解的区域。Python `beauty_color_quality.constrain_region_palette` 是独立对照实现，输入为现有 CIEDE2000 距离、面积、前后区域与色板列索引；不代表人工锁色/换材策略，也不将不可行区域面积当作实际退化面积。
