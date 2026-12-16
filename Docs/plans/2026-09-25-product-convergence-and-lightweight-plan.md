<a id="ios-sdk101-20261216"></a>

# IOS-SDK101｜iOS SDK 1.0.1 与应用接入

用户于 2026-12-16 明确授权实施，承接此前只分析范围：iOS 至少达到 Android SDK 1.0.1
的模型与切片能力，完善正式构建、打包后替换、真实加载字节身份检查、参数写入及材料计划。
原 Android 制品、批准及默认构建选项不变。应用的授权、任务恢复与页面适配由移动应用继续负责。

负责会话：当前 iOS SDK 会话；两个仓库分支均为 `codex/ios-sdk-101-20261216`。
隔离工作树位于本机 `.codex/worktrees/ios-sdk101-20261216/{OrcaSlicer,orca-mobile}`。
来源基线：源码 `1c0a7b31e6552d19e592569186a29e2a2cc1105a`；移动端
`5d1b02f9bed66eea94f6563f4d1be22a1fd81540`；已通过 API 精确导入并合入 main
`b1d66a8e1cfe83a8d44bd4e212b6c1991f7cb969`，保留新增耗材库功能，merge `eb7cb564`。
原工作区已有的 20 个源码文件和 12 个移动端文件已在仓外备份并保留。

状态：正式 `ios-sdk` 入口启用完整 Model/Slicing profile，来源
`6688671389a5301a185fc9455f4dac7fd6eec65f` / tree `4d4a4c830bc05640860b49d271f85202e151a1b0`；
arm64 真机/模拟器正式构建与重复构建通过，四 raw SHA 全部一致，构建后重新核对 pins 与 clean 来源。
NLopt 内部链接安全物化；上游 configure 可写副本与 OpenCV 下载缓存均在仓外。
移动端已替换 1.0.1 候选，精确清单与真实 Mach-O 校验通过，只有 Debug 允许未批准候选，
Release/Profile 拒绝；独立批准不复用 Android。Generic iOS 无签名 Debug 测试构建通过。
最终身份的 Model 严格检查 39、修复 30、状态/制造色回归通过；应用原 12 项及新增真实身份/
3MF v1/v2/参数事务恢复/只读检查/本地方案 3 项通过，Duo/iPad 各 3 项 SDK 测试通过；Flutter 30 项通过。
iPhone/iPad 真实页面入口竖屏及左右横屏测试通过；Duo 横屏窗口尺寸断言失败，未放宽断言，原因待验。
实物 iPad 独立测试应用签名失败（账号/App Groups provisioning/team），未覆盖原设备应用。
完整有模型 GUI、实物打印、独立 iOS runtime review/QA 尚未完成，不宣称生产资格。
编译/测试证据在仓外 `/Users/feitiandasheng/.codex/backups/ios-sdk101-20261216/`。
Android Model 旧发行源码 `eead19a4` 暂无法取得，不能声称其与当前 Model 源码完全相同。
原工作区后续审计有三文件与初始备份不同，归属待核实，本任务未覆盖它们。
Android 原 Device lock LF/CRLF 摘要不一致使总交付/安装器检查失败；Source 原 root CMake
差异 +214/-33 超 +210 架构预算；均保留为既有问题，不更改原批准/锁或降低门槛。

范围：`ios-sdk` 构建入口，SDK 的 Apple 便携适配和现有提取器精确 hash；移动端
打包器、框架与 Pod 版本、Swift 加载器和工程任务状态、Flutter 材料计划与参数消费者。
SDK 源码不接管 GUI/供应商状态，不增加日志系统。依赖下载、raw、生成树、缓存和日志不入交付。

验收：真机与模拟器构建；模型导入/严格检查/修复/编辑/颜色/纹理；3MF 与 GLB
材料映射；参数写入；切片/导出/取消/重试/过期/恢复；iPhone、iPhone Duo、iPad
横竖屏完整流程。真机运行和实物打印未测时必须保留待验，不用 Android 或模拟器记录代替。
仅提交本任务，默认草稿 PR，源码 PR 指向 `codex/team/integration`，移动 PR 指向 main；不合并。

下一步：分别提交源码及移动端草稿 PR，固定版本后独立只读审查，意见交开发者逐项决定。
后续补齐真机签名、Duo 横屏归因及完整 GUI/打印验收，再按新 runtime 身份独立批准。
维护文档入口为 [iOS 构建说明](../../ios-sdk/README.md)，移动端 `ios/OrcaMobileSDK/validation-1.0.1.md`
保存精确受测身份、结果、失败及回退边界。

---

<a id="external-3mf-six-head-filaments-20261214"></a>

# 外部 3MF 同步 Honor Forge 六头耗材草稿

在 `task/workbench-ai-color-mixing` 当前校验基线上实施。工作台读取归档文件的原色和材料类型，匹配本机耗材预设。六色及以下保留实体原色，超过六色从源色选六个底色，剩余色生成原生叠色。预览和原生按盘追加共用明确的源槽绑定，以当前打印机、工艺和支撑设定为准。

验收包括新开和旧历史、模型用色统计、多盘涂色、占用、容量、回滚与 3MF 重开。用 Windows 隔离运行树检查显示和交接，用 Honor Forge 生成的 G-code 确认实体喷头调用。

代码已接入工作台。未匹配的源材料可以选择本机兼容材料后重新准备草稿。切片盘和支撑仍引用的耗材受保护，槽位不足时提示处理占用。预览显示叠色估算和实体耗材比例。

Windows Release 已构建。定向 CTest 75/75 通过，包含 Honor Forge 六实体头及虚拟叠色组件的 G-code 验证。共享配方及外部模型测试 61/61 通过，1、5、6、7 色样本归档和解码均通过。当前工具策略拦截自动启动，实窗应用、双盘交接和保存重开待用隔离实例验收。[验证记录](D:/TEST/artifacts/external-3mf-six-head-filaments-20261214/evidence/verification.md)

---

<a id="workbench-sync-mainline-20261214"></a>

# 工作台验证分支同步团队主线

在 `task/workbench-ai-color-mixing@e94f177188` 依次合入团队主线 `c233670002` 和 `79691f61a3`。后一批包含 PR #119 的 YOYOClaw 桌面授权与会话恢复。色卡详情沿用浮窗分批准备与复用，锁色沿用主线区域更新。切片统计使用当前工程修订判断匹配，导入取消同时释放加载状态和待提交的切片交接记录。验证版产品版本为 `1.0.0.7`。

[合并与验证记录](/D:/TEST/artifacts/workbench-sync-mainline-20261214/evidence/verification.md)

<a id="pr120-review-fixes"></a>

## PR #120 独立审查复核

- PR120-001。启动和故障排查清理共用原生日志文件识别与保留逻辑。自定义目录里的归档、崩溃报告、辅助日志及链接保留在原处。
- PR120-002。主窗恢复仍等待当前尺寸和 DPI 的有效帧。若渲染或布局迟迟未就绪，3 秒后释放遮罩和等待该帧的观察者。
- PR120-003。美颜收到当前画布的首帧失败回调时，撤下遮罩并注销观察者。未编辑的美颜会话通过现有返回路径回到总览，可重新打开。已有修改交给用户通过返回流程处理。

本轮按隔离日志目录、持续等帧、失效帧和美颜回退验证。现场合盖唤醒与隔夜场景沿原问题实测。

---

<a id="honor-forge-1-0-0-7-validation"></a>

# Honor Forge Studio 1.0.0.7 本地验证

在 `task/workbench-ai-color-mixing@315d16bfac` 合入 `task/upstream-backport-followups-20261205@2d716d8372` 和该工作树的未提交改动，包括工作台浮窗的两个新源码文件。保留当前侧日志目录和写入故障恢复。产品版本由 `config/product.json` 的构建号生成。

验收使用对应版本的 Windows Release、独立配置和样本，覆盖启动、页面切换、工作台浮窗、日志目录及显示版本。记录运行文件校验和测试结果。 [验证记录](D:/TEST/artifacts/honor-forge-1-0-0-7-validation/evidence/verification.md)

---

<a id="honor-forge-107-layout-regression-20261214"></a>

### 安装版工作台空白与智能切片画布回归（2026-12-14）

`WIN-INSTALLER-1.0.0.7` 子项。当前诊断会话在 `codex/team/integration@e3a59593c1` 核对安装版，EXE/DLL 与转测包提取件的 SHA-256 一致。归因已记录，待修复。范围为 `RedesignShell` 工作台和切片导航、工作台宿主与 `Plater` 的首次显示布局。

两个现象均复现于 Windows 已安装主窗口和独立配置。首次点击工作台后约 25 秒仍仅见背景，切片后重新进入可见工作台。首次进入智能切片时，打印板和方向轴停在偏上的区域。切到 Orca 原生切片再切回后，智能切片恢复全高。隔离日志 `debug_Mon_Dec_14_22_59_25_40760.log.0` 的 9543–9551、9574–9640 行记录两路首次导航均 `layout-reused`，并在约 213/232 ms 提交。现场日志在截图之前已完成原生 GL 初始化。

引入提交为 `d1f92ade23`（2026-12-11，优化常驻页面切换与 Windows 主窗恢复），2026-12-14 由 PR #120 的 `d711fe8e92` 进入团队主线。根页面缓存只覆盖边界和 DPI。首次显示时工作台内容随后才切为可见，但路由跳过父容器布局。切片的 `Plater` 显示后也因 `layout_prepared=false` 跳过嵌套布局。切换切片模式调用完整布局，现场路径因此恢复。提交归因依据父提交 diff、合入路径和安装版实窗，未做父提交二进制 A/B。

验收覆盖已有布局缓存时的冷启动首次进入、空工程、有模型、智能↔原生往返和窗口尺寸／DPI 变化。 [工作台复现](../../.tmp/dev/evidence/honor-forge-107-layout-regression-20261214/01-workbench-blank.jpg) · [首次智能切片](../../.tmp/dev/evidence/honor-forge-107-layout-regression-20261214/02-first-smart-slice.jpg) · [切回后](../../.tmp/dev/evidence/honor-forge-107-layout-regression-20261214/04-smart-after-native.jpg)

最小修改评估。`RedesignShell` 管页面路由和外层布局，工作台宿主管工作台控件可见性，`Plater` 管原生视口。普通工作台入口在 `present_existing_workbench()` 打开内容后补工作台页的局部 `Layout()`。切片入口在 `Plater` 由隐藏转为可见时执行既有原生子树排版，无论外层缓存是否命中。用冷启动、空盘及有模型、切片预览和打印返回、导入／历史恢复及最大化／跨屏 DPI 验证。工作台风险低，切片风险低至中，主要检查重复布局、焦点、首帧的尺寸和相机位置。方案已评估，产品代码待修改。

同提交追加复核。`d1f92ade23` 把预览首帧等待期间的离页从立即取消改成排队。慢预览时，最后一次导航要等首帧或现有约 15 秒超时，最小化会暂停计时。源码确认行为变化，慢场景待实窗验证，单列验证。任务栏恢复遇到控件／DPI 未就绪时缺硬超时，由 `e1c8923a44` 增加三秒退出遮罩，同一安装包已包含。美颜首帧失败遮罩在 `e94f177188` 的安装包祖先链上可见，`d1f92ade23` 无该回调，亦由 `e1c8923a44` 处理。两个历史栏同时刷新和保留卡片，长历史下的 UI 与内存开销待实测。

紧急出包方案评估。用 `git merge-tree --write-tree --name-only --no-messages --merge-base=d1f92ade23 e3a59593c1 d1f92ade23^` 模拟整笔撤销，冲突 10 个文件，其中 7 个是生产源码、1 个是测试、2 个是文档。涉及工作台、智能切片、页面导航和 Windows 恢复，也与 `e1c8923a44` 的三秒遮罩兜底重叠。建议沿当前基线补两个首次显示布局，再用新 Windows 候选核对已复现路径及任务栏恢复。现阶段为方案评估。

实窗追加验证。1.0.0.7 安装版使用独立配置和 20 mm 方块 STL 副本。有效切片预览返回工作台后最大化，从侧栏重进切片。日志先记录预览 staged，随后记录「AI 创作」点击反馈，168 ms 后有效首帧才到，点击约 240 ms 后才显示目标页。确认离页排队。达到 15 秒的预览等待尚未复现，大刀路工程未进入有效预览。两次最小化后通过 Windows 窗口激活恢复，切片预览和有模型的工作台分别在 241 ms、289 ms 撤罩，均经有效 GL 帧路径。三秒兜底及真实任务栏点击／跨屏情形仍缺实窗覆盖。发包修复建议纳入两处首次显示布局与预览离页取消展示等待。恢复遮罩作为复验项。 [实窗报告](../../.tmp/dev/evidence/honor-forge-107-preview-restore-20261214/index.html)

<a id="honor-forge-107-layout-fix-design-20261215"></a>

#### 开发方案与测试用例（2026-12-15，待审批）

基线为 `codex/team/integration@e3a59593c1` 和对应的 `1.0.0.7` 安装版。实施归属当前回归会话。审批范围包括两处首次布局和切片预览主动离页。窗口恢复在安装版实测分别于 241 ms、289 ms 收到有效帧并撤罩，列入发包复验。核心落点为 `RedesignModelWorkflow.cpp` 的工作台与切片入口、`RedesignShell.cpp` 的侧栏导航及 `RedesignWorkbenchPresentation.cpp` 的页面过渡衔接。测试落点为现有 UI 状态及 Windows 实窗套件。[基线实窗报告](../../.tmp/dev/evidence/honor-forge-107-preview-restore-20261214/index.html)

**首次进入工作台。** `RedesignShell` 持有工作台页和页面几何，工作台宿主持有内层控件。普通侧栏导航先记目标工作台页的可见状态，保留外层预排版。`show_model_view()` 调用 `present_existing_workbench()` 显示已挂载内容后，在首次或从隐藏页进入时对 `m_workbench_page` 做一次局部 `Layout()`。沿现有显示调度更新视口及叠层，并在此之后完成目标页的呈现。用空历史和有历史两种配置验首次显示，兼顾历史打开及本地导入到工作台的专项首帧流程。风险低，主要观察首帧闪烁、焦点与历史滚动位置。[工作台入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1295)

**切片页首次显示。** 外层缓存覆盖边界和 DPI。`refresh_workflow_layout()` 以原 `Plater` 的隐藏→显示作为补布局条件，即使 `prepare_workspace_page()` 命中缓存。先应用页面可见性、原生子视图和侧栏状态，再按当前容器尺寸布局切片页、画布宿主及 `Plater`，按最终尺寸定位叠层。已有尺寸变化和打印画布归还继续使用各自的布局入口。`Plater` 管原生画布和相机，目标是画布填满宿主，复用 Orca 的相机适配。风险低至中，重点检查 3D/预览子视图切换、智能/原生参数区、打印往返、尺寸和 DPI 变化。[切片布局](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1565)

**用户主动离开切片预览。** 在现有侧栏导航入口传递明确的用户离页意图。通过既有导航和模态检查后，目标是其他工作区且当前活动 token 属于切片预览时，优先取消该次预览呈现。复用 `cancel_preview_presentation()`，停止 timer，终结该 token 与首帧门槛，收起预览遮罩。用户导航优先于该预览等待期间的旧排队请求。随即用现有路由进入目标页，选中状态与焦点跟随提交。等待期间再次点「切片」继续当前等待。历史打开、导入交接以及自动回调各用现有过渡策略。`Plater` 持有 G-code 结果，导航只终结展示等待。风险中等，重点查晚到帧、旧超时提示、连续点击竞态和错误路由。[过渡取消入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1368) · [过渡完成和队列](../../src/slic3r/GUI/Redesign/RedesignWorkbenchPresentation.cpp#L101)

**返回切片。** 由当前盘和有效结果校验决定返回目标。相同且仍有效的结果恢复预览，几何与 DPI 符合现有条件时复用已有帧，尺寸或 DPI 改变时以新的 token 请求当前尺寸的有效帧。结果失效或换到空盘时进入切片准备视图，打印、导出资格按当前盘和当前结果重算。记录 `plate_id`、`result_id`、画布尺寸与 DPI、切片任务启动次数，核对有效结果复用。主动离页前后的合法导出可采用相同目标的刀路和层数核对。使用 `ORCASLICER_UI_LATENCY_TRACE=1` 取点击、预览等待、取消、首帧、撤罩及目标页时间线。若需要补充原因日志，沿用该诊断开关。[返回切片入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1191)

**最小化和任务栏恢复。** 保留 `e1c8923a44` 的有效帧与约三秒遮罩兜底。最小化时预览等待按已有可见时间预算暂停。恢复同一页时先校验布局，再确认该 token 在当前尺寸及 DPI 的新首帧。任务栏恢复遮罩以现有 `layout-ready`、`viewport-frame`、`revealed` 或 `cover-timeout` 日志验收。Windows 主线程可处理消息且恢复计时器继续运行是三秒规则的适用条件。实窗强制故障路径需要可控地让有效帧或布局未就绪，受控条件缺失时记录为待覆盖。[恢复判定](../../src/slic3r/GUI/Redesign/RedesignRestorePresentation.hpp#L10)

##### 监督实窗用例

使用独立配置和匹配的 Windows Release EXE、DLL、资源及 sidecar。固定两份样本。样本 A 为上轮 20 mm 方块 STL 副本，正常通过工作台交接和本地切片。样本 B 为已核验的双盘工程副本，两盘物体或刀路可区分，另保留可切到的空盘或未切盘。每条保存前置动作、截图、日志及样本 SHA-256。先复用 `WORKSPACE-SLICE-NAV-DPI`、`WORKSPACE-SLICE-PRINT-EXPORT` 及 `WB-HISTORY-HANDOFF` 的匹配步骤。下表是审批用的补充场景，实施时登记进现有 GUI 用例体系。

| 编号 | 优先级 | 前置与操作 | 通过条件 |
|---|---|---|---|
| HF107-01 | P0 | 干净配置冷启。首页可操作后等待页面空闲预排版，再首次点击「工作台」。有一条本地历史的配置另跑一次。 | 首次点击即可显示工作台参数、视口及历史容器，空历史显示可操作的空状态。历史配置的记录可见、可选。截图附首路由提交日志。 |
| HF107-02 | P0 | 冷启空工程，直接点击「切片」，默认智能模式。另跑样本 A 经工作台「去切片」进入智能模式。 | 右侧实际画布与宿主的客户端范围对应。打印板、坐标轴和工具栏按宿主尺寸定位。有模型时可旋转，空盘时切片按钮按规则禁用。 |
| HF107-03 | P0 | 样本 A 在智能→原生→智能间切换，再经工作台往返切片。改变窗口大小后再操作一次。 | 每一步画布范围正确。对应参数面板可用，回到原位置后保持正确焦点。样本、打印盘及切片模式符合进入路径。 |
| HF107-04 | P0 | 样本 A 得到有效 G-code，切到工作台并最大化，再进切片。日志报 `staged` 后、首帧前点「AI 创作」。再用「工作台」作为目标重跑。 | 日志证明点击发生于等待期。目标路由由该点击提交，次序独立于旧 token 取得首帧。遮罩撤除，选中指示正确，切片任务启动计数在离页动作前后相同。 |
| HF107-05 | P0 | 在 HF107-04 离页后从侧栏返回切片，分别在相同尺寸和改变尺寸后验证。 | 同一 `plate_id/result_id` 的刀路、层数和当前盘统计一致。尺寸变化时，新 token 用对应画布的新帧完成。离页至返回的切片任务启动增量为 0。打印和当前盘 G-code 导出资格恢复。 |
| HF107-06 | P0 | 样本 B 成功切片后切换到空盘或未切盘。另跑一次修改当前盘摆放使原结果失效。离页再返回。 | 当前盘进入切片准备视图，预览、打印及 G-code 导出资格与该盘结果一致。回到仍有效的另一盘时可校验该盘身份及刀路。 |
| HF107-07 | P0 | 切片预览可见时最小化，从 Windows 任务栏图标恢复。对工作台有模型的状态重跑。 | 两处都看到模型或刀路和可操作控件。恢复日志中当代帧和撤罩顺序正确，切片预览保留相同盘及结果身份。 |
| HF107-08 | P0 | 在匹配的有效预览点击「去打印」，确认页返回切片。另执行工作台导入或历史恢复一次。 | 打印确认往返后返回同一有效预览。导入或历史打开达到既有有效首帧和项目提交条件。使用本地副本验证页面及文件资格。 |
| HF107-09 | P1 | 在 `staged` 后再次点「切片」。另跑快速点两个不同侧栏目标，观察旧首帧或旧超时回调晚到。 | 相同页点击延续同一次等待。不同页连续点击后最终页匹配最后一次有效选择。旧 token 对最终页、遮罩和提示的影响次数为 0。 |
| HF107-10 | P1 | 预览等待中最小化。观察超过 15 秒后从任务栏恢复。同一设备做普通窗口、最大化和可取得的异 DPI 屏幕组合。 | 最小化不计入 15 秒可见等待预算。恢复后以当前尺寸及 DPI 的帧结束展示等待，或运行当前剩余预算的超时和重试。滚动、遮罩边界、焦点均可操作。 |
| HF107-11 | P1 | 受控的恢复环境持续缺少布局、控件或当前 GL 帧。记录从恢复遮罩开始的时间和日志。 | 主窗可处理消息时按三秒规则出现 `cover-timeout` 并撤罩，常规恢复能继续操作。缺少可控条件时保留阻塞原因及同构逻辑测试证据。 |

##### 自动回归与交付顺序

1. 复用 `test_ui_redesign.cpp` 中的 token、队列、有效结果复用和 15 秒计时测试。补上侧栏异页优先取消、同页保持等待、旧 token 完成及超时到达的断言。保护历史及导入队列，覆盖取消期间保留有效结果以及失效结果进入准备视图。若几何判断抽成现有纯策略的分支，则定向覆盖外层缓存命中但子树刚显示。布局大小与绘制时序由实窗用例验证。
2. 运行 `test_redesign_restore_capture.cpp` 现有覆盖。包括有效帧揭示、一秒局部遮罩、三秒超时和旧帧代际校验。使用测试时钟验证超时分支。GUI 捕获要求记录点击和 staged 的先后，错过时间窗时重新取证或登记为阻塞。
3. 审批后按工作台、切片布局、离页顺序拆小改动并复核 diff。使用既有 `./dev.ps1 Build` 做 Windows Release 增量构建，执行定向 CTest。用同一候选先跑 P0，再覆盖可执行的 P1。准备新候选安装包时用已构建产物并核对源码及产物身份，用安装后的同版本回跑 HF107-01、02、04、05、07。P0 的失败或阻塞在发包前列明并处理，P1 缺硬件或复现条件时保留证据缺口。结果按编译、自动测试和实窗分别记录。

2026-12-15 已审批并实施。工作台与切片入口补局部布局，显式侧栏离页取消当前预览展示等待。首轮实窗发现同尺寸返回时有效数据可复用，而原画布仍空白。最终候选让重新显示的原生预览提交一帧，结果身份和视角继续走现有复用条件。Windows Release 构建及 29 项定向 CTest 通过。实窗确认两次主动离页，返回同一 100 层刀路且只有一次正式开切。实测 Windows 窗口激活恢复后 339/298 ms 撤罩。双盘已覆盖未切盘离页返回及导出置灰，待补摆放失效、任务栏图标点击、跨屏及超时场景。11 条监督 GUI 用例已登记。候选安装包按本节验收条件核对。 [实窗报告](../../.tmp/dev/evidence/honor-forge-107-layout-fix-20261215/index.html)

内部候选 `20261215-e3a59593c1-layout-fix` 已构建。快照 `cf86ca3d1ba4ddbf02840030a1200ffd607b24912b9fa35e3e906c42618806db`，安装包抽取的 EXE/DLL 与实窗运行树同哈希。包内集成门禁、59 项 Python guardrail、75 项模型呈现、259 项智能切片及安装包完整性检查通过。最终运行树复验了空历史及有历史的工作台首次显示。11 条监督用例中 6 条完成，其余 5 条有部分结果或缺触发条件，以报告各项为准。安装到现场系统后的复验、任务栏真实点击、双盘摆放失效及跨屏与超时场景仍待覆盖。 [候选安装包](../../.tmp/h7r/Honor_Forge_Studio_Internal_1.0.0.7_20261215-e3a59593c1-layout-fix_x64.exe) · [便携候选](../../.tmp/h7r/Honor_Forge_Studio_Internal_1.0.0.7_20261215-e3a59593c1-layout-fix_x64_portable.zip) · [打包清单](../../.tmp/h7r/Honor_Forge_Studio_Internal_1.0.0.7_20261215-e3a59593c1-layout-fix_x64.exe.manifest.json)

<a id="honor-forge-diagnostic-log-directory"></a>

# Honor Forge 诊断日志目录与写入保护

基于 `task/workbench-ai-color-mixing@315d16bfac` 的本地改动。设置 → 开发者 → 更改日志目录保存上级目录，重启后写入其下的 `Honor Forge Studio Logs`。启动环境变量 `ORCASLICER_LOG_ROOT` 优先于保存项。自定义目录不可写时使用默认目录，日志导出读取生效目录。

原生日志打开、写入或轮转失败时暂停磁盘写入，30 秒后随下一条日志重试。Windows Release 整机构建、7 项隔离实窗、设置保存重启、10 项导出、5 项原生故障及 15 项侧车回归通过。12 月 13 日隔夜异常待原机定位。 [验证记录](D:/TEST/artifacts/honor-forge-diagnostic-log-directory/evidence/verification.md)

---

# 源材料支撑执行域（2026-12-11）

PR114-001／R114-V1-SUPPORT-001为同一兼容问题，本次fix1保v1原direct support目的及原materialId+1双selector；PR114-002 fix1统一严格JSON整数1/2版本，浮点2.0亦拒，缺字段ordinary不提升source，prepare仍显式版本。R114-MERGE-001通过正式merge57ee（8656ab1）保双方有效源任务与GUI事项。14真实Native选项/路由、155契约、296原域、51回读主机检查通过；完整配置helper仅TU编译通过，host完整链接仍缺原38符号未执行，不替代SDK制造。新合成public v1/reordered/tool5与版本边界输入待最终新source review→host QA→实际SDK构建/派生/审批→公开CABI验证。旧82e已有145/6slice及原九库61f批准仅适用82e，不借给本次新源码；用户原件/正式App/组合SDK未验，旧失败与001～003历史保留。

R-SDK-SOURCE-READBACK-DOMAIN-003初反馈round0→fix1：实际r4第10调用slice报SOURCE_PLAN_ACTUAL_TOOL_UNBOUND，源码证明Native统计/move已逻辑域，engine两次消费却又按physical tool逆映。修复由统一生产helper在原域保留ID并核direct/Print physical closure/唯一实体绑定/CoreRouting，不改工具期望、Native温度映射或G-code物理T。task-20261211-source-support-execution-palette同worktree；原001/002关闭和d67旧制品审批仅限原字节保留，新提交需独立review/QA、新source增量构建身份与shipping审批后再隔离目标运行。r4没有offending ID观测，7/tool5只作为源码反例，不冒真实新slice/usage通过。

R-SDK-SUPPORT-INHERIT-002 round1补桌面body/interface独立current：v2显式两字段对象内null映射Native0，direct0映射Native1，extras不接受缺整体对象。保001原域保护与全部实体/叠色；plan/config/指纹和actual evidence均绑定routes。主机helper、Native选项/装配编译、完整链接/SDK/runtime分别验；源码修后重新独立review→QA再构建，不以子集自测冒完成。

用户实际失败MATERIAL_ROUTE_OUT_OF_RANGE与“参考桌面端，实体槽位与叠色逻辑”由关联task-20261211-source-support-execution-palette处理。保原五逻辑与paint，确认库存六实体与两虚拟混色各保身份；显式v2执行域及supportRoutes闭合预设/温度/flush/恢复/usage/ORCAPV，禁止按物理tool猜逻辑ID。[契约](../../docs/mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md)。生产函数主机测试与TU、完整新SDK编译、真实C ABI切片、用户原件真机分别验证；Mobile配套与新runtime审批由父流协调，旧失败历史不清零。

同R-SDK-SOURCE-SELECTOR-DOMAIN-001初次检视round0后，round1补统一九selector全作用域与真实MMU paint原材料域检查；仅全局支撑允许显式v2替换，descriptor只提示待确认不授制造许可。主机边界/编译与完整runtime继续分列，待原review复检后才QA/build。
---

<a id="windows-648202-restore-paint"></a>

# 648202｜Windows 恢复绘制

在 `task/workbench-ai-color-mixing@8e009e977d` 实施。Windows 子类注册持有恢复绘制状态，窗口销毁时释放该状态。`WM_PAINT` 转发返回后，先确认仍是原控件和原注册，再清理像素缓存并更新 OpenGL 上下文。

原生窗口回归在转发期间销毁控件。修复前回调仍清空退役缓存，修复后恢复绘制 10 项定向回归和 Windows Release 构建通过。完整生命周期套件受基线页面协调器接口不匹配阻塞。 [修复前](D:/TEST/artifacts/windows-648202-restore-paint/evidence/baseline-restore-capture.log) · [修复后](D:/TEST/artifacts/windows-648202-restore-paint/evidence/fixed-restore-capture.log) · [构建结果](../../.tmp/dev/logs/20261211-180107-430/result.json)

问题单待用同构建符号定位 V1.0.5 崩溃，并在原测试机的切片准备和刀路预览页分别复测合盖唤醒。

<a id="sdk-source-dependency-boundary-20261211"></a>

# SDK 源码供给边界（2026-12-11）

用户明确桌面仅 SDK 源码及正常构建入口，移动仅运行制品，不随交付构建依赖和过程文件。关联独立任务 task-20261211-sdk-source-dependency-boundary，精确基准 d0318a613eda2e800767af6ade54465e4ad12e2c。外部官方固定 Git/逐文件 SHA 与本地六文件补丁保持原输入身份，Windows 预置库及构建工具按需外置；源码只保配方、固定声明、补丁及必要许可证。[正常构建说明](../sdk-source-delivery.md)。

PR112 本轮按用户要求正常合入最新目标 `ac75460b00859eff325f40700619a220db06890a`，合并 `9ced6ddfc57f` 保留双方计划及业务改动。审查条目 `PR112-001/002/003` 分别接通自动 CI/Flatpak 外部输入、两 CAD 容器当前 scripts 及源码 ZIP 的 Git 可执行位；Windows ARM64 只消费原固定架构输入，不再覆盖成未固定的 MSYS2 DLL。主机定向行为回归、真实锁准备和归档隔离校验证据留在任务制品；真实平台 CI、Unix 解压直接执行和合并后对应 SDK 编译须另记。旧 `c4a7` 完整构建不代表新组合。SDK 算法与移动运行制品不因这些接线修复而主动改动，远端业务差异按原提交保留。

实际范围和状态以任务控制面为准。源码冻结后独立 review → QA，完整 Slicing 和受影响桌面平台编译分别列证据；不得以旧版源码实际编译或少量目标冒全平台通过。原制造/C ABI、原 SDK 工作区和所有已交付移动字节保持。

---

<a id="source-plan-config-replay-20261210"></a>

# 源计划完整有效配置恢复（2026-12-10）

用户2778诊断显示真实Native工程config与plan失配；原3MF source-only字段前8键与诊断精确吻合。关联任务task-20261210-source-plan-config-replay在独立2280241a基准修复producer完整快照与consumer原profile merge不闭合：执行域用实际具体ConfigOption恢复完整序列化，再由原source/recipe/geometry/显式override独立重算校验plan与完整config，不能删字段或重写读回。普通导入/局部更新语义保持；[协议](../mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md#complete-effective-configuration-replay)同步。

主机实际类型/TU验证、完整Native运行、正式ARM64制品与原件G-code分层记录；源码冻结后独立review与QA再正式组包摄入。没有模拟器或自动设备操作。原失败/仲裁历史保留，任务控制面为唯一进度源。

---

<a id="source-model-slicing-sdk-20261208"></a>

# 源3MF混色与GLB普通切片（2026-12-08）

用户要求参考桌面机制使两个原3MF/GLB正常切片。新关联任务task-20261208-source-model-slicing-sdk基于移动批准b1 SDK独立现场，保原3MF五逻辑/三实体+两mixed的配方/paint；新增Native source plan、global physical参数投影、实际G-code物理用量证据。GLB通过桌面Assimp世界变换和UV颜色采样，明确单位/配色误差与最终尺寸确认，不默认丢纹理或暗缩。契约见[Source material plan v1](../mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md)。

工作顺序为唯一dev→独立review→第三QA；源码边界与TU检查、完整构建/正式derived composition制品批准、移动消费和两原件实机G-code分别验证。无未获授权的真实发送、打印、付费或部署。历史同家族修复/仲裁计数保留，当前完整目标未完成，以任务控制面为唯一进度源。

---

<a id="sdk-desktop-parity-20261203"></a>

# SDK-DESKTOP-PARITY-001｜桌面切片 SDK 基础（2026-12-03）

原生任务 `task-20261203-sdk-desktop-slicing-parity` 与移动任务 `task-20261203-mobile-full-slicing-sdk-integration` 为用户明确新增目标，基准 Native317ef838；各独立 worktree 单 writer。完整范围包括桌面实际能力→Core→C ABI→移动消费→对应平台/制造验证，不以 cap/schema、旧候选、编译或有限子集通过代替完成。

工程维护入口：[能力族矩阵和增量契约](../../docs/mobile-slicing/DESKTOP-PARITY-v1.md)、[几何候选契约 v1](../mobile-slicing/GEOMETRY-CANDIDATES-v1.md)。配置状态继续复用原生 config/projectCommands，采用/撤销权威在移动日志；模型准备实现属于 Core；参数命令显式版本与预检/资源输入契约见同一矩阵，受控新 source producer 入口为 tools/sdk_parity/README.md。具体候选版本、稳定 finding、修复计数和进度只由[任务控制面](D:/Codex/control/tasks/task-20261203-sdk-desktop-slicing-parity/task.json)维护，本段不另建状态台账。

验证口径：独立 review→不同第三 QA；词法 EXE、源码等价、单 TU 编译、完整链接、Core API、平台与制造分别记证据。旧 Windows SDK DLL/设备安装及旧保存/GLB、旧依赖受拒链约束保留。完整 NDK/Native/Gradle/大包须协调租约及双 8.5GiB/运行>3GiB、磁盘启动>=15GiB/运行严格>8GiB守卫；不复制旧 GO 或冒旧 producer ready。

根授权窗口 2026-12-03 00:33:36—08:33:36 Asia/Shanghai，跨对话/Agent 全局<=10，每流至多一个活跃 review 或 QA；窗口不是完成证明。原 MAINLINE-BUGFIX 等历史目标/授权/阻塞保留，不作为本任务自动执行队列。
---
<a id="retained-workspace-pages-20261210"></a>

# UX/REDESIGN-PAGE-TRANSITION-20261210｜常驻已排版页面

本轮在 `task/upstream-backport-followups-20261205@1e3a3d071d` 的本地工作树实施。RedesignShell 页面协调器保留导航、布局和焦点。普通页展示之前，在首屏之后分批预排版，边界或 DPI 变化时更新受影响的布局。AI 创作和工作台的历史栏共用数据、筛选和操作，各自持有控件和滚动位置。模型库在空闲时预热本地 WebView。

原生 Plater 继续持有工程、盘位和刀路。预览复用已呈现的刀路和匹配的画布几何。失效时使用局部遮罩等待有效帧，导入与历史加载卡保留 300 ms 门槛。侧栏蓝条跟随已提交页，动效约 140 ms，遵循 Windows 动画设置。Windows 主窗保留自绘标题栏，最小化、最大化和还原交给系统。

旧候选同一小样本的工作台 → AI 创作准备耗时 268–469 ms，揭示 P95 为 497 ms，共 16 次。新版验收要求普通页稳定尺寸往返时无同步准备，首个可见反馈 ≤50 ms，热切页揭示目标 P95 ≤50 ms、门槛 180 ms。另记录首次进入、3D 有效首帧、启动、内存及实窗焦点、连点、DPI、窗口动效和无闪帧表现。 [对照基线](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/retained-page-verification/baseline-timings.json) · [隔离验证说明](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/README.md)

## Windows 自绘标题栏、侧栏蓝条与白闪修复

上一隔离候选记录到 30 次普通页热切换均复用布局，应用侧揭示 P95 为 13 ms。实窗录屏确认激活或还原期间曾露出经典 Windows 标题栏，AI 设置区与模型历史栏也出现白块。

主窗在首次显示前配置原生窗口样式，统一两种非客户区计算和标题栏绘制。左侧蓝条在现有宽度内使用独立的 2 DIP 绘制区，跟随已提交页面和系统动画偏好。启动缓冲及出现白闪的区域在创建后接管背景绘制。冷启动交接提交自绘标题栏和已选工作区，任务栏还原走合并后的局部重绘，GL 画布使用现有首帧保护。

第一次实窗复测确认蓝条已经显示，经典标题栏和展开白闪仍可见。AI 创作、工作台切换的提交耗时为 13–18 ms，随后仍有约 400 ms 的界面事件间隔。后续候选在尺寸或 DPI 变化时预绘 AI 引导图，绘制消息复用缓存。工作台随页面保留视口和内部控件。深色设置区及历史栏直接处理 Windows 的背景擦除请求。原生窗口动效与非客户区绘制通过各自的 Windows 路径控制。 [第一次实窗日志](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/retained-page-verification/profile/log/debug_Thu_Dec_10_19_14_27_7120.log.0:4384)

原生控件在重新显示时仍会收到绘制请求。Windows 隔离实窗采样定位到小控件多次清理和复制大尺寸共享 DIB。AI 创作与工作台的自绘控件使用当前控件尺寸的双缓冲。历史栏创建时同步搜索框的内外底色，200% 实窗已验证搜索、过滤和切回焦点。 [搜索框截图](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/window-visual-verification/ai-history-search-200.png) · [测试和采样记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/window-visual-verification/verification.md)

最新 Windows Release 的 DLL SHA-256 前缀为 `76b8400aef00`。同一样本记录到 67 次切换复用布局，其中进入模型库和 AI 创作 30 次，提交 P95 为 25 ms，最慢 30 ms。进工作台后仍有 172–236 ms 界面事件间隔，蓝条也有慢样本。录屏逐帧确认的首个可见反馈和无闪帧验收继续待办。 [隔离验证统计](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/window-visual-verification/client-sized-buffer-timings.json)

使用同一隔离样本在 125%／200% 验收冷启动、最小化／还原、最大化／还原、失焦／激活和减少动画。稳定尺寸下覆盖鼠标、键盘和快速连点，复核前述热切换门槛。 [实窗反馈基线](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/retained-page-verification/profile/log/debug_Thu_Dec_10_18_39_17_46408.log.0:4372)

## 最大化与任务栏还原白闪、切页淡出

用户确认任务栏还原仍闪白，切页仍卡顿。旧候选 `9e847ce23d36` 的 125% 窗口录到工作台画布、设置区与历史卡片先后露白。17 次普通页热切提交 P95 为 20 ms，零同步布局准备。预览回工作台附近仍出现 1,040 ms 界面线程事件间隔。 [复现短片](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/maximize-fade-verification/9e847ce2-125-taskbar-restore-reproduction.mp4) · [计时](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/maximize-fade-verification/9e847ce2-user-reproduction-timings.json)

最新候选为实际露白的视口和历史控件指定主题底色，同尺寸还原复用现有布局。切页时把目标页放到最前再隐藏来源页，工作台按内容与视口的变更范围刷新。已接入 15% 暗层和 120 ms 淡出，以进程开关试用。Windows Release、189 项定向 C++ 回归及 AI 集成检查通过。独立运行目录绑定 DLL `125724f119af`，旧隔离窗口仍可继续使用。 [构建与验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/maximize-fade-verification/verification.md)

新版隔离入口默认关闭淡出，待人工打开后继续 125%／200% 的最大化、还原和首个可见反馈复测。保持每种淡出模式至少 20 次热切换的对照门槛。 [新版验证入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/打开页面切换验证.cmd)

## 任务栏深色还原与侧栏 DPI

Windows 主窗在执行最小化前提交深色客户区。深色层由主窗的分层子窗口持有，随系统还原动画移动。普通控件与当前 GL 帧就绪后一次揭示，超过 300 ms 显示恢复提示，1 秒后允许先揭示已就绪的普通控件。快速往返、尺寸及 DPI 变化会使旧帧回调失效。

200% 隔离实窗的十次还原中，九次先录到完整深色客户区，另一次的首次可判读样本在应用揭示后。记录中未见旧版的大块控件露白。200% 转 125% 复现账号头像消失和底部位图尺寸异常，已按新 DPI 更新账号头像、通知、设置和帮助图标。最新版 DLL 前缀 `eebd890cd601` 已绑定原验证入口，200% 桌面已恢复，Windows Release、193 项界面与恢复回归和 5 项生命周期回归通过。 [实窗、构建与回归](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/dark-restore-verification/verification.md)

新版的 125% 逐帧还原和侧栏往返仍需实窗复核。淡出关闭时，25 次普通页热切换应用提交 P95 为 70 ms，稳定尺寸零同步准备。保留 50 ms 优化目标及淡出开关配对验收。

## 主窗四周白边与 Windows 任务栏图标

在同一分支接管自绘主窗的非客户区边条。常规重绘、窗口激活和快照均按实际客户区外缘填主题色。Windows 支持时关闭合成器细轮廓。系统 DPI 变化后从现有品牌图标组重新提交窗口大小图标。

隔离 DLL `e6a7014a68f0` 通过 Windows Release 与 187 项定向回归，原验证入口已更新。125% 与 200% 下四边取样均无白像素，两档 DPI 的 EXE 与窗口图标为荣耀标识。200% 核对了窗口快照、四边四角缩放命中和最大化后恢复普通窗，125% 核对了从最小化恢复后窗口的四边。125% 最大化及原生任务栏还原动画的逐帧复核继续待验。 [四边对照与验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/page-transition-20261210/window-border-verification/verification.md)

<a id="workbench-popup-motion-20261211"></a>

## 美颜工作台和色卡详情从点击处展开

工作台为这两个入口记录鼠标触发点，键盘操作取按钮中心。Windows 主题圆角层在 120 ms 或 140 ms 内展开，分别交给现有色卡浮窗和美颜工作台。色卡在总览空闲时分批建控件并预排版，关闭后保留布局。美颜先完成耗材核对，使用总览空闲时预备的虚化背景，画布等最终尺寸下的有效 GL 首帧。系统关闭动画时直接呈现，窗口状态变化会结束临时动效。

验证覆盖 125%／200% DPI、鼠标、键盘、连点、Esc、系统减少动画和慢 GL 首帧。首个可见反馈目标为 50 ms 以内，色卡内容完整揭示在 180 ms 以内。 [隔离验证记录](/D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-popup-motion-20261211/verification.md)

<a id="workspace-tabs-20261208"></a>

<a id="yoyoclaw-desktop-auth-20261213"></a>

# YOYOCLAW-AUTH-01｜桌面设备身份与认证复用（2026-12-13）

**状态**　2026-12-13 用户确认本次范围为 Windows SN 和 Sidecar Token 复用。代码、离线回归及单机四入口真实查询的结果见下。双机及新 Windows 候选实窗待验。基线 `codex/team/integration@f247fc210f`。

## 需求与改动范围

| 需求 | 开发方案 | 验收口径 |
| --- | --- | --- |
| 同一账号跨 PC 独立登录 | 在 `tools/ai/yoyoclaw_client.py` 的配置和登录入口沿用原请求头 `X-Client-ID: change-hmac-client-id`。设备 SN 加密后放在登录 JSON 请求体的 `sn_ciphertext`。当前登录 JSON 沿用原三个字段。服务端 `app_id` 试验保留在下文，后续接入待用户与维护团队确认。`X-Client-ID` 与 HMAC 签名输入使用同一个值。保留运维显式配置入口 `YOYOCLAW_HMAC_CLIENT_ID` 和兼容别名 `YOYOCLAW_CLIENT_ID`，发布验收核对候选实际生效值。软件版本取安装包已有 `ORCASLICER_AI_APP_VERSION` 用于诊断。供应商确认能采集时再用独立的 `User-Agent` 标记版本。 | 按当前测试环境的登录协议，用 Windows SN 区分设备。同一账号两台 PC 的 SN 不同，第二台登录后，第一台原 Token 仍有效。 |
| 获取稳定的 Windows SN | 在 Sidecar 的 YOYOClaw 配置入口解析设备 SN。优先读取非空 `YOYOCLAW_SERIAL_NUMBER`，其次用有超时的 Windows CIM 查询获取 `Win32_ComputerSystemProduct.IdentifyingNumber`。过滤空值和 OEM 占位值，进程内复用已解析结果。读不到时返回可定位的供应商配置错误，并引导设置显式 SN。供应商认可安装 ID 后再纳入回退。 | 普通用户能读到有效整机 SN。同机重复调用与重启后的 SN 一致。空值、占位值、超时路径均可诊断。 |
| 同机跨业务复用认证 | 由 Sidecar 组合入口持有进程生命周期的 YOYOClaw 认证状态。按服务地址及有效身份配置隔离 Token，配置包括 `userid`、SN、`X-Client-ID` 和 HMAC 凭据。文本、图像和 3D 客户端从同一认证状态取得 Bearer，请求传输仍按各自客户端生命周期管理。每个身份的并发首次登录和临期刷新各合并为一次，刷新结果按 `expires_in` 计算有效期，有轮换时原子更新 Token。 | 同一进程内，三种模型目录及后续调用复用首次登录。并发临期调用只刷新一次。不同身份与不同服务环境各自登录。 |
| 处理失败并跟踪服务结果 | 登录、刷新和业务调用记录版本、操作、耗时、状态和供应商请求 ID。日志使用脱敏字段。区分明确会话失效、权限拒绝和暂时网络失败。已有任务继续按当前轮询策略和原任务 ID 查询。付费请求的失败沿既有确认及同操作幂等规则处理。 | 失败能关联具体入口与请求 ID。原任务引用可回查。受理不明确或下载失败时，能够从原记录定位，创建次数与用户已确认的操作数一致。 |

认证状态归 `tools/ai` 的 YOYOClaw 适配层持有。`orca_ai_sidecar.py` 在组合入口注入同一个认证状态到 `YoYoClawTextGateway` 和 `YoYoClawModelProviderGateway`。覆盖文本润色、智能切片建议、高级 2D、智能与高级 3D，以及目录查询和任务轮询。回查各实际工厂的注入点，包括高级图像运行时的默认工厂。GUI、HTTP 和业务 Application 沿既有契约取能力及结果。

当前智能创作用 GPT 取得 2D 参考图，选择 YOYOClaw 时由 YOYOClaw 单图建模。高级创作分别选择 2D 供应商及 3D 供应商，覆盖同一身份跨两类调用。对应源码见 [智能创作准入](../../tools/ai/model_job_application.py#L108)、[高级图像网关](../../tools/ai/advanced_multiview_image_gateway.py#L258)、[模型网关](../../tools/ai/yoyoclaw_provider_gateway.py#L199)、[文本网关](../../tools/ai/yoyoclaw_text_gateway.py#L96) 和 [Sidecar 入口](../../tools/ai/orca_ai_sidecar.py#L449)。

## API 覆盖

| 供应商请求 | 实际消费路径 |
| --- | --- |
| `POST /yoyoclaw/auth/login`、`POST /yoyoclaw/auth/refresh` | 下列业务共用的首次认证和临期刷新。 |
| `GET /yoyoclaw/model/{library}/whitelist` | `model-library` 用于魔法棒与智能切片建议。`image-model-library` 用于高级 2D。`3d-model-library` 用于智能与高级建模。 |
| `POST /yoyoclaw/model/chat/completions` | 纯文字、带参考图的润色、智能切片建议、高级 2D 文生图与图生图、智能与高级的单图和具名多图 3D 提交。 |
| `GET /yoyoclaw/model/3d-model-library/tasks/{task_id}?model=…` | 轮询智能及高级 3D 任务，使用已确认的模型 ID 和供应商任务 ID。 |
| 供应商结果 URL 的下载 | 下载高级 2D 图片和 3D 模型，验证实际图片、模型预览及历史能打开。 |

## 离线用例

P0 为发版候选必测。固定样本包括原创短描述、合成参考图、已确认的主左后右设计图副本、能在当前打印机预设下切片的小型现有模型。用现有 Python 传输测试注入响应与时钟。应用层复用已有测试套件，实际 Windows 读取用标准用户和隔离配置确认。

| 用例 | 前置与操作 | 通过标准 |
| --- | --- | --- |
| `YC-OFF-01` P0 签名与版本 | 用测试凭据捕获两种软件版本的登录请求，按现有登录协议核对正文与 HMAC，另测显式配置覆盖。 | 解密后的测试 `userid`、SN 与样本一致。登录 JSON 沿用原三个字段。默认 `X-Client-ID` 精确为 `change-hmac-client-id`，签名包含同值，两种版本的身份字段一致。 |
| `YC-OFF-02` P0 SN 解析 | 输入显式值、有效系统 SN、空值、占位值、读取超时及无效供应商配置。在本机以普通用户测真实 Windows 读取。 | 优先级正确，取值稳定。错误能指向 SN 配置。日志中没有样本 SN、Token、密钥。 |
| `YC-OFF-03` P0 并发与隔离 | 同一身份并发查三个目录，再走文本、生图、建模和轮询。推进时钟到刷新窗口，加入两个不同 SN、不同账号及不同服务地址的客户端。 | 首个身份恰好登录一次、临期只刷新一次、所有消费者使用正确 Bearer。其他身份的 Token 不串用，凭据变化后独立认证。 |
| `YC-OFF-04` P0 鉴权失败与恢复 | 分别返回登录失败、刷新超时、刷新 Token 轮换、业务 401／403、429、网络中断和超时。覆盖当前任务轮询与已受理结果下载失败。 | 错误分类、超时和请求 ID 可核对。进程可按现有流程恢复业务，任务查询沿原 ID。每个已确认的生成目标最多受理一次。响应丢失时核对原操作记录。 |
| `YC-OFF-05` P0 文本与图片契约 | 回放文字、图文、SSE／JSON、建议结果。覆盖高级 2D 的纯文字、已有参考图、全组和单视角编辑／补图，验证白名单空、模型停用及下载。 | 正确目录与模型 ID 发往供应商。四格和单图更新正确。有效结果能解析和落盘，错误与空目录显示可定位状态。 |
| `YC-OFF-06` P0 3D 请求与结果 | 智能按文本或图片入口准备 GPT 参考图。高级遍历 1～4 张已选图，覆盖两张、三张及四张具名组合、GLB／OBJ 结果，以及取消和失败。 | 单图与多图字段正确，仅上传已确认方向。确认模型、输入摘要及 task ID 在提交、轮询和下载之间一致。取消前的准备阶段创建数为 0，每次合法确认仅创建一次。 |
| `YC-OFF-07` P0 回归与包验证 | 用当前源码运行 YOYOClaw、文本能力、切片建议、高级 2D／3D、智能创作及现有包验证。覆盖服务不可用时的普通导入、手动切片和既有资产回读。 | 定向测试通过，ABI／HTTP 契约按既有检查通过，安装包 Sidecar 模块和版本与候选一致，普通 Orca 流程及历史资产可用。针对认证边界变化运行 `python scripts/verify_ai_integration.py --json`。 |

实现阶段沿 `tools/ai/test_yoyoclaw.py`、`test_text_capabilities.py`、`test_slicing_recommendation.py`、`test_advanced_multiview.py`、`test_advanced_multiview_models.py` 及对应智能创作测试补证据。现有 Windows 包扫描对 `yoyoclaw_client.py` 检查整文件指纹，随实际改动复核并同步维护记录。现有 Windows GUI 仓库用例的配置为 `offline`。真实服务步骤保留在本项的 `YC-LIVE` 矩阵，联调复用已登记的历史资产样本。现有用例定义和索引已通过 `qa.py validate`、`qa.py export --check`。

## 下一版真实 Windows 主窗口用例

前置为两台可访问 YOYOClaw 的 Windows PC、同一授权账号、同一候选安装包、不同有效 SN 和独立测试配置。真实生成按单独确认的供应商和额度执行，优先用已完成的设计图副本串联建模用例。每条记录候选版本、时间、脱敏设备标签、供应商及模型、HTTP 状态、请求 ID、任务 ID 和结果证据。

| 用例 | 从主窗口操作 | 通过标准 |
| --- | --- | --- |
| `YC-LIVE-01` P0 双机登录与三个目录 | A 打开魔法棒、高级 2D 和 3D 模型选择。B 同账号重复操作，随后回 A 再触发实时目录查询。连续使用跨一次自然 Token 刷新期。 | 三个真实目录均成功且有预期模型。A 在 B 登录后使用原有效 Token 查目录，服务端没有 A 被替换或重复登录。自然到期刷新后，两台继续可用。 |
| `YC-LIVE-02` P0 魔法棒纯文字与图文 | 智能模式输入短描述点击魔法棒。高级模式分别在纯文字页和带主图的图文页润色。 | 真实 `model-library` 请求返回建议。文案出现在对应编辑区，图文提交关联当前主图，页面切换沿用同一认证会话。 |
| `YC-LIVE-03` P0 智能切片在线建议 | 打开固定模型副本，选择在线建议并获取参数，查看对比，显式应用后切片，再执行撤销。 | 请求确由 YOYOClaw 返回、界面显示可用建议。应用前预设保持原状态，应用后能生成预览，撤销恢复初值。 |
| `YC-LIVE-04` P0 高级 2D 生图与局部重生成 | 在高级纯文字页选 YOYOClaw 及可用图像模型，确认生成。然后在图文页用授权的参考图补一个方向，再从已生成的设计图局部重生成一个方向。按确认框核对各自的提交范围。 | 真实图像请求成功，下载图片可在四格或单图打开。单方向操作只发布目标图，其余方向保持原版本，历史可重开。 |
| `YC-LIVE-05` P0 智能 3D 单图完整链路 | 分别用短描述和上传样本走智能创作，选择 YOYOClaw 建模并确认。 | GPT 参考图显示后，YOYOClaw 受理单图任务。原任务 ID 轮询到成功，下载后能在工作台预览，历史能重新打开。每个确认对应一个供应商任务。 |
| `YC-LIVE-06` P0 高级 3D 单图及多图 | 复用已确认的设计图组，先仅勾主图，再选主图加辅助方向发起第二次授权。多图优先使用主、左、后、右。用这两笔任务覆盖候选界面可选的 GLB 和 OBJ 输出。 | 分别走单图和具名多图请求。两笔任务均成功下载并打开，OBJ 取回供应商的 OBJ 或 ZIP 结果。确认方向与真实提交相符，任务与历史一一对应。 |
| `YC-LIVE-07` P1 当前任务连续性与历史 | 正在轮询时切换页面或经历短时断线，在原会话恢复后核对进行中的任务。重启后打开已完成模型，并回读一个升级前的完成历史。 | 当前会话沿原 ID 继续查询，重开后展示历史中同一模型。重启时进行中任务遵循现有终止及收尾规则。 |
| `YC-LIVE-08` P1 账号切换与服务不可用 | 在授权配置下切换至另一测试账号，再恢复。另用常规断网方式检查服务不可用提示与普通切片。 | 两账号各自取得会话，恢复可用后消费正确身份的 Token。故障有可定位提示，普通导入、手动切片和已有模型可用。 |

## 风险与放行条件

- **应用凭据兼容。** 下一版观察沿用原 `X-Client-ID` 的登录成功率、401／403 和刷新成功率。请求头与签名正确而仍失败时，供应商按请求 ID 核对应用、凭据与服务端规则。
- **设备身份碰撞。** OEM SN 缺失、虚拟机克隆以及系统维修后 SN 变化均可能影响身份。双机仍互踢时，供应商按请求 ID 检查实际三元组和设备指纹是否参与会话判定。
- **会话缓存和存量任务。** 并发刷新、身份切换及旧身份历史各有独立用例。已完成资产按现有历史加载。旧身份任务的远端可见性由下一版运行证据确认，记录原任务 ID 与供应商响应。
- **离线放行。** 全部 `YC-OFF` P0 通过且安装包身份核对通过后，候选具备试用条件。实际 API 成功以 `YC-LIVE` P0 的完整业务证据为准，含返回值、可打开结果及双机服务端日志。真实登录及生成待下一版联调。

**实施记录（2026-12-13）**　首轮实现将 YOYOClaw 默认签名应用 ID 设为 `HonorForgeStudio`。后续用户决定及验证记录见下。生产配置以显式覆盖优先，普通 Windows 权限下实测自动 SN 跨两次独立进程稳定。Sidecar 中实际文本、切片建议、图像和几何网关使用同一个认证状态注册表，目录调用测试覆盖并发首登及刷新轮换。3D 轮询收到供应商明确的 `invalid_token`、`token_expired` 或 `expired_token` 时，按原任务 ID 重查一次。认证日志记录版本、HTTP 状态和能取得的请求 ID。

**离线证据**　588 项定向测试通过，其中包扫描 25 项。[测试汇总](../../.tmp/dev/evidence/yoyoclaw-auth-20261213/test-summary.txt) · [候选源码摘要](../../.tmp/dev/evidence/yoyoclaw-auth-20261213/source.txt)。`verify_ai_integration.py --json` 报告团队基线 `CMakeLists.txt` 加行预算 `+214 > +210`，本次无 CMake 变更。[集成检查](../../.tmp/dev/evidence/yoyoclaw-auth-20261213/integration-final.json)

**Windows 运行树**　Sidecar 快速刷新检测到团队原生输入变化。带已解析外部依赖的 `dev.ps1 Run -NoLaunch` 完成 CMake 配置并进入原生核心重编译，本轮结束该编译。候选运行树与安装包验收待完成。[Windows 构建日志](../../.tmp/dev/logs/20261213-211143-610/build.log)

**继续验收（2026-12-13）**　用户授权 YOYOClaw 调用不限额，目标覆盖全部 `YC-OFF`／`YC-LIVE`。当时的候选使用系统 SN 和 `HonorForgeStudio`，在供应商测试环境收到两次 `POST /yoyoclaw/auth/login` 的 `401 UNAUTHORIZED`。请求 ID 为 `96e93a53-cb03-467d-8f49-d60dc79b17a4` 和 `8520c2c9-9145-482c-a213-7974f19afa84`。本地已复算签名并校验 SN 和用户 ID 加密往返。服务端判定仍须按请求 ID 核查。[登录证据](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/provider-auth-diagnosis.log) · [本地签名核对](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/local-login-audit.log)

**SN 单变量试验（2026-12-13 21:48）**　以改动前 `f247fc210f` 的测试配置为基准，仅把固定 SN 替换为同一台机器的 Windows SN。保留原 `X-Client-ID` 时登录返回 HTTP 200，请求 ID `b9f5f1af-0059-48ad-886a-f8b3c65152d3`。同一 Token 查询文本、图像、3D 白名单均为 HTTP 200，分别返回 16、3、9 条模型。在相同本机 SN 下，前序 401 配置与本次成功配置的唯一字段差异是 `X-Client-ID`。`HonorForgeStudio` 的服务端注册或凭据绑定仍需核对。[SN 单变量请求记录](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/provider-sn-only.log)

`YC-LIVE-01` 的单机登录及三类白名单已验证。`YC-LIVE-02`～`06` 的真实主窗口业务结果仍待验收。`YC-LIVE-07`／`08` 中需真实会话或第二账号的步骤待联调，本地历史、导入及切片可独立验收。双机验证需要第二台受控 Windows 电脑。智能 3D 用例的 GPT 参考图环节按原供应商授权执行。

Windows 增量构建曾在当前 checkout 从既有缓存恢复。切换为本次请求头纠正后结束了该构建。本地已准备创作切换、历史回工作台、多色 3MF 切片三条实窗用例的候选验证记录。实窗以最终匹配的主程序、Sidecar 和样本身份为准。三份本地样本已重新计算 SHA-256，均与 fixture 清单相符。另按集成锁指定的比较基线复算发行门禁，团队 HEAD 和候选的 `CMakeLists.txt` 字节一致，相对该基线均为 `+214/-33`。Windows 安装包须通过原有零错误门禁。已在独立 CMake 试验验证，把现有语言目录检查移入 Windows AI 构建模块后，根目录预计 `+205/-33`，简繁目录齐全可继续安装，缺任一目录仍报原错误。候选源码的迁移与集成验证仍待处理。[构建日志](../../.tmp/dev/logs/20261213-212826-198/build.log) · [实窗用例准备](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/windows-fixtures/index.html) · [样本完整性](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/fixture-integrity.json) · [门禁基线比较](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/integration-baseline-comparison.json) · [语言目录 CMake 试验](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/cmake-localization-probe.json)

**恢复原应用标识（2026-12-13 21:56）**　用户明确要求沿用原 `X-Client-ID`，已恢复默认 `change-hmac-client-id`。SN 从 Windows 读取或由显式配置提供，加密后发送在登录 JSON 的 `sn_ciphertext`。修正后的默认配置在真实环境登录与三种白名单查询均返回 200，分别取得 16、3、9 条模型。登录请求 ID 为 `a23d29c1-0760-436c-a059-d5965af50284`。YOYOClaw 定向测试 46 项和包扫描测试 25 项通过。[真实请求记录](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/client-id-restored-live.log) · [定向测试](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/client-id-restored-unit.log) · [包扫描测试](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/client-id-restored-package-audit.log)

**登录 JSON 字段复核（2026-12-13 22:03）**　用户澄清改动目标为登录 JSON 的 `app_id`。此前方案误将其视为请求头 `X-Client-ID`。复查基线、当前源码和本地运行树的登录构造，并离线截获当前客户端准备发送的请求。JSON 正文只有 `device_name_ciphertext`、`sn_ciphertext` 和 `user_id_ciphertext`。`X-Client-ID` 在 HMAC 签名头中。当前实现缺少 `app_id` 字段，服务端期望类型、取值和编码待以登录接口规范或脱敏请求核对。[序列化请求字段记录](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/login-body-wire-shape.json)

**补齐登录 `app_id`（2026-12-13 22:10）**　用户已核对供应商开发文档。客户端在 `POST /yoyoclaw/auth/login` 的 JSON 写入必填字符串 `app_id`，值为 `HonorForgeStudio`。实服请求使用 `X-Client-ID: change-hmac-client-id`，请求正文 SHA-256 与签名请求头一致。测试环境登录返回 `401 UNAUTHORIZED`，请求 ID `4206c1b3-2d27-490b-b3f9-9edb2f5b493a`，因此此轮三种白名单均未触发。前序 `200` 记录对应无请求体 `app_id` 的候选。请供应商按请求 ID 核对测试环境的应用授权与字段校验。46 项 YOYOClaw 定向测试及 25 项包扫描测试通过。[真实请求记录](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/body-app-id-live.log) · [定向测试](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/body-app-id-unit.log) · [包扫描测试](../../.tmp/dev/evidence/yoyoclaw-auth-20261213-live/body-app-id-package-audit.log)

**最终范围复核（2026-12-13）**　保留 Windows SN 读取并重新接入 Sidecar 进程级 YOYOClaw 认证状态。登录 JSON 采用基线的 `device_name_ciphertext`、`sn_ciphertext`、`user_id_ciphertext`，请求头沿用 `X-Client-ID: change-hmac-client-id`。测试环境上，文本、图像、3D 和切片建议四个业务入口的可用性查询均返回 HTTP 200，四次查询共享同一 Bearer 并且只登录一次。登录请求 ID 为 `313d4209-4bb3-416c-af55-6b6f8dc2e934`。并发登录、刷新轮换、短时刷新故障和身份隔离用离线测试覆盖。双机交替调用及自然刷新和 Windows 候选实窗尚待联调。集成检查仍报告团队基线 CMake 加行预算 `+214 > +210`。[真实目录请求](../../.tmp/dev/evidence/yoyoclaw-sn-auth-final-20261213/live-shared-catalog.log) · [离线测试](../../.tmp/dev/evidence/yoyoclaw-sn-auth-final-20261213/test-summary.txt) · [集成检查](../../.tmp/dev/evidence/yoyoclaw-sn-auth-final-20261213/integration.json)

**10 次调用上限的实窗复验**　Windows Release 构建、安装树身份及内置 Python 环境验证通过。使用独立配置打开候选主窗口后，Windows 防火墙入站权限提示拦截主窗口操作，待操作者取消弹窗。已发出 0 次 YOYOClaw 请求。测试运行的 Sidecar 引导层限制发送次数，原生产 Sidecar 模块参与测试。测试限定最多 10 次真实 HTTP 发送。[构建收据](../../.tmp/dev/logs/20261213-224348-025/result.json) · [防火墙提示截图](../../.tmp/dev/evidence/yoyoclaw-gui-budget10-20261213/firewall-prompt.png)

**10 次调用的实窗结果（2026-12-14）**　防火墙提示解除后，已定位原生进程启动的 `pythonw` 运行 CIM 时继承无效标准输入句柄（Windows 错误 6）。在 SN 查询中为 CIM 子进程设置 `stdin=subprocess.DEVNULL` 后，匹配的 Windows 运行树从主窗口成功读取 SN 并登录。45 项客户端定向测试和 25 项包扫描复测通过。本轮真实发送 10 次，全部 HTTP 200，其中 1 次登录。智能创作完成文字润色，云端切片生成有效建议并切出 140 层预览，高级图像及 3D 白名单查询成功，3D 供应商显示已连接。图片生成、3D 建模与产物下载留待后续预算。双机和自然刷新仍待联调。[实窗报告及请求账本](../../.tmp/dev/evidence/yoyoclaw-gui-budget10-20261213/index.html) · [Sidecar 刷新收据](../../.tmp/dev/logs/20261214-093657-844/result.json)

**追加 20 次的实窗结果（2026-12-14）**　累计发送 30 次。本轮新增的 20 次均为 HTTP 200，其中登录 1 次、目录 10 次、生图及下载 2 次、建模提交 1 次、任务查询 6 次。高级主视角由 YOYOClaw Qwen-Image-3.0 生成并下载 768 × 1024 PNG，主窗口和历史套图均显示。该 PNG 与 3D 冻结输入的 SHA-256 相同。高级单图 GLB 任务 `1523873871912034304` 由 Hy-3D-3.1 受理，本地 job `26b24bad-c19f-4f6a-894e-5a54058b6909`。最后一次已发送轮询后界面仍显示生成中。预算计数器拦截了后续 4 次状态查询，GUI 记录 `provider_connection_failed` 并保留任务 ID。该错误来自本地预算限制。原任务完成回执、下载、工作台预览和历史重新打开待验证。`YC-LIVE-04` 完成主视角图生图和下载子项，`YC-LIVE-06` 完成高级单图提交和轮询子项，其他用例按原记录继续。已关闭测试实例并核对候选引导文件恢复。[补充实窗报告](../../.tmp/dev/evidence/yoyoclaw-gui-budget10-20261213/extra20-report.html)

**第二次追加 20 次的结果（2026-12-14）**　实际新增 16 次真实请求，均返回 HTTP 200，累计 46/50。以原供应商任务 ID `1523873871912034304` 查询到 `completed`，经 YOYOClaw 客户端下载 25,497,016 字节 GLB，Windows 1.0.0.6 主窗口从工作台导入同一文件，显示 50 万三角面并检查通过。原高级任务的自动恢复待单独验收。重开独立配置中的原套图后，通过主视角星芒完成一笔局部生图和下载，核对主图从 `149464e5-b8b3-4de8-80e0-930c2d4e5d8a` 更新到 `099e810f-3398-435c-aa59-75106f41b7ff`，两个版本保留，仅主视角发生变化。高级图文和纯文字润色均从主窗口成功运行及回填，承接前轮智能模式润色结果，`YC-LIVE-02` 三入口已验证。高级多图、智能 3D、其余生图组合和双机会话／自然刷新待验。[本轮实窗报告](../../.tmp/dev/evidence/yoyoclaw-gui-budget10-20261213/continuation20-report.html) · [原任务回执](../../.tmp/dev/evidence/yoyoclaw-gui-budget10-20261213/original-task-recovery.json)

**团队交付（2026-12-14）**　用户授权本地提交及创建集成 PR，并跳过本笔 AI 提交核对。分支 `codex/task/yoyoclaw-desktop-auth-20261214` 基于团队集成 `c233670002`，纳入 SN、Token 复用、配套测试及维护文档。此前 Windows 构建及实窗证据沿用已记录的运行树身份。候选合入状态以远端检查、非作者复核及维护者操作为准。

# WORKSPACE-TABS｜工作台、切片与打印

在 `task/upstream-backport-followups-20261205@5e90b84a2a` 拆分工作台、切片和打印入口。工作台保留总览、美颜和右侧模型历史。按 12 月 8 日实窗反馈，切片和打印沿用原有画布宽度。切片恢复已有工程和有效预览。打印提供设备、当前盘刀路及监控，缺刀路时引导回切片。工作台模型由「去切片」显式交接。导航采用 Figma 线框图标，选中时描边、文字及左侧指示条变蓝。 [Figma 导航](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=4683-37024)

页面协调器管理切片准备与预览的路由。原生 Plater 持有工程、盘位、预设和刀路。准备切片首帧期间沿用来源 Tab 的高亮。工程暂存后的回滚使用本次原生导入的撤销记录，替换工程确认窗的取消直接结束本次交接。打印页通过现有画布挂载租约显示只读预览。

固定目录 Windows Release 与 AI 集成检查通过。定向回归 226 项通过，2 项 Windows 符号链接用例跳过。200% 隔离主窗核对了切片和打印的全宽布局、工作台历史栏开合、蓝色线框图标、双盘交接及第 2 盘刀路往返。取消替换工程后留在工作台，直接点击「切片」仍显示第 2 盘和原刀路。100% 与 125% 缩放、工程暂存后的首帧失败及取消仍待实窗复测。 [验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workspace-tabs-20261208/verification.md)

## 2026-12-08 打印机发现与切片预览修复

双盘 Bambu Lab P1S 3MF 载入后使用通用 Orca 适配器。打印机选择窗沿用活动适配器发现，同时在非 Honor Forge 适配器下独立只读发现并按设备去重。荣耀发现结果随请求和工程校验。选择需换机的设备时进入现有打印机设置并预选 `Honor Forge 0.4 nozzle`。应用成功后保留当前盘，清除旧刀路，回到切片准备，并通过活动适配器重新发现所选设备。切片面板已移除游离的导出按钮，打印确认继续提供本地 G-code 导出。

固定 Windows Release、AI 集成和 47 项定向回归通过。原双盘工程与本机虚拟打印机实窗覆盖刷新去重、取消换机、确认后回第 2 盘、重切、连接和导出。100%、125%、200% 已核对智能和原生预览左上角及切片、打印全宽布局。运行中切换到 125% 时已有预览一度偏移，重新切片后取景恢复。工程暂存后的首帧失败与取消仍待实窗复测。 [本轮验证](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/printer-discovery-20261208/verification.md) · [隔离入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workspace-tabs-20261208/打开三页签隔离验证.cmd)

<a id="workspace-tabs-slice-actions-20261210"></a>

## 2026-12-10 切片空态、3MF 另存与 G-code 直出

`WORKSPACE-TABS` 范围内补充。按同线程批准的 R1–R5，在 `codex/team/integration` 当前工作树实现并验收。清理空工程诊断和底栏，统一通过工作台 Tab 导航。整项目 3MF 从右上角工程菜单另存，正式刀路从预览左下角导出当前盘。原打印确认保留本地导出。导出准备结束后，在原生排队点复核当前盘、刀路和工程版本。

Windows Release 最终候选 DLL SHA-256 为 `366e98ecf92db6d38e5dfeb4a033eefd0fb85b2f457236522c777de9b11501e6`，运行树与本机源码及资源匹配。29 项相关 C++ 回归和 25 项 GUI 用例工具测试通过，AI 集成检查通过。最终布局调整后复测了实窗行为。 [构建记录](../../.tmp/dev/logs/20261210-215917-393/result.json) · [运行树身份](../../.tmp/dev/evidence/workspace-slice-actions-final-20261210/runtime-verified.json)

Windows 主窗口 7 条用例中 6 条通过，缩放用例部分验证。空工程与删除最后一个模型通过。空盘选中时另存带对象的双盘 3MF，取消覆盖保留目标字节，确认覆盖后回读盘组、摆放、耗材颜色及所核预设一致。智能与原生在离线时各导出 80 层，双盘分别导出 100 和 50 层，修改层高后阻断旧导出，重切后导出 80 层。取消保存、只读文件反馈及可写目录重试通过，打印确认导出返回同盘预览通过。200% 真实桌面验证两种模式的 Tab 往返和窄窗可达性。100%／125% 和完整键盘焦点、U 盘另存待相应环境补验。 [用例目录](../../tests/gui/CASE_INDEX.md) · [实窗验收报告](../../.tmp/dev/evidence/workspace-slice-actions-final-20261210/index.html)

返回点为三页签独立验证及 PR #106 剩余实窗项。

<a id="workspace-tabs-export-menu-20261210"></a>

## 2026-12-10 切片页合并导出菜单

同线程批准替代上一轮的右上角工程入口和左下角单项导出按钮。移除右上角控件和画布顶部占位，左下角通过「导出文件」选择整份 3MF 或当前盘 G-code。整份工程是否有模型决定入口显示，两项分别判定可用性。菜单打开至选择之间校验工程、盘位及预览身份，G-code 继续走原生写入前校验。涉及 Redesign 切片页及原有回归用例，在当前 `codex/team/integration` 工作树实施。

沿用 [WORKSPACE-SLICE 用例](../../tests/gui/CASE_INDEX.md)。上一轮运行树和实窗报告保留为变更前证据。Windows Release、16 项定向 C++ 回归、25 项用例工具测试及完整 AI 集成检查通过。最终代码在弹出菜单和保存期间保持菜单所有者的状态稳定，关闭后刷新。 [构建记录](../../.tmp/dev/logs/20261210-233628-442/result.json) · [运行树身份](../../.tmp/dev/evidence/workspace-export-menu-final-20261210/runtime-verified.json)

Windows 实窗 6 条通过，缩放用例部分通过。空工程与删除最后一个模型正常。切片前及选中空盘时另存整份 3MF，验证取消覆盖、确认覆盖及回读。智能和原生离线各导出 80 层，双盘分别导出 100 层和 50 层，切回原盘与修改层高后重切正确。取消、只读目标及重试、打印确认往返通过。200% 的普通及窄窗实测菜单向上展开、两种模式的导航，以及 Shift+Tab、Enter、Space、方向键、Esc 和焦点恢复。100%／125% 及 U 盘留待对应测试环境。 [实窗报告](../../.tmp/dev/evidence/workspace-export-menu-final-20261210/index.html)

<a id="preview-vertical-orbit-20261214"></a>

## PREVIEW-VERTICAL-ORBIT · 统一 3D 预览垂直旋转范围

**状态**　已实施，五项 P0 实窗通过，独立配色预览 P1 受阻。2026-12-14，本会话单写者，本地 `codex/team/integration` 已同步至 `origin/codex/team/integration@79691f61a3`。方案初稿所查源码为 `codex/task/yoyoclaw-desktop-auth-20261214@b62532b653`。已有工作台和高级创作实窗根因证据。原开发焦点和返回点仍由本页对应事项管理。[工作台复现](../../.tmp/dev/evidence/preview-camera-live-20261214/index.html) · [高级创作实窗与样本身份](../../.tmp/dev/evidence/preview-camera-followup-20261214/index.html)

### 需求与边界

- 智能模式、高级模式结果预览与工作台的模型区鼠标拖拽，都能从俯视转过水平视角到仰视。垂直范围约 180°。两个端点同向超拖停在端点，反向一拖即离开端点。工作台通过导航器点击或拖出朝向后，鼠标继续从该朝向旋转，遵循同一限位。
- 保留水平旋转、水平自动转动、视角预设、双击复位、平移、滚轮缩放和视图恢复的交互。该项到达的是相机朝向，资产、模型变换及切片配置按各自原流程管理。范围仅限上述三个桌面预览入口的拖拽俯仰。固定旋转投影比例保留为延期项，现行按角度适配导致的显示大小变化记为本轮已知现象。

### 开发步骤与预计文件

1. **收口俯仰策略。** 在 `ModelPreviewCamera.hpp` 由 `ModelPreviewCameraRotation` 统一计算允许应用的垂直增量。沿用现有视图矩阵的坐标约定。当前视图中模型竖直轴记为 `u = R * UnitZ`，用 `atan2(hypot(u.x, u.y), u.z)` 得到从俯视开始的极角 `θ`。将 `θ - 鼠标垂直增量` 限制到 `[0, π]` 后，仅应用有效角度差。已有导航器四元数继续描述当前朝向。非极点将 `u × UnitZ` 归一化为屏幕平面内的俯仰轴，避免以另一份陈旧欧拉角重建朝向。极点沿用最近有效俯仰轴，导航器直接选极点或无历史轴时用约定的屏幕横轴。水平增量沿用世界 Z 轴，对俯仰限位无影响。极点附近需核对数值容差、符号和反向响应。把极点信息与朝向一起纳入相机状态，以便精确恢复。
2. **限制启用范围。** `ModelPreview3D.hpp` 负责现有拖拽入口、导航器朝向回调、复位和保存恢复。智能与高级共用的 `InlineModelGenerationView.cpp` 以及 `ModelGenerationPanel.cpp` 的工作台角色显式启用新拖拽规则。其他共用预览调用按现有交互策略执行，包括 `LocalPrintColorPanel.cpp`。`workbench_model_display_basis()` 及默认朝向按既有定义使用。切片的原生 `Camera`、工具坐标逆变换及投影适配不属于改动落点。
3. **先跑定向测试，再生成同一候选运行树。** 在 `tests/slic3rutils/test_model_preview_state.cpp` 扩充 `ModelPreviewState`，覆盖默认与导航器朝向、俯仰端点和状态恢复。使用 `./dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel ModelPreviewState`。随后 `./dev.ps1 Run -NoLaunch` 增量编译并准备完整 Windows Release。正在试用的实例按正常退出流程处理，核对候选源码、EXE、DLL、资源和 sidecar 运行身份后用独立配置启动。用例按 `tests/gui` 的规则登记，需加入用例库时保留上游用例编号，运行 `qa.py validate` 和 `qa.py export`。
4. **风险判定。** 俯视或仰视接回拖拽时的跳角、倒转、端点反向无响应、恢复丢失朝向，以及仰视错面、选择错位、交接模型错误，均为转测阻塞。配色和原生切片用定向冒烟检查作用范围。回归失败保留完整实窗帧、操作和日志，先明确影响再决定修复范围。

### 定向自动测试

| 用例 | 操作与预期 |
|---|---|
| PREVIEW-ORBIT-UT01 · 基础范围 | 从默认姿态分别施加大幅正负垂直增量。比较视图矩阵中的模型竖直轴与俯／仰视期望，确认经过水平而未越过两端。持续同向输入后，施加一个小的反向增量，下一步就离开端点。 |
| PREVIEW-ORBIT-UT02 · 导航器接管 | 输入六个导航器预设、一个普通斜视和一个非水平的合法导航器朝向。先检查零位移保持矩阵，接着混合水平和垂直增量，核对朝向连续、角度有限、两端无翻转。 |
| PREVIEW-ORBIT-UT03 · 状态与范围 | 在斜视和两个极点保存、复位和恢复朝向，核对恢复矩阵与后续同一手势的结果。纯水平拖动和自动转动前后极角相同。确认配色等采用现行策略的入口保持原边界。 |

### Windows 实窗回归

前三组使用同一候选版本与独立副本。旧版截图只作复现对照。每个端点记录达到端点、同向超拖、第一次反向拖这三帧，辅以非对称模型的顶底识别。测试模型的 ID 和 SHA-256 必须可追溯。

| 用例 · 优先级 | 前置条件 | 操作步骤 | 预期与证据 | 预计外部模型 API |
|---|---|---|---|---:|
| PREVIEW-ORBIT-01 · P0 智能模式 | 用智能任务 `e4b178b3-806e-4cf6-bb95-6e55e5dc8e46` 的完成记录与本地 GLB 副本。GLB SHA-256 为 `196317ddeca282c73e10d1e953e2fab5bb2fa8b105af8bc612b4d4c78dce8afe`。审批后先验证能否经原恢复入口在智能模式页内显示结果。 | 在智能页内确认结果首帧，从俯视经水平拖到仰视，两端分别同向超拖和反向小拖。再水平拖动、滚轮缩放，切换高级后返回智能。 | 同一模型可见，俯仰覆盖上下且不翻圈，反向立即离开端点，水平旋转和滚轮响应。返回后核对可用性与当前结果身份。截图含智能模式高亮与页内成品状态。若历史入口跳转工作台，记录该路径，智能页内用例继续按预算段处理。 | 0，必要时使用总预算内的回退路径 |
| PREVIEW-ORBIT-02 · P0 高级模式 | `advanced-history-single-glb-v1`，已恢复验证的宇航员，任务 `5a1e195e-379d-4661-9739-5705e5a538e1`。 | 打开历史套图，在 3D 标签恢复同一任务。完成俯视、水平、仰视、两端超拖和反向小拖。水平拖到侧面，打开或收起历史栏，恢复取景后继续旋转。 | 高级创作页内可辨识正面、顶部和脚底，两个极点行为与智能一致。视口调整后仍可拖拽。保留任务 ID 与前后截图。 | 0 |
| PREVIEW-ORBIT-03 · P0 工作台导航器 | 导入上一轮圆筒 GLB，并用高级创作历史的宇航员作非对称交叉样本。 | 首次打开后直接拖到仰视。用导航器点击俯视、仰视和侧面，分别在模型区域做小拖拽。再拖动导航器后接回模型拖拽，覆盖同向超拖、反向和双击复位。 | 任一入口遵守同一约 180° 范围。导航器显示和模型朝向对应。过端点不倒转，动作连续，复位回到现有预设。以导航器标签与模型特征交叉核对。 | 0 |
| PREVIEW-ORBIT-04 · P0 工作台仰视操作 | 本地非对称带底座样本的副本，进入美颜工具。 | 从模型区域拖到仰视，开启和关闭网格检查底面，依次点选及笔刷涂一处可辨识底面，在已缩放和平移后再操作。撤销，打开并关闭原色对比，切回编辑；通过已存在的美颜版本或编辑返回路径恢复相机，再继续小幅拖拽。 | 显示底面可辨认，拾取落在屏幕指向的面，撤销恢复对应颜色。网格和对比没有遮蔽必要操作。恢复后朝向、缩放、平移和当前资产符合原交互，首次拖动无跳角。保留命中、撤销前后和恢复证据。 | 0 |
| PREVIEW-ORBIT-05 · P0 工作台交接 | 沿用 PREVIEW-ORBIT-02 的历史 GLB，进入独立项目。 | 在高级结果拖到仰视，点击「进入工作台」并等待检查完成，核对模型身份。执行「去切片」，确认当前盘，选 Orca 原生切片并执行本地切片，在预览中操作原生视角、滚轮和一个层滑块。 | 工作台与切片使用同一来源模型，原生取景与导航按现有行为，切片和预览可正常操作。记录模型／盘标识和结果。复用 `WB-HISTORY-HANDOFF` 的交接断言。 | 0 |
| PREVIEW-ORBIT-06 · P1 共用配色预览 | 打开含本地模型的配色预览，使用现有样本。 | 旋转、滚轮缩放、平移和复位，再关闭并返回原页。 | 与转测版同一输入对照，配色预览原有交互、模型显示与关闭返回保持可用。 | 0 |

### 模型 API 预算与转测交付

- **计划 0 次，累计上限 10 次。** 先在隔离试验中使用已完成的本地样本，出站模型预算设为 0，确认恢复在本机完成后再开始实窗操作。这里将用户的“模型调用 API”按外部模型链路实际发出的 HTTP 请求记账。包括该链路所需的登录及目录、提交、每次轮询、下载地址和产物下载。超时、失败与实际重试均占用次数。本机 localhost 上读取已有文件的接口单列，远端总账在进程重启和更换供应商后沿用。
- 智能页内离线恢复若确实不可用，优先恢复同一已完成任务。只有此次审批涵盖真实调用、已确认可直接复用现有输入，且发送前可验证全链路硬限额时，才走一次真实路径。最多一个新任务，可参考登录及目录 2、提交 1、查询 5、取件 2 的上限分配，按实际用量共用总账。第 10 次实际发送即耗尽额度，第 11 次在发送之前拦截。路径需额外新任务、不能覆盖全部出站传输、等待超过额度或产物缺失时，智能页内用例记为受阻并附具体原因；其他离线用例继续。
- 同一 Windows 候选交付源版本与运行文件身份、定向测试结果、逐条主窗口证据和 API 脱敏账本，风险项按实际通过或受阻标明。P0 均实际通过后再给出转测结论。测试样本原件及已有历史保留。

### 2026-12-14 实施与验收

用户已批准本轮范围。在 `codex/team/integration@79691f61a3` 实现统一俯仰。智能、高级和工作台显式启用新策略。状态快照携带完整姿态和极点俯仰轴。Windows Release 完整运行树检查通过，ModelPreviewState 67 通过、1 跳过、0 失败。运行与 CTest 源码身份 `c23f75f604eaa805782dd216bf610033bdc562b70fb74a030f3eafd12a307607`。[构建回执](../../.tmp/dev/logs/20261214-150235-707/result.json) · [定向测试](../../.tmp/dev/logs/20261214-151028-686/cpp-tests.log)

高级页内的俯仰端点、反向和历史栏变化通过。工作台默认和导航器接回拖拽通过，仰视下吸色、鞋底涂色与撤销、缩放后命中、原色对照和新增底座显示通过。实际复位入口为美颜顶部按钮，计划中的画布双击未触发复位。已用原生切片生成 500 层并验证层滑块。独立配色对话框、原生取景输入，以及仰视平移后再命中和切换美颜历史版本待补。智能本地历史跳转工作台，智能页内结果尚未完成实窗验收。[实窗报告](../../.tmp/dev/evidence/preview-vertical-orbit-accepted-20261214/index.html)

**转测受阻。** 智能回退实测中，测试请求限额只覆盖 requests，漏计 urllib 经过本机代理发出的请求。核实至少 51 次外部请求，超过 10 次上限。已关闭该隔离实例和侧车，保留真实任务与下载产物。修正隔离用例的零额度拦截并验证两条出站路径。后续围绕已有资产与本地用例复核。[外部请求核对](../../.tmp/dev/evidence/preview-vertical-orbit-accepted-20261214/api-audit.json)

### 2026-12-14 补充验收

用户新增 20 次外部模型链路请求额度。隔离测试共用拦截器在本机代理回环测试中覆盖 requests、urllib、重定向和第 21 次拒发。真实请求账本与侧车日志核对为 12 次，含 1 次图片编辑、2 次 Tripo 上传与提交、8 次状态查询、1 次取件。轮询在隔离测试传输层间隔 12 秒。回读成品后额度置零。上一轮至少 51 次的超限记录保留。同一 Windows Release 候选 DLL SHA-256 `cd35103682d9b3e8d2bb92eede59440d51e06252db996e7a1abfe7600f49df64`。

智能模式真实任务 `99249a8e-57c9-4beb-8999-464d7432b92c` 已在页内完成并复验两端限位、反向响应、水平旋转、缩放及智能与高级往返。工作台补验左视接回拖拽、仰视平移后笔刷命中、应用后保持朝向及新旧美颜历史重开。涂色版本交接到原生切片生成 500 层，原生俯视、仰视、空白区拖拽和滚轮缩放通过。智能、高级、工作台及交接共五项 P0 完成。

`PREVIEW-ORBIT-06` 独立配色预览 P1 待补。平台策略拒绝了经典界面隔离启动命令，返回 `blocked by policy`。共用相机的旧策略已有同一候选的定向测试结果。[补验报告](../../.tmp/dev/evidence/preview-vertical-orbit-retest-20261214/index.html) · [请求及样本核对](../../.tmp/dev/evidence/preview-vertical-orbit-retest-20261214/results.json)

<a id="workspace-tabs-camera-audit-20261211"></a>

## 2026-12-11 切片初始取景实窗对照

在本会话与 `codex/team/integration` 当前候选上做只读对照。原生 OrcaSlicer 2.5.3 与新 UX 用同一 3MF、Honor Forge 0.4 nozzle、正交相机，关闭自动透视。300 × 270 mm 打印盘在两边俯视均为矩形，网格高宽比约 0.90。原生默认盘视角高宽比约 0.64，新 UX 工作台交接后的初始取景约 0.45，对应原生 45° 与新 UX 30°。相机差异来自新 UX 导入取景路径。 [实窗记录](../../.tmp/dev/evidence/slice-camera-comparison-20261211/index.html)

建议仅调整首次切片取景的相机姿态，采用原生盘视角并用现有的视口就绪与包围盒取景方法。回归空盘、擦料塔、手动旋转、智能与原生切换、多盘、预览往返，以及缩放后相机与点击位置。改动方案待确认，原合并导出用例的 100%／125% 和 U 盘补验保留。

<a id="workspace-tabs-sidebar-width-20261211"></a>

## 2026-12-11 原生切片侧栏同宽与顶部工具栏验收方案

`WORKSPACE-TABS` 范围内补充，用户已审批实施与验收。本会话以 `codex/team/integration` 本地提交 `614ea12b53` 为基线。目标是智能切片与 Orca 原生切片采用相同的侧栏宽度，为目标笔记本的常规摆盘视图腾出空间。取景差异仍按[两机设置与进页路径核对](#workspace-tabs-camera-audit-20261211)跟踪。

### 实施步骤

1. 在 [RedesignModelWorkflow.cpp](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L427) 统一切片设置栏创建与模式挂载时的宽度基准。以智能切片的 372 DIP 为两种模式共用目标，替换原生挂载时的 420 DIP 分支。最大可释放 48 DIP。侧栏尺寸变化沿现有布局事件刷新底部按钮和画布。
2. 从实际窗口读取侧栏和画布的宽度，核对原生面板的子控件是否撑开侧栏。若发生撑宽或裁切，优先调整新 UX 挂载时的横向留白和可伸缩项目，例如预设名称区域、对象列和字段标签区。保留数值输入、单位、覆盖状态和关键按钮的可见空间。需要在控件内部处理时，将调整限定在 [ParamsPanel.cpp](../../src/slic3r/GUI/ParamsPanel.cpp#L874) 的工作台挂载形态及实际撑宽的控件。挂载仍沿用同一份原生参数面板和既有恢复路径。
3. [NativeSlicingControls.hpp](../../src/slic3r/GUI/Redesign/NativeSlicingControls.hpp#L13) 按主工具栏与 Gizmo 的总宽判断同行条件。[GLCanvas3D.cpp](../../src/slic3r/GUI/GLCanvas3D.cpp#L11318) 按实际画布宽度扣除层高编辑条的预留空间。目标笔记本在日常缩放、最大化及常规摆盘状态下验证单行。宽度不足时沿用分组换行。若收窄后目标窗口仍分行，记录两组实宽和画布缺口，以实测决定是否另立工具栏调距项。

`RedesignShell` 管理侧栏挂载与宽度，`GLCanvas3D` 管理工具栏布局与命中，原生参数面板和 `Plater` 管理工艺与工程状态。实施阶段用当前 Windows Release 的匹配运行树、独立配置和固定样本副本验收。

### 测试用例

| 编号 | 前置与操作 | 通过标准 |
| --- | --- | --- |
| WIDTH-01 | 用目标 14 寸笔记本和日常 Windows 缩放最大化窗口。用同一工程从智能切片切换到原生，再切回。记录分辨率、实际缩放、窗口客户区、侧栏及画布宽度。 | 两种模式实际左栏同宽，以 372 DIP 为目标。原生常规摆盘的主工具栏与 Gizmo 单行，首尾命令可达。 |
| WIDTH-02 | 在常规摆盘下将窗口拖过单行临界宽度，再恢复。另在可变层高模式下重复。 | 按可用宽度切换单行与两行，工具组、缩略图和曲线条互不遮挡，首尾图标的命中及工具浮层与绘制位置一致。 |
| WIDTH-03 | 原生模式分别检查全局、对象、打印盘及适用的层范围编辑。使用长预设名、长对象名和带单位、覆盖提示的字段，检查纵向滚动、分类及参数搜索。 | 必需操作可见且可正确输入。长名称能识别，数值、单位和覆盖控件完整。搜索结果能滚到并聚焦目标字段。 |
| WIDTH-04 | 在两个模式往返时核对选区、工艺分类和参数值。在可用环境的 100%、125%、150%、200% 下冷启动并检查现有热切 DPI 回归。 | 同一工程、打印盘、对象和已编辑值跟随原生流程恢复。缩放后参数、搜索弹窗、工具栏和滚动布局可用。 |
| WIDTH-05 | 在两种模式用底部「导出文件」切片前另存 3MF，切片后导出当前盘 G-code，并操作「去打印」及键盘焦点。 | 按钮和菜单完整可达，按现有规则响应。已有导出、打印准备和多盘回读结果符合对应回归。 |

定向回归复用 `slic3rutils_tests` 的 `NativeSlicingControls` 与现有挂载布局用例，实窗复用 [WORKSPACE-SLICE-NAV-DPI 等场景](../../tests/gui/CASE_INDEX.md)。将测试条件、首尾命中、字段与出盘文件作为证据。目标屏的单行结论以实测为准。

### 实施与本机验收结果

已在本地工作树实现。`RedesignModelWorkflow` 统一两种模式的 372 DIP 侧栏宽度。`OG_CustomCtrl` 复用工艺面板的紧凑标签宽度处理对象及打印盘参数，重新布局时按换行更新行高和最小尺寸。在本机 3120 × 2080、200% 缩放和最大化客户区 3120 × 1984 px 下，侧栏宽度均为 744 px，原生工具栏单行。常规摆盘和可变层高在窄窗仍可分组换行。

Windows Release 构建及 8 项定向测试通过。四档 DPI 冷启动的实测宽度均为 372 DIP。运行中 150% → 200% 后仍同宽，当前盘和参数编辑区可见。对象层高 0.26 mm 与高度范围上限 3.2 mm 往返保留，「外墙」搜索可定位精准外墙尺寸。两种模式的单盘 3MF、G-code、打印准备和菜单键盘焦点通过。原生双盘另存读回两盘，第 1、2 盘分别导出 100、50 层，切回第 1 盘导出与首次文件一致。

剩余验收包括目标 14 寸笔记本采用不同显示条件时的单行复核、完整长名称读取和热切 DPI 后的搜索及滚动组合。长名测试样本在工作台导入阶段弹出失败提示，侧栏名称显示待替代样本复核。依据用户授权合入 `codex/team/integration` 最后一笔本地提交，本次跳过 AI 提交核对。 [用例报告及截图](../../.tmp/dev/evidence/workspace-sidebar-width-20261211/index.html) · [构建收据](../../.tmp/dev/logs/20261211-123356-440/result.json) · [定向测试](../../.tmp/dev/logs/20261211-124513-332/cpp-tests.log)

### 团队提交与独立审查

2026-12-11 在 `codex/task/workspace-slice-controls-20261211` 将远端集成 `ac75460b00859eff325f40700619a220db06890a` 与本地切片改动无冲突合并，候选为 `741f644faed2fe7ef0f7281d6c9c3e86ccfc00a5`。Windows Release、8 项定向测试、25 项 GUI 工具测试及集成、映射和文档校验通过。当前候选在 200% 实窗确认两模式侧栏均为 372 DIP，最大化单行，窄窗两行。 [PR #111](https://github.com/arsenaltj/OrcaSlicer/pull/111) · [构建](../../.tmp/dev/logs/20261211-134713-107/result.json) · [实窗测量](../../.tmp/dev/evidence/workspace-sidebar-width-20261211/capture-layouts-pr-741f644faa/result.json)

独立审查已交付会话并同步 PR。`PR111-001` 涉及多对象工程再次交接时可能复用缺件工程，专家建议合入前处理。`PR111-002` 涉及从原生切换到智能时画布工具状态可能残留。两项均待开发者决定。 [独立审查意见](https://github.com/arsenaltj/OrcaSlicer/pull/111#issuecomment-7611853101)

### PR111-001 实窗验证

2026-12-11，在 `codex/task/workspace-slice-controls-20261211` 的 PR 候选 `741f644faed2fe7ef0f7281d6c9c3e86ccfc00a5` 用三盘、六对象 3MF 的测试副本复现。首次点击「去切片」后第 1 盘有 3 个对象。删除非末尾对象 `____01_(7)`，返回同一工作台模型再次点击「去切片」，第 1 盘仍只有 2 个对象，界面未提示是否复用。导入日志记录 `resumed current project object=522`。可确认切片入口复用了已删除对象的工程。额外尝试另存取证时遇到外部 3MF 耗材映射提示，本次结论依据实窗对象树、画布与导入日志。后续待确认再次交接时对已编辑工程的预期。 [实窗报告](../../.tmp/dev/evidence/pr111-001-handoff-20261211/report/index.html)

同文件对照原生 OrcaSlicer 2.5.3。删除 `____01_(7)` 后从「准备」切到「预览」再返回，第 1 盘保留 2 个对象。用 Ctrl+O 重新打开原 3MF，Orca 询问是否先保存当前修改，选择「否」继续后，第 1 盘恢复为 3 个对象。样本的外部工艺校验失败，本轮观察了页面切换和对象树。对照结论是页签切换应保留编辑。PR111-001 的范围是工作台「去切片」交接时，复用判断在离开切片页时采集工程版本，并用单个对象验证整份来源。复用已编辑工程的交互语义待确认。 [原生页签往返](../../.tmp/dev/evidence/pr111-001-handoff-20261211/upstream-orca-2.5.3/07-native-back-prepare.png) · [原生保存提示](../../.tmp/dev/evidence/pr111-001-handoff-20261211/upstream-orca-2.5.3/08-native-reopen.png) · [重新打开结果](../../.tmp/dev/evidence/pr111-001-handoff-20261211/upstream-orca-2.5.3/11-native-reloaded.png)

### 单盘切片按钮状态对照

用户要求与 Orca 原生单盘切片行为保持一致。原生 `MainFrame` 以当前盘结果有效性判断是否还需切片，工程或实际切片输入的变化由 Orca 使刀路失效。新 UX 的 `workbench_slice_route` 使用是否有可打印实例判断原生入口可用性，并通过同一条件放行点击处理，遗漏了当前盘已有匹配刀路的状态。相关判断已存在于 PR #111 的集成基线。`PR111-001` 的工程版本守卫则服务于工作台交接复用，在离开切片页时记录版本，无法判断离开前已发生的删除。此复用分支由 PR #111 引入，原生准备和预览共享同一份当前工程。

候选 `741f644faa` 实窗确认原生模式完成后按钮仍可点击。无变化时重复点击到达 `Plater::reslice`，后台返回 `result=0`，页面显示「未能开始切片」。将首层层高从 0.20 mm 改为 0.24 mm 后，旧 G-code 导出与打印入口均失效，正式重切时后台返回 `result=1`。智能模式在同一方案下也能重复点击，本样本未观测到第二次正式后台重启。 [原生实窗回执](../../.tmp/dev/evidence/workspace-single-plate-slice-state-20261211/capture-native-edit/result.json) · [智能实窗回执](../../.tmp/dev/evidence/workspace-single-plate-slice-state-20261211/capture-smart/result.json)

后续按单盘结果是否仍匹配当前盘、模式和有效输入决定启动资格，统一按钮和快捷键检查。工作台的再次交接仍需明确复用已编辑工程的条件。当前处于对照分析阶段。

<a id="workspace-tabs-slice-parity-development-20261211"></a>

### 单盘切片状态与 PR111-001 软件开发方案（已实施，实窗分项验收）

**审批范围。** 审批基线为 `codex/task/workspace-slice-controls-20261211@741f644fae`。范围是新 UX 的当前盘正式切片启动资格，以及工作台再次「去切片」时的同源复用。372 DIP 侧栏、工具栏换行、整份 3MF 另存、当前盘 G-code 导出和打印往返作为相邻回归。`PR111-002` 的画布工具退出状态和初始取景沿各自事项跟踪。

#### A. 对齐 Orca 原生单盘切片

1. **统一按钮、快捷键和执行入口。** 在 `RedesignModelWorkflow.cpp` 的现有切片路由收敛两处判定。按钮刷新读取当前盘、模式和现有状态，点击及 `Ctrl+R` 使用同一判定重新读取现场状态。经过风险确认、试切退出等异步等待后，在实际应用和启动前复核项目、当前盘、模式与输入。失效请求按现有会话取消或拒绝路径收尾。已有匹配结果时正常结束本次命令，保留当前预览及提示状态。
2. **复用原生与智能状态。** `Plater` / `PartPlate` 持有盘位、正式切片和结果有效性。原生切片根据当前盘的模型可切片条件与正式结果判断。智能切片通过 `SmartSlicingFeatureHost` 与现有输入身份核对方案实际内容。`SmartSlicingWorkbenchState.hpp` 的路由同时考虑准备、运行、失败和可重试状态。试切估算或方案档位名称不足以代表正式结果。切换模式或档位后根据真正匹配的结果重新判定。
3. **驱动状态切换。** 可切片且没有匹配结果时启用。已有匹配的正式有效结果、忙碌中和现有校验阻塞时停用。层高、对象或摆放等修改经原生输入失效机制触发刷新。观察准备／预览、切盘、方案更新、撤销、失败和取消后的刷新。G-code 和「去打印」继续用各自的当前盘和预览资格。3MF 另存使用整份工程资格。

#### B. 修正工作台再次「去切片」

1. **保留两个入口的用途。** 左侧「切片」恢复当前工程及仍有效的当前盘预览。首次「去切片」或从不同来源、美颜版本、底座选项发起交接时，按原生导入规则处理。
2. **在交接成功后登记复用凭据。** 在 `RedesignModelWorkflow.cpp` 的原生项目接受及首帧提交成功点登记，`RedesignShell.hpp` 只保留复用当前工程所需的本次凭据。包含来源 ID 和内容标识、外观及底座身份、项目身份、导入对象和实例的完整成员关系、盘归属，并通过现有原生快照或版本数据核对交接后影响复用的编辑。以成功接受时为比对点。优先从原生提交结果获取成员，必要时在 `PlaterWorkbenchImport.ipp` 补充桌面事务回执。多盘身份按实际盘对象核对，当前盘或最后一个对象的存在不足以证明完整性。对缺少可信记录的来源走现有导入确认路径。
3. **同源且已编辑时要求显式选择。** 已批准交互为「继续当前工程」「重新交接」「取消」，建议初始焦点放在「继续当前工程」。继续时保留编辑、盘位和当前有效结果。重新交接走实际来源的导入规则。外部 3MF 按现有流程追加，明确告知可能增加对象。受支持的项目 3MF 使用原有保存或替换确认。取消时保留工作台当前模型及切片工程。选择和原生确认结束后重新校验来源、工程及会话，确认仍匹配后提交。
4. **沿用事务边界。** 只接受当前导入会话对应的工作台请求。用户取消、源文件读取失败、首帧呈现超时和迟到回调沿用现有项目回滚及页面恢复路径。只有成功接受的事务能登记后续复用记录。验证公共适配器的现有守卫及相关打印入口仍遵守各自契约。

| 拟涉及文件 | 改动位置 | 风险和控制 |
| --- | --- | --- |
| [RedesignModelWorkflow.cpp](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L3220)、[SmartSlicingWorkbenchState.hpp](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingWorkbenchState.hpp#L96)、[SmartSlicingFeatureHost.cpp](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2854) | 切片路由、状态投影、实际启动及等待后复核。 | 中。按盘和实际输入判断，覆盖过期命令、合法重切和有效刀路的独立使用。 |
| [RedesignShell.hpp](../../src/slic3r/GUI/Redesign/RedesignShell.hpp#L440)、[RedesignModelWorkflow.cpp 的交接入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1745)、[PlaterWorkbenchImport.ipp](../../src/slic3r/GUI/PlaterWorkbenchImport.ipp#L180) | 交接复用记录、确认、事务接受。原生导入文件按完整回执的实际需要调整。 | 高。通过完整成员及版本核对避免静默缺件，追加和替换复用已有确认和回滚。 |
| [MainFrameWorkspace.ipp](../../src/slic3r/GUI/MainFrameWorkspace.ipp#L1123)、[OrcaWorkspaceAdapter.cpp](../../src/slic3r/GUI/AI/Orca/OrcaWorkspaceAdapter.cpp#L226) | 原生可用性、快捷键转发和现有版本守卫的参考与回归入口。 | 观察旧入口及共享守卫消费者的兼容性。 |
| [test_post_generation_workbench.cpp](../../tests/slic3rutils/test_post_generation_workbench.cpp#L1538)、[GUI 用例目录](../../tests/gui/CASE_INDEX.md)、[工程导航](../AI_ENGINEERING.md) | 审批后补充定向判定测试、登记监督实窗场景，同步两个入口的使用规则。 | 基于现有设施核对真实流程。 |

#### 实施顺序与验证方式

先统一单盘切片判定与刷新，完成 A 组定向回归。再实现交接凭据和审批后的确认交互，完成 B 组回归。两项均在现有 PR 分支开发。使用本 checkout 的 Windows Release 增量构建，复跑相应 C++ 标签和既有导出／打印用例。GUI 使用匹配的 EXE、DLL、资源与独立配置。下列用例为待执行定义，审批前的实窗记录用于复现对照。测试结束记录候选 SHA、样本哈希、逐步骤预期和观察、截图及必要产物。缺少现有可控的失败触发条件时，区分定向注入覆盖与真实主窗口覆盖。

#### 定向自动测试

| 编号 | 测试输入 | 断言 |
| --- | --- | --- |
| AUTO-01 | 切片路由依次输入可切片、有效且匹配、失效、忙碌、失败可重试和原生校验阻塞。 | 原生与智能路由均按实际资格返回可启动、可重试或不可用。两种触发方式消费同一判定。 |
| AUTO-02 | 使用相同档位但不同实际参数、不同盘的结果、仅有试切估算，以及同盘同输入的正式结果。 | 仅同盘且实际输入匹配的有效正式结果阻止重复启动。 |
| AUTO-03 | 两次发出相同正式请求，或在等待期间更换盘、工程或待应用输入。 | 当前代次最多分派一次，失效请求退出且释放准备状态，当前请求可重新提交。 |
| AUTO-04 | 用首帧已接受的多盘交接记录依次核对完整集合、删除对象、删除实例、移动至另一盘、外观变化和项目更换。 | 完整且可证实未编辑时允许复用，其余情况要求显式处理或走现有导入入口。 |
| AUTO-05 | 原生项目已暂存，分别送入取消、首帧失败、过期完成及有效接受。 | 取消和失败恢复本次事务，过期完成无法写入复用记录，成功凭据对应已接受的项目和来源。 |

实施后在现有 `PostGenerationWorkbench`、`WorkbenchImportUiGuard`、`NativeSlicingControls` 和 `SliceExport` 相关覆盖中选择对应测试执行。状态与事务的自动断言和主窗口的实际操作分别记录。必验是切片完成后的重复触发、输入改变后的重切、已编辑工程显式确认及取消恢复。

#### Windows 实窗测试用例

**样本。** S1 为原生模式可正常切片的单盘方块工程，复用已确认首层层高为 0.20 mm 的副本。S2 为两个盘有不同层数的工程，其中一盘可在完成切片后单独改摆放。S3 为复现 `PR111-001` 的三盘、六对象外部 3MF，第 1 盘含 3 个独立对象。S4 为受支持的 Honor Forge 工程 3MF，含至少两个可识别的对象或实例。智能测试使用已有合法本地方案或已归档方案。

| 编号 | 前置与实际操作 | 通过标准与证据 |
| --- | --- | --- |
| SLICE-01 | S1 进 Orca 原生切片。点击「开始切片」后立即尝试重复点击及 `Ctrl+R`。等待正式预览就绪后再操作一次。 | 待切片时按钮可用。运行与完成后按钮禁用。一次正式任务，完成后沿用同一预览，界面保持切片完成状态。保留按钮、状态和任务日志。 |
| SLICE-02 | 延续 SLICE-01，把首层层高从 0.20 mm 改到 0.24 mm。检查按钮和导出菜单，用 `Ctrl+R` 发起重切，再验证导出和打印准备。 | 旧刀路的 G-code 导出及「去打印」停用，3MF 仍可另存。重切实际启动一次。新结果就绪后切片键置灰，导出和打印准备恢复。回读新 G-code 和已应用参数。 |
| SLICE-03 | S2 先切盘 1，切到未切的盘 2 后切片。只修改盘 2 的一个对象摆放，在两盘间往返。 | 盘 1 与盘 2 的按钮和结果随各自状态更新。盘 2 失效时，仅盘 2 待重切。盘号、预览和导出文件对应选中盘。 |
| SLICE-04 | S1 在智能模式完成某一方案。重复点击和按快捷键，随后切换为实际输入不同的方案和原生模式，分别显式启动。 | 同一有效方案下禁用启动。输入不同且满足现有启动条件时可切片。推荐或试切结果仍区分于可导出的正式刀路。 |
| SLICE-05 | 选中智能方案后更新同档位的实际参数。在准备阶段通过取消或修改输入触发旧请求失效，再以当前方案切片。 | 同档位的新输入按新身份判断。旧请求无法在等待后使用过期参数启动，界面可恢复并接受合法重试。以方案实际参数和任务日志核对。 |
| SLICE-06 | 使用可让任务持续数秒的样本取消正式切片，随后用已有可恢复失败样本验证诊断与重试。另测空盘及只读刀路视图。 | 忙碌中阻断新任务。取消或失败后按现有资格允许重试。空盘和只读刀路不产生新切片任务。 |
| HANDOFF-01 | S3 首次从工作台「去切片」。通过左侧 Tab 回工作台，保持来源和工程内容，再次点击「去切片」。 | 首次交接 3 盘 6 对象。二次交接后盘、对象与实例集合一致，无重复追加。核对导入次数和撤销记录。 |
| HANDOFF-02 | S3 首次交接后，在切片页删除第 1 盘的 `____01_(7)`。返回同一工作台来源，再点击「去切片」，确认后选择「继续当前工程」。 | 以可见提示告知当前工程已编辑。选择继续后第 1 盘保持 2 个对象，保留用户删除及撤销记录。直接从左侧「切片」往返时保留同一工程。 |
| HANDOFF-03 | 用 S3 独立副本重做删除场景，选择「重新交接」。再以删除原来最后登记对象作为变体。 | 两种删除都进入显式处理，不依赖被删对象的位置。按外部追加规则交接完整来源，核对新导入对象、实例及盘的对应关系。已有对象只受用户确认的导入操作影响。 |
| HANDOFF-04 | S4 首次交接后在切片页编辑。再次「去切片」后分别执行取消，以及重新交接后在原生替换确认中取消。第三次确认重新交接及替换。 | 两种取消都保留已有工程，工作台来源仍可交接。确认替换后工程对象、实例及盘组与保存的源工程匹配。记录各分支的工程和撤销状态。 |
| HANDOFF-05 | S3 首次交接后保留源文件，分别以工作台外观变化、底座选项变化及另一模型作为第二次交接输入。 | 按实际选定来源进入现有交接流程，交接凭据随被接受的来源更新。核对外观、底座和盘归属。 |
| HANDOFF-06 | 在现有受控条件下分别触发读取失败、待首帧时取消、首帧超时、事务已取消后回调到达。随后用原来源重试。 | 失败可见，原工程、工作台和撤销边界可恢复。迟到回调不提交项目。再次交接仅复用已成功接受的工程。 |
| ADJACENT-01 | 在同一候选验证 372 DIP 侧栏的常规／窄窗布局，从两种模式走 3MF 另存、当前盘 G-code 和「去打印」往返。 | 布局和功能符合既有验收。3MF 读回整份工程，G-code 对应当前有效盘，返回切片保持当前有效预览。 |

#### 本地实施与验收

2026-12-11 用户确认开始实施。基于 `741f644fae` 的本地候选完成单盘启动资格、快捷键复核和 `PR111-001` 同源再次交接。同源判断使用首帧接受后的工程撤销位置、配置与完整盘位成员。当前候选 DLL SHA-256 为 `7f9b1565c25fbd733b498e785e915ecd4b0eb62ac395b85551439fd8e2a51984`。Windows Release 和 138 项定向 C++ 测试通过。 [构建收据](../../.tmp/dev/logs/20261211-204828-884/result.json) · [测试日志](../../.tmp/dev/logs/20261211-205615-262/cpp-tests.log)

实窗核对了完成后重复触发、改参后 Ctrl+R 重切、双盘导出、智能方案和模式切换。三盘样本无编辑时直接复用，删除非末尾对象后出现三个确认选项。选择继续保留删除，取消留在工作台，重新交接调用原生追加。受支持的双盘工程在取消替换后可重试，确认恢复后另存回读与源工程的成员及摆放一致。两模式的侧栏、3MF、G-code 和打印准备往返通过。 [验收报告](../../.tmp/dev/evidence/slice-parity-fix-20261211/index.html)

剩余项按报告逐条登记。主要包括快速重复点击的忙碌窗口、同档位变参、运行中取消与失败重试、外部追加结果完整回读、首次呈现故障及回调过期。当前候选保存在本地工作树。`PR111-002` 和相机事项仍按各自状态跟踪。

#### PR111-001 减少再次交接弹框

用户提出「评估下是否能够默认选择”继续当前工程“，不用做弹框显示？」并要求先保证既有缺件问题得到解决。实窗样本在默认继续时仍保留第 1 盘的两个对象。若对所有已编辑的同源项目自动执行继续，原来从三个对象变为两个对象后的静默复用会再次发生。

建议把无弹框继续限定为同一来源、同一工程，且实际交接成员完整的情况。工艺参数或同盘摆放变化可随当前工程保留。发现来源对象或实例缺失、盘归属无法确认时，沿用已验证的显式选择。当前候选记录的是交接接受时整份工程，后续若要精确区分无关对象的编辑，需能证明本次实际交接的对象、实例与盘关系。在证据不足时采用保守判断。首次、新来源和工程切换按已有导入规则走。若要求对缺件场景也取消新增弹框，需保留可见的重新交接选择，且沿用原生追加或替换确认。用户已批准按交接成员完整性缩小弹框触发范围。

验收用同源未改动、仅改参数或同盘摆放、删除非末尾对象、删除实例或移动到其他盘、换来源、外部 3MF 追加和受支持工程替换核对。在缺件场景验证默认动作无法让用户误以为已重新导入完整来源。 [原修复实窗报告](../../.tmp/dev/evidence/slice-parity-fix-20261211/index.html)

本地实现从原生导入事务接受点取得本次导入的对象身份。追加工程时记录实际新增对象，恢复项目时记录整份载入工程的对象。切片页以成功呈现时的对象、实例和盘归属作为无弹框资格。确认框打开后的版本复核仍覆盖整份当前工程。

2026-12-11 Windows Release 构建和 153 项 C++ 定向测试通过，运行 DLL SHA-256 `2e2ddeeb20ebecdb9b164d4bfdd60237f1f60c61a26a43569499bf262aa7c8c7`。三盘实窗确认改首层层高、同盘拖动和删除上次导入遗留对象后可直接进入。删除本次来源对象仍提示，重新交接后原生追加事务完成。支持的双盘项目跨盘移动实例后弹框，取消及切片页签往返后另存回读一致。单盘完成状态、改参重切、G-code 与打印准备也已复测。外部追加的完整成员回读和前轮异步边界保留待补。 [本轮报告](../../.tmp/dev/evidence/workbench-handoff-fewer-dialogs-20261211/index.html) · [构建收据](../../.tmp/dev/logs/20261211-223605-137/result.json)

#### 2026-12-12 补充验收

沿用上轮 Windows Release 候选和三盘外部 3MF 副本。通过实窗耗材映射以单槽完成结构验收。`HANDOFF-03` 的非末尾对象删除分支已完成追加回读。原工程剩 5 个对象，重新交接追加来源的 6 个对象和 6 个实例，最后为 6 盘 11 对象 11 实例。新盘内的相对摆放、朝向和缩放保持一致。原第 3 盘随盘网格平移，实例的盘内位置保持一致。删除末尾对象变体仍保留在用例中。 [结构回读](../../.tmp/dev/evidence/workbench-handoff-final-acceptance-20261211/comparison.json)

`HANDOFF-06` 实窗核对了提交后、首帧显示前取消。取消前后另存的 3 盘 5 对象及实例变换、盘归属一致。工作台保留来源，重新交接成功。43 项定向自动回归通过，覆盖首帧时限、页面过期回调、原生事务收尾及撤销历史。读取失败和真实视口超时仍待实窗。 [取消与重试日志](../../.tmp/dev/evidence/workbench-handoff-final-acceptance-20261211/rollback-readback/workbench-import-trace.log) · [CTest 日志](../../.tmp/dev/evidence/workbench-handoff-final-acceptance-20261211/transaction-tests.log)

`SLICE-01` 补验运行中重复点按钮和按 Ctrl+R。按钮禁用，期间仅启动一次后台任务。`SLICE-06` 的运行中取消样本完成较快，本轮未抓到可取消窗口，后续用耗时更长的样本复测。 [补充验收报告](../../.tmp/dev/evidence/workbench-handoff-final-acceptance-20261211/index.html)

#### 2026-12-12 读取失败、视口超时与切片取消验收

沿用 `741f644fae` 的相同本地 Windows Release 候选。`HANDOFF-06` 读取失败分支通过。短时锁住隔离配置中的归档副本，交接时应用提示无法读取。失败前后的另存文件回读为 3 盘、5 对象、5 实例，模型、摆放和全部项目配置一致。解除文件占用后，重新交接成功。 [实窗报告](../../.tmp/dev/evidence/slice-handoff-boundary-acceptance-20261212/report/index.html)

`HANDOFF-06` 的完整工程回滚判定未通过。原生事务提交后，把隔离实例的切片画布暂时调整为零尺寸触发约 15 秒视口超时。应用回到工作台。原工程的模型、摆放和盘归属恢复，重新交接也成功。3MF 配置回读发现第 2、3 盘的 `wipe_tower_x` 和 `wipe_tower_y` 从 `(165, 246.8)` mm 变为 `(40, 200)` mm。复查上一轮首帧前取消的两个 3MF，复现相同的坐标差异。初步定位到原生撤销在塔位数组大小变化时重设默认值，并在恢复首个不同盘后退出循环。后续修复与实窗回归应覆盖逐盘塔位和项目配置，含手动指定塔位的多色样本。 [配置对照](../../.tmp/dev/evidence/slice-handoff-boundary-acceptance-20261212/comparison.json) · [对应源码](../../src/slic3r/GUI/PlaterUndoRedo.ipp#L277)

`SLICE-06` 的运行中取消与重切分支通过。使用 196 个柱体的本地测试 3MF。正式切片中重复点击并按 `Ctrl+R` 后仍只有一次任务启动，随后点击取消，程序提示取消并停用 G-code 导出。再次启动，正式切片成功，恢复打印入口。其他用例继续按原表跟踪。 [切片日志](../../.tmp/dev/evidence/slice-handoff-boundary-acceptance-20261212/capture-native-long/result.json)

#### 2026-12-12 擦料塔坐标差异来源

原生 OrcaSlicer 2.5.3 的 Windows 实窗以三个盘各自不同的擦料塔坐标执行新增第 4 盘及 `Ctrl+Z`。3MF 回读确认撤销前后均为 3 盘、6 对象，塔位分别保持 `(65, 210)`、`(83, 185)`、`(101, 160)` mm。上游 `v2.5.3` 的原生撤销循环会逐盘恢复。本地分支在该循环写回第一个不同的盘后执行 `break`，这段逻辑从旧原生代码继承，移动到 `.ipp` 之前已存在。新 UX 的首帧前取消和超时通过同一原生撤销路径触发该差异。 [原生回读与源码对照](../../.tmp/dev/evidence/orca-253-wipe-tower-undo-20261212/comparison.json)

<a id="workbench-slice-restore-wipe-tower-20261212"></a>

#### HANDOFF-06 多盘擦料塔恢复（本机实施与验收通过）

沿用 `codex/task/workspace-slice-controls-20261211` 的本地修复候选。`Plater` 负责应用撤销快照。快照中的 `model.wipe_tower.positions` 提供逐盘坐标，`PresetBundle::project_config` 中的 `wipe_tower_x` 和 `wipe_tower_y` 供画布、切片及 3MF 保存使用。普通撤销和重做，以及工作台首帧前取消和超时回滚，共用原生恢复路径。 [本地配置对照](../../.tmp/dev/evidence/slice-handoff-boundary-acceptance-20261212/comparison.json) · [原生 OrcaSlicer 2.5.3 对照](../../.tmp/dev/evidence/orca-253-wipe-tower-undo-20261212/comparison.json)

**源码改动。** 在 FFF 工程的 `Plater::priv::undo_redo_to()` 中对齐 OrcaSlicer 2.5.3，删除写回第一组不同塔位后的 `break`。盘数变化时，沿现有逻辑调整 X、Y 数组长度，再按快照遍历并恢复每个盘的坐标。循环结束后沿现有 `need_update` 路径统一刷新当前盘切片上下文及预览。修复范围限于逐盘坐标写回。 [修改文件](../../src/slic3r/GUI/PlaterUndoRedo.ipp#L277) · [上游同版本源码](../../.tmp/dev/evidence/orca-253-wipe-tower-undo-20261212/orca-v2.5.3-Plater.complete.cpp#L15528)

**相关入口。** `PlaterWorkbenchImport.ipp` 负责接收导入事务取消或失败并请求精确回滚，`PlaterAIFeatureHosts.ipp` 将对应快照交给原生撤销。两处列为调用链检查和实窗回归入口。C++ 定向回归复用 `ProjectConfigUndo`、`WorkbenchImportUiGuard` 和工作台页面生命周期用例。逐盘坐标由真实窗口另存的 3MF 直接回读。 [工作台导入回滚](../../src/slic3r/GUI/PlaterWorkbenchImport.ipp#L56) · [快照回滚入口](../../src/slic3r/GUI/PlaterAIFeatureHosts.ipp#L152) · [撤销事务测试](../../tests/slic3rutils/test_project_config_undo.cpp#L93)

改动面小，验收风险为中等，因为原生撤销、重做和交接回滚共用这一段代码。重点核对坐标数组缩短与扩展、同一盘的 X/Y 对应关系、原生旧操作的撤销历史，以及回滚后保存的工艺和塔位来源。

| 用例 | 前置与操作 | 通过标准 |
| --- | --- | --- |
| TOWER-01 原生撤销与重做 | 三盘工程设置三组不同且有效的塔位。原生入口新增第 4 盘，记录四盘坐标。按 `Ctrl+Z` 后另存，再重做并另存。 | 撤销后盘数由 4 回到 3，逐盘坐标与新增前一致。重做后四盘坐标与撤销前一致。核对对象、实例变换和盘归属。 |
| TOWER-02 首帧前取消 | 复用 `HANDOFF-06` 的三盘外部 3MF，先保留删除后 3 盘、5 对象的工程并另存。确认重新交接，日志记录工程提交和视口暂存后、首帧显示前点击取消。返回切片页另存。 | 回到工作台，取消的事务没有显示首帧。回滚前后 3 盘、5 对象、5 实例及其变换、每盘塔位和项目配置一致。同一来源可重新交接。 |
| TOWER-03 视口超时 | 同一已编辑工程发起重新交接。在隔离窗口中复用已验证的画布零尺寸触发方式，等待超时提示。恢复画布后另存，再用原来源重试。 | 超时后回到工作台，回读确认每盘塔位及工程设置完整恢复。原试次没有显示首帧，重试可正常进入切片页。 |
| TOWER-04 多色手动塔位 | 使用实际启用擦料塔且多个盘有不同手动塔位的可切片多色工程。记录每盘 X、Y 和塔位来源。复测一次盘数变化后的原生撤销及一次已提交的工作台回滚。另存回读后切片核对塔位。 | 多个盘的坐标和自动或手动来源与基线逐盘一致。正式预览中的擦料塔与回读的对应盘位置一致。 |
| TOWER-05 相邻回归 | 使用正常单盘工程修改摆放再撤销，复核塔位、原对象和可切片状态。成功交接多盘工程后重新选择当前盘，复核已有 3MF 另存和有效刀路的 G-code 导出。 | 单盘撤销可用。成功交接的盘归属、工程另存和当前盘导出符合已有规则。 |

审批后增量构建 Windows Release，执行相关 C++ 标签回归，再使用匹配的 EXE、DLL、资源及独立配置实测。TOWER-01 到 TOWER-04 的验收以真实保存的 3MF 为准，逐盘对比 `wipe_tower_x/y`、塔位来源、成员和变换。配置按字段比较，并核实项目路径等保存过程产生的元数据差异。保存候选源码指纹、运行 DLL 哈希、样本哈希、截图、回滚日志和读取结果。 [当前失败与复现记录](../../.tmp/dev/evidence/slice-handoff-boundary-acceptance-20261212/report/index.html)

**2026-12-12 验收结果。** Windows Release 基于 `741f644faa` 加本地候选完成构建，39 项定向 C++ 测试通过。同一运行树在独立实窗配置下完成 `TOWER-01` 至 `TOWER-05`。三盘新增第四盘后，撤销和重做均恢复逐盘塔位。首帧前取消和视口超时均完整恢复原 3 盘、5 对象、5 实例及其项目配置，原来源重试成功。双盘多色样本在原生撤销和交接超时回滚后保留 `(65, 202)` 与 `(92, 220)` mm 的手动塔位，两盘 140 层预览的 G-code 刀路与各自坐标相符。单盘摆放撤销与双盘成功交接后逐盘导出也通过。 [实窗报告](../../.tmp/dev/evidence/slice-wipe-tower-restore-20261212/index.html) · [逐字段回读](../../.tmp/dev/evidence/slice-wipe-tower-restore-20261212/comparison.json) · [刀路回读](../../.tmp/dev/evidence/slice-wipe-tower-restore-20261212/toolpath-verification.json)

构建的原生源码指纹为 `0358816b737b69b9507144b1e8730c120715b852ca076b7f48d518c3b24b3866`，运行 DLL SHA-256 为 `46c405b36e76e1e0be6950f6c2ca945f4397c7c410e22676033387c00856549f`。该证据对应同步团队最新基线前的本地候选。 [构建结果](../../.tmp/dev/evidence/slice-wipe-tower-restore-20261212/build-result.json) · [运行树身份](../../.tmp/dev/evidence/slice-wipe-tower-restore-20261212/runtime-state.json)

本轮按用户授权将本地修复 `8b0dae7324` 纳入 PR #111。团队基线 `57ee8082df` 已集成外部 3MF 原生按盘追加和荣耀套装叠色事务。冲突收口保留原生追加、耗材回滚及提交时的项目身份检查，复用继续以这次交接实际新增的对象为准。基线变化后的验证随同一 PR 记录。

#### PR #111 已更新，合并候选待验证

本地修复 `8b0dae7324` 随普通合并提交 `f7f1fe6b83` 推送至原 [PR #111](https://github.com/arsenaltj/OrcaSlicer/pull/111)，目标基线 `57ee8082df`，PR 为草稿。文档同步、SDK 源码交付边界、diff 检查及 GUI 运行器 8 项离线测试通过。AI 集成检查在团队基线现有的 CMake 加行预算失败。Windows 默认配置停止在依赖告警目录查询，启用 `SLIC3R_BUNDLED_WARNINGS` 后编译停止在 MCUT 头文件查找。合并候选的定向 C++ 与实窗复验等待基线修复。 [配置日志](../../.tmp/dev/logs/20261212-112201-509/configure.log) · [编译日志](../../.tmp/dev/logs/20261212-112409-226/build.log)

独立审查已同步并回读。`PR111-001` 的缺件静默复用机制已在合并候选源码修正，留待实窗复验。`PR111-002` 的画布工具状态残留待决定。`PR111-003` 为新增发现，智能切片同档位更换实际参数时可能仍可导出上一份正式刀路。此项待实窗验证及决定。 [独立审查](https://github.com/arsenaltj/OrcaSlicer/pull/111#issuecomment-7643465910)


<a id="pr111-merged-acceptance-20261212"></a>

#### 2026-12-12 PR #111 合并候选 Windows 续验

`f7f1fe6b83` / 团队基线 `57ee8082df`。复用当前 checkout 的 Windows 构建目录。清除本机过期的 `MCUT_INCLUDE_DIR` 缓存后，CMake 从已校验的外部依赖目录恢复头文件路径。使用现有 `SLIC3R_BUNDLED_WARNINGS=ON` 完成 Windows Release 构建。运行 DLL SHA-256 为 `c0aa62dfb32652e2ceee0a8b95515b8367ccbd1d987f16d7949569e2f5c54e9c`，59 项定向 C++ 测试通过。默认第三方告警目录问题和团队基线 CMake 行数预算失败仍待处理。 [构建及测试证据](../../.tmp/dev/evidence/pr111-merged-acceptance-20261212/index.html)

`TOWER-01` 至 `TOWER-05` 在合并候选实窗全部通过，包含逐盘坐标、手动塔位、工程配置和刀路回读。`PR111-001` 复验确认同源完整成员直接继续，缺件显式确认。删除非末尾对象后可继续当前工程，也可重新交接并按盘追加。追加后回读为 6 盘、11 对象、11 实例。来源读取失败、提交后首帧前取消与视口超时均完整回滚并可重试。继续与回滚证据包含实际保存的前后 3MF。原生和智能切片的重复启动、原生改首层层高后重切、长样本取消后重切、双盘输出、项目另存、空状态和打印确认导出已复测。第一次长样本重切触发预览超时，隔离重试完成。 [实窗验收报告](../../.tmp/dev/evidence/pr111-merged-acceptance-20261212/index.html)

`PR111-002` 实窗失败。可变层高编辑切到智能后，面板与编辑条残留。随后同一实例异常退出，Windows 记录 `0xc0000005` 和 `0xc000041d`，具体位置待符号定位。独立剖切步骤也复现面板关闭后画布仍保持剖切。`SLICE-03` 在共享对象的双盘工程中失败，移动第 2 盘实例后切回第 1 盘，原有效结果被重新应用流程判为失效。独立对象对照样本打开时有弹窗阻塞。`PR111-003` / `SLICE-05` 仍需构造合法的同档位不同实际参数对照。旧工程替换用例需走当前有效的原生打开入口，目标 14 寸硬件与其它剩余变体按报告逐项跟踪。 [失败与未决用例](../../.tmp/dev/evidence/pr111-merged-acceptance-20261212/index.html)


<a id="pr111-crash-and-plate-cause-20261212"></a>

#### 2026-12-12 PR111-002 崩溃定位与 SLICE-03 双盘对照

同一 Windows Release 候选 `f7f1fe6b83`，运行 DLL SHA-256 `c0aa62dfb32652e2ceee0a8b95515b8367ccbd1d987f16d7949569e2f5c54e9c`，19,666 个运行文件匹配。 [诊断报告](../../.tmp/dev/evidence/pr111-root-cause-20261212/index.html)

`PR111-002` 的崩溃根因已确认。打开可变层高后直接切到智能切片，Windows 再次记录 `0xc0000005` 与同一模块偏移 `0x2cf3663`。匹配 PDB 和机器指令定位到可变层高浮层的 `get_item("layersediting")->render_left_pos`。新 UX 切换模式禁用原生主工具栏，`get_item()` 在禁用时返回空，浮层仍按编辑对象状态绘制并解引用。先退出层高工具再切换、切回及关闭窗口均通过。剖切残留同样源自模式退出，入口只清除 `panel_open`，剖切仍读取非零 `ratio`。受影响状态由画布持有，模式适配器调用退出路径。 [符号解析](../../.tmp/dev/evidence/pr111-root-cause-20261212/fault-symbols.txt) · [发生异常的指令](../../.tmp/dev/evidence/pr111-root-cause-20261212/fault-instruction.txt) · [复测 Windows 事件](../../.tmp/dev/evidence/pr111-root-cause-20261212/layer-crash-repeat/windows-application-error.txt)

`SLICE-03` 的独立对象用例通过。用同一网格、缩放、初始摆放和工艺建立对照，两组只改变两盘是否共享同一个对象。独立对象只改变第 2 盘实例的 X/Y，第 1 盘 100 层 G-code 可再导出且 SHA-256 一致。共享对象的两个不同缩放实例分别位于两盘。拖动第 2 盘后 3MF 回读确认第 1 盘实例的 Z 从 10 mm 改为 5 mm。既有 `Selection::synchronize_unselected_instances()` 对 FFF 兄弟实例同步 Z 平移分量，`GLCanvas3D::do_move()` 提交画布中的实例变换。第 1 盘按变更后的 Z 重新应用，原生切片层确认打印对象已变并使旧结果失效。两组的第 2 盘均需重切并导出不同的 50 层刀路。共享实例行为按其既有同步语义另行跟踪。 [3MF 与 G-code 对照](../../.tmp/dev/evidence/pr111-root-cause-20261212/comparison.json) · [独立对象盘 1 应用](../../.tmp/dev/evidence/pr111-root-cause-20261212/capture-native-independent/plate-1-apply.log) · [共享实例盘 1 应用](../../.tmp/dev/evidence/pr111-root-cause-20261212/capture-native-shared/plate-1-apply.log)


<a id="pr111-native-tool-exit-20261212"></a>

#### 2026-12-12 PR111-002 修复与模式隔离评估

`PR111-002` 已在本地修复。`GLCanvas3D::show_native_slicing_tools()` 在禁用工具栏前结束层高编辑、恢复通知位置并把剖切比例归零。层高浮层绘制先确认工具栏项可用。已提交到模型的层高曲线随项目保存。候选基于 PR #111 的 `f7f1fe6b83` 加本地修复，Windows Release 和 22 项 C++ 定向回归通过。实窗连续切换、重开层高工具及剖切均成功，切换前后 3MF 的层高曲线 SHA-256 一致。 [实窗复验](../../.tmp/dev/evidence/pr111-native-tools-fix-20261212/index.html)

用户提出智能切片和 Orca 原生切片跨模式重切。实窗核对同一盘经过智能、原生、智能，换模式后两次均需要显式重切。待切期间 G-code 和打印资格禁用，工程可另存，目标模式切片后恢复输出。一次包含原生导出后立即切回智能的组合在禁用检查通过后出现智能预览等待超时，后续独立双向用例通过，原组合留待复核。跨模式重切无法避免 `SLICE-03` 共享实例的摆放变化，后者在原生模式内已发生。建议保留当前模式刀路资格规则，若产品要求纯 XY 平移保持另一盘的 Z，单独评审实例变换同步、撤销重做及逐盘失效语义。 [模式隔离证据](../../.tmp/dev/evidence/pr111-native-tools-fix-20261212/capture-smart-isolated/result.json)


#### 2026-12-12 SLICE-03 原版 OrcaSlicer 2.5.3 对照

使用同一双盘工程和 Windows 原版 OrcaSlicer 2.5.3。在「准备」只拖动第 2 盘实例，第 1 盘实例 Z 从 10 mm 变到 5 mm，撤销恢复到 10 mm。两盘归属一致。另一次先切第 1 盘再拖第 2 盘，原版日志记录第 1 盘旧结果从有效变为失效。进入「预览」时，原版启动新一轮切片，第 1 盘预览由 100 层变为 75 层。

原版 `Selection.cpp` 的实例平移同样调用实例同步，并将选中实例的 Z 平移分量写给同对象的其他实例。`SLICE-03` 共享实例分支归入 Orca 原生摆放行为。PR #111 沿用该规则。用户确认该场景沿用 Orca 原生规则，暂缓修改共享实例的 Z 同步。 [原版实窗、源码及回读](../../.tmp/dev/evidence/orca-253-shared-instance-20261212/index.html)

<a id="workbench-3mf-policy-20261208"></a>

## 2026-12-08 工作台与原生打开共用 3MF 导入规则

归档原件的 Honor Forge 工程版本标记决定导入方式。外部和无标记 3MF 在工作台按盘预览，「去切片」沿用原生几何导入，将模型按原尺寸和盘组追加到当前工程，使用当前打印机、耗材和工艺预设。旧历史在交接时重新识别原件。美颜子面的槽位按对象、实例、部件和源面映射写入。

受支持的 Honor Forge 工程按原生方式恢复盘位、预设和已保存涂色。版本不兼容或预设不可恢复时，沿用「仅导入模型数据」和「取消」。外部 3MF 的信息提示复用生成完成 Toast，在工作台首帧就绪或原生追加成功后于窗口顶部显示 3 秒。历史重开和切盘沿用已有提示状态。

第三方工程加载和主动选择第三方机型仍可能启用通用 Orca 适配器。打印页继续通过独立 Honor Forge 发现获取设备，确认换机后返回原盘重新切片。

定向回归覆盖标记识别、盘组去重、涂色优先级和取消。双盘 Bambu 与无标记文件的追加、有效标记工程恢复、缺预设回退和虚拟打印机发现均有隔离实窗记录。 [本轮验证](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-3mf-policy-20261208/verification.md) · [隔离入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workspace-tabs-20261208/打开三页签隔离验证.cmd)

<a id="workbench-ai-color-mixing"></a>

## 工作台 AI 配色与荣耀套装叠色

2026-12-11 在 `task/upstream-backport-followups-20261205` 先以 `d1f92ade23b` 固化常驻页面、Windows 还原和边框修复，再本地合入 `task/workbench-ai-color-mixing@d59758c0e3`。来源包含配色快照 `2125932dc3` 及团队同步中的人物参考图肤色还原。工作台使用常驻历史栏和对照标题的视口内布局。 [合并验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-color-mixing-merge-20261211/verification.md)

- 基线为 `f55ea0aa8db`，实现分支为 `task/workbench-ai-color-mixing`。工作台统一呈现自动推荐与手动改色，沿用历史色卡的原色分组和锁定信息。
- 荣耀人物及萌宠套装在已应用的模型实体槽上生成叠色候选。保留语义与局部涂色。候选使用原生耗材槽号，经显式应用进入工程和切片。
- Windows Release 和 186 项定向测试通过，覆盖旧色卡、耗材事务、双盘 3MF 和 Honor Forge 虚拟槽的实际刀路。萌宠样本实窗完成 5→8→5，应用后以桌面「打开工程」重开，恢复六实体槽和三条叠色配方。人物样本实窗测试覆盖近色回退，目标 10 色时实际使用 7 色。语义命中后的实窗效果和打印色差待补验。 [打印与颜色边界](../domain/printing-color-boundaries.md#荣耀套装叠色)

- 配色导入、荣耀套装应用及实体耗材改色前核对切片盘引用。受影响的耗材或混色仍有引用时，提示对应盘与模型。解除引用后重试，移除多余的原生混色槽。等效配方继续复用，留存的配方槽号可随原生事务移动。
- Windows Release 构建成功，342 项定向测试通过、1 项跳过。实窗核对了 AI 导入和实体改色的占用提示、解除引用后的 14→6、撤销重做与 3MF 回读。萌宠套装实窗 5→8→5，应用配方仅使用前五个实体槽，降色后释放引用可从 9 槽回到 6 槽。

- 原色对照在左右视口内显示「当前模型」和「原贴图」，出入对照时使用相同的画布边界。对照期间收起模型信息和检查结果，退出时根据当前模型状态恢复。导入记录标明无原始颜色时停用对照。Windows 实窗覆盖历史栏收展、无原色 STL 和美颜返回。

- PR #113 审查修复。荣耀套装确认「去切片」时，耗材配方和模型追加进入同一撤销记录。外部 3MF 的未编辑盘沿用源颜色，缺少或存在多个精确匹配时交给原生耗材映射确认。共用对象的实例按各盘使用的色卡拆分。 该批工作区改动已纳入 	ask/upstream-backport-followups-20261205 的本地组合版。 [隔离验证记录](/D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-color-mixing-refresh-20261211/verification.md)

<a id="external-3mf-workbench-handoff-20261210"></a>

## 2026-12-10 外部 3MF 去切片沿用当前预设

本次修复在 `task/external-3mf-workbench-handoff` 进行，基于 `task/upstream-backport-followups-20261205@1e3a3d071d8`。当前独立工作树负责 Plater 工作台导入、定向回归和维护文档。页面过渡开发在原分支接续。

导入工作台的 3MF 通过「去切片」按原生外部模型规则追加到当前工程，保留几何、盘组、可读颜色及已保存的美颜涂色，使用当前打印机、工艺和耗材预设。带工程标记的样本和旧历史沿用同一交接，去切片时省去工程替换及自定义预设确认。桌面「打开工程」按原生规则恢复受支持的 Honor Forge 工程。

Plater 在后台核验归档并准备模型，主线程完成追加，切片首帧事务使用本次导入的原生快照。Windows Release 构建及运行检查通过。22 项定向回归通过，覆盖双盘带标记和无标记 3MF、同色槽位与子面涂色，以及取消和首帧回滚。隔离主窗已载入带工程标记的双盘样本，实窗交接和另存回读待验证。 [构建回执](../../.tmp/dev/logs/20261210-173659-021/result.json) · [定向回归](../../.tmp/dev/logs/20261210-173446-527/cpp-tests.log)

<a id="workbench-pr106-fixes-20261208"></a>

## 2026-12-08 PR #106 审查修复

- **PR106-001**　外部模型去切片复用原生后台任务。归档校验、文件解码及分面准备支持取消。恢复工程的确认留在主线程，确认结束后复核当前请求、资产和工程，再进入原生提交与首帧事务。
- **PR106-002**　同一对象的多个实例各自保留已保存的子面和耗材槽位。相同涂色和底座的实例共用对象，差异实例独立写入，盘组和层高曲线随对象重新绑定。已变更盘的旧刀路需要重新生成。
- **PR106-003**　「增加底座」复用原生 3 mm 圆形底座，与当前预览盘的单一可用实例一起交接。底座沿用主体部件的耗材槽位。其他实例保持原几何。缺少底座兼容信息的旧历史可继续编辑和去切片。重新导入原模型会建立底座资格。

本轮候选同步团队集成 `323a55c6b990509129b36745f7af8a1d81e14731`。Windows Release 定向回归 286 项通过，涵盖归档读取取消与重试、同色槽位的分面、盘组与层高曲线的 3MF 回读，以及当前盘底座。 [验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-fixes-20261208/verification.md)

<a id="workbench-pr106-review-fixes-20261209"></a>

## 2026-12-09 PR #106 后续审查修复

桌面打开支持的 3MF 工程时，暂存期接受取消，确认替换后使用已暂存的模型和配置提交。提交阶段无进度回调也能继续。首次生成预览可在没有历史元数据时完成渲染准备，有历史记录时继续验证外部模型字段。美颜的色板、吸色和当前色块使用画笔接受的入场耗材槽位，旧模型的入场颜色和槽位仍可供擦除恢复。

Windows Release 和 365 项定向回归通过。三角面测试逐面核对混合叶片状态、T 形接缝扩展及按状态筛选，确认原 `out_states` 已正确追加状态。桌面打开工程取消和同进程重试见后续实窗记录。既有 `PR106-004` 原生计数器并发风险待开发者处置。 [本轮验证](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-review-fixes-20261209/verification.md) · [后续实窗](#workbench-pr106-external-3mf-paint-20261209)

<a id="workbench-pr106-external-3mf-paint-20261209"></a>

## 2026-12-09 外部 3MF 美颜保存与 PR #106 审查修复

沿用 `task/upstream-backport-followups-20261205@d65fe33b30`，保留本地复检与美颜蒙层。美颜版本的预览、原色载体和重开使用 OBJ 保序读取。版本按模型坐标校验顶点、面序、颜色和实际耗材槽位。外部模型的退化面按原始角点保留，拓扑结果用于风险提示。版本发布提交当前盘和原面对应关系，停止旧版检查并返回总览。切片交接在原生面写入子面涂色。

原生载入记录本次导入实际创建的撤销快照，追加和替换按快照精确回滚。Windows 实例消息优先处理下载协议，多文件继续提示单文件导入。底板模型和纹理按实际资源包身份生成保存清单，同名能力可以来自不同包。桌面普通打开工程和无历史元数据的首次生成预览已补回归。

固定 Windows Release 已准备。原风险 3MF 与负体积双盘样本均完成应用返回、历史重开和去切片。回读确认原风险样本原生面序及涂色细分，双盘样本保留盘组和当前盘涂色。四份样本原件哈希一致。定向 CTest 314 项通过、3 项符号链接用例跳过。实窗已覆盖保存失败重试、撤销后取消替换、同进程重试与中文路径。首帧失败有自动化验证，检查中保存与真实服务首次生成的实窗结果待补。下载协议实窗启动被自动审批拒绝。当前候选保留在本地工作树。 [逐项验收](/D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-beauty-publication-20261209/verification.md) · [隔离验证入口](</D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-review-fixes-20261209/desktop-open/打开 PR106 当前验证版.cmd>)

<a id="workbench-recheck-beauty-20261209"></a>

## 2026-12-09 外部模型复检与美颜蒙层

以 `d65fe33b30` 为基线。工作台检查状态绑定模型版本和请求，外部模型重新检查沿用只读路径，完成后打开原来的三列结果表。五工具美颜隐藏旧分区绘制和提示，编辑会话继续管理入场颜色、槽位及撤销记录。

美颜蒙层挂载同一展示卡和原生视口。卡片上方留 60 DIP，两侧及底部各留 10 DIP，外围显示捕获的虚化背景。历史栏隐藏后立即重新布局卡片，让视口占满可用宽度。窄窗下底部工具与导航重叠时上移，颜色仍可点选。返回时恢复历史栏和工作台按钮焦点。

最终 Windows Release 来源为 `12d4803a87af`，AI 集成及 55 项 C++ 定向回归通过。100% 验证了横向铺满，最终版本在 125% 窄窗和 200% 最大化验证了工具栏、色板和边界，退出后历史栏恢复。外部 3MF 首次检查和复检使用同一结果表，原始样本 SHA-256 一致。小样本画笔、撤销、重做及保存重开已实测。98 万面旧历史模型在耗材映射期间卡住，分区显示仍待实窗复验。复检取消、迟到回调及风险样本的切片交接待实窗补测。 [实窗与构建记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-recheck-beauty-20261209/verification.md) · [打开 PR106 当前验证版](<D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-review-fixes-20261209/desktop-open/打开 PR106 当前验证版.cmd>)

<a id="workspace-tabs-team-sync-20261208"></a>

## 2026-12-08 同步团队集成与创作页签

本地提交 `2d11b5e5585ac3965158d476f8247f03bf99865c` 固定三个工作区、3MF 导入和打印机发现。团队集成同步到 `18ea321dae29d46b56b95d6bc5db549c561bbe25`（PR #104）。远端开发主线 `12c4f82d594b66501b6402211a78fe6db7ac2a1a` 已在本地历史中。

合并将远端智能图生与文生、高级三类输入及按比例预览接到现有页面协调器。参考图文件框同时受工作台请求和当前输入页签约束。历史请求通过首帧验收后，创建页根据原历史选择记住输入，工作台沿用回滚、选中态和外部 3MF 顶部提示。两端的历史请求回归一并保留。 [本地提交报告](/D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/upstream-backport-followups-20261205/.tmp/ai-commit-reports/2d11b5e5585ac3965158d476f8247f03bf99865c.html) · [合并验证](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/team-integration-sync-20261208/verification.md)

<a id="beauty-overview-sync-20261207"></a>

# BEAUTY-OVERVIEW-SYNC｜同步美颜总览与 3MF 分盘

在 `task/upstream-backport-followups-20261205@27155a443ea` 续接外部模型导入。以 `16337e566b` 为共同基线合成 `beauty-workbench@0fe450f47d` 的验证版本和本地总览资源。工作台继续由历史打开事务持有当前模型和盘号，原生 3MF 加载器持有盘位及切片配置。新版总览接入外部来源的单行只读风险结果。

多盘 3MF 的底部操作依次为「美颜工作台」「预览盘」「下载」。窄窗使用「盘 N」，单盘仅显示美颜和下载。切盘使用现有历史和首帧事务。下载导出当前盘的已保存 GLB。去切片恢复完整工程，由原生部件映射保存的子面涂色和耗材槽位。

Windows Release 和 277 项定向回归通过。隔离实窗已验证双盘切换、第二盘美颜保存与历史重开、单盘 GLB 回读、风险表和进入切片。切片页重存的 3MF 证实两盘位置、原生几何、打印参数及第二盘涂色保留。候选入口已指向本轮 Release。极窄窗仍需横向滚动。待补切盘取消的实窗证据、最终二进制的 100% 和 125% 完整走查，以及安装关联。 [验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/verification.md) · [候选入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/打开美颜后三笔候选.cmd)

## 同步团队主线后的双盘显示

团队 `codex/team/integration@430fe958a17` 已合入本地候选 `3be93fb097`。远端开发分支 `task/mainline-bugfix@12c4f82d594` 也在候选历史中。旧隔离版已载入两个盘，精简切片视图缺少盘位卡片。候选复用主线 `4dc908244e6` 的画布局部专注、盘位切换和缩略图刷新。切片页通过左侧卡片选择打印盘，画布显示该盘并跟随取景。总览继续在底部操作栏切换预览盘。 [主线与旧版日志核对](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/mainline-and-plate-display-proof.json)

同步后的 Windows Release 和 429 项 C++ 定向回归通过，AI 集成、8 项 Windows 文件关联和 5 项产品配置检查通过。两个现有隔离入口已核对运行树。200% 隔离实窗通过双盘卡片、1→2→1 取景、历史美颜重开与原生工程交接。回读两盘变换和原始几何一致，第 2 盘的 623 个白色子面保留第 2 槽。仅在隔离副本关闭源样本的旋转花瓶模式后，原生和本地智能切片均生成第 2 盘的双色刀路。 [构建与验证身份](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/mainline-sync/release-proof.json) · [实窗与工程回读](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/verification.md) · [双盘入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/打开美颜总览分盘验证.cmd)

切回已有原生刀路的第 2 盘时，刀路和耗材统计恢复，左侧仍显示「工程已变化，请重新切片」。状态文案待复核。新版单盘实窗、切盘取消、100% 和 125% 完整走查及安装关联沿用待验项。 [原生侧栏实窗](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/mainline-sync/gui-37728-native-toolpath-restored.jpeg)

## 2026-12-08 安装版交付

按用户要求将本地候选 `3be93fb097` 及 120 个改动路径封为 Windows x64 内部安装包 1.0.0.6，完整来源摘要为 `98969a312e3b2b9ebc51f89eb039bdf5632c7e87ef55c6198ee8a46943897ba6`。封包复用固定 Release，安装包和便携 ZIP 中的 EXE、DLL 与昨日双盘实窗版一致，45 项指定载荷核验、完整集成检查、包内容检查和 7-Zip 完整性检查通过。安装程序包含 12 种模型后缀的打开方式支持，以及主线注册归属和卸载处理。用户安装后验收资源管理器冷启动、已有窗口接收及软件内打开模型。自动审批拒绝旧包和 CPack 中间目录的清理（`blocked by policy`），现场保留。 [安装包](D:/TEST/packages/current/beauty-workbench/Honor_Forge_Studio_Internal_1.0.0.6_20261208-3be93fb097-snapshot-98969a312e_x64.exe) · [交付记录](D:/TEST/packages/current/beauty-workbench/delivery.json) · [来源清单](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/package-20261208-beauty/source/manifest.json)

---


<a id="installed-external-import-fix-20261208"></a>

## 2026-12-08 安装版导入故障修复

安装后从资源管理器打开多色 3MF，原生读取成功，预览转换超出 GLB 描述的 32 MiB 限制。原样本共 962,590 面与 169,520 个连续涂色段。启动 Reveal 强制选中切片页，历史事务的源页面快照使读取期间和失败后均停在切片页。

沿用当前候选的历史请求、首帧和原件归档事务。Windows 单文件冷启动在图形初始化后的 Reveal 发起模型导入。软件内和已有实例接收同样在请求接受后进入工作台，加载卡覆盖工作台，取消或失败恢复此前的工作台模型和输入。原生多色预览将各面颜色写入单 primitive 的顶点色，沿原顶点与耗材槽共享索引，保持面序和实际槽位记录。

固定 Windows Release、358 项定向回归、原 3MF 副本的归档与 962,590 面回读均通过。合成 204,800 面交替着色测试覆盖同色多槽。原件哈希一致，AI 集成检查、运行载荷和内置 Python 检查通过。隔离版实窗日志证实工作台挂载、启动路由提交先于后台解析，首帧 5.080 秒完成，后续用户进入切片成功。安装版冷启动、已有窗口及软件内导入期间显示、取消和失败后重试待复核。[验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/installed-import-fix-20261208/verification.md) · [隔离验证入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/installed-import-fix-20261208/打开外部导入修复验证.cmd)

新版 1.0.0.6 安装和便携包已生成，来源快照 `1f009e65c4c20807bf82d11eb5536966fdd13f4567894364f896470e7d9aae96`。包内容、完整性、集成及 45 项实际载荷核验通过。打包以相同产品源码和新的内部包版本信息重新编译，DLL 与最终 Release 构建一致。安装包 DLL 的实窗验收待用户安装后进行。旧版大文件和新包 CPack 中间目录清理被自动审批拒绝（`blocked by policy`）。[新版安装包](D:/TEST/packages/current/beauty-workbench-import-fix/Honor_Forge_Studio_Internal_1.0.0.6_20261208-3be93fb097-snapshot-1f009e65c4_x64.exe) · [交付记录](D:/TEST/packages/current/beauty-workbench-import-fix/delivery.json)

---

<a id="external-workbench-import-20261207"></a>

# EXTERNAL-WORKBENCH-IMPORT｜外部模型单文件导入

在 `task/upstream-backport-followups-20261205@27155a443ea` 续接。本会话负责 Windows 导入入口、工作台历史、只读检查和切片交接。入口和安装关联共用 GLB、glTF、OBJ、FBX、STL、OLTP、STEP／STP、3MF、AMF、SVG 和 DRC 的后缀范围。应用内单选导入及外部打开均先进入工作台，`.gcode.3mf` 交给原生预览。

历史打开事务保存源文件、相对贴图依赖和各盘预览。外部来源只读检查，风险通过三列表提示，可带入原生切片。只有实际被面引用且可解码的颜色贴图开放 AI 配色和荣耀耗材套装。完整 3MF 恢复原生多盘工程，应用工作台保存的面和子面编辑。

固定 Windows Release 和 105 项定向回归通过。已在隔离主窗口验证冷启动风险 STL、中文名 GLB、FBX、DRC、历史重开、贴图选项、选文件取消和坏文件恢复。多盘预览和切片交接的最新实窗结果另见证据。资源管理器安装关联和 DPI 验收待完成。通过后更新原候选验证入口。 [实窗与回归记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/external-model-import-verification.md)

---

<a id="workbench-import-20261207"></a>

# WORKBENCH-IMPORT-20261207｜工作台导入等待与重试

在 `task/upstream-backport-followups-20261205@f7ea1c779c1` 本地候选修复，使用带现有美颜界面的隔离版本验收。安装版已复现模型读取完成后与选择参考图的文件框重叠，约 15 秒后首帧等待失败。此前回挂发生在主窗禁用期间，文件框关闭后历史栏仍禁用。[安装版复现](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/model-import-incident-20261207.md:52)

模型读取和回滚继续由历史打开事务管理。主窗恢复输入后，工作台再处理当前请求的加载结果并等待带模型与视口标识的首帧。可绘制时间累计到 15 秒时更新加载卡，保留计时和取消。上传区通过匹配按下、松开打开文件框。取消和真实错误等待后台任务结束，再恢复页面、模型、历史和焦点。

首轮隔离版在实窗成功归档和读入模型后卡住。计时器默认把事件发给自身，工作台未处理导入请求，加载卡未打开且导入按钮持续禁用。已在窗口构造时显式绑定计时器和事件。用户导入的 972,448 面模型已归档，历史记录的 SHA-256 核对一致。[首轮实窗反馈](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/model-import-incident-20261207.md#首轮导入修复的实窗反馈)

计时器修复后，两套固定目录的 Windows Release 重建成功。候选 73 项原生定向回归通过，覆盖 15 秒和 60 秒、文件框期间暂停计时、读取及首帧中取消、失败和迟到回调。美颜隔离版通过原生启动和内置 Python 检查。用户手动重开后，同一进程连续导入两份模型，均已进入工作台，两个归档的 SHA-256 均与各自的历史记录一致。[更新后的回归](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-import-timer-ctest.log) · [运行身份](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/workbench-import-timer-runtime.json) · [连续导入日志](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/import-fix-profile/log/debug_Mon_Dec_07_14_36_59_46856.log.0:4083)

原复现 OBJ 的双击和主动参考图框重叠、取消和坏文件后的再导入、从历史重开仍待新版实窗验收。通过后更新现有候选入口。[隔离实窗入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/打开导入修复隔离版.cmd)

---

<a id="journey-breakpoints-20261205"></a>

# JOURNEY-BREAKPOINTS｜工作台到本地导出的断点（2026-12-05）

实窗基线为 `16337e566b`。按用户决定，本次沿用 `task/mainline-bugfix` 向 `codex/team/integration` 提 PR，后续修复沿用现有主线。PR 基点为 `64f3017ee6`，已合入的人像提示词保留在主线基点。工作范围是 Orca 擦拭塔足迹校验、工作台布局、配色确认及默认六色减色，沿用已有事务、分区格式和工程格式。

| 用例 | 方案与实际验收 |
| --- | --- |
| E2E-19 首次智能导出 | 生成和复检使用一致的单盘坐标精度。新配置首次导入原企鹅 GLB（998,414 面），用智能「综合最优」0.16 mm 切片，经打印确认直接导出。文件实际包含 625 层和工具 T0 至 T5。另用原生回归验证边缘齐平通过、真实越界仍被拒绝。 |
| E2E-20 普通窗口 | 工作台视口可收缩，方向导航在画布内绘制，页脚按控件宽度布局。1190×795 的空工作台和已加载工作台均能完整显示左右栏。带模型状态核对了历史栏收起、展开、最大化与恢复。 |
| E2E-05 配色交接与原色 | 关闭配色确认时原模型及耗材保留。重开后点击「保留模型配色并去切片」，应用耗材成功即交给原切片入口。默认六色只调整合并顺序，企鹅脸颊和腹部的大块浅棕带明显缩小，橙色围巾、深蓝主体和六色仍可辨认。可用原色对照查看原贴图，下腹仍有深色分区。 |

实窗版本的 Windows Release、安装树与原生启动核对通过。AI 集成锁检查通过。擦拭塔定向用例 40 项，工作台、配色和导航定向用例 208 项，均通过。兼容性回归在同一擦拭塔修订上验证 Orca 原生 0.20 mm 导出 500 层并含六槽，旧六槽 3MF 实窗打开为一盘一对象。原生方案仍为该模型报告悬空提醒。运行版身份、界面截图和落盘核对保存在本机的 `.tmp/dev/evidence/journey-breakpoints-20261205/`。

最终冷载入的本地分区用时约 62 秒。该样本最终智能切片估算 12 小时 14 分钟、171.97 g，相比本轮同输入的初版候选多 18 分钟、1.23 g。这是单样本的切片估算。云生成重跑、长时性能和实体打印待单独验收。

---

<a id="workbench-native-controls-20261209"></a>

# 工作台原生切片三处控件接入（2026-12-09，开发方案与验收用例）

本会话在 `codex/team/integration` 工作区核对用户两张截图。范围是工作台「Orca原生切片」内的顶部主工具栏、画布左下角视图工具和左侧工艺区。用户已确认三处按 Orca 原生功能完整接入，继续保留控件形态、图标、分组及交互，配色沿用新 UX 主题。方案基线为 `codex/team/integration` 的 `7cca436b80`。用户已授权实施和验收。当前状态为本地实现及 Windows Release 构建完成。2026-12-10 已完成本机 Windows Release 验收，24 项通过。

- 顶部主工具栏存在于现有 `GLCanvas3D`，工作台紧凑模式关闭它。建议按原生切片准备态显式开放，沿用 `Plater` 原生命令、选盘和启用条件。验收多盘、模型操作、窄窗/DPI，以及编辑后旧切片资格刷新。
- 左下角视图工具已有随方向立方体定位的原生实现，工作台紧凑模式抑制绘制。验收剖切、视图菜单、适合视图及预览滑条的布局和输入。
- 工艺区已挂载原生 `ParamsPanel` 的全局视图。全局／对象切换和工具按钮在原侧栏标题以及对象列表接缝，工艺预设按钮受工作台展示模式限制。建议复用原生工艺、对象树和预设操作，统一由工作台侧栏滚动。验收对象/零件参数切换、预设操作、保存重开 3MF 和切页回挂。

<a id="workbench-native-controls-design-20261209"></a>

## 软件开发方案

### 显示范围与状态归属

| 场景 | 顶部主工具栏 | 左下角画布工具 | 左侧工艺区 |
| --- | --- | --- | --- |
| 工作台 → Orca 原生切片 → 准备 | 主工具栏位于画布上沿、现有 Gizmo（模型操作工具）之前。沿用 Orca 的显示、禁用及选区条件 | 与方向立方体并排。沿用剖切、视图菜单、缩放按钮的原有配置 | 原生工艺标题、全局／对象控件、对象列表及对应参数 |
| 工作台 → Orca 原生切片 → G-code 预览 | 由 Orca 的预览画布决定可用项。切换到准备后按当前工程恢复模型编辑工具 | 使用预览画布的视图菜单及其上下文条件。给层滑条和走线进度滑条留出点击空间 | 保留当前原生切片页的工艺入口。参数更改后由 Orca 原有逻辑判定切片结果是否仍可用 |
| 导入、切片处理中 | 由原生可用条件和当前工作台操作门控共同决定 | 按原生画布的交互状态显示 | 所有影响工程的命令沿用既有忙碌与状态校验 |
| 切到智能切片、返回模型编辑或进入打印页 | 恢复对应页面原有的工具配置 | 恢复对应画布的原有布局 | 交还原生控件，恢复目标页内容、原挂载位置及主题 |

`RedesignShell` 根据页面、切片页签及当前画布决定显示与挂载。`GLCanvas3D` 管理画布工具的绘制、布局和鼠标命中，`Plater` 管理当前工程、打印盘、选区、原生命令及撤销。`Sidebar`、`ParamsPanel`、`Tab` 与 `PresetBundle` 继续管理对象树、参数和预设。预览、保存工程、导出与打印读取现有工程和切片结果。依赖方向为工作台展示层调用原生宿主与控件，原生内核沿既有事件刷新工作台。 [页面布局与挂载](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L422) · [原生命令绑定](../../src/slic3r/GUI/Plater.cpp#L7443)

### 实施顺序与代码落点

1. **接入时机。** 在 `RedesignModelWorkflow` 的页面布局及原生／智能页签切换处集中刷新显示策略，覆盖初次进入、预览往返、主题切换及关窗。将顶部主工具栏和画布左下角工具的显示条件从当前紧凑模式中独立出来，保留紧凑模式对其他工具及浮层的现有控制。隐藏工具时同步结束本组悬停、弹窗和鼠标捕获。复用 `RedesignPageCoordinator` 的页面状态及既有切片、导入门控。 [页面布局](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1433) · [页签切换](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L2396) · [紧凑模式](../../src/slic3r/GUI/GLCanvas3D.hpp#L1266)
2. **顶部主工具栏。** 直接显示 `GLCanvas3D` 现有 `GLToolbar`。以原生按钮注册顺序核对添加模型、添加打印盘、自动朝向、自动摆放、增加实例、减少实例、拆分成对象、拆分成零件、可变层高共九项，以及各项原生提示、菜单和快捷键。沿用自动朝向、摆放的整场景、选区及当前盘入口，以原版本实际提供的条件为准。新原生准备态沿用 Orca 的多盘焦点规则，确保添加的盘可见，能切回目标盘。 [主工具栏注册](../../src/slic3r/GUI/GLCanvas3D.cpp#L8313) · [打印盘可见范围](../../src/slic3r/GUI/GLCanvas3D.cpp#L9878)
3. **顶部响应式布局。** 宽度允许时沿用 Orca 的原位顺序，主工具栏和 Gizmo 同行。建议窄窗把两个原生分组排成两行，单组仍超宽时支持横向滚动，让所有命令可达。以画布客户区和实际 DPI 计算可见范围。绘制、命中、弹窗锚点及可变层高编辑区共用同一套工具栏几何。布局方案以实测为准，验收以原有功能完整可达、拖拽和弹窗定位准确为准。 [原生工具栏定位](../../src/slic3r/GUI/GLCanvas3D.cpp#L11255)
4. **画布左下角。** 恢复 `_render_canvas_toolbar()` 中的原生剖切视图、视图菜单和适合视图按钮。剖切保留面板及原生鼠标行为，视图菜单逐项核对方向立方体、缩放按钮、悬空、轮廓、线框、X-Ray、真实视图、透视、坐标轴、网格线、焦点、标签与质心。保留特定机型、视图和构建条件下的菜单项。方向立方体隐藏时沿用原生左下角锚点，预览下方根据滑条高度调整位置。 [视图工具绘制与菜单](../../src/slic3r/GUI/GLCanvas3D.cpp#L11979)
5. **左侧工艺区。** 扩展 `mount_custom_process()`。通过 `Sidebar` 提供窄接口，按现有顺序挂载工艺标题行、对象搜索与树、对象层设置及单一 `ParamsPanel` 实例。用现有 `WindowMountLease` 恢复控件父级、布局位置、显隐及有效焦点，覆盖部分挂载失败的回退。把当前用于强制全局视图的工作台条件与显示层级设置拆开。由原生作用域决定当前 `Tab` 和对象树显示，工艺标题沿用原生简单／高级／专家切换。恢复原生预设选择、搜索、保存、撤销、用户预设删除等入口，以及参数总表与预设对比。对象、零件、打印盘及对象层设置按源版本的可见性和权限呈现。侧栏使用已有工作台滚动宿主，搜索跳转、键盘焦点和下方切片操作都保持可达。 [工艺区挂载](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L422) · [原生侧栏布局](../../src/slic3r/GUI/Plater.cpp#L3582) · [作用域切换](../../src/slic3r/GUI/ParamsPanel.cpp#L774) · [预设按钮条件](../../src/slic3r/GUI/Tab.cpp#L7499) · [挂载生命周期](../../src/slic3r/GUI/Presentation/WindowMountLease.hpp)
6. **配色与数据联动。** wx 控件使用现有 `NativeWorkspaceTheme`，画布项使用对应的工具栏主题和图标变体。保留原生图标、控件形态、分组、选中和禁用交互，应用新 UX 的背景、文字、分割线与状态色。模型、盘、工艺及预设操作交给现有的 Orca 命令、项目保存和切片结果校验。影响几何、摆放或有效切片配置的变更应刷新相应盘的预览与导出资格。返回模型编辑后再次进入切片时，验证同一工程的原生编辑仍可见。 [主题适配](../../src/slic3r/GUI/Redesign/NativeWorkspaceTheme.hpp) · [结果匹配与导出门控](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L81)

### 风险与重点验证

| 风险 | 影响及验证重点 |
| --- | --- |
| 多盘、选区和切片结果归属 | 修改走同一个 `Plater`。验收当前盘和选区是否正确、撤销重做，以及原切片结果在相关输入修改后是否失效。最高优先级 |
| 工艺控件重新挂载 | 标题和参数面板原来属于不同位置，对象列表带有搜索及层设置。验证切页、关闭、部分挂载失败和重复进入时的焦点、父级与事件绑定。最高优先级 |
| 原生主题与窄窗布局 | 对照原生控件逐项核对正常、悬停、按下、选中和禁用。验证 DPI、缩放、菜单定位、两组工具栏及预览滑条的命中区域 |

<a id="workbench-native-controls-acceptance-20261209"></a>

## 验收用例

**样本与执行环境**　使用独立 Windows 配置、当前 checkout 的完整 Release 运行树和本地样本副本。用空白工程核对初始状态，用单盘双对象 STL 或 3MF 验证选区、实例与可变层高，用多盘多零件 3MF 验证对象层级、工艺和保存恢复。将原生页面同一项目、机型、选区和窗口条件下的行为作为对照。建议使用 1190×795、1560×992 和最大化窗口，覆盖 100%／150% 缩放及可用主题。模型调用预算为 0。打印入口验收到确认页，G-code 实际导出到独立测试目录。

| 用例 | 验收动作 | 通过标准 |
| --- | --- | --- |
| 01 三处入口与状态 | 开空白工程，依次进入智能切片、Orca 原生切片准备、G-code 预览。分别对照空盘、选中对象和切片运行中的原生界面 | 三处清单逐项可核对，按钮的显示、禁用、工具提示与原生对应状态一致。切换后当前页功能可用 |
| 02 添加模型 | 顶部添加兼容 STL 或 3MF，检查新增对象，再以另一份样本打开文件选择器并取消 | 导入结果符合原生流程，落在正确工程及盘上，画布与对象树同步。取消后工程保持原状 |
| 03 添加盘与切盘 | 添加第二盘，分别选择两个盘，并在各盘放入独立对象后切回 | 盘数、活动盘、对象归属和轮廓正确。新增盘及原盘均可访问，指令以本次选盘为准 |
| 04 自动朝向 | 在单盘和多盘样本上执行 Orca 提供的选区／当前盘或全场景入口 | 同版原生对照下目标范围一致。检查变换、未操作对象及撤销结果 |
| 05 自动摆放 | 执行原生摆放及其当前盘入口，然后撤销重做 | 各入口按原生范围放置对象，目标盘和实际坐标符合预期。原生摆放选项菜单可打开并操作 |
| 06 实例增减 | 在空选区、有效选区下检查加减按钮。增减实例，再尝试在原生下限继续减少 | 实例数量、选区和所在盘正确。下限处理与原生一致 |
| 07 两种拆分 | 对有断开壳体的对象分别执行拆分成对象和拆分成零件，再撤销 | 对象树层级、计数、坐标与原生对应操作一致。撤销回到原层级 |
| 08 可变层高 | 按 Orca 的支持条件选择模型，打开编辑区，调整层高曲线，重新预览并恢复 | 编辑区与画布比例正确。更新后的曲线进入实际切片结果，撤销或恢复后与原生结果一致 |
| 09 剖切视图 | 打开剖切面板，调剖切比例，测试原生滚轮、右键和中键操作，关闭后切页 | 视觉裁切、开关及相机对齐正确，文件与切片输入保持原有内容。离开后鼠标输入归当前页面 |
| 10 视图菜单 | 按页面与机型逐项核对菜单，操作可用项，再切到预览画布核对差异 | 菜单显示及禁用条件与原生对照一致，选中状态和图像反馈匹配对应设置 |
| 11 适合视图 | 分别适合当前选区和整体场景，切换方向立方体和缩放按钮的显隐 | 取景与原生一致。工具在立方体显隐后仍贴合左下角，按钮与滑条均能准确点击 |
| 12 工艺分类与层级 | 核对工艺标题和质量、强度、支撑、多材料、其他分类。切换简单／高级／专家，搜索并定位一项参数 | 层级、分类与原生对照一致。搜索跳到对应字段并取得焦点，内容滚动到底后切片按钮仍可访问 |
| 13 全局与对象联动 | 全局设一项工艺，在对象树选 A 并设对象覆盖，选 B 和空白画布，再从画布选回 A | 两处选区双向同步。A 使用对象覆盖，B 使用原有配置。全局值及对象、零件、盘、层的作用域符合原生规则 |
| 14 对象树与参数总表 | 用多盘多零件样本搜索对象并展开树，打开参数总表，选择一项可编辑参数并保存或取消 | 当前工程及对象身份正确，改动可在树和对应参数页回读，取消保留原值 |
| 15 预设操作 | 在隔离配置里切换预设，修改一项参数，测试撤销、另存、对比、删除临时用户预设，并核对系统预设按钮条件 | 工艺配置、差异及可用按钮与原生一致。重新选择已另存预设可回读对应值，系统预设的原生限制生效 |
| 16 工程保存恢复 | 编辑多盘多零件工程的摆放、对象参数、耗材分配及层高，保存新 3MF 并重开，再打开一份旧版 3MF | 新文件还原盘、实例、坐标、工艺层级、耗材和曲线。旧工程按原生兼容规则读取 |
| 17 工程撤销重做 | 完成添加实例、拆分、自动摆放及原生支持撤销的参数编辑，执行撤销、重做 | 同一工程的盘、选区、层级、坐标及工艺按原生撤销记录恢复，画布与侧栏显示一致 |
| 18 旧切片结果失效 | 切片成功并记录预览。分别修改摆放或对象工艺，尝试预览、导出和去打印，再重切 | 影响切片的编辑使相应旧结果失去导出和打印资格。重切后的预览和 G-code 对应当前盘、模型与配置 |
| 19 窄窗、高 DPI 与菜单命中 | 在初始窗口、窄窗、最大化及 100%／150% 显示缩放之间切换，操作首末图标、可变层高区、剖切菜单和预览滑条 | 工具组和侧栏控件无相互遮盖。每个原生功能均可访问，绘制位置和点击响应一致。窗口恢复后能访问正常布局 |
| 20 原生形态与主题 | 在同一窗口、选区和页面条件下对照三处的原生图标、形态、分组及状态，检查新 UX 主题和主题切换 | 默认、悬停、按下、选中、禁用色与新 UX 一致，图标、分组、提示与原生一致 |
| 21 切页、返回模型编辑与关闭 | 保持带多盘和对象覆盖的工程。往返准备、预览、智能切片和模型编辑，检查旧工程后正常关闭 | 当前工程与选区按原生流程恢复，临时挂载的控件正常交还，界面无残留弹窗、重复控件或错误输入捕获 |
| 22 切片忙闲、取消及恢复 | 开始本地切片，尝试模型及预设编辑，取消一次再重新切片完成，并打开「去打印」确认页 | 忙碌期间原有门控生效。取消后界面可继续操作，重新切片结果及打印确认对应正确盘 |
| 23 挂载回退与失效回调（自动） | 模拟对象区挂载途中失败、重复切页及较旧页面的延迟刷新 | 原父级、顺序和主题还原，旧回调不能改动当前挂载或抢占焦点。重复进入只绑定一次 |
| 24 可见性与命中布局（自动） | 给页面策略输入准备／预览、原生／智能、打印及隐藏状态。为布局输入宽窗、两行及单行超宽条件 | 各状态生成预期工具集合，渲染与点击坐标使用同一布局数据。不可见项从命中范围移除 |

先跑新增的策略、布局和挂载测试，再跑 `ui_lifecycle_tests` 的 `UiLifecycle` 以及 `slic3rutils_tests` 的 `UiRedesign`、`UnifiedWorkbench` 和切片相关定向标签。执行 `python scripts/verify_ai_integration.py --json` 与 `./dev.ps1 Run -NoLaunch`。实窗从匹配的 `.tmp/dev/run` 启动，使用本地样本，保留三组控件的逐项对照、操作后工程状态、3MF 重开及导出证据。交付分别记录自动测试、Windows 构建和实窗结果。按三处各自的原生功能清单检查遗漏，所有影响工程、导出资格和页面生命周期的用例通过后完成本轮验收。 [工程验证入口](../coordination/quick-development.md) · [Windows 实窗证据规范](../../tests/gui/README.md)

## 实施和验收记录

2026-12-09，在当前工作区完成三组原生控件接入，复用 `Plater` 和单一工艺容器。适配了对象树深色文字和选中行、原生工艺区宽度、画布工具初次进入时的窗口尺寸。工具栏宽度不足时分行，组内按可用宽度缩放。Windows Release 运行树已更新至 `.tmp/dev/run`。最终构建 [记录](../../.tmp/dev/logs/20261209-171011-146/result.json)，最终候选 214 项定向测试通过，上一候选 58 项生命周期测试通过，AI 集成检查通过。

实窗核对了原生控件显示、两个尺寸条件下的工具栏、添加 STL、添盘撤销、实例增减、两种拆分撤销、自动朝向和摆放、视图工具及对象树联动。平底 STL 导出 100 层 G-code。改对象层高后旧结果失效，重新切片得到 80 层。对象层高写入 3MF 后重开可回读。24 项逐步结果及待复验分支见 [验收证据](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html)。

同版补测后，01 原生控件状态、02 添加模型、03 添盘与切盘、04 自动朝向、05 自动摆放、06 实例增减、07 两种拆分、08 可变层高、09 剖切视图、10 视图菜单、11 适合视图、12 工艺分类和层级、13 工艺作用域、15 预设操作、16 工程保存恢复、17 工程撤销重做、18 旧结果失效、22 切片忙闲取消恢复、23 挂载回退、24 工具可见性与布局命中完整通过。双盘分别导出 80 层和 100 层 G-code，核实对象名、挤出指令和哈希。17 实例、单盘摆放、自适应层高和两种拆分撤销重做均已核对。第四盘实际取消及重切通过，首次预览超时后重试可打开 495 层预览，打印确认对应第四盘。01 全清单与各状态对应关系仍待补。23 已注入重挂载失败并验证原始布局保留、旧回调忽略和重试，当前生命周期测试程序全量 42 项通过。切回第一盘时出现重切提示与有效预览并存，提示触发条件待复验。21 同源往返发现未编辑即再进切片时，在第一盘重复导入同一工作台资产。3MF 中对象 ID 8 和 10 同名、坐标不同，盘归属相同。集成基线和干净工程待复核。19 已在系统 150% 与 100% 实测，工具和滑条命中，但在预览剖切面板中发现标签和百分比难以辨认。系统已恢复原 200%。为 19／20 本地调整剖切面板在工作台的配色来源，首次候选 C++ 编译返回 0，构建期间更新主计划触发源码身份检查，尚未更新运行树。随后重新执行校验、构建与运行树安装通过。修正候选在 200% 实窗打开准备和 80 层预览，两个页面的剖切标签及百分比均清晰显示。随后在最大化且启用可变层高时发现右侧曲线条遮挡顶部末端工具。为曲线条预留宽度的候选已通过 [Windows 编译](../../.tmp/dev/logs/20261209-221151-206/result.json)，已更新运行树并在 200% 下复验最大化与恢复窗，曲线条遮挡未再出现。最窄窗及修正版 100%／150% 待补。14 在单挤出机上搜索与总表可用，但 Esc 调用原生保存编辑，实测 0.25 改为 0.26 后按 Esc 仍写入。原生表格实现与集成基线一致。20 当前产品固定深色，主题切换控件禁用。对象搜索和层范围编辑区存在白色背景，记录为配色验收失败。16 使用带对象、零件、盘、层覆盖以及曲线的双盘工程冷重开，3MF 的对象、打印盘、实例变换、曲线、范围和耗材六组数据与重存结果一致。24 使用生产可见性策略和两排工具坐标执行四项专项测试，全部通过。最新运行树构建 [记录](../../.tmp/dev/logs/20261209-214603-584/result.json)。01 和 10 已比对准备、预览与智能页工具状态，四种产品可选机型均为普通平台，皮带项为机型限定。剩余失败为 14、20、21，19 为部分通过。模型调用和实际设备提交均为 0。


**12 月 9 日补测**　更新后 24 项中 21 项完整通过、1 项部分通过、2 项失败。14 在隔离实窗通过 Esc 保留 0.26 和 Enter 提交 0.25，另存 3MF 回读 0.25。19 在 200% 的 1191×795 窄窗发现两排工具与缩略图、层高浮层遮挡，已用两排实高布置浮层。候选实窗复验布局及首末工具通过，100%／150% 和预览滑条待补。20 对象搜索深色及定位通过，层范围外层是自绘分组框，新增配色修正待构建验证。独立参数总表仍为浅色。21 用改造前的 2026-12-05 内部候选和空工程实窗复现同源重复导入，已另存对照 3MF，两个对象 ID 和坐标不同。既有交接缺陷继续按失败记录。 [逐项证据](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html) · [修正候选构建](../../.tmp/dev/logs/20261209-234032-221/result.json)。


**12 月 10 日补测**　24 项中 21 项完整通过、2 项部分通过、1 项失败。19 在 100% 和 150% 复验首末工具、可变层高、预览剖切和双滑条通过，系统恢复原 200%。100% 运行中切回 200% 后对象搜索首次定位偏移，重开仍裁切结果，200% 冷启动恢复正常。20 深色搜索和高度范围编辑条通过，独立参数总表内容仍是浅色。已在工作台范围补两处显示适配，待构建复验。21 重复导入维持失败，已有老版本空工程和双盘对照。14 最新候选冷重开 3MF 再读为 0.25。 [最新已验证构建](../../.tmp/dev/logs/20261209-235410-159/result.json) · [逐项证据](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html)。


**12 月 10 日最新候选核对**　14 的深色总表再次验证 Esc 保留原值。20 对象搜索、层范围编辑条、参数总表和右侧参数均通过主题复验，独立窗口保留系统标题栏。19 在 100% 冷启动并热切 200% 后，搜索浮层左下定位和选区均正确。该多盘样本热切后常用工艺数值框出现纵向裁切，切换分类后参数区未正常显示，维持部分通过。16 因跨槽分配未获得完整实窗证据，修订为部分通过。21 继续按既有重复导入缺陷记录，三个导入交接函数与集成基线一致。系统恢复 200%。大模型调用和实物打印提交均为 0。 [最终构建](../../.tmp/dev/logs/20261210-004632-354/result.json) · [逐项证据](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html)。

**两槽 3MF 补验**　通过隔离 Honor Forge 双槽配置和实窗原生映射，将第一盘主耗材改为槽 2，第二盘留槽 1。另存后冷重开，两个盘、槽标和双色表面均恢复，包内记录与实窗一致，16 改为通过。19 在原生控件重新缩放后补工作台视口及外层滚动布局，待回归。 [两槽 3MF 核对](../../.tmp/dev/evidence/workbench-native-controls-20261209/supplement/16-two-slot-readback.json)。

**DPI 复验**　Windows Release [构建](../../.tmp/dev/logs/20261210-020350-600/result.json) 和运行树校验完成。复验运行中从 100% 热切回 200%，常用及强度参数输入完整，短对象列表和长工艺页独立滚动，智能／原生往返保留选区。19 改为通过。21 仍待处理模型编辑回到同一切片工程的重复导入，修正落点限定在工作台页面交接并沿用 Orca 工程状态。

**模型交接补验**　工作台界面记录已入盘资产、工程和对象身份，工程实体、选区和盘归 Orca。经正常匹配与准入后，回到同一未发生变化的工程时复用原对象。双盘四对象的往返 3MF 完全对得上对象、盘、变换和几何。开启底座走普通导入并添加底座子零件。独立验证版本[构建](../../.tmp/dev/logs/20261210-030017-312/result.json)与[实窗记录](../../.tmp/dev/evidence/workbench-native-controls-20261209/supplement/21-current-unchanged-handoff-verification.json)。将工作台原生工艺区布局实现统一到原生工作区文件后，复验集成检查和最终运行树。

**最终验收**　24 项通过。最终 Windows Release 运行树安装及校验通过。双盘工程从原生准备、两盘 G-code 预览、智能／原生往返到模型编辑及再次去切片均已实窗核对。恢复第二盘，首盘仅有一份同源工作台模型，原对象 0.25 mm 工艺覆盖保留，并正常关闭。集成检查通过。调用大模型 0 次，设备打印提交 0 次。 [逐项验收](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html) · [构建记录](../../.tmp/dev/logs/20261210-032659-500/result.json)。

---

<a id="advanced-creation-input-tabs-20261208"></a>

# UX/ADVANCED-MULTIVIEW-20261107｜高级模式输入 Tab（2026-12-08，实施与验收）

本会话沿 `codex/team/integration`，本机基线 `3ba460b0e3`。用户已确认三页提交矩阵，并回复「其余按建议」确认默认页签、草稿保留、历史回填及润色依据。用户授权实施与 16 项验收。使用指定 `.tmp/dev/run` Windows 实窗。高级验收的大模型调用累计上限为 20 次。智能模式剩余实窗验收沿原任务接续。

## 产品行为

范围为高级模式「生成 2D 设计图」阶段左栏输入区和描述框润色。三页先形成本次 2D 输入，再进入现有的设计图计划、确认、设计图生成、选图及 3D 转化。先按页签校验，随后校验现有公共选项与服务能力。

| 页签 | 显示与提交 | 点击生成前必填 | 魔法棒 |
| --- | --- | --- | --- |
| 多视角图生 3D 模型 | 显示主、左、后、右四槽。只提交已选择的参考图 | 有效主视图。其余槽位按现有上传规则 | — |
| 文字生 3D 模型 | 显示描述框。只提交当前描述 | 非空白且最多 2000 UTF-8 字节的描述 | 纯文字，`has_reference_image=false`，无附件 |
| 多视角图＋文字生 3D 模型 | 上方四槽，下方描述框。提交有效参考图和描述 | 有效主视图及有效描述，两项均满足 | 有可用主视图时随描述带主视图附件。只有有效描述时仍可纯文字润色 |

新建时默认图页。编辑会话使用一组参考图和一份描述，在三页之间共享。切页更新可见输入和本次生成资格，保留同一草稿。显式上传、替换、清除和修改描述沿用各自编辑行为。历史成功打开后按可用原始输入回填并选页。图和有效描述都在则选组合，只有主视图则选图，主视图缺失且有有效描述则选文字。两项都不可用时，审批稿拟定落在图页空态。历史任务的设计结果继续用于原有预览和建模入口。

缺输入沿用窗口上方居中的 Tip。拟用现有高级主视图提示及「请先填写模型描述」。组合页两项同时缺失时拟优先显示主视图提示，补图后再反馈描述。超限仍显示当前字节数并保留输入。计划中的拦截须发生在创建套图、确认计划与生成提交之前。

## Figma 落地规格

三张稿同为 `1440×960`。输入区左栏为 `344 px`，左右各 `16 px`，内区 `312 px`。三张稿分别是[图生](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=252-8276)、[文生](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=5076-79690)与[图文](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=5076-81845)。按稿读出的基础尺寸映射到现有 DIP 缩放与字体回退。

| 图层 | 尺寸、间距和外观 |
| --- | --- |
| 输入区外框 | 图 `312×280`、文 `312×176`、图文 `312×412`。外框圆角 `10`、填充黑 `40%`、内边距 `8`。输入内容按实际页签高度重排。 |
| 三项页签 | 底板 `296×32`、圆角 `10`、填充黑 `30%`。内边距、间距均 `2`。单项 `96×28`、图标 `16×16`。选中底色白 `20%`、圆角 `9`，未选底色透明。图标与状态对照可见图层导出。工具提示和可访问名称使用三种方式的完整名称。 |
| 四视角槽 | 主/左、后/右形成 `2×2`。单格 `144×90`，间距 `8`，圆角 `10`。保留当前槽位的选图、拖入、替换、移除及原图校验。图文稿上传块与描述框间距 `12`。 |
| 描述框 | `296×120`、圆角 `12`、填充黑 `30%`、内边距 `12`。占位为 PingFang SC Regular `13`，计数 `12`，行高均 `22`，稿面字色白 `45%`。按用户要求将魔法棒 `16×16` 置于底行左侧，`0/2000` 同行右对齐。沿用现有恢复原文、进行中和异常反馈。 |

<a id="advanced-creation-input-tabs-development-20261208"></a>

## 开发步骤与改动位置

1. **输入投影和资格。** 在 [AdvancedCreationSession](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationSession.hpp) 增加默认图页的输入选项状态与一处纯校验/投影逻辑，继续持有现有 `InputDraft`。生成点击时冻结本次选项、经校验的可用输入和公共选项。该快照供资格判定、目标视角、Host 请求和确认回读使用。验证结果区适用性和首次建模引导时比对本次使用的输入与结果版本，兼顾保留的隐藏草稿。用当前 context、草稿和选择版本保护迟到刷新。历史切换仅在同一打开请求成功安装后采用其原输入，隐藏或解码失败的图片按可用性计算。
2. **左栏和润色。** 在 [AdvancedCreationWorkspace](../../src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp) 使用同一套四槽与描述控件按模式显隐并重排，复用既有高级阶段切换、滚动、上传校验和顶部反馈。移除独立润色按钮并将动作绑定至描述框左下魔法棒。保留文本框计数及错误反馈，核对鼠标、Tab 键焦点、Enter/Space 激活、可访问选中态和高 DPI。根据当前页签投影 `AITextClient::PolishRequest`，组合页只取主视图，校验服务可用性、文本、附件身份、请求序号和当前编辑上下文。恢复原文限定在同一编辑上下文。既有生成、工作台只读、上传提交及润色进行中使用现有编辑锁。
3. **高级 2D 计划接口与兼容。** [AdvancedCreationFeatureHost](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationFeatureHost.cpp) 当前从同一份草稿创建套图，已有套图还会先同步，再由 [高级 2D 计划入口](../../tools/ai/advanced_multiview_application.py) 直接冻结持久化的上传图。复用全量替换接口来屏蔽图片会使现有视角的当前版本失效。因此在高级全局 2D 计划的 `design_request` 中拟增加可选的输入模式，配合现有草稿字段取得本次有效描述。已有套图用已保存资产的身份参与图页/组合页计划，文字页计划冻结空的用户参考图列表。先同步实际改动且本次需要的参考图，保留历史草稿指针和未选页草稿。纯文字生成命令跳过隐藏参考图的同步上传。图片生成时隐藏的超限描述保留在编辑态，生成和确认均以空描述执行。新套图按本次有效输入创建，采用返回快照时仍保留本地另一页草稿。
4. **计划校验与生命周期。** 在 [高级多视角契约](../../tools/ai/advanced_multiview_contracts.py) 和 [桌面客户端](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedMultiviewClient.cpp) 对新增可选项做成对校验。计划入口按有效输入计算现有文生/参考图目标、能力门禁和依赖，冻结原图资产、描述及当前设计底图。执行按计划的有效来源检查并路由。已有设计版本仍按现有编辑管线提供底图，与用户上传参考图分别取证。确认回读核对页签模式、套图/命令 ID、输入和视角范围，指纹或上下文不匹配时拦截。取消和过期后重新点击要重新计划，已受理操作重放及恢复使用原冻结请求。显式重试沿用既有重试资格和供应商约束，按原输入模式重新校验适用的当前输入。缺省输入模式时采用旧协议的来源解释，单视角局部编辑、3D 选图和工作台继续走各自入口。桌面和随包 Sidecar 成对验证，版本错配在发起生成前提示。
5. **同步与验证。** 补齐高级草稿、计划适配及误用输入回归，更新 `Docs/AI_ENGINEERING.md` 和 `Docs/architecture/review-map.json` 的消费者与状态归属，执行 AI 集成锁及 README 架构生成区检查。沿现有 `dev.ps1` 复用 Windows 构建与运行树。核对安装 EXE、主 DLL、资源和 Sidecar 收据后跑定向自动与实窗。配置与样本按仓库实窗规范准备，沿既有回归报告流程落盘。

## 主要风险与验收门槛

| 风险及触发条件 | 对策与验收门槛 |
| --- | --- |
| 已有图文套图切纯文，历史参考图仍被送入计划或供应商 | 逐层对比按钮资格、请求、确认计划、冻结输入和供应商适配字段。纯文字计划里原始图为零。验收时单列既有设计底图。 |
| 切页时同步覆盖已保存内容或改变已有视角版本 | 只切换输入选项，按已有输入身份恢复，验证原图及套图版本 SHA-256。显式替换参考图时走原有失效规则。 |
| 隐藏输入影响资格或确认后提交另一组输入 | 以点击时的有效快照为准，覆盖超限描述、无效主图、服务能力差异、历史切换、取消、迟到响应及重放。 |
| 三页高度不同造成裁切或焦点留在隐藏子树 | 实窗核对三页在普通窗口、100%/150% 缩放下的重排、滚动、快捷键、范围及焦点。 |
| 桌面与 Sidecar 确认协议错配 | 新旧输入模式建立契约测试，旧任务可读，新客户端必须验证计划回读再生成。 |

<a id="advanced-creation-input-tabs-acceptance-20261208"></a>

## 验收用例

样本使用四张可区分视角的本地静态 PNG（主 A、左 B、后 C、右 D）、损坏图、超大图及含中文的短描述 P。准备纯图、纯文、图文、缺失原图、带已有 2D、带已有 3D 的历史副本。把参考图、已生成底图及素材身份分别记录。自动用例覆盖输入/计划契约，实窗断言覆盖用户动作及反馈。

| 编号 | 优先级 / 方式 | 前置与步骤 | 可判定预期与证据 |
| --- | --- | --- | --- |
| `ADV-TABS-01` | P0 / 实窗 | 新建高级创作，鼠标依次选三页，用 Tab、Enter、Space 往返。比对普通窗口及 100%/150% | 默认第一项。布局、图标、提示与稿面对应。焦点可见，三个完整可访问名称与可见选中态对应。计数与魔法棒位于描述框同一行。截图及可访问属性。 |
| `ADV-TABS-02` | P0 / 自动＋实窗 | 组合页放 A/B 并填 P。依次切图、文、组合，刷新状态。替换一张图，再改描述 | 图文数据分别保留。替图只改该槽，改描述只更新描述。切页本身不发生成请求。保留文件哈希与计数。 |
| `ADV-TABS-03` | P0 / 自动 | 图页保留 A/B，输入过 P，分别对空套图和已有套图准备计划并用测试适配器执行 | 图请求只带两张参考图和空用户描述。确认与执行均按有效参考图目标。分别检查计划、执行快照和供应商参数。 |
| `ADV-TABS-04` | P0 / 自动 | 文页填写 P，图草稿留有 A/B。分别选新建和已有图文套图准备计划并执行 | 仅提交 P，无原始上传图；正常文生目标可用。若已有设计底图，按原编辑路径列出底图身份。退出后原上传图仍可恢复。 |
| `ADV-TABS-05` | P0 / 自动 | 图文页用 A、B 和 P，从现有入口点击生成并确认 | 请求同时绑定该主图、可选图和 P。走原参考图计划及现有能力选择。一次确认产生一笔 operation。 |
| `ADV-TABS-06` | P0 / 自动＋实窗 | 图页缺主图；文页试空、纯空白；图文页分别仅有主图、仅有有效描述和两项皆空 | 缺项的顶部 Tip 文案对得上，约 3 秒收起，停留在当前页。提交链中创建套图、prepare 和 execute 次数为 0。 |
| `ADV-TABS-07` | P0 / 自动＋实窗 | 输入含中文的 1999、2000、2001 UTF-8 字节，测试图页保留 A 时隐藏超限描述 | 计数和边界准确。超限正文保留，润色禁用，文字相关生成在提交前拦截。图页资格仅受参考图与公共选项影响。 |
| `ADV-TABS-08` | P0 / 自动＋实窗 | 对话框选主图并取消其他槽，实际从资源管理器拖入 B，测试损坏/超限替换。验证文字页拖入 | 取消及拒绝保留原文件，成功替换仅更新对应槽，无主图时侧图校验生效。文字页拖入保持页签和草稿。跨窗动作保留双窗实测证据。 |
| `ADV-TABS-09` | P0 / 自动＋实窗 | 图有 A、文有 P，从文字页触发魔法棒；从图文页分别在有主图和缺主图时触发 | 三场景依次为无附件、只带当前主图、无附件。成功编辑对应的共享描述。恢复原文取首次润色前内容。保留脱敏请求、响应和实窗证据。 |
| `ADV-TABS-10` | P0 / 自动＋离线实窗 | 复现服务不可用、响应失败、重复润色。切换历史或关闭后放出迟到回调 | 可编辑的原描述保留。显示不可用/失败反馈且当前请求可恢复编辑。旧回调无法写入或解锁新上下文。 |
| `ADV-TABS-11` | P0 / 自动＋实窗 | 打开纯图、纯文、图文、缺原图仍有描述的历史，再切页与关闭重开 | 选择图、文、组合、文。恢复对应的原图／描述。已有设计视图和记录可用，打开历史的生成次数为 0。对比原件哈希。 |
| `ADV-TABS-12` | P0 / 自动＋实窗 | 查看确认框后取消。测试图文输入模式或命令上下文变化、旧确认回调、进程重启后的已受理恢复 | 取消或过期时无 execute，编辑草稿保留。旧确认不可提交。恢复沿用原 operation 与原冻结模式。 |
| `ADV-TABS-13` | P0 / 自动 | 用旧计划和新计划检查缺省模式、错误值、指纹失配、失败重试、已受理重放 | 旧协议可读可用。无法核对模式/指纹的计划被拦截。重放仅保留一笔任务身份，重试沿原模式和供应商资格。 |
| `ADV-TABS-14` | P1 / 自动＋实窗 | 已有套图走局部单视角编辑、2D→3D 阶段切换、选图建模计划和工作台交接 | 局部目标与原版本身份可追溯。3D 仍使用选中的设计图，无静默提交。已打开模型、只读与返回编辑按现有事务恢复。 |
| `ADV-TABS-15` | P1 / 实窗 | 切回智能模式并复验双页签及空输入 Tip，再返回高级模式，在测试实例退出 | 智能页提交入口和纯文字魔法棒通过邻接回归。高级模式可往返。复用 `CRE-MODE-SWITCH-EXIT` 并记录退出状态。 |
| `ADV-TABS-16` | 真实服务 / 单列 | 如进入真实服务验收，按批准预算完成三页各一笔 2D 计划、确认、生成与回显，选取产物接一笔 3D | 每笔以确认框和日志可关联的 operation/任务 ID 和结果为证据。统计服务请求、重试与产物身份。审批本稿的开发与本地验收可以先完成，真实模型调用按当次授权预算执行。 |

本地验证计划包括 `dev.ps1 CppTest` 定向 `AdvancedCreation|AIText|UiRedesign|SmartCreationInput|ModelHistoryOpen`、随包 Python `test_advanced_multiview*.py` 与 `test_text_capabilities.py`、`scripts/verify_ai_integration.py --json`、README 架构生成区校验及 Windows 实窗 HTML。验收报告逐项记录已通过、失败、阻塞及待执行，记录安装树身份和本地或真实服务证据。


### 实施与实窗进度

`design_request.input_mode` 是可选的内部字段，当前 Tab 自动决定其值。现有确认框与选图界面不增加对应控件。Windows 首版运行树及 340 项 C++ 定向测试使用 `f80053b373d08afa6649e55434c7fa64745773a62369165d4bbc31e2479bbe86`。156 项多视角 Python 离线回归和集成锁校验通过。构建收据 `.tmp/dev/logs/20261208-011818-249/result.json`，原生测试收据 `.tmp/dev/logs/20261208-012958-596/result.json`。

实窗已验证文字缺输入顶部 Tip、文字润色并应用、取消 2D 确认后保留 150 字节草稿、重新确认生成四张设计图、历史重开后自动选择文字页。纯文套图 `a260528a-0630-497e-9f9c-15c810502777` 的 2D operation `aee48509-238c-45b1-b4d9-231b90854778` 上传图数为 0。仅选择主视角和左视角后，真实 Tripo GLB 任务 `78aa0b71-31d5-4ee2-8aee-a4e377b620b3` 成功并进入工作台。当前按 1 次润色、4 次生图和 1 次建模记账，共 6/20。实窗发现「恢复原文」「清除所有」两控件宽度不足并已修正，源码身份 `01e118b39c5658182706acd3387b45965a7a4ee495ce1f51dd193a8eb0795e91` 的 Windows 增量编译通过，部署及复验待完成。图与图文的实窗提交、保留历史原图的文字计划、剩余输入与异常路径按上表接续。截图与脱敏任务、产物记录在 `.tmp/dev/evidence/advanced-input-tabs-20261208`。


Windows 实窗验收累计 14/16 项通过。当前运行树的源码身份为 `4e14687e316f151bbeedc91c4d00993ec2af02a5d74f862ab6790fa7e7ffb730`，构建及部署收据 `.tmp/dev/logs/20261208-024406-146/result.json`，实际启动记录及累计验收报告分别为 `.tmp/dev/evidence/advanced-input-tabs-20261208/runtime-launch-dpi-fixed.json` 和 `.tmp/dev/evidence/advanced-input-tabs-20261208/index.html`。图、文、图文真实生成、单视角编辑、3D 选图及工作台交接均已验证。图文套图切到文字页后，其文字计划与执行快照的原上传图数量为 0。继承原编辑底图身份。此前的 12 个原图及设计版本文件哈希一致。新增 33 项文字能力离线回归通过。修正两处按钮宽度、按当前 Tab 提示缺项及新图标实时 DPI 更新，修正版通过 100% 与 150% 显示验证，宿主恢复到原 200%。跨候选沿同一业务代码核对真实任务，未因布局修正重复提交。

累计记录 19/20 次模型调用，包含 14 次设计生图、4 次润色、1 次建模。进程关闭时已发出的 1 次生图远端结果未确认，仍计入 19 次。重开显示同一 operation、原主图、原冻结模式及待恢复状态，调用仍为一笔。合成主图缺失恢复用例临时保留原件、归一化件和缓存，观察到文字页、78 字节说明及四张原设计图。文件复位后三项哈希一致。

`ADV-TABS-08` 已完成文件选取、校验、替换、取消及清除，待从资源管理器拖入左视图及验证文字页拒收，实窗工具仅支持窗口内拖放。`ADV-TABS-10` 已验证润色防重、进行中拦截切换历史及拒绝润色结果后恢复编辑。离线实例启动被自动审批拒绝，剩余离线实窗和迟到回调只具备自动证据。保留这两项未结状态和原再验条件。

续验补齐 `ADV-TABS-10` 的真实迟到响应。高级文字页开始润色后切到智能模式，服务 18.561 秒后返回 `needs_clarification`（诊断 `c680b7a6-9a59-455c-945c-bc90384fa89d`）。智能模式未弹出旧结果，返回高级后原 24 字节描述、计数和可编辑状态均保留。截图、诊断和状态均已进入原验收报告。累计 20/20 次调用，为 14 次 2D、5 次润色和 1 次 3D。`ADV-TABS-10` 剩余服务不可用和响应失败的离线 UI 反馈。`ADV-TABS-08` 目前实窗左视图槽仍为空，已并排摆出资源管理器并选中 `orange-block-left.png`，文字页放入 24 字节对照草稿，等待人工拖放。

高级模式 `ADV-TABS-01` 至 `ADV-TABS-16` 全部通过。复用指定运行目录的 Windows 实窗，在 `ADV-TABS-08` 从资源管理器拖入合成左视图并看到对应槽回显。另一张图拖到文字描述框后，仍在文字页，原草稿 `24/2000` 和全部已选图保持。`ADV-TABS-10` 用真实本地服务返回的解码错误 HTTP 400 验证失败提示，在同一验收实例暂时停止其专用本地服务后验证连接中断提示。两条路径均显示「AI 润色暂不可用」，关闭提示后原稿恢复可编辑。连接中断时弹窗正文显示底层连接错误。验收后用普通启动恢复本机服务。`ADV-TABS-15` 实窗复验空描述提示和模式往返，记录正常退出码 `0`。

本轮只有两次本地润色请求。一次参考图解码失败，另一次因侧车端口没有监听而失败，两次均未到达模型供应商。累计 20 次模型调用，后续授权的 15 次使用 0 次。构建身份、调用账本及全部步骤证据见 `.tmp/dev/evidence/advanced-input-tabs-20261208/index.html`。


<a id="creation-input-layout-20261208"></a>

### 智能描述框底行和高级上传区微调

用户以「开始实施和验收」批准当前方案。本会话沿 `codex/team/integration` 及此前高级输入页签的本地候选。高级工作区删除共用上传区的「清除所有」控件、绑定和占位，`ADV-TABS-08` 后续验收以单槽移除承接，保留原验证证据。智能 `RedesignShell` 用一行布置左侧魔法棒、可用性提示和右侧计数，将腾出的高度还给正文。高级 `AdvancedCreationSession` 仍持有三页共享图文草稿，走现有「新建创作」重置和防旧回调机制。本轮以本地样本和定向测试验收，生成计划取证到确认窗口后取消。

| 编号 | 操作 | 验收标准 |
| --- | --- | --- |
| 01 | 在高级图和图文页查看上传区，分别验证空态、有图和文字页。 | 两个含图页无「清除所有」和残留占位，四槽与图文描述布局完整。 |
| 02 | 选主、左图并填写文字，切图和图文页。替换并移除左图，移除主图后尝试生成。 | 单槽生效，描述保留。缺主图用原顶部提示拦截，生成提交数为 0。 |
| 03 | 智能文字页用固定多行文本比较同窗口、同 DPI 的旧版和新版。检查普通窗口、100% 和 150%。 | 魔法棒左、计数右且同一行，描述框高度保持，正文至少多显示一整行。 |
| 04 | 测试 1999、2000、2001 UTF-8 字节，检查键盘焦点和不可用提示。 | 计数正确完整，超限保留文本并禁用魔法棒，服务不可用提示可读。 |
| 05 | 从高级三个页签分别带图片和文字草稿点击新建，再切换页签。 | 回 2D 阶段默认图页，所有图片和隐藏文字草稿均清空，预览回到新建态。 |
| 06 | 新建后分别准备图、文、图文的有效输入和计划，检查确认与请求投影。 | 图只取参考图，文只取描述，图文同时取主图和描述，新建动作的生成提交数为 0。 |
| 07 | 新建后重开已保存的套图，用定向测试验证旧确认和迟到结果。 | 原图、描述、设计版本可重开，旧确认和迟到结果不能改写新草稿或预览。 |

Windows 实窗 7/7 通过，定向 C++ 123/123 通过。用相同宽度、200% 缩放和八行固定文本比较，正文从 3 行增至 5 行。普通窗口、100% 和 150% 实窗的底部控件均同行。1999、2000、2001 UTF-8 字节、键盘焦点和服务不可用提示均已核验。高级图页和图文页无「清除所有」占位，单槽操作及缺主图反馈通过。从三个页签新建均回默认图页，清空图文和当前预览。三种确认计划核对输入后取消，已保存的合成套图重开时回显原图、描述及设计视图。真实模型调用 0 次。

构建并部署到 `.tmp/dev/run`，源码身份 `f9933cf7efc1c73faf6ed4115d1da34c7e88d7d41ba80eefeedd2bb3af28ed04`。构建收据 `.tmp/dev/logs/20261208-105109-026/result.json`，定向测试收据 `.tmp/dev/logs/20261208-110126-735/result.json`，验收证据 `.tmp/dev/evidence/creation-input-layout-20261208/index.html`。临时缩放和本机服务测试条件已恢复，匹配运行树已正常重启。

<a id="advanced-preview-sizing-20261208"></a>
### 高级模式四格和单图预览等比放大

同一事项的显示调整在 `codex/team/integration` 本机会话完成。两种预览保留原卡片宽高比，以状态提示和底部切换组之间的实际空间等比缩放。高度预算上下各留 12 DIP，四格间距 8 DIP，窄窗优先缩放适配宽度。切换组底边对齐左栏面板。改动在 `AdvancedCreationWorkspace` 和 `AdvancedPreviewLayout`，由现有预览控件消费布局矩形。

Windows Release 源码身份 `b23b30598b67e5e1d682f4f08ff40794026427b515f1c4443f1a810c840ed289`。保留原运行实例，使用独立运行树和历史套图副本对照。Windows 200% 实窗通过空态、普通及窄窗口、最大化、历史栏收展、缩略图切换、局部浮层随缩放、双击详情和 3D 阶段选图。最大化时同一套图的图片显示边长，四格由 472 增至 544 像素，单图由 1048 增至 1145 像素。C++ 高级创作 113/113 通过，模型调用 0/10。实窗证据 `.tmp/dev/evidence/advanced-preview-sizing-20261208/index.html`。

<a id="advanced-mode-button-background-20261208"></a>
### 高级页顶部模式按钮圆角底色

用户确认方案后，在 `codex/team/integration` 本机会话修改 `AdvancedCreationWorkspace` 的两个顶部按钮实例。背景擦除和圆角绘制共用中央父容器的画布色，原按钮事件继续处理页面切换。

Windows Release 源码身份 `328dacd53502af50a1584a1c38ffff2d521e7127d38e62b0e445b83be2f8a460`。独立配置实窗验收 6/6 通过，覆盖四角采样、悬停与按下、移出松开、Tab/Space、往返切页 5 次、100%/150%/200% 窗口恢复和相邻预览／输入页签。旧版四角 RGB(35,35,38)，新版与画布同为 RGB(49,49,53)。已恢复原 200% 缩放，模型调用 0 次。构建收据 `.tmp/dev/logs/20261208-142954-607/result.json`，实窗证据 `.tmp/dev/evidence/creation-mode-button-fix-20261208/index.html`。

<a id="creation-mode-appearance-20261208"></a>
### 统一智能页和高级页顶部模式按钮

`codex/team/integration` 本机会话完成。两页复用顶部模式按钮的尺寸、布局和绘制规则。每个按钮 150 × 40 DIP，间距 6 DIP，圆角半径 10 DIP。智能页移除深色底座。`RedesignShell` 的切页入口继续控制导航，智能页的 `Button` 继续承接焦点、鼠标和辅助功能。

Windows Release 源码身份 `57d927ff2669e8a18c5fb5e3573e65729fc2a56113903dd8552f9b809680f3bc`，独立配置实窗 7/7 通过。两页在 100%、150%、200% 缩放和窗口恢复后保持居中，按钮间距和四角与画布同色。鼠标往返 5 次和双向空格切页正常。参考图、描述草稿和单图预览在往返后保留，测试进程退出码 0，已恢复原 200% 缩放。模型调用 0 次。验收报告 `.tmp/dev/evidence/creation-mode-appearance-20261208/index.html`，构建收据 `.tmp/dev/logs/20261208-151721-735/result.json`。

<a id="advanced-image-text-hint-20261208"></a>
### 高级模式图文页描述框占位文案

`codex/team/integration` 本机会话完成。图文页的空描述框显示「结合已上传的参考图，描述希望保留或调整的细节」。共享描述框按高级模式的当前输入页签更新占位文案。程序清空草稿时在输入值同步后恢复占位文案。图与描述的提交校验仍由 `AdvancedCreationSession` 处理。

Windows Release 源码身份 `91ea0ec2b7ba78c1c05bcaa9c4e1e1face70b7560e22105a5e009811ffed8fe6`。使用独立配置实窗验收 5/5，通过主图上传前后、三页往返、草稿保留与清空、图文缺项 Tip、普通与窄窗口及 100%/200% 缩放。模型调用 0 次，原 200% 缩放已恢复。实窗证据 `.tmp/dev/evidence/advanced-image-text-hint-20261208/index.html`，构建收据 `.tmp/dev/logs/20261208-163104-062/result.json`。

<a id="advanced-sidebar-heading-20261208"></a>
### 高级模式左栏标题合并与内容上移

`codex/team/integration` 本机会话完成。左栏以阶段切换条开头，2D 阶段把「生成模型」放到「新建创作」同一行并保留上传说明。3D 阶段的第一个内容项为「3D模型选择」。改动落在 `AdvancedCreationWorkspace` 的左栏布局与标题初始化。

Windows Release 源码身份 `2b2fa670c300dc56129e1b42330d66ac96842c7388cb60702f1e9234a60cb66f`。同窗口 200% 缩放实测阶段切换条、标题行和页签均上移 36 DIP。Windows 实窗 5/5 通过，覆盖三页签、上传说明、2D/3D 切换、草稿和新建、100%/200% 短窗口滚动及固定底部按钮。模型调用 0 次，已恢复原 200% 缩放。验收证据 `.tmp/dev/evidence/advanced-sidebar-heading-20261208/index.html`，构建收据 `.tmp/dev/logs/20261208-165648-930/result.json`。

<a id="creation-input-pr-104-20261208"></a>
### 智能与高级模式输入和界面提交集成

2026-12-08 本机会话将三个本地提交推到 `codex/task/ai-creation-ux-20261208`，提交 [PR #104](https://github.com/arsenaltj/OrcaSlicer/pull/104) 到 `codex/team/integration`。最新远端基点 `430fe958a17abc087c7cbbd2ec15a23fbeb3aead` 已是本地候选 `fadd5f6ac4a8ae9ccefde711f40010572b53c00f` 的祖先。集成锁、文档同步检查、Windows C++ 334/334 和 Sidecar 离线 116/116 均通过。

独立审查固定同一 base/head 并[同步到 PR](https://github.com/arsenaltj/OrcaSlicer/pull/104#issuecomment-7512595785)。`PR104-001` 的纯文结果被未保存主图挡住、`PR104-002` 的首次回执恢复丢另一页草稿均为 P1 阻塞建议。`PR104-003` 的首尾空白误判为 P2。开发者随后确认三项均本次修复。PR #104 的原候选 `fadd5f6ac4` 已合入，集成提交 `18ea321dae`。记录见 `.tmp/dev/evidence/ai-creation-ux-pr-20261208/`。

#### PR #104 三项回归修复

开发者确认 `PR104-001`、`PR104-002`、`PR104-003` 均本次修改。本机会话基于 `fadd5f6ac4` 更新 `AdvancedCreationSession`、`AdvancedCreationFeatureHost`、`AdvancedMultiviewClient` 和定向用例。纯文设计绑定已受理任务及视图版本，保留延后的本地参考图。首次提交在本地回执保存草稿并在同任务正常或回执恢复时合并。高级全局描述以规范化值构造计划，编辑器保留原文和计数，回读核对具体参考图身份。

Windows Release 和 AI 集成检查通过。C++ 高级创作 122/122，Sidecar 离线 116/116。回执和纯文结果由离线测试回放。Windows 实窗覆盖两个文字页签的全空白拦截、原文与计数、页签往返和新建。模型调用 0 次。证据 `.tmp/dev/evidence/pr104-fixes-20261208/index.html`，实窗构建 `.tmp/dev/logs/20261208-195627-209/result.json`，C++ 回归 `.tmp/dev/logs/20261208-201145-435/result.json`。原 PR #104 已合入。最新集成 `18ea321dae` 与修复起点的源码树一致，本地已快进同步，三项修复从该基点提交后续 PR 并重新进行独立审查。

#### 后续 PR #105

本地提交 `c4c5d6b5cd1f5a84e47d15fa95e39cf0b76e493f` 从 `codex/task/ai-creation-pr104-fixes-20261208` 推送至 [PR #105](https://github.com/arsenaltj/OrcaSlicer/pull/105)，目标 `codex/team/integration`，固定集成基点 `18ea321dae29d46b56b95d6bc5db549c561bbe25`。本次快进只同步了原 PR #104 的合并历史，集成基点源码树与修复起点一致。文档同步检查通过。

独立审查已交付并[回读核对 PR 评论](https://github.com/arsenaltj/OrcaSlicer/pull/105#issuecomment-7517394016)。`PR104-002` 和 `PR104-003` 的原问题在本候选未被复审再发现。`PR105-003` 承接 `PR104-001`，再次编辑延后参考图后的纯文结果保护仍有缺口。`PR105-001` 跟踪重复纯文任务失败或停止时保留上次已验证结果的回归，`PR105-002` 跟踪星芒入口与失败提示的一致性。前两项建议阻塞，复审尚无对应完整动态复现。原 `PR104-001` 继续本次修，两条新增项待开发者处置。候选和审查回执保留在 `.tmp/dev/evidence/pr104-fixes-20261208/`。

2026-12-08 20:55（北京时间）PR #105 已合入 `codex/team/integration`，合并提交 `323a55c6b9` 的源码树与候选 `c4c5d6b5cd` 一致。机器人提到的局部重试覆盖是 `PR105-001` 同源的状态问题。源码核对确认，单视图 `retry` 可沿用原纯文任务范围并重绑未参与视图，但合并版本的桌面入口只接入 `single_view` 局部重绘，该路径不更新纯文绑定。当前可由主窗口走到的场景是保留本地主参考图后连续提交两次纯文生成，第二次在发布主视图前失败或被停止，第一次已发布的主视图被屏蔽。继续保留原审查编号和处置状态。

2026-12-08，`PR105-001` 停止分支已在 Windows `.tmp/dev/run` 实窗复现。任务 A 四图成功且主图已勾选。保持同一个本地参考图草稿，任务 B 受理后主图立即消失，停止后点 3D 入口提示缺少可用主视角，重开历史仍不恢复。Sidecar 当前主图版本和图片哈希维持 A，本地延后绑定从 A 变为 B。新版未发布，B 最终记录 `stopped_with_result`。两轮共 5 次图像请求、0 次 3D 任务。独立测试配置、截图、任务和版本回执见 [实窗证据](../../.tmp/dev/evidence/pr105-pure-text-repro-20261208/index.html)。供应商失败与单图 `retry` 当时未动态复现。

2026-12-09，用户确认实施并验收 `PR105-001`。本会话沿 `codex/task/ai-creation-pr104-fixes-20261208` 修复。Host 按任务计划的实际目标和套图逐视图受理记录更新纯文绑定。Sidecar 在快照给出当前版本的纯文来源，Session 继续保留通过图片校验的当前版本及独立的最近尝试状态。C++ 125 项、Sidecar 118 项、AI 集成检查通过。Windows Release 实窗从停止时证据恢复旧样本，新生成受理后旧主图仍在，停止后四图均可选，3D 计划引用同一个原版本及哈希。新增 1 次真实图像请求，0 次 3D 任务。确认失败、成功替换和单图目标隔离由自动回归覆盖。[修后验收证据](../../.tmp/dev/evidence/pr105-pure-text-fix-20261209/index.html)。`PR105-002`／`PR105-003` 沿原记录跟踪。

2026-12-09，本机在 `codex/team/integration` 上核对远端 HEAD 为 `7cca436b800e114b05c2290557e9129c3aeb61e2`（PR #107 合入），使用 `./dev.ps1 Run -NoLaunch` 将完整 Windows Release 运行树更新至 `.tmp/dev/run`。运行树记录与该提交一致，翻译、编译、安装、原生启动和捆绑 Python 环境核对均通过。[构建记录](../../.tmp/dev/logs/20261209-113507-303/result.json)。本轮仅验收运行树和启动。

---

<a id="smart-creation-input-tabs-20261207"></a>

# UX/N-WORKBENCH-STYLE-20261029｜智能模式输入 Tab（2026-12-07，已批准实施）

用户已确认图片与文字生成互斥、魔法棒替代旧润色按钮、首页默认图片 Tab、两页各自保留草稿、旧混合历史默认图片 Tab 且原描述可单独使用、文字 Tab 纯文字润色。用户已批准实施和本地验收。当前候选覆盖两份草稿、单一提交、纯文字润色、历史回显与上方 Tip。Windows Release 与定向测试通过。Windows 实窗发现需复验的键盘和无障碍问题。源码评估基线为本机 `codex/team/integration` 的 `430fe958a1`，会话 `01a24f91-cf74-7a91-a802-4497bd194dff`。接续开发时复核本机现有开发分支及相关改动。

<a id="smart-creation-input-tabs-implementation-20261207"></a>

### 开发方案

| 项目 | 拟实现行为及落点 |
| --- | --- |
| 智能模式左栏 | 在 `RedesignShell` 的智能模式分支构建「生成模型」卡片，图片在左、文字在右。空态按 Figma 设计基准，卡片 `312×176`，内边距 `8`，圆角 `16`。分段条 `296×32`，内边距和项间距各 `2`，两项等宽，基准单项 `145×28`。选中底白色 `20%`、圆角 `9`，内容区与 Tab 条间距 `8`，内容区 `296×120`。标题 14 px、行高按稿件标题行 `20`，与卡片间距 `12`。卡片、分段条和两态内容区采用各自黑色 `30%` 底。图片区圆角 `10`，居中上传方块 `40×40`，蓝色链接 `#256FFF`。文字区圆角 `12`，内边距 `12`，占位字号与计数字号分别为 13 和 12 px，行高 22 px，白色 `45%`。复用描述框、计数和中文输入行为。沿当前 wxWidgets 尺寸适配和图标资源接缝，核对图稿的白色 `16×16` Tab 图标和魔法棒。图标 Tab 支持键盘、焦点和可访问名称，提示语为「图生3D模型」「文生3D模型」。上传态复用文件选择、拖放、预览、替换和删除。图稿与业务有差异时，文字上限采用现行 2000 UTF-8 字节，使用现行模型风格和筛选。见 [图片态](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=252-5951)及[文字态](https://www.figma.com/design/RT3UGdgNumKCUfWKJ2hhLO?node-id=4951-56646)。 |
| 草稿、编辑权和快照 | `RedesignShell` 管当前 Tab 和两页未提交草稿，复用已有图片状态、路径、缩略图和描述输入。模式切换只改变本次提交来源。上传、删除、替换只写图片草稿，文字输入和润色只写文字草稿。Host/Panel 管任务、业务输入快照和历史。主动编辑当前页后向 Host 同步当前页输入，切换 Tab 时先更新界面选择，再同步可编辑输入。常规刷新、同步失败、后台状态和空快照都保留另一页草稿。同一编辑上下文保留草稿，显式打开另一条历史时按该记录重新回填两页。接入 `apply_model_generation_state()` 的 revision、会话与任务判定。上传、润色请求未完成，以及已有生成或工作台编辑锁生效期间，Tab 切换随编辑权锁定，故障或结束后按现有状态解锁。切换选项时保护尚未返回的启动恢复，覆盖两边都空导致投影相同的情况。 |
| 组装和校验 | 智能模式的 `current_generation_input()` 直接按当前 Tab 投影。图片态只给现有 `image_path`，`prompt` 为空。文字态只给 `prompt`，`image_path` 为空。沿用 `ModelGenerationUIInput` 的风格和自定义风格字段。提交前一次快照冻结当前 Tab、输入和生成选项，沿 `synchronize_input()` → `request_generate_smart()`。当前页为空、图片无效或描述超限时在提交前给出对应提示。拟在智能文字入口把纯空白视作缺描述，合法内容按原样提交。页面可编辑且空闲时，空输入仍可点击「生成3D模型」。缺图或缺描述时复用 `show_generation_error()` 的窗口上方居中非模态 Tip，约 3 秒自动收起。图片 Tab 拟提示「请先上传参考图」，文字 Tab 拟提示「请先填写模型描述」。两种情况均在启动任务前返回。另一页的草稿值不参与这次校验。智能模式的新任务入口再校验一次图文互斥，旧任务加载仍能读到两个字段。检查共享 `request_generate_smart()` 的其它调用者，将新增约束限定到智能模式 Shell 的新任务入口。任务启动后使用已冻结请求和原 request ID 完成运转及传输重放。 |
| 润色 | 描述框左下 `(12, 89)` 放置 `16×16` 魔法棒图标，将智能模式的旧独立按钮替换为该控件。绑定既有 `request_prompt_polish()` 及 `AITextFeatureHost`，智能文字页请求设置 `has_reference_image=false`、无图片附件。保留可用性、进行中、失败和恢复原文反馈。接受结果时校验当前文字草稿、请求序号、编辑上下文、任务和会话身份。关闭、撤销或切换上下文后，迟到结果不能写入新页或解锁新请求。 |
| 旧历史和任务 | 纯图记录回显图片页，纯文记录回显文字页，原图和描述都存在时优先图片页。两页从旧记录分别回填，以原始上传图识别图片态，2D 生成结果留在结果区。若原图已丢失且描述有效，拟默认文字页并通过图片页给出缺图提示。打开历史或查询已受理任务按原 job ID 恢复现有状态。显式重新生成使用当前 Tab 的单一输入和新的生成意图。旧历史及源文件按原件保留。 |
| 影响范围 | 预计修改 `src/slic3r/GUI/Redesign/RedesignShell.{hpp,cpp}`、智能生成提交校验落点及少量本地 UI 资源。优先复用现有控件、`ImageDesignDraft` 的显式上下文规则、已有上传/润色失效检查和智能任务恢复守卫。方案依赖现有 Host、GPT 图片/文字预处理、3D 供应商、任务存档与工作台交接。高级模式和独立图像创作页是共享入口回归对象。 |

实施顺序先建立可定向测试的草稿和单一输入规则，再接 Tab 布局与魔法棒，然后接历史回显和任务恢复，最后增量编译并跑定向回归。代码变更及维护文档随同一候选核对。若实施发现必须改共享契约或 runtime，按工程规则单独核对受影响消费者，并执行 `scripts/verify_ai_integration.py --json`。

<a id="smart-creation-input-tabs-tests-20261207"></a>

### 测试用例

自动测试使用本地脱敏 PNG、损坏图片、纯图/纯文/混合历史快照，以及现有任务状态与回调接缝。逻辑测试验证发给客户端的字段与调用次数。Windows 实窗使用与候选匹配的完整运行树、独立配置和同一批样本副本。下列用例均待实施，优先级用于审批执行范围。

| 用例 | 层级 / 优先级 | 前置与操作 | 预期与证据 |
| --- | --- | --- | --- |
| `SMART-TABS-01` 图稿与键盘 | 实窗 / P0 | 新配置从主窗口打开 AI 创作智能模式，用鼠标和键盘切两项，查看提示及焦点。再用普通窗口、100% 和 150% 缩放核对。 | 首次选图片。图左文右，选中态、局部尺寸、提示气泡、可访问名称和焦点可辨，两态高度一致。文字页只有框内的魔法棒入口。保留两态带运行树标识的截图。 |
| `SMART-TABS-02` 图文互斥 | 定向自动 / P0 | 两页分别填带可识别标记的文字和一张有效图片，用图片页和文字页分别提交。对智能新任务门禁直接给出混合输入。 | 图片调用只含参考图，用户描述为空。文字调用只含描述，图片路径及附件为空。各发一次，混合输入被智能入口拒绝。记录字段是否存在及调用次数。 |
| `SMART-TABS-03` 当前页校验 | 定向自动、实窗 / P0 | 新配置空页和仅另一页有输入时，分别点击图片页、文字页的「生成3D模型」。再试纯空白描述、超限及无效图，并将有效图片与另一页超限描述配对校验。 | 缺图显示「请先上传参考图」，缺描述或纯空白显示「请先填写模型描述」。Tip 位于窗口上方居中，约 3 秒自动收起，始终停在当前 Tab，空输入产生的生成请求数为零。超限沿用字节上限并保留全文，图片页资格只由本次图片和公共选项决定。 |
| `SMART-TABS-04` 两页草稿和拒绝回流 | 定向自动、实窗 / P0 | 1. 图片页上传 A。2. 文字页用中文输入描述。3. 往返切换，刷新一次任务状态。4. 分别替换/删除图片、修改文字。5. 用定向夹具模拟同步拒绝。 | 1–3. 文件身份及完整描述分别保留。4. 操作只改变对应草稿。5. 本地编辑保留，恢复可编辑后可重新校验。记录图片标识、描述计数和状态。 |
| `SMART-TABS-05` 上传及失败 | 实窗、定向自动 / P0 | 图片页分别通过对话框和拖拽选有效图，再试取消选择、损坏/超限图和成功替换。定向模拟离开原上下文后旧上传完成。 | 成功时每次只更新选定图片，取消和拒绝保留原图，旧回调不替换新上下文。文字页拖入文件时保持文字页和原草稿，当前源校验仍有效。 |
| `SMART-TABS-06` 纯文字润色与恢复原文 | 定向自动 / P0 | 图片页留有参考图，文字页填写描述。触发魔法棒一次，注入成功返回，再恢复原文。重复润色并检查首次原文。 | `has_reference_image=false`，无图片附件，描述来自当前文字页。结果只更新文字草稿，恢复取对应原文。保存请求字段及回调记录。 |
| `SMART-TABS-07` 润色边界与迟到结果 | 定向自动、离线实窗 / P0 | 分别设为空、超限、服务不可用、请求失败。模拟取消或更换历史后放出旧成功/失败回调，再放出新请求结果。 | 不合格状态下调用次数为零并显示可理解的原因。失败后原草稿可继续编辑，旧回调不能写入、报错到或解锁新编辑上下文。实窗检查魔法棒在离线状态的反馈。 |
| `SMART-TABS-08` 历史回显和重新提交 | 定向自动、实窗 / P0 | 用独立配置分别打开纯图、纯文、旧混合和缺原图但有描述的记录。混合记录切到文字页，再模拟两页分别重新提交。 | 四类记录按方案选择页签，旧混合另一页保留原描述。打开记录零新增生成调用。重新提交仅对应当前输入。对照旧记录及复制资源的文件哈希。 |
| `SMART-TABS-09` 任务恢复、冻结及停止 | 定向自动 / P0 | 覆盖加载或润色时尝试切换，提交后改变本地草稿并模拟同一请求重放，播放启动恢复回调、已受理历史恢复和取消后的晚到状态。 | 编辑锁按方案生效。重放使用原 request ID 与冻结单一输入，新生成以显式动作启动。启动恢复保持已有任务身份，过期回流不能覆盖新的编辑上下文或触发后续生成。 |
| `SMART-TABS-10` 文字边界和公共选项 | 定向自动、实窗 / P1 | 输入 1999、2000、2001 UTF-8 字节并包含中文多字节场景。切换两态，试原有风格、模型选项和工作台只读保护。 | 计数与实际字节一致，超限提示保留全文。两态承接当前公共选项及现有编辑保护，智能 Tab 的后续动作只能在可编辑上下文发生。 |
| `SMART-TABS-11` 相邻流程 | 定向自动、实窗 / P1 | 在智能与高级模式间往返，检查高级输入和已有历史，然后退出测试实例。核对独立图像创作页的输入及旧润色入口。 | 各页按本身的输入合同运行，退出成功。复用已有 `CRE-MODE-SWITCH-EXIT` 的相同场景与证据要求。 |
| `SMART-TABS-12` 真实生成 | 实窗、真实服务 / 按单独预算 | 批准样本与预算后，从真实主窗口分别走一笔图生和一笔文生，完成现有确认、生成及历史重开。润色服务若纳入预算，在文字样本内触发一次。 | 两笔任务分别具备可以关联的请求证据、任务 ID、结果和历史回显。保留脱敏的字段检查、日志路径和产物身份。真实生成与真实润色按实际授权及结果单列，离线覆盖分别登记。 |

构建与证据方案采用本 checkout 的 `dev.ps1`、`.tmp/dev` 和现有 `slic3rutils_tests`。按实际变更选择 `UiRedesign`、`SmartGenerationFlow`、`AIText` 标签，记录源码与运行树身份、用例结果、日志及证据链接。实窗沿 `tests/gui` 的受监督执行和报告流程，真实服务用例按批准的次数执行。Windows Release 和运行树部署校验通过。`UiRedesign`、`SmartGenerationFlow`、`AIText` 组合共 204 项通过，其中新增 `SmartCreationInput` 3 项覆盖输入投影、缺输入、字节边界和历史 Tab 选择，独立 Catch2 子集记录 39 条断言。AI 集成锁校验通过。构建与定向测试使用相同源码身份 `3781b67cd4b55f2e4af355d9297f74a247311ed7492a5ae4bf7f20c4bde8fbf4`。构建收据 `.tmp/dev/logs/20261207-173643-696/result.json`，定向测试日志 `.tmp/dev/logs/20261207-181242-342/cpp-tests.log`，集成锁输出 `.tmp/dev/smart-input-tabs-ai-integration.json`。

自动审批拒绝启动独立配置的 Windows 候选主窗口，返回 `CreateProcess rejected: blocked by policy`。对应实窗用例待验，已保留独立样本和阻塞证据 `.tmp/dev/evidence/smart-input-tabs-20261207/gui-blocked.json`。真实生成及润色待确认样本和预算。用户随后要求直接操作当前 Windows 实窗。进程及可见窗口复查均未发现 Orca 主窗口，候选与独立配置已就绪，待手动启动候选进入验收。复查见 `.tmp/dev/evidence/smart-input-tabs-20261207/gui-existing-window-check.json`。

用户手动打开了候选版。本轮在 Windows 主窗口 PID `24352` 和独立测试配置中操作，候选运行树 19622 个文件均匹配原构建收据的哈希。实窗覆盖普通和最大化窗口、两态空输入及纯空白 Tip、中文计数、两份草稿、文件对话框选图、取消、替换、损坏和超限图片反馈、文字超限时的魔法棒禁用，以及智能与高级模式往返。测试配置未发现生成任务记录。

`SMART-TABS-01` 实窗失败。Tab 和 Shift+Tab 能移动焦点，空格可以选择页签。焦点在文字 Tab 时按 Enter 两次仍留在图片页，Windows UIA 未返回两个图标 Tab 的可访问名称。`SMART-TABS-03` 本轮实窗步骤通过。`04`、`05`、`07`、`10`、`11` 记录已观察步骤，后续注入、拖放、异常、工作台编辑锁及退出等步骤待验。`08` 当前测试配置缺少旧历史样本，`12` 待确认真实服务样本和预算。HTML 报告及步骤截图位于 `.tmp/dev/evidence/smart-input-tabs-20261207/windows-acceptance/index.html`。候选主窗口保留在智能文字页。

<a id="smart-creation-default-profile-20261207"></a>

### 默认用户数据补验（2026-12-07）

按用户决定直接运行 `.tmp/dev/run/Honor Forge Studio.exe`，使用默认用户数据，PID `50696`。EXE、主 DLL 和三个 Tab 相关 SVG 的 SHA-256 与候选构建收据一致。四条已有历史均从同一右侧历史列表进入工作台，保留了任务 ID、模型和元数据哈希。空图片和空文字 Tip 复验通过。`SMART-TABS-01` 的 Enter 与 UIA 名称问题在默认数据复现。

`SMART-TABS-08` 由缺样本阻塞转为实窗失败。纯图样本返回 AI 创作后仍在先前的文字页。纯文、图文混合及缺原图但有描述的样本都没有回填已保存描述，计数仍为 `0/2000`。缺原图样本也没有自动选中文字页。候选的智能模式右侧复用工作台历史栏，打开的是真实已有模型，和创作草稿恢复走不同入口。实际重新生成待修复回填后验收，真实服务样本与预算仍待确认。[默认数据验收报告](../../.tmp/dev/evidence/smart-input-tabs-20261207/windows-default-profile/report/index.html)

### 验收续办（2026-12-07）

按用户目标继续用例。`SMART-TABS-01` 增加图标 Tab 的 Windows 可访问名称、角色和选中态，并通过 `wxEVT_CHAR_HOOK` 处理 Enter。`SMART-TABS-08` 沿原工作台历史成功打开的边界，根据已安装记录身份暂存原输入，回到可编辑的智能创作时回填。旧图路径依次使用已恢复的原图和有同一任务 ID 的原始 `input_path`，纯文仍保持文字输入。取消或过期的历史请求不承接草稿。新增 1 条历史交接定向用例，独立运行 6 条断言通过。修改的 3 个生产翻译单元通过 Windows MSVC 语法检查，AI 集成锁通过。完整构建和新候选实窗仍待登记，旧候选失败维持原状态。

`SMART-TABS-05` 已在默认用户数据实例和原样本哈希下准备实窗跨窗拖放。无障碍操作工具要求落点仍属于资源管理器，输入未送达 Orca，保留待验。记录在 `.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/native-drag-observation.json`。默认用户数据候选的已打开实例保留。

### 真实服务与历史回填复验（2026-12-07）

用户授权本轮大模型调用不超过 20 次。按要求在 `codex/team/integration` 的 `.tmp/dev/run/Honor Forge Studio.exe` 中沿用默认用户数据。候选 `99d5080680080358807e0df97ac5555d68c30b9ac3d84663ba96b57f3a565180` 的 240 项 Windows 定向测试通过，另有 160 项 Python 离线用例通过。实窗观察到图生 `133ab0f2-f2ac-4324-84e1-698bc32e87ed` 与文生 `4ad63ac7-57b2-43ad-ad82-9863768d7f00` 均生成 GLB 并从历史栏重开。图生保留合成参考图且描述为空。文生的 117 字节描述与样本一致，原图字段为空。文字魔法棒以 `text_to_image` 完成一次无附图润色，可恢复原文。日志累计 5 次模型调用，对应一次润色、两次参考图推理和两次 3D 生成。智能与高级模式往返后退出码为 0，已将 Windows 显示缩放恢复为原来的 200%。[真实服务与实窗证据](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/live-acceptance-report/index.html)

从右侧历史栏点击原条目时，工作台可能优先安装已校验的修复版本。首个修复候选从安装版本查询创作输入，混合记录复验仍回填为空。现由 `ModelGenerationFeatureHost` 在确认安装身份及请求编号之后，从该请求保留的原始选择读取描述和原图，同任务的原始 `input_path` 用于旧记录回退。胶着或取消的工作台事务不提交草稿。修复后的源码身份为 `beedb28445ac8cbf419415a5f4267be10108282c56cdfb6cbbeb437a552386a6`。240 项 Windows 定向测试、集成锁和安装树 19,622 个文件哈希核对通过。测试收据为 `.tmp/dev/logs/20261207-212742-887/result.json`，部署收据为 `.tmp/dev/logs/20261207-220549-755/result.json`。

修正版实窗观察到混合与纯图默认图片页，混合切回文字页保留 213 字节描述。纯文与缺原图样本默认文字页，分别保留 24 和 30 字节描述。缺原图时图片页点击生成显示顶部 Tip。零新增云请求。四条原模型、库条目元数据和参考图 SHA-256 一致。纯图及混合记录的 `job.json` SHA-256 有变化，具体字段未追溯。图文两页共享雕塑风格和 200 万面选择，验收后恢复原设置。[修正版历史、Tip 及公共选项证据](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/history-selection-retest-report/index.html)

按既定场景和各候选证据合计 8 项通过，`02`、`03`、`04`、`06`、`08`、`09`、`10`、`12`。`04` 的草稿替换与清除来自前次实窗，同步拒绝由定向测试覆盖。`08` 的再次提交使用定向输入投影测试。`01` 的键盘、UIA 名称、100%/150% 布局已核对，悬停气泡及平台选中态属性待补。`05` 的文件对话框、替换和拒绝有证据，跨窗拖放由 Windows Computer Use 的窗口目标检查拦住，待人工拖放。`07` 的空白、超限及迟到回调已核对，服务不可用和失败在离线用例已覆盖，实窗异常反馈待补。`11` 的模式往返与退出通过，独立图像创作入口仍待定位和验证。新候选主窗口保留在智能模式图片页，后续可在此接续。


### 悬停提示与离线润色补验（2026-12-07）

`SMART-TABS-01` 在默认数据实窗补验。两项悬停分别显示「图生3D模型」和「文生3D模型」。结合既有 100%/150% 布局、键盘焦点、可访问名称与视觉选中态证据，完成计划中的图稿与键盘项。空闲普通窗口恢复到原显示设置。追加截图位于 `.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/01-fixed-image-tooltip-0.jpeg` 和 `01-fixed-text-tooltip-0.jpeg`。

`SMART-TABS-07` 在相同 Windows EXE 上使用默认用户数据，通过进程级回环端点复现服务不可用。旧候选的禁用魔法棒无法在 Windows 显示提示气泡。修正版在魔法棒旁显示「AI 润色服务暂不可用」，沿用已有服务能力和描述资格状态。离线时输入和点击后 27 字节草稿保留，恢复正常启动后魔法棒可用且离线提示消失。请求失败与过期结果使用已有定向及离线回归。该用例实窗与离线核对完成。部署收据为 `.tmp/dev/logs/20261207-223824-549/result.json`，源码身份 `bc19bb114e29728462e5991f131f374a64a1d5dbf97313e66bcb2d52f19f4b6f`。本轮场景增量调用 0 次，累计为 5/20 次。[离线润色复验](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/offline-polish-retest-report/index.html)

`SMART-TABS-11` 已查正常壳与旧壳。高级模式「生成2D设计图」中可见多视角、描述、原润色按钮和历史套图。关闭新版壳后实窗可进入旧壳「3D 生成」，显示图文组合入口。当前基线 `430fe958a1` 和候选中的智能页均固定启用智能创作。单独的图像创作入口待按产品指引定位。[旧壳实窗证据](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/11-alternate-generation-0.jpeg)

本候选的高级 2D 入口补验。打开一条已有套图后，可看到四视角、原有 23 字节描述及可用的原「AI润色」按钮。新建临时草稿后，通过文件对话框加载 `fixture-a.png`，再输入 36 字节合成描述。参考图与描述可同时保留，原润色按钮可用。测试后恢复空的高级草稿，42 组历史仍可见。该轮实窗模型调用为 0。若产品另有独立图像创作页面，按该入口补验。[历史套图](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/11-current-advanced-history.jpeg) · [高级图文草稿](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/11-current-advanced-two-inputs.jpeg)

累计 10 项通过。`05` 待人工操作 Windows 跨窗拖放到图片与文字页，`11` 待核对独立图像创作入口。正常配置下的修正版窗口停在图片上传区，文字页已有 27 字节的试验描述，可直接比对拖入前后结果。

正常窗口保持默认用户数据和测试草稿。图片上传区以及资源管理器中的蓝格和橙格样本已并排显示。当前进程没有上传处理日志，拖放仍待人工输入。新候选定向回归全部通过，共 87 项，覆盖智能输入、历史交接、任务流、润色和高级草稿。测试源码与已部署二进制的源文件清单仅两份协调文档不同。[Windows 定向日志](../../.tmp/dev/logs/20261207-231948-225/cpp-tests.log) · [样本布局](../../.tmp/dev/evidence/smart-input-tabs-20261207/acceptance-followup/05-manual-side-by-side.jpeg)

---

<a id="portrait-delighting-20261205"></a>

# PORTRAIT-DELIGHTING-20261205｜人像参考照按需去光影

用户在 5 张人像的桌面流程对照后确认将去光影提示词接入 2D 生成并提交 PR。前序采用用户描述词做实验，固定六色复算中 4 组小色块面积下降，均值从 9.94% 到 7.44%。红蓝侧光组的六色碎色增加，柔光花衬衫组出现肤色变浅和纹样褪色。

本轮在 `codex/task/portrait-delighting-prompt` 实施，基线为 `16337e566be4dbf2cf6913203ec8df7f779e236b`。Sidecar 的现有照片参考图提示词负责此规则。写实和人像素描的真人照片轻减明显投影、强反光和光源偏色，保留柔光、脸型、肤色深浅和细节，尊重用户指定的光照。修改范围为提示词数据、生产拼接、定向回归和[提示词维护说明](../../tools/ai/README_image_preprocessing.md)。

112 项离线回归通过，覆盖请求单次发送、适用风格与不适用路径、设计流程和 Sidecar 消费者。本轮未调用收费生成。正式版本的图像观感、3D 配色和实物尚未复验，候选按团队 PR 流程提交。

---

<a id="mainline-workbench-cancel-base-20261204"></a>

# MAINLINE-BUGFIX-001｜人像优化取消与底座耗材（2026-12-04）

基于 `0d14ca12ae` 和本轮萌宠六色分流改动。工作台把「取消优化」交给当前的原生分区、待启动的续接或人物识别任务。续接校验当前请求，识别取消走已有快照恢复。

用户确认所有工作台底座继承主体默认耗材。同步和异步导入都复用原生底座准备，预览按当前整面耗材匹配选择相同槽位。旧底座字段按原格式校验，新保存省略该字段。完整 3MF 按工程记录打开。

固定 Windows Release 和 614 项原生定向回归通过，1 项 Windows 符号链接用例跳过。实窗用固定构建目录的 CMake 安装树与模型副本，验证普通检查取消、人物分区取消及重试成功、识别期间按钮可见与萌宠六色去切片。萌宠保存工程记录主体和圆底座均为第 3 槽。Esc 停止了后续自动操作，识别中止后的回退与重试待补验。[验证记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-cancel-base-20261204/validation.json)

---

<a id="mainline-workbench-pet-suite-20261204"></a>

# MAINLINE-BUGFIX-001｜萌宠六色误进人像优化（2026-12-04）

`task/mainline-bugfix` 从 `4c7485cd47` 快进到团队集成 `0d14ca12ae` 后修复。同事日志的 `d1fc369` 和本机复现窗口的 `7a4d9ac` 均记录分区完成后执行本地语义配色。工作台现按所选套装校验打印机，人物六色才会等待原生分区，萌宠六色走已有的近色匹配。颜色准备成功后才切换套装及创建撤销快照。

固定 Windows Release 及 479 项原生定向回归通过。AI 集成、架构映射与 README 检查通过。实窗验证的隔离配置和两组模型副本已备齐，自动审批拒绝启动验证窗口，仅返回 `blocked by policy`。实窗待补验。[构建及验证记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-pet-suite-20261204)

模块排查发现人物识别阶段隐藏取消入口。另一个场景是人物底座已有独立槽位时切换萌宠，底座可能仍按人物槽显示颜色，同时把槽位序号传给当前工程导入。这两项有源码路径，具体实窗触发待核对。[进度弹窗](../../src/slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchPresentation.cpp#L966) · [底座预览](../../src/slic3r/GUI/AI/ModelGeneration/ModelPreview3D.hpp#L4638) · [导入绑定](../../src/slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchHost.cpp#L817)

---

<a id="ai-commit-report"></a>

# ai-commit-report｜聊天需求与代码变更核对（2026-12-02 至 2026-12-03）

本任务位于 `codex/task/ai-commit-report` 的独立工作树，基于团队集成 `5c40eb50ba`。用户要求从讨论代码修改开始保留相关原话与决定，并逐笔核对带 `AI-Assisted: yes` 的本地提交。报告列出逐项落实、偏差与缺口、超出讨论的改动和必要配套，每条结论指向受影响的聊天及代码证据。聊天与报告保存在本机工作树的忽略目录。[技能入口](../../.agents/skills/ai-commit-report/SKILL.md)

根 AGENTS 已接入技能，本机已有 Git 提交钩子，并补录了本次聊天。八项独立 Git 仓库端到端用例通过，覆盖需求改口、分批、漏做、额外功能、测试配套、暂存变化、连续提交、amend、人工补核对和文件类型。Edge 检查通过，包含证据链接、桌面双栏、390 像素布局及离线打开。Windows 的两项 Codex 钩子命令已通过事件输入测试。此客户端从主检出发现关联工作树的配置，已将定义放至本机忽略目录，待确认项目及钩子信任后复验真实会话。

2026-12-03 用户授权提交当前改动并创建正式 PR。候选已同步团队集成 `6dfdf873a6`，保留主线新增的独立审查记录。按团队流程核对 GitHub 候选与非作者审查。

PR #97 的初审截图显示项目钩子配置触发副本隔离限制，完整副本复审被拒绝。仓库改为提供会话钩子模板，由开发者安装到本机忽略目录并通过 Codex 确认信任。按更新后的 PR 版本等待原初审流程复核。[启用说明](../../.agents/skills/ai-commit-report/references/workflow.md) · [PR #97](https://github.com/arsenaltj/OrcaSlicer/pull/97)

---

<a id="advanced-multiview-tripo-side-20261202"></a>

# UX/ADVANCED-MULTIVIEW-20261107｜Tripo 左右视角诊断（2026-12-02）

本轮按用户要求诊断。D 盘 Windows 会话沿 `codex/task/windows-desktop-sync-20261202` 的 `6dfdf873a6`，核对 `.tmp/dev/run/Honor Forge Studio.exe` 实际启动版本。部署侧车的相机契约、任务快照、工作流及 Tripo 请求模块与工作区对应源码字节一致。

- **现象与证据**　北京时间 23:00:35，任务 `e741a5c8-47b4-4f3b-9a3b-78dcb2047755` 向 Tripo `v3.1-20260211` 提交四图，Tripo 任务 `8edbfa9e-f5dc-44d2-ba3c-2dbce7e4374a` 于本地 23:03:38 就绪。原照、设计图及确认快照的侧面均为左槽鼠标头朝画面左、右槽朝右。保存的请求尝试所记输入哈希与四张冻结文件相符。11 月 10 日和 11 日的两份同原照历史（任务 `c5e6da59-8f27-469b-8132-e4a4d4a18a88`、`d5251143-22b0-4c43-ae9a-c2600bed22fe`）的前后原照哈希相同，左右原照哈希交叉相同，冻结的侧图朝向相反。三次使用同一 Tripo 建模版本，2D 设计图的字节不同，正常模型为用户的本轮视觉反馈。原始证据保留于本机用户数据的 `log/orca-ai-sidecar.log`、对应 `models/<job>/job.json`、`attempts.json` 及 `inputs`，不复制原照到仓库。
- **根因定位**　高级会话槽位、确认快照与 Tripo 网关按原键透传。API 的命名输入由键确定方向，数组顺序无关。Tripo 官方 ComfyUI 仓库的 v2.5 工作流把鼻尖朝画面左的侧图接到 `image_left`，样例只接了单侧。v3 标准接口文档没有说明相机相对主体的朝向。现行补图合同已写左顺时针、右逆时针。内部还记录了鼻尖在画面里的朝向说明，实际补图提示只使用相机角度与相对侧面文字。12 月 3 日用户确认以主视角主体自身的左右侧定义槽位。已有各向原图时，2D 分支保持上传视角，不纠正槽位。目前的实测用于确认各次侧图归属，修复口径以下方用户决定为准。[Tripo 建模 API](https://developers.tripo3d.com/zh/docs/generation-multiview-to-model/standard) · [Tripo 官方 ComfyUI 工作流示例](https://github.com/VAST-AI-Research/ComfyUI-Tripo/blob/8d4117494dd7416c09eab716240f7fdab5542576/workflows/multiview_to_model.png)
- **状态与验收**　3 项匹配请求格式及命名引用的离线定向测试通过。仅完成诊断，产品代码未改，无新增生成。后续修复验收使用非对称主体核对上传槽、自动补图、确认快照和历史恢复。固定同一套 2D 图与建模参数，按预算只切换左右归属，比较鼠标前后外形与侧键位置。兼容历史图和原任务引用，分别核对供应商。原 `ARCH-20261102` 返回点保留。

---

<a id="advanced-multiview-side-minimal-proposal-20261203"></a>

## 左右视角修复（2026-12-03，v4 鼠标样本通过四图和 3D 实窗复验）

沿 `UX/ADVANCED-MULTIVIEW-20261107`。以主参考图相机为 0°。主图正对主体时，左视角拍摄主体自己的左侧，从上方看相机逆时针转 90°（项目按顺时针为正，记为 -90°）。右视角拍摄主体自己的右侧，相机顺时针转 90°（+90°）。主参考图斜拍时，提示词以看见主体自己的目标侧为准。

1. **相机契约和恢复。** 在 `advanced_multiview_contracts.py` 修改左右的 `signed_yaw_degrees`、`top_view_orbit` 和 `camera_result`，给新计划的内嵌相机约定标记 `advanced-relative-camera-v3`。`advanced_multiview_application.py` 按既有逻辑冻结约定。`advanced_multiview_design_workflow.py` 将已冻结版本传给提示词构造，缺少相机快照的旧记录按原 v2 默认解释。恢复历史套图及下载使用保存的方向、版本和任务 ID。以原冻结输入重试时读取原约定，按现有规则使用当前输入的新计划读取 v3。历史设计图不改名、不转槽。
2. **提示词。** 在 `advanced_multiview_image_gateway.py` 仅对新版左右缺图且有主参考的分支应用侧图要求。左侧描述为 `Move only the camera to the subject's own left side (90 degrees counterclockwise when viewed from above if the main reference is straight-on).` 右侧用 `right side`、`clockwise`。说明保持主体原位、姿势、形体和非对称部件的物理归属，把合理推断限定在从目标角度新露出的表面，取消按鼻尖在画面上的朝向判侧。复用现有几何提示词的分层构造，对泛用的保留输入相机角度及禁止推断新露出区域的语句给出目标侧图用的版本。将同一优先级用于已有的局部描述，主参考可以确定视角时采用目标侧相机。保留身份、非镜像、裁切范围、风格、材质和背景等要求，各风格原有几何限制按其语义保留。已有对应上传侧照时，以该侧照作为首张参考并保留其相机角度。已有设计图的普通局部重绘以当前设计图为参考。
3. **上传提示和3D输入。** `AdvancedCreationWorkspace.cpp` 的 `UploadSlot::update_tooltip()` 在可编辑的左／右槽原提示末尾分别追加 `(主视角自己的左边)`／`(主视角自己的右边)`。空槽给出点击或拖入提示，有图给出替换和移除提示，锁定时显示任务状态。左槽图按 `left`、右槽图按 `right` 进入 3D 确认快照和供应商请求。上传、补图范围及单／多图建模分派由现有流程决定。
4. **验收。** 离线断言新版左右和主／后方向、实际提供给 GPT／YOYOClaw 的提示词内容、已有侧照与局部编辑、v2／v3 恢复及同输入重试。对照 3D 冻结的槽位、文件哈希和请求名。修改后运行 `scripts/verify_ai_integration.py --json`，同步现有高级模式需求及原子能力文档。复用 Windows 增量构建，在隔离配置的主窗口验收左右空槽、有图、生成锁定及历史恢复。真实出图以单侧有辨识标记的鼠标为例，用现有纯文字四视角入口检查左右实际侧面，再确认对应输入归属。真实生成预算提议为最多四次 2D 和一次 Tripo 3D，实施确认时明确是否包含此预算。固定图文件的付费对照使用单独核定的调用次数。

---

### 实施与验收结果

- 用户确认后在 `codex/task/windows-desktop-sync-20261202` 实施相机约定 v3、两种供应商共用的补图提示及上传区悬停文字。Windows Release 构建与部署通过，源码身份 `cbd2540340384f705ea0aecd472ac8db3535503b8929c59efa709809df780cb6`。183 项离线测试及 AI 集成检查通过。隔离配置的真实主窗口确认左右空槽、有图、生成锁定文案，恢复原鼠标四张设计图与已保存 GLB。3D 确认计划冻结新套图的四个具名输入，设计图哈希与计划匹配。[构建收据](../../.tmp/dev/logs/20261203-094948-020/result.json) · [实窗结果](../../.tmp/dev/evidence/advanced-multiview-side-20261203/index.html)
- GPT `gpt-image-2` 在实窗新建纯文字鼠标套图 `4491fc21-d4b2-4731-ab44-84c8bcca4b76`，操作 `1d92e675-11d2-4400-a2c4-fef3a5d42346` 使用 v3，四次 2D 调用均发布。两颗蓝色按钮只在左侧图出现，两张侧图的橙色滚轮和鼠标头均朝画面左，右侧图朝向未通过。该问题在 2D 设计图中已可观察。Tripo 验收到四图确认窗，付费建模调用为 0。保留生成图、请求 ID、冻结哈希和实窗证据。

同套图复盘（用户补充截图）。描述要求蓝键只在主体左侧。主图的蓝键在画面左缘，后图的蓝键在画面右缘，按鼠标前后轮廓和滚轮位置判定，两张都把蓝键放到主体右侧。左侧图的前端朝画面左，正确展示主体左侧蓝键，与主、后图的部件归属冲突。右侧图虽然没有蓝键，前端仍朝画面左，未形成对向侧视图。实际保存图片与四个确认槽的哈希相符。按运行时同源代码及冻结输入重建请求，左、后、右分别引用同一张主设计图 `8231a787fbb0…`，右侧提示确为顺时针 90°。原描述的正面起始机位句子随全局描述出现在各图提示里。图像发布校验文件和尺寸，待补主图非对称部件及各视角一致性验证。此补查替代仅重跑右侧的建议。下一步先核对主图的非对称部件，再验收三张衍生视角与主图的一致性。四次 2D 调用已用完，本轮只读分析的新增调用为 0。

低延时提示词方案补查（2026-12-03）。用户提供的方向正确截图，对应隔离配置中同一 `gpt-image-2`、写实风格和相机约定 v3 的操作 `8d84b3fc-ee3f-4cb2-ab04-21b310e24bec`。从主窗口确认到第四张设计图发布，鼠标套图约 84 秒，对照套图约 109 秒，均实际调用四次。这两轮的主体、提示和服务耗时不同，作为现场基线。建议首轮仅调整现有每次请求里的提示词，把「要拍的机位」「能在输出图上检查的朝向」「主体和部件的物理位置」写在前面。正面要求仅在建立主图时生效，补图要求以目标机位为准。正对主体且前后清晰时，左、右图前端分别朝画面左、右。统一重复或冲突的相机句子，按同型号、风格、输出设置测组耗时及朝向通过情况。方案仍一次主图加三次分视角生成。该补查未授权实施或新增生成。

用户随后确认实施提示词调整。高级 2D 新计划冻结 `advanced-relative-camera-v4`。补图分别使用槽位机位和画面方向要求，主图和后图分别说明主体左右投影，并根据物理侧别决定非对称部件是否可见。使用原鼠标任务离线重建确认了 4 次请求及相同参考图数量，旧 v3 计划的 4 条提示词与已部署版逐字一致。新版四条提示词合计从 23376 到 24418 字节，真实出图耗时仍待测。185 项离线回归、Windows 自带 Python 3.12 的 5 项定向验证和 AI 集成检查通过。工作区源码已验，当前运行树仍是 v3，后续需加载新版侧车并使用同参数测整组方向和耗时。本轮新增真实生成次数为 0。[离线回归](../../.tmp/dev/evidence/advanced-multiview-prompt-20261203/python-tests.log) · [原任务重建](../../.tmp/dev/evidence/advanced-multiview-prompt-20261203/frozen-mouse-requests.json)

续验。使用 `dev.ps1 Sidecar -NoLaunch` 更新同一 Windows Release 运行树，核对部署侧车与源码字节一致。隔离配置 `advanced-multiview-side-20261203` 通过主窗口新建套图 `0c8592d9-2ac0-48ee-aa00-5620ddf2856d`，操作 `b58e7c18-6030-45aa-91fd-a95946d07dbb` 冻结 v4。与 v3 鼠标基线使用逐字相同的描述、同一 GPT `gpt-image-2` 和写实风格，各四次 2D 请求，各图均为 1536×1024。从确认到第四张发布，v3 为 83.54 秒，v4 为 82.77 秒。v4 四图前后互对、两侧前端反向，蓝键物理侧别一致。按原剩余预算生成一次 Tripo `v3.1-20260211` 多视图模型，任务 `31bd7a06-0f1e-4e12-8ee0-17fb6da6130b`，本地 `8712616a-8fbb-4db7-afc8-19ef64b887b7`。四图的版本与冻结文件哈希一致，GLB 就绪，实窗左侧两颗蓝键、右侧无蓝键，前端有一个橙色滚轮。预览曾短暂报加载失败，随后同一模型正常显示并可旋转，保留前后截图。本轮用量四次 2D、一次 3D。结果适用于本轮鼠标样本及一次耗时对照。[侧车部署](../../.tmp/dev/logs/20261203-110235-990/result.json) · [主窗与用量证据](../../.tmp/dev/evidence/advanced-multiview-prompt-20261203/index.html)

### 首次预览失败诊断（2026-12-03）

按用户提供的 9:30–9:50 和鼠标截图核对两套配置。09:35 的主配置任务 `c6eb22b1-a440-4ea2-834e-608e0c1022e8` 经 Tripo 受理，09:38:19.069 交付 GLB，09:40:19.971 本地任务就绪，09:40:20.401 桌面产物请求返回 HTTP 200。首次 CPU 预览准备在 09:40:22.155 成功，重载后 09:40:53.790 首次记录模型渲染，`gl_error=0`。11:12 的隔离配置鼠标任务 `8712616a-8fbb-4db7-afc8-19ef64b887b7` 在 11:14:31.719 下载结束，11:15:41.408 本地任务就绪，11:15:42.730 桌面产物请求返回 HTTP 200，11:15:44.295 首次 CPU 准备成功。11:16:21 截取预览失败，随后重载同一缓存，11:16:35.506 首次记录模型渲染，`gl_error=0`。两个任务各只有一个 Tripo 任务，交付 GLB 与客户端下载缓存 SHA-256 一致。截图采集时段的同组日志保留同一任务。

故障落点为桌面 `InlineModelGenerationView` 的首帧呈现。后台准备／安装失败走 `[InlineModelPreview] reason` 日志，两次均未记录该警告。`AwaitingFirstFrame` 经 `RedesignPresentationDeadline` 累计可见等待 15 秒后转 `Failed`，高级模式把失败统一显示为模型文件暂时无法预览，该超时分支缺少指明原因的日志。重载通过原 `artifact` 重走本地准备并重新等待绘制。日志能够定位至首帧条件，尚待通过同一 GLB 的本地复现确认具体的画布调度、遮罩或帧回调阻塞条件。分析轮未新增生成。

复现补查。同一 Windows Release、隔离配置及两个原 GLB 副本。鼠标任务从高级历史首次进入 3D 页复现预览失败，点击重载后同一缓存正常渲染。坦克在已建立的画布及两次冷启动中显示正常。临时诊断版在最大化窗口记录到画布收到尺寸变化之后的第一次 Paint，画布 `1484×1719`、可见且未冻结、DPI 布局标记为 false。在首次 Idle 到达前无有效绘制，持续 10.34 秒。Idle 后完成渲染并收到首帧回调。结合 `ModelPreview3D` 的尺寸事件、视口等待标记和 `wxEVT_IDLE` 消费路径，确认首帧绘制可因空闲事件迟到而被推迟。诊断样本收到回调时仍在 15 秒期限内，原版鼠标样本复现超时。根因候选为首帧依赖空闲调度，后续验证改在有效布局提交后调度重绘，保留首帧身份校验。临时诊断源码及常用运行树 DLL 已恢复，原件、缓存哈希均核对，新增生成请求为 0。[复现截图与事件](../../.tmp/dev/evidence/advanced-preview-first-frame-20261203/diagnosis.html)

首帧调度对照（2026-12-03）。同一临时 Windows Release 候选 DLL、隔离配置、鼠标 GLB 与操作步骤。两组均在 `AwaitingFirstFrame` 拦截画布的 Idle 处理，实际均未收到画布 Idle。原路径收到一次 Paint 后无有效帧，15.019 秒进入超时。候选在现有定时器检测布局稳定后消费待重绘标记，调度 Paint，0.266 秒收到当前任务的首帧回调。时间从进入首帧等待起算。候选在同一窗口切换到坦克模型并从最大化恢复，预览正常。两份原件和缓存哈希相符，新增生成为 0。临时构建收据 `20261203-124841-632`。两个源码文件、常用运行树及构建输出的原 DLL 已恢复。

修改方案。`ModelPreview3D` 提供一次性待重绘操作，画布可见、尺寸有效、未在绘制且 DPI 布局已完成时消费待重绘标记，再异步 `Refresh(false)`。`InlineModelGenerationView` 只在 `AwaitingFirstFrame` 用现有 UI 定时器调用。完成动作由当前任务、画布布局和身份均匹配的有效帧解锁。正式实现覆盖智能／高级、历史重载、首次生成交接、可见性与窗口布局转换及晚到首帧；超时日志记当前呈现阶段和重绘标记。已确认的缺陷为首帧重绘依赖空闲事件，系统何时推迟空闲事件可作为后续性能观测项。[对照截图与日志](../../.tmp/dev/evidence/advanced-preview-first-frame-fix-probe-20261203/index.html)

引入版本回溯（2026-12-03）。直接引入回归的是北京时间 2026-11-30 14:42:45 的 `431967f198`（`fix(workbench): 保留原色接缝并修复 DPI 切换崩溃`）中共用预览画布的 DPI/尺寸调度修改。该提交把 `wxEVT_SIZE` 中的 `Refresh(false)` 改为设置视口待重绘标记，由 `wxEVT_IDLE` 清除并请求刷新，同时令 `on_paint` 遇到标记直接跳过。其父提交 `28c65dc4ee` 与 11 月 27 日的 `7c7298edc8` 使用相同的旧预览文件；创作页 `7c5d39f2ed` 自 11 月 13 日已按 15 秒首帧等待转失败。DPI 修改于北京时间 12 月 1 日 19:37:04 随 PR #94 合入集成（`317ef83891`），随后进入 12 月 2 日本机 Windows 测试构建 `535d393a07` 和 12 月 3 日候选。该预览文件从 `431967f198` 至这两个构建的 Git blob 完全相同。历史归因以父提交源码差异、构建收据及已完成的 Idle 缺席实窗对照为证。 [11 月 30 日修复记录](#mainline-workbench-original-color-dpi-20261130) · [12 月 2 日构建收据](../../.tmp/dev/logs/20261202-131143-697/result.json)

正式实现与验证（2026-12-03）。`ModelPreview3D` 在可见、尺寸有效、未冻结、未进入 Paint 且 DPI 布局已提交时消费现有待重绘标记，并调用原有的异步 `Refresh(false)`。智能和高级共用的 `InlineModelGenerationView` 仅在可见且等待首帧时从现有定时器触发该操作。任务、画布和布局身份校验继续由原有首帧路径负责。诊断对照使用临时埋点，正式实现只改重绘调度。

Windows x64 Release 1.0.5 源码快照 `3175ebaff7113f981f845cc4185adea01caaea4dc0aad92725b963773fbf1bd6` 构建、部署、运行树和 Python 校验通过。原任务鼠标在 96 DPI 首次打开，坦克在 192 DPI 首次打开，来回跨屏、2D／3D 往返及离开创作页后再次打开均恢复显示。鼠标跨屏中截到一张局部未重绘画面，稳定后恢复。预览日志记录的 `gl_error` 均为 0。智能历史卡片打开同一坦克到工作台。两份 GLB 本地副本与桌面下载缓存共四份均匹配样本 SHA-256，隔离侧车记录新增生成 0 次。`InlineModelGeneration` 16 项及 `ModelPreviewFrame` 6 项均通过，AI 集成检查通过。[构建收据](../../.tmp/dev/logs/20261203-142427-715/result.json) · [实窗、渲染和资产身份](../../.tmp/dev/evidence/advanced-preview-first-frame-final-20261203/index.html) · [页内状态测试](../../.tmp/dev/logs/20261203-143544-182/cpp-tests.log) · [画布测试](../../.tmp/dev/evidence/advanced-preview-first-frame-final-20261203/ctest-model-preview-frame.log)

待补实窗覆盖为真实新建任务完成后的页内预览（高级／智能）和故障态「重新加载预览」按钮。历史回归只使用既有样本，完整 `WB-HISTORY-HANDOFF` 用例继续沿原工作台回归项管理。按用户授权在 `codex/task/windows-desktop-sync-20261202` 本地提交左右视角、提示词和首帧调度修复及配套测试和文档。

---

<a id="desktop-3mf-turntable-plate-display-20261205"></a>

### 2026-12-05 转盘多盘显示实窗复验

补验原审批稿 `3MF-10`。用户提供的下载文件与既有验收样本 SHA-256 相同，使用样本副本在 Windows 运行树 `a371c6903521`、DLL `F6AF68124A4B` 进行两轮实窗，源码为 `codex/team/integration` 的 `b8b34447e8`。应用配置独立。

- 源包有 3 个盘和 6 个实例，按盘分布为 3、2、1。外部导入创建相应的本机盘，工作台日志记录 6 个实例加入对应盘。独立开启专注模式后，点击第 2、3 盘分别显示红色圆盘和字件、绿色圆片，以及相应盘号和底板。盘组导入通过。
- 默认配置的切片页只绘制当前盘底板，同时显示其他盘的模型，画布没有切盘栏。`RedesignModelWorkflow.cpp:1450` 进入精简工作台时关闭原生主工具栏，`GLCanvas3D.cpp:3534` 以工具栏关闭为信号只绘制当前盘，`PartPlate.cpp:8060` 跳过其余盘。模型可见性和盘切换栏分别读取专注模式等视图状态，显示范围没有统一。
- 第 2、3 盘的卡片可选，实窗中只显示盘号，缩略图为空。刷新原因待查。此轮核对了模型归属和画布，`3MF-10` 中的全部颜色映射及落盘保存保留原验收状态。

后续在工作台显示层确定总览和单盘视图的底板、模型及切盘入口规则，并复验非空盘缩略图。此次只做诊断。[实窗报告与代码定位](../../.tmp/dev/evidence/desktop-3mf-plates-20261205/report/index.html)

#### 多盘显示修改方案（待确认）

- 建议默认切片准备视图显示所有打印盘和所属模型，复用左侧盘位卡片。选中卡片更新 `PartPlateList` 的当前盘，高亮并把选中盘带入视野。专注模式显示当前盘底板和模型，保留卡片。刀路预览保持按当前盘呈现。单盘场景沿用现有布局。
- 在 `RedesignModelWorkflow` 及新 UX 适配器配置 Orca 已有的总览、专注模式和切盘能力。复用原生盘组、拾取、预览和切片结果。实施检查同时覆盖相机适配、盘号、点击行为及两种切片标签。
- 旧实窗 `focused/sample/profile/log` 的导入日志第 4144–4164 行在模型列表提交完成前为三盘渲染时均命中零个绘制对象，第 4259–4263 行仅为第 1 盘按 3 个绘制对象重绘。`ThumbnailData::is_valid()` 只核对像素缓冲尺寸，过早生成的空图因此可被当作有效缓存。建议在导入完成且画布模型同步后使受影响盘的缩略图失效，复用盘位卡片刷新机制重新生成。验收前检查第 2、3 盘首次导入成功后都显示对应缩略图。
- 复用 `3MF-10` 三盘样本。默认视图同时显示三个底板及其 3、2、1 件模型，切盘选中状态和缩略图对应。指定第 2 盘点击「开始切片」，智能和原生两条入口各自确认只产出所选盘结果。补单盘、专注及预览切盘场景。本节为方案与复验口径，等待后续实施指令。

**风险复核（方案阶段）。** `PartPlateList` 继续持有盘归属与当前盘，原生切片进程持有运行盘和各盘结果，画布从现有接口读取和呈现。主要风险在新增切盘入口与当前切片进程的时序。`GLCanvas3D.cpp:11835` 的现有切盘栏只在工作台预览模式检查切片进程是否运行，`Plater.cpp:20487` 先更新当前盘，再判断能否切换后台切片上下文。建议普通准备视图的新增切盘入口共用忙碌状态，在延后执行的切盘回调内再核对一次。点击卡片复用现有 `select_plate` 的 `need_slice=false` 行为。

画布范围的调整收在工作台的 3D 准备画布，验收单盘、默认多盘、专注模式和刀路预览，并核对点击位置与盘号是否对应。缩略图沿独立缓存失效和版本刷新路径处理，建议在场景就绪后只调度受影响盘的一次刷新，检查导入多盘的首帧与切盘响应。以 01 号盘保有有效切片结果、02 号盘未切片的工程复验快速切盘、切片期间尝试切盘、预览及「去打印」归属。智能和原生两条入口分别确认仅显式开始当前盘切片。

**2026-12-05 审批稿已交付。** `3MF-10` 补项沿用 `codex/team/integration`、基线 `b8b34447e8` 和当前会话。开发方案包含准备视图的显示范围、切盘回调的状态与身份检查、导入后缩略图刷新和盘级结果核对。审批稿登记 16 项用例，11 项 P0、5 项 P1。实施等待用户审批。[开发方案与测试用例](2026-12-05-desktop-3mf-multiplate-display-development-and-tests.md)

**2026-12-05 修改边界确认。** 用户将产品源码范围限定在新 UX 切片页及适配层 `src/slic3r/GUI/Redesign/`。原生代码链接只用于定位现有接口与行为。上一稿扩展原生画布卡片条件的步骤由工作台适配方案承接。现有原生画布将全盘底板与主工具栏绑定，恢复原生总览时会露出主工具栏。修订稿将这一外观取舍纳入审批，保留 16 项用例并增加源码范围核查。

**2026-12-05 工具栏隐藏确认。** 用户确认多盘准备页沿用精简外观，原生主工具栏保持隐藏。撤销「复用原生主工具栏」候选。已核对的公共画布接口把主工具栏关闭与只绘制当前盘底板绑定。维持新 UX 源码范围和全盘显示验收目标，步骤 A 的适配路径待核实。`3MF-10-01` 和 `3MF-10-03` 增加主工具栏隐藏断言。

**2026-12-05 方案完整性复核。** 盘位卡片、切盘限制和缩略图刷新无法解决默认准备页缺失其他底板，`3MF-10-01` 仍是交付阻塞。Git `5b066da6b0` 表明造成开关联动的 `use_compact_slicing_tools()` 是 Honor 新 UX 引入的适配代码。现有公开接口未找到可独立保持主工具栏关闭并恢复其余底板的调用。修订稿记录一个最小候选，允许新工作台多盘准备画布复用原生绘制全部底板，同时保留隐藏工具栏和专注模式。候选涉及在 `GLCanvas3D.hpp/.cpp` 补 Honor 专用展示接口，修改范围例外仍待用户确认。

**2026-12-05 专注模式默认方案评估。** 用户提议保持原生主工具栏隐藏，默认使用专注模式。既有独立配置实窗已证明当前转盘工程可以逐盘显示底板与模型。该提议以逐盘呈现代替同屏显示全部盘，建议采纳为 `3MF-10` 的最小候选，等待审批。应用级 `focus_mode` 牵涉原生准备页和相机跟随。收敛到工作台准备画布的局部适配，单盘保留原有盘旁显示，复用原生多盘卡片、取景和切片结果。保留切盘忙碌限制及缩略图刷新验收。此前全盘方案作为审批历史。

**2026-12-05 需求确认与方案审批稿。** 用户确认采用新 UX 多盘默认专注、逐盘访问及隐藏主工具栏的建议，并要求先提交开发方案和测试用例。`3MF-10` 保留原编号，以逐盘显示承接此前同屏全盘的目标。当前 `codex/team/integration`，候选实现范围为 `src/slic3r/GUI/Redesign/` 及申请中的 `GLCanvas3D.hpp/.cpp` Honor 展示接缝。更新 16 项用例，11 项 P0、5 项 P1。需求已对齐，开发方案和具体源码范围待审批。[开发方案与测试用例](2026-12-05-desktop-3mf-multiplate-display-development-and-tests.md)

**2026-12-05 已实施并验收。** 用户授权「实施并验收用例」。当前会话沿 `codex/team/integration` 的 `b8b34447e8` 修改 `Redesign` 及两份 `GLCanvas3D` 文件中的工作台展示接缝，并补充定向测试。多盘准备页使用工作台局部专注状态，选盘与切片继续使用原生盘身份。工作台取景跟随卡片切换和盘网格重排，缩略图在场景同步后按盘刷新，预览根据目标盘结果显示模型或刀路。独立配置复测全局专注开关、原生准备和装配视图。

16 项用例全部通过，包括 11 项 P0、5 项 P1，另有 3 项 C++ 定向测试通过。最终 Windows 运行快照 `927fecaa1c31`，DLL `d9abb3ddc247`，源匹配运行树核对 19,619 个文件。部分正式切片用例使用上一个候选 `b92524a9c3f8`，最终增量只改变准备画布盘网格重排后的取景，并以追加、撤销、重做及相邻流程复验。转盘样本 02 的原生和智能 G-code 均只有该盘两个对象。旧安装版 `V1.0.0.6_beta` 用于三次打开耗时对照，该流程包含确认 3MF 自定义预设。全仓 AI 集成检查仍报告既有 `Plater.cpp` 和 `Plater.hpp` 差异预算超限。 [16 项实窗验收及产物核对](../../.tmp/dev/evidence/3mf-10-focus-20261205/report/index.html) · [候选运行收据](../../.tmp/dev/logs/20261205-182011-422/result.json)

---

---

<a id="windows-model-file-association-20261205"></a>

# DELIVERY/WINDOWS-INSTALLER-20261126 补项 FILE-ASSOC-01｜Windows 模型文件打开方式（安装层已实现，完整包及实窗待验）

用户选择方案2，要求安装后在 Windows 资源管理器中可选 Honor Forge Studio 打开 OBJ、GLB、STL、3MF。沿当前 `codex/team/integration` 基线 `b8b34447e8`、本会话单代理，现阶段交付开发方案与 15 项验收用例。拟修改现有 CPack NSIS 安装/卸载钩子、产品专属关联脚本及发布说明。保留 Windows 默认应用选择、自定义安装路径、旧开发版用户级注册兼容验证和 Orca 原生加载流程。等待用户审批后方实施；原 `3MF-10` 验收及工作树改动保留。[评审稿](2026-12-05-windows-model-file-association-design-and-tests.md)

用户已批准实施。2026-12-05 安装层代码、发布说明及定向回归完成，8 项通过（实际 NSIS 宏隔离注册表及 CPack 生产钩子编译）。最终全仓检查只余既有 `Plater.cpp` / `Plater.hpp` 差异预算错误。完整安装包与 Explorer 实窗验收待准入恢复，不修改相关原生源码或放宽集成检查。历史测试键清理平台拒绝、实窗用例状态及后续在 [实施记录](2026-12-05-windows-model-file-association-design-and-tests.md#file-association-implementation)。

2026-12-05 用户要求构建安装包并实际右键打开四格式。完整源快照通过身份核对，正式包准入 `BLOCKED`（exit 1，既有 Plater 两项预算超限）。已准备并校验四格式测试副本，完整包及实窗继续待验。相关文件对 HEAD 无工作区差异，集成限制维持原规则。 [续验记录](2026-12-05-windows-model-file-association-design-and-tests.md#file-association-package-blocked-20261205)。

2026-12-05 用户提出 Plater 架构抽取可行性评估（保障功能）。当前只读定位与临时副本预算模拟完成，候选 `Plater.cpp` +254/-5262、`Plater.hpp` +48/-8，按 6 个职责组延续同一编译单元组织。待实施后编译、架构检查、功能回归和恢复原包验收。[评估方案](2026-12-05-plater-composition-budget-refactor-evaluation.md)

2026-12-05 用户明确架构整改须保证现行预算和既有业务逻辑、UX 体验等价，审批后实施。已交付完整开发方案及 62 项对照回归（P0 50、P1 12），按私有状态、工程导入与颜色、切片传输三批抽取，并以当前完整工作区为行为基线，最终恢复原文件关联安装包实窗。[开发方案](2026-12-05-plater-composition-budget-refactor-development.md) · [测试用例](2026-12-05-plater-composition-budget-refactor-test-cases.md)。

用户批准开始实施。三批抽取按审批范围完成，逐区段与剩余文件内容校验一致，实际 cpp +254/-5262、hpp +48/-8，全仓集成检查通过。Windows 三批 Release 构建通过；最终运行树通过校验，589项 C++ 相关回归及8项文件关联专项通过。A/B 仓库实窗各1通过1失败（同一项目名断言）。最终三盘转盘原生/智能切片、当前盘导出、追加/撤销/重做实窗已执行。其余功能等价用例及完整安装包实窗仍待逐项验收。证据 `.tmp/dev/evidence/plater-refactor-20261205/`。

2026-12-06 正式包构建及检查完成，安装包版本 1.0.0.6、SHA256 `DCBA5964CD7721F1C80796472E3F98C1E199E4ED75A29804E4857A4E18122303`，源快照 `812c6419a13b05f4e7d232214f72cf6421a05d3383ff2ef213bcd8cc24ff9548`。独立 profile 下包内同 EXE/DLL 命令行打开 OBJ、GLB（配色确认）、STL、三盘 3MF 四格式，实窗可见且正常退出。候选与历史转盘参考对照，两份第2盘 G-code 指令流各自完全相同、均50层2对象。62项验收状态为通过7、部分26、未执行28、阻塞1；本机中等权限、已有用户配置且无 Windows Sandbox，真实安装后的 Explorer 右键验收尚待隔离环境。 [安装包](../../.tmp/dev/package-plater-refactor-20261205/Honor_Forge_Studio_Internal_1.0.0.6_plater-refactor-20261205_x64.exe) · [逐用例记录](../../.tmp/dev/evidence/plater-refactor-20261205/case-status.md)。

2026-12-06 续验：B 包内程序6种文件菜单打开、保存及重开通过，三盘保存归档6个对象按3/2/1分盘。B 未知3MF版本取消、坏包读取失败、脏工程取消及放弃后打开目标工程，通过对应实窗步骤。按冻结输入重建 A，独立运行树核对19,619文件；A DLL `4653f2dd35381a472a0b9102fbe7c9686def61f54339304a47423b8852e5ccb3`，B源码逐字节恢复且正式集成检查通过，现有运行树B与包内DLL一致，本机编译目录最后产物为A，下次应用构建正常增量更新。A实窗首轮受 Windows 防火墙安全提示抢占前台阻塞，等待用户关闭提示后复验。62项状态通过7、部分31、未执行23、阻塞1。 [续验逐项记录](../../.tmp/dev/evidence/plater-refactor-20261206/case-status.md)。

2026-12-06 用户关闭系统提示后恢复 A/B 实窗。6 个样本的打开、保存及重开两版均完成。三盘保存保留 3、2、1 件。自家 3MF 和转盘样本的模型设置按对象及实例标识配对后相同，其他归档成员内容相同。GLB 首轮初始标题读数有差别，双侧复测一致。未知 3MF 版本取消、坏 3MF 报错、脏工程取消及放弃替换的两版测试结果相同。三盘第 2 盘原生及智能各 50 层、2 对象，对应 G-code 仅生成时间注释不同。原 62 项累计通过 15、部分验证 23、未执行 23、阻塞 1。剩余的详细回归及 FILE-ASSOC-01 的 Explorer 四格式打开、升级和卸载仍待验收。[A/B 实窗报告](../../.tmp/dev/evidence/plater-refactor-20261206/ab-report.html)

2026-12-06 按「开始完成所有剩余的用例回归」续验，关闭 PL-06、13、14、16、17、18、20、21、22、23、27、28、29、31、32、35、37、38、39、42、43、44、45、49、50、51、52、53、55、59。累计 61 项通过、1 项阻塞。单盘原生入口复核后重跑为 475 层，智能速度优先 432 层，两者均为 2 个对象，各自的 A/B G-code 只差生成时间。四格式命令行均正常退进程。多色保存后重启重开两份 3MF、三盘重开切换、损坏 GLB 和纹理回退实窗已保存对照。脏工程三分支、只读目标保护、批量导入、ZIP 子集、以及新建/导入/重开接续验证通过。继续验证材料映射取消后再确认、越界修正与相邻盘保留、原生取消后改为 0.24 mm 重切，均通过 A/B。含空盘工程已走原生全盘切片并逐盘查看。隔离离线配置下完成普通导入、手动摆盘、保存和切片。已有盘追加转盘后三个追加盘与原盘对象数为 2、3、2、1，在部分盘待映射时干净盘仍可切片，盘卡片和编号的切换序列一致。使用仓库虚拟打印机在 127.0.0.1 独立目录完成单盘及第 2 盘选择与取消、连接与耗材提示、失败重试、仅上传和两个 100 层模拟任务完成。智能正式切片期间快速切盘、离开创作页后返回和取消已闭合。补齐 PL-47、57、58。预览逐盘查看、隐藏内墙走线和 292→233 层滑块操作一致。192 DPI 匹配窗口对照另存、准备、切片控制、预览、打印及确认。单盘和三盘在每版各执行两轮另存再重启，12 个进程全部正常退出，逐轮工程模型和预设一致。PL-25 从同一份由软件另存并生成的完整备份恢复三个对象，A/B 导出网格一致，原工程和保留的备份哈希保持。损坏、缺失及放弃恢复的处理一致。首次从原项目直接打开后生成的备份两版均缺少旧网格，保留为范围外于该已保存工程分支的现场观察。PL-24 在原生文件菜单导出当前第 1 盘和全部已切片盘，空盘不上包。对应归档成员、工程配置和模型头相同，三盘 G-code 仅差生成时间。PL-15 两版各实测 10 次 Explorer 拖放，覆盖空工程和已有工程，分别拖入 OBJ、STL、GLB、3MF 及四种混选。对象数量、提示和保存网格一致。PL-46 删第 1 盘对象仅失效该盘，相邻第 2 盘可导出。第一盘重切后全局层高 0.24 mm 和耗材切换分别让前三盘过期，重新切片资格的 A/B 事件一致。PL-48 三次平移触发试切，取消后重新调度，A/B 最后一次输入、完成状态和统计显示一致。PL-54 空闲和活动上传中关闭对话框再退出，两版以 0 正常结束。PL-19 工作台既有历史分支两版恢复同一资产并复检通过，模型库的我的模型入口也已导入同一副本，资产标识与工作台交接匹配。PL-34 确认项目耗材映射后两版另存重开，三盘对象和槽位一致，可直接切片。PL-26 逐轮保存比较追加、删除、平移和耗材配置。撤销重做恢复模型事务，PETG 配置保留。已重开确认。PL-56 原生物理打印机绑回环后两版打开上传对话框并取消，未配置时打印禁用，新版设备选择与取消对照通过。PL-61 在 144 和 192 DPI 完成深浅主题和尺寸切换，保持原分辨率，测试后恢复 Windows 200%。PL-33 六头加虚拟混色、切换单头及恢复六头配置一致。PL-36 已核验两版从同一历史资产执行各两轮取消、应用和撤销。首轮空工程撤销表现不确定，使用已存两对象工程重跑后，四次从 2 件增至 3 件，撤销恢复 2 件，盘位、颜色和预设与原件一致。返回点为 PL-62 安装及 Explorer 实窗；FILE-ASSOC-01 仍需隔离 Windows 环境执行。 [续验报告](../../.tmp/dev/evidence/plater-refactor-20261206/remaining-092518/report.html)

FA-15 续验校对正式 1.0.0.6 便携 ZIP 哈希及完整成员，从解压路径启动并读回测试进程路径。启动前后 40 处文件关联注册表指纹相同。新解压路径启动的手动导入被 Windows 防火墙提示挡住，测试实例等待超时后已清理。另复核既有实窗采用正式 ZIP 的原解压路径，19,725 个归档文件中仅 Python 缓存有差异。四格式手动导入实窗、正常退出和工程产物核对完成。[FA-15 验收证据](../../.tmp/dev/evidence/plater-refactor-20261206/remaining-092518/fa15-portable-acceptance.json) 复核内部包签名配置、未签名的实际产物状态，以及生成的快捷方式命令。已固定 1.0.5 升级样本和摘要。PL-62 / FA-01～14 等待独立 Windows 安装环境。当前会话为中等完整性，复核本机未发现可用 Windows Sandbox 或已配置的 Windows 来宾。恢复后优先跑 Program Files 安装和标准账户四格式右键打开，再按原矩阵完成默认应用、冲突、升级和卸载验收。[本次便携续验证据](../../.tmp/dev/evidence/plater-refactor-20261206/remaining-092518/fa15-portable-continuation.json)

2026-12-06 用户安装内部版 1.0.0.6 后，截图显示「打开方式」有两个 Honor Forge Studio。只读核对四种产品 ProgID 指向 `Program Files` 安装版，`HKCU` 的旧 `Applications` 打开命令指向 `.tmp/dev/run` 开发版。

按用户「直接在当前系统上验证即可」续验。EXE 与 DLL 匹配发布候选。在 Explorer 以含中文和空格的样本副本冷启动安装版，OBJ、STL、双色 GLB、原生及外部三盘 3MF 均正确加载。两份 3MF 的三盘可分别切换显示，第 3 盘可正式切片。原生工程切完第 3 盘后第 1、2 盘的去打印仍禁用。OBJ 两个同名项分别实测启动安装版及开发版，其他格式已实测安装版项。已有未保存工程时右键 OBJ 另开窗口，原三盘项目及预览保留。OrcaSlicer 项仍可启动并打开同一 STL。FA-02～05 通过，FA-11、12 当前环境通过，FA-15 沿用既有证据。PL-62 部分验证，62 项仍过 61 项。剩余 FA-01、06～10、13、14 中的干净安装、完整安装器默认项与路径迁移、升级卸载及失败条件。已有安装的 UserChoice 只留现场快照。原 `3MF-10` 返回点保留。[当前系统实窗报告](../../.tmp/dev/evidence/file-assoc-installed-20261206-170316/report.html)

2026-12-06 按「继续完整剩余用例验证」固定 1.0.0.6 候选与无关联钩子的 1.0.5 升级样本，保存安装前 50 处注册表快照和三份已装文件摘要。8 项定向自动测试通过。生产 NSIS 宏在中等权限进程对独立 HKLM 测试命名空间的真实写入拒绝返回 10，无残留键。FA-14 完整安装器仍待验。已启动正式安装包并显示已存在版本提示，管理员向导未响应当前自动输入，现场关联和已装文件与基线匹配。返回点为实机手动完成同目录覆盖，再继续默认项、卸载重装、路径迁移及其余安装器分支。总回归 61/62，PL-62 部分验证。[安装器续验](../../.tmp/dev/evidence/file-assoc-lifecycle-20261206/report.html)

2026-12-06 已在当前系统完成 1.0.0.6 同目录覆盖（向导保留同一路径并选择跳过卸旧版）。安装前后 50 处关联键、四个 UserChoice 及三份产品文件摘要一致。Explorer 右键 STL 在同版本安装路径成功加载 20 mm 模型，OrcaSlicer 候选仍可见。FA-06 当地安装验证通过、FA-08 同目录分支通过。启动正式卸载器时管理员确认返回操作已取消，卸载未开始，复核现场关联与已装文件仍匹配。待重新授权进入完整卸载，随后按原矩阵验重装、旧版升级、路径迁移、应用已设为默认及异常状态。PL-62 仍部分验证，61/62。[安装后实证](../../.tmp/dev/evidence/file-assoc-lifecycle-20261206/report.html)

2026-12-06 按用户「继续卸载」重试正式卸载器并原目录重装 1.0.0.6，两步均退出 0。卸载后 50 处关联核验通过，安装版的命令与候选清理，四格式原 UserChoice、第三方候选及用户级开发版注册保留。重装后 50 处注册表和三个文件哈希均恢复至基线。Windows Shell 重新列出四格式安装版候选，STL 与 3MF 仍列原 Orca。FA-09 和 FA-10 当前环境通过。PL-62 仍部分验证，61/62。剩余干净 Windows 条件、中文空格安装路径、旧版升级与目录迁移、主动设为默认及异常条件。[卸载与重装证据](../../.tmp/dev/evidence/file-assoc-lifecycle-20261206/report.html)

2026-12-06 完成 FA-07、FA-08。实装无专用关联的 1.0.5.0，从该版本升级至中文空格路径 1.0.0.6。四种 Shell 命令指向新路径，原路径 EXE 已卸载，四种原默认应用保持。OBJ、GLB、STL 实测 Shell 路径及模型，三盘 3MF 在 Explorer 右键打开实测通过。首次并行快照中 3MF 未捕获进程的观察已保留。再迁回标准目录，临时 EXE 移除，50 处关联键及三个文件哈希匹配原基线。FA-13 本机实测 STL 的 UserChoiceLatest 指向 Honor，重装及卸载前后四格式 UserChoice 与 UserChoiceLatest 保留。卸载后双击 STL 实际回退到 OrcaSlicer，重装后恢复用例开始时的默认选择。场景采用同版重装。迁移后观察到临时目录残留 Uninstall.exe，已保存摘要并清理自有临时副本，原目录 1.0.0.6 文件摘要正确。剩余 FA-01 洁净 Windows 首次安装和 FA-14 完整安装器受控冲突及失败验证。总回归 61/62，保留 3MF-10 返回点。

2026-12-06 PL-62 目标续验。真实旧 1.0.5.0 程序载荷使用生产关联钩子重封为 FA-13 专用包，升级至正式 1.0.0.6 后四格式 UserChoice 和 UserChoiceLatest 逐值一致，正式安装已恢复。FA-14 以正式 1.0.0.6 复现晚期注册冲突，退出 10，回滚新增注册并保留原冲突值。另一安装路径冲突下，实际卸载子进程退出 10，GLB 归属项及无关注册值保持；常规 `/S` 外层进程退出 0，作为已观察到的返回码差异保留。测试后原路径安装、哈希及关联恢复。FA-01 洁净 Windows 尚待，已验证 QEMU WHPX，Microsoft 评估镜像继续下载。工具策略拒绝无人值守应答媒体生成，接续点为下载完成后用标准镜像交互安装。PL-62 部分验证，61/62。原 3MF-10 返回点保留。[续验证据](../../.tmp/dev/evidence/file-assoc-final-20261206/report.html)

2026-12-06 用户请求同步远端并创建集成 PR。候选分支 `codex/task/windows-workbench-integration` 从本地三笔提交 `bdf3b30782`、`b8b34447e8`、`4dc908244e` 合并 `d71721459ecb6168797a6a769a245130c039f2d5`。在独立工作树处理短状态冲突，保留远端工作台、打印和人像事项及本地切片回归记录。现行包的 61/62 和 FA-01 返回点沿用。

---

<a id="mainline-pr94-review-20261201"></a>

# MAINLINE-BUGFIX-001｜PR #94 审查修复（2026-12-01）

`task/mainline-bugfix` 在 `c1f4a5f223` 上处理四项 P2。模型更新预先绑定作品 ID，原文件恢复失败时停留在当前步骤并提供重试。平台鉴权 401 复用账号会话刷新，同账号保留表单、原草稿和文件回执。Windows 迁移遇到旧索引或分块消失时回读并发保存的 DPAPI 记录。发布按原草稿核对重试资格，以有效发布回执打开详情。

323 项原生定向回归和 26 项网页回归通过，2 项 Windows 符号链接用例跳过。覆盖更新恢复失败与重试、草稿目标不一致、拒绝的凭据与排队请求、凭据迁移并发及发布回执丢失。首次创建草稿的响应若丢失，仍缺少可关联原请求的服务端回执，重复草稿风险待平台处理。真实断网、草稿恢复和发布更新待测试账号实窗复验。[PR #94](https://github.com/arsenaltj/OrcaSlicer/pull/94)

---

<a id="mainline-history-filament-import-20261201"></a>

# MAINLINE-BUGFIX-001｜历史模型去切片耗材确认（2026-12-01）

`task/mainline-bugfix` 在 `7a4d9ac252` 工作树修复历史模型「去切片」的耗材确认流程。配色不匹配或多个同色槽缺少绑定时，用户可以选择「映射耗材并去切片」。工作台沿用已有精确配色、版本保存和原生导入。映射版本保存成功后，校验当前工作台、模型与耗材配置再开始导入。关闭提示时留在工作台。

固定 Windows Release 构建、124 项原生回归及 AI 集成检查通过，1 项符号链接用例跳过。用隔离配置和历史样本副本实测 `#FEFEFE` 对 `#FFFFFF`、六个同色槽缺少绑定、关闭提示和带绑定历史版本直接导入。两次确认各提交一个模型实例，近白样本实际切片并显示 G-code 预览。两份原始测试模型摘要一致。故障报告中的原模型待现场复测。模型库发布页验收作为返回点保留。[验证记录](/D:/TEST/artifacts/mainline-bugfix/evidence/history-filament-import-20261201/verification.json)

---

<a id="mainline-library-publication-20261201"></a>

# MAINLINE-BUGFIX-001｜模型库发布页适配（2026-12-01）

在 `task/mainline-bugfix` 的 `7a4d9ac252` 工作树接入软件内发布。用户从模型库「上传模型」进入上传文件、填写资料与配置、发布并预览。草稿、云文件、上传和新版本提交复用平台接口。所有上传路径及认证材料由原生会话持有。缺失的三项活动路由按空结果呈现，真实服务错误继续显示。

发布界面用官方 Figma MCP 的七个桌面状态作为对照。复用现有侧栏、GLB 查看器和作品详情操作。格式及大小提示读取线上能力，当前图片最多九张，每张 20 MiB，说明附件使用 PDF、TXT。确认发布时携带同一个草稿 ID，响应丢失后核对草稿和作品版本。

同轮 Windows 凭据保存复现了 `CredWriteW` 错误 8。512 字节的合成凭据可保存，1024、1536 和当前使用的 1800 字节均失败。本机有 544 个 Honor 相关凭据目标，其中 42 个是旧版长会话测试索引。Windows 保存改用当前用户的 DPAPI 加密文件，兼容旧分块读取，覆盖和退出使用原子替换。见 [凭据实现](../../src/slic3r/Utils/HonorAccount/HonorStore.cpp)。

固定 Windows Release、76 项定向原生测试及 24 项网页测试通过。实窗核对了访客点击「上传模型」后的登录路由，桌面和窄窗口布局使用浏览器样本验证。真实账号验收待验证上传与校验、草稿恢复、发布和更新。[验证记录](/D:/TEST/artifacts/mainline-bugfix/evidence/model-library-publication-20261201/validation.json)

同日实窗上传后，线上账号文件列表确认模型和两张图片均已校验为 `ready`。桌面轮询的单文件详情只返回 `actions.saveToCloud`，文件列表则返回四项操作。共享解析器原先要求四项都出现，导致已校验文件在页面被标成失败。现按响应实际提供的布尔字段读取操作，缺省操作视为不可用。定向用例覆盖提交校验后的状态查询和错误字段类型。

后续实窗的网络提示由旧版统一映射，日志无法定位到具体连接错误。旧文件 PUT 的连接上限为 8 秒，整次请求上限为 180 秒，速率低于 64 B/s 持续 20 秒也会中止。固定 Release 将文件 PUT 的连接上限调至 15 秒，传输过程按连续 60 秒无进展中止，诊断日志按上传步骤记录错误码。

当前发布会话在原生端保留文件 ID。确认上传或查询校验遇到临时错误时最多补试两次。用户重试会先核对现有记录，已成功传输时沿用原 ID 确认或查询。只传了部分字节时重新发送该文件。平台现有整文件 PUT 契约需要扩展才能按字节续传。

此版固定 Windows Release 已重建并核对安装树。81 项原生、25 项网页和 AI 集成检查通过。实窗观察到实际文件上传后进入填写资料步骤。断流后确认和停止重试由定向用例验证，真实断网、草稿恢复、发布和更新待验。[上传验证记录](/D:/TEST/artifacts/mainline-bugfix/evidence/model-library-publication-20261201/upload-retry-validation.json)

---

<a id="mainline-slice-diagnostics-20261130"></a>

# MAINLINE-BUGFIX-001｜切片判定和错误提示（2026-11-30）

`task/mainline-bugfix` 从 `7a4d9ac252` 继续。智能切片、Orca 原生切片和重试共用当前盘的原生归属和越界校验。当前盘模型跨边或超高时拦截，完全移出所有打印盘后由 Orca 跳过。导入沿用 100 mm 静默缩放及满盘暂放。

G-code 警告区分两个模型实例重叠与模型碰擦料塔，保持 Orca 的警告等级和切片规则。手动擦料塔沿用原生判定。冲突定位在 ImGui 帧结束后切换至模型编辑画布，仍有效的当前盘结果可以定位到原生模型实例。预览首帧超时以当前盘和 G-code 结果为准，优先提示已知诊断，符合条件时可重开同一个预览。

固定 Windows Release 构建及 35 项定向 C++ 回归通过。实窗覆盖两种切片模式的跨边和超高、拖出盘后的恢复、多盘分开校验、两类冲突警告及定位、旧警告随切盘消失、正常预览和实际预览超时。实窗用合成工程及独立配置，超时通过延迟测试进程的首帧呈现复现。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/slice-diagnostics-20261130/validation.json)

---

<a id="mainline-import-sizing-full-plate-20261130"></a>

# MAINLINE-BUGFIX-001｜切片导入尺寸和满盘摆放（2026-11-30）

在 `task/mainline-bugfix` 为新增到切片准备页的模型统一应用尺寸和摆放规则。单位、方向转换后，按 X、Y、Z 中的最长边等比例缩至 100 mm。打印范围较小时进一步缩小，工作台的 3 mm 圆底座计入总尺寸。缩放作用于导入实例，源模型用于原件和历史回读。打开完整 3MF 工程恢复保存的尺寸与位置。

优先使用当前打印盘的合规空位。现有模型或打印范围限制导致没有空位时，把新模型放到盘旁，避开其他打印盘和已暂放的对象。暂放对象走原生对象列表、选择、编辑和撤销。正式切片读取当前盘对象。

定向 C++ 回归覆盖尺寸和底座、边界和障碍、满盘连续导入及原有事务。Windows 实窗以独立配置验证文件导入、模型库下载记录经历史导入、工作台「去切片」、持续满盘、删除、拖回、切片和 3MF 重开。使用合成样本与同一打印配置进行验证。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/import-sizing-full-plate-20261130/validation.json)

---

<a id="mainline-team-integration-20261130"></a>

# MAINLINE-BUGFIX-001｜同步团队主线及代码管理规范（2026-11-30）

先将工作台原色保存和 Windows DPI 切换修复提交为 `431967f198`，再将团队主线 `da6920948857b16381f23611efc221b11d61ea09` 合入 `task/mainline-bugfix`。主线的创作草稿流程与本分支的模型库原生导入在同一版本中保留。两侧原有的任务及验收记录见下文。

本分支采用团队主线的独立 PR 审查试点、PR 模板及 Windows 实窗回归用例，沿固定 Windows Release 构建目录核对本次合并。[本轮验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/team-integration-sync-20261130/validation.json)

---

<a id="mainline-workbench-original-color-dpi-20261130"></a>

# MAINLINE-BUGFIX-001｜工作台原色保存与切屏崩溃（2026-11-30）

`task/mainline-bugfix` 基于 `28c65dc4ee` 实施。11 月 28 日现场日志记录模型通过几何检查后因共顶点原色冲突中止保存。工作台在暂存阶段为冲突角点复制同坐标顶点，双 OBJ 共用索引，分别写入配色和原色。回读通过后沿用原子发布与 v1 引用。Windows 主窗口延后合并 DPI 布局，预览与导航画布在布局结束后呈现，尺寸事件只请求重绘。

固定 Windows Release 构建通过，88 项 C++ 定向回归通过，1 项符号链接用例跳过。复用原快捷方式对应的安装目录，核对 19,757 个运行文件。隔离配置实窗发布本地样本，保存后原色对照、旋转、最大化、还原及最小化恢复通过。保存文件逐角点核对原色 RGB 和有序坐标。共顶点冲突、回滚及保存后原生导入由自动回归覆盖。骑毛驴原始 GLB 和双屏主屏切换留待现场复测。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-original-color-dpi-20261130/validation.json)

---

<a id="mainline-login-library-history-20261127"></a>

# MAINLINE-BUGFIX-001｜登录主题与模型历史（2026-11-27）

`task/mainline-bugfix` 基于 `7c7298edc8` 实施。账号页在主题和控件就绪后显示 WebView。荣耀找回密码的 `/AMW/portal/resetPwd/` 页面原先未进入桌面主题范围，专用表单卡片也使用网页默认白底，本轮补齐。两台机器当时的实际构建和页面路径暂未取得对照。

「我的模型」用 `GET /v1/me/models` 获取本人线上上传，保留线上「全部」「点赞」「收藏」「下载」「浏览历史」。本地卡片及本地打印筛选移出模型库。原生层按核验的模型和版本发布「已下载」标记，详情仍可操作对应文件。AI 创作和工作台的共用历史补齐登记的原生格式下载，导入图标的提示与无障碍名称均为「导入模型」。

固定 Windows Release 构建和安装树校验通过，199 项原生和 22 项网页回归通过。实窗进入登录和找回密码页面，验证深色、登录过期后重试、取消。60 fps 连续录像覆盖一次重开，窗口主内容区未出现整块白帧。访客个人标签提示登录，四份本地样本同时出现在 AI 创作和工作台，STL、STEP、3MF 分别进入原生切片准备。真实账号作品状态和换号隔离待实窗核对。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/login-library-history-20261127/validation.json)

2026-11-28 用户授权形成本地提交。四项修复与前序账号角色兼容一同提交，22 份源码、资源和测试文件的 SHA-256 与本轮 Release 构建记录一致。真实账号和同事运行版本的对照沿上文待验范围接续。

---

<a id="mainline-bugfix-sync-build-20261127"></a>

# MAINLINE-BUGFIX-001｜同步集成与 Windows V1.0.5 构建（2026-11-27）

本轮按用户要求同步远端最新代码，`task/mainline-bugfix` 从 `fc47246507` 快进到团队集成 `7c7298edc895b1655138f2736bff563d339221aa`。保留五个未提交的账号兼容相关文件，两份协调文档保留双方新增记录，账号源码和测试恢复后与同步前的 SHA-256 一致。

复用固定 `.tmp/dev/build` 增量构建 Windows Release，产物版本为 1.0.5.0，内置运行时和原生启动检查通过。467 项定向 C++ 回归全部通过，覆盖账号、模型库、高级创作、打印机设置及界面生命周期。AI 集成、架构映射与 README 检查通过。[构建及回归证据](/D:/TEST/artifacts/mainline-bugfix/evidence/sync-build-20261127/validation.json)

新产物位于 `.tmp/dev/build/src/Release`。原配置窗口退出后，Electron 对照窗口仍在使用 `.tmp/dev/run`。完整 V1.0.5 运行文件已安装到固定构建的 CMake 安装目录 `.tmp/dev/build/OrcaSlicer`，核对了 EXE、DLL、资源和内置 AI 运行时。原桌面快捷方式已切换到该入口，使用原配置打开主窗口，账号配置读取正常。真实账号授权待实测。[启动记录](D:/TEST/artifacts/mainline-bugfix/evidence/sync-build-20261127/runtime-1.0.5-launch.json)

---

<a id="mainline-bugfix-platform-roles-20261126"></a>

# MAINLINE-BUGFIX-001｜平台账号角色兼容（2026-11-26）

本地复现显示，平台会话携带 `developer` 时，原桌面解析规则会在收到授权码后报协议错误。桌面端校验角色列表格式，按原值保存平台返回的角色。登录、`/v1/me`、会话刷新和本机恢复共用这套规则，平台业务接口判定权限。

固定 Windows Release 构建通过，`HonorAccount|PlatformLibrary` 的 66 项定向回归通过。回归覆盖线上四种角色、平台新增角色、角色随账号资料及会话更新、启动恢复、格式异常和既有账号状态校验。修复已同步到原运行目录，经原快捷方式启动，主窗口加载修复版 DLL 并读取原账号配置。实际账号授权待验证。

---
# Android latest desktop7c7298 integration (2026-11-27)

Merge7c7298 after standalone skirt repair2; maintain all SDK guards and both current/historical desktop records. Conflict resolution preserves GUI include compatibility while relocating upstream palette changes into the existing GUI-free shared header, so Model as well as Slicing needs actual affected Android compilation. Source-only, no binaries rebuilt or phone pass; repair1 reviewed failure1 remains. Final combination review precedes normal own Android builds and package/consumer qualification; Windows native and held GLB/AI/16KiB/physical work remain excluded.

# MOB-LOCAL-MFG-SKIRT-DIRECTIVE-01 repair2 source (2026-11-27)

Mainline: retain repair1 independent review failure1: classic stream accepted leading plus while Native fast_float reader rejects it. Same issue, no counter reset.
This round: inspection invokes the exact existing Native string_to_double_decimal_point parser with full-consumption/finite/range checks. Fraction45.5 stays positive; +45.5 is an explicit rejection regression. Native parser and desktop behavior unchanged.
Open: source/fixture validation only, no C++ execution or rebuild. Actual new SDK/phone qualification pending; all held histories retained.
Next: separate fixed latest desktop merge, complete combination review, then authorized Android-only source-identity rebuild.
Plan change: lexical alignment correction after review, not acceptance relaxation or new contract.

# MOB-LOCAL-MFG-SKIRT-DIRECTIVE-01 repair1 source (2026-11-27)

Mainline: continue the nonGLB Android manufacture/slice flow; b5f original phone first failure and all unrelated held histories remain.
This round: inspector validates native skirt_start_angle plate metadata (finite [-180,180], complete scalar, no conflicting duplicate), then load_project verifies the actual Native PlateData option before existing single/explicit selected plate configuration application. Unknown directives and invalid metadata on every source plate still block. Original source bytes are retained.
Open: source and pure fixture checks only; no compiler, SDK loading, Android rebuild or phone retry. Public-CABI positive/negative/source-override/selected-plate/export/slice regression assertions are prepared, not executed.
Next: freeze this source, independent review, then root-authorized incremental Android producer/package/consumer rebuild and different phone QA using the preserved first 3MF. No Windows native build.
Plan change: narrow compatibility bug repair, no new contract, process-prefix key, UI route, unsupported-content waiver or GLB/16KiB/physical qualification.

# NATIVE-HOST-B6-THERMAL-01 empty-map oracle correction (2026-11-25)

Mainline: same task/B6 issue, original pre3/post1 history not reset; next real failed verification is post2. Independent oracle review proves e8/406/01 routing same blob: empty map requires REQUIRED, duplicate invalid map AMBIGUOUS, missinglogical UNMAPPED.
This round: only physical({},0) expected string AMBIGUOUS→REQUIRED; keep empty input/required rejection, other2negative expectations, all13 real export inputs/temperature/preview/assert/order and product code unchanged. Necessary docs maintain actual state.
Open: normalWin01 fullproducer passed with new rawbc836e/601actualcommands/deps+own87/406audits. Post1 actual13Gcodes exist but whole target failed negative oracle, other3CPP unrun; old files/firsterror preserved. No newly correctedsource compiler/SDK run yet.
Next: cleanfreeze plus narrow v6 exactnewsource/currentownsuccessful01 predecessor from current3021file/fullCLreadmetadata snapshot, other3still406, cumulative406GCode proof and rawmarker mandatory. Fresh realCore/cooling outputs must not overwrite failed13Gcodes; reviewed sixDLL/fiveprocessPATHprefix preserved, no globalPATH/payload changes. Differentreview/necessary identityfixture before rootGO.
Plan change: formal1-line oracle correction with exactold/current proof, not sample/config/product safety relaxation, no framework or unchangedmatrix restart. B5tools still need exact future newsourcebinding; all GLBheld/phone/service restrictions remain.

## Prior repair retained
# NATIVE-HOST-B6-THERMAL-01 round3 test ownership (2026-11-25)

Mainline: same task/writer, stable B6 issue: initial406 missing heat; round1 beda source review failed; round2_87 actual C2280 fixture compile failed, Coreexports0. This is next round3; another failed repair/verification requires root arbitration, not another automatic repair.
This round: only Export test-holder move ownership via GCodeProcessorResult's existing move-assignment. Preserve all13 real export inputs, assertions, order and production code. Before editing captured exact Win87 prior-live full3011-file hash/size and CL read/commands/generated/projects plus full unique source/header inputs, without archiving intermediate object bytes.
Open: no new compile/SDK/Core; Win failed87 lineage differs from historical406 base. v5 will validate exact prior-live own87 bytes/source/header/flags/deps/argv before configure and record87-to-new plus cumulative406-to-new object hashes; unchanged GCode may reuse normally only with complete evidence. Other3producers retain406 premise. New actual raw marker remains mandatory.
Next: newclean source and v5 narrow source/tool review/necessary fixtureQA/freshGO; owner waiting alone no longer creates failure, while exactownership/resource/cancel/IO/timeout failures remain. No kill/name whitelist or automatic retry; root handles any verified own auxiliary separately.
Plan change: narrow source fixture and provenance/owner correction after preserved firstfailures; no product assertion, profile/config/temperature/budget or GLBheld change, originalB5 histories and pending futurebinding retained.

## Previous correction retained
# NATIVE-HOST-B6-THERMAL-01 zero-delta correction (2026-11-25)

Mainline: task-20261124-v102-desktop-sdk-sync, original isolated Native dev writer; preserve original source fix1 reviewfailed1 and dynamic validation0, all product/tool histories and immutable406/851/411/192 evidence.
This round: only the exact SDK Honor mapped multihead startup condition now permits noninitial idle/standby targets when standby delta is nonzero, matching unchanged OozePrevention::post_toolchange restoration. Zero delta keeps the actual first-layer print target and wait. Ten original actual-export test sources/assertions remain; add delta0 idle177,235,0 controls (13 exports total).
Open: no corrected-source compiler/Core/SDK run; real13exports/fourproducer package/source-artifact review/affected Host remain pending. Actual custody copied4151 verified rows but final global rehash failed foreignDart; it is failed_incomplete, not qualification. Existing619 immutable references and both environment stops are preserved.
Next: corrected clean freeze, different source review and precise producer-v4 identity/CLI preparation. Reuse of4151 partial requires a separate reviewed strict validation design, smallQA and freshGO; do not change fixed619script or automatically repeat custody. Compilation/SDK requires root freshGO, originaltools/flags/owner logic unchanged.
Plan change: root-authorized narrow SOURCE_OOZE_ZERO_DELTA_IDLE_TARGET correction, no globaldesktop behavior/template/config/profile/thermal oracle changes. Original B5 prepared beda tools require explicit newsource+package binding later, not a historical text replacement. GLB/held/collector/phone/services remain stopped.

## Earlier source preparation (review failed; retained)
# NATIVE-HOST-B6-THERMAL-01 fix1 (2026-11-24)

Mainline: task-20261124-v102-desktop-sdk-sync, authorized Native dev writer; preserve immutable406 bundle and original851/411 failure evidence and all issue histories.
This round: only exact SDK Honor mapped-template independent Klipper multihead exports initialize actual sliced-tool-order participants after START_PRINT through the existing logical-to-physical Writer once; keep source/mapped templates, config, initial tool, user/ooze and normal-layer semantics. Add a permanent actual-Core export boundary target.
Open: source prepared; compilation, public SDK self-tests, four exact-source normal producers/new immutable sdk-resource-complete bundle and independent review/affected nonGLB QA remain pending. No runtime success is asserted.
Next: freeze source, provide resource/producer plan with old raw/object custody before reusing any build site; fresh root GO before any compiler or SDK operation. No Mobile, device, service, GLB/held/collector restart.
Plan change: necessary real thermal-initialization repair after B5 standalone18-call diagnostic closure; original B5 qualification driver/oracle/profile and samples remain unchanged.

# SDK-V102-FILAMENT-VARIANT-01 (2026-11-22)

- DEC06 repair2: independent review v2 changes_requested on ordinary generic public-CABI logical1 missing-self output, failed repair1/pre-arbitration1 retained. The68d/0c5b artifact/source audit passed its exact scope but cannot qualify erroneous execution. Preserve every old package/request/G-code and all other issue histories.
- Ordinary execution now requires known logical/variant ownership covering the actual material domain. Legitimate repeated logical IDs across distinct variant rows, shared singleton parameters and one-value-per-material inputs are interpreted deterministically; selected rows become a detached SDK execution layout. Verify actual Print::apply material parameters/routing for every slice entry, without a brand predicate, blanket generic ban, desktop Core fallback change, false native-authority flag or rehashing drifted output. Bad layouts fail before executable publication while import/history preview remain available.
- New permanent ordinary public-CABI tests cover the exact missing-self case, duplicate/zero/out-of-range/unknown/unmatched/ambiguous layouts with no executable files, legal differing-temperature/fan/flow/diameter/nonzero-PE logical1 control, legal repeated self1/multiple-variant and singleton/per-material broadcasts. Actual Core gather drift is independently rejected by the postcondition unit. The final WIP production-input batch passed unit, ordinary6positive/9negative, Honor identity/sparse/permutation, fullbridge36 negatives and mixedsupportT3/5+1. Initial test-const compile error and optional GUI metadata false rejection, the partial native-six-variant fixture replacement and implicit-T0 oracle correction are preserved as actual development evidence. Generic authority remains false. Singleton self1 may explain multiple known variants only for actual N1; it never invents missing self2 in N2. WIP binaries retain the old HEAD marker and cannot qualify as a release. Next: final source freeze and four actual producer markers/new immutable package, different review and third QA; original safety/resource and Android/consumer gates remain.

- Same task/worktree/session and dev writer. ca592/c74 remains immutable historical evidence, with actual native PLA/PETG prepare temperatures220/255 becoming effective220/220, fan100/20 becoming100/100 and flow.98/1 becoming.98/.98. Independent SE confirmed the missing logical variant ownership contract, initial0; no prior issue or correction count is reset.
- Authorized DEC05 implementation is limited to native material selection/flattening and a post-PrintApply material preservation guard. Select the trusted preset row matching the resolved physical machine variant; emit logical self IDs1..N, preserve singleton/nonvariant meanings, reject unknown/ambiguous/unmatched/malformed layouts, and leave global Core/UI fallback unchanged. Binding order and repeated presets must not change logical ownership.
- Permanent internal tests cover a non-first trusted machine fixture, actual Core gathering, guard drift and strict negatives; full normal C ABI tests require native PLA/PETG parameters in effective config and actual thermal/fan/feedrate G-code across identity/sparse/permutation. Existing single T4, supportT3,5+1, authority, Model resource and PE controls remain required. Honor catalog DDStandard/1.75 support is not expanded by internal or generic fixtures.
- Before freeze, a normal one-compiler WIP build and the strict internal unit/Cooling16 passed. The normal Model→manufacturing→slice PLA/PETG identity, sparse4/5 and permutation1/0 now preserve effective220/255,100/20,.98/1,4/8 and logical self1,2; actual main-fan values differ and the208 fan/1185 feed command sequences are invariant across mappings. Existing full bridge36 negatives plus mixed PETG supportT3 and5model+support six tools passed. The first support helper lacked its relative OBJ fixture; that tool failure is preserved and the corrected explicit original fixture passed, without a product code change. WIP binaries bearing the old HEAD marker are never a qualified release. Next: all four real producers/new immutable SDK/source manifest and shared runtime regression, different review and third HostQA; Android4K/16K and consumer integration remain pending. Historical1b/af0/ca result compatibility uses full producer identities and exact Git blobs, with no generic/brand/PE0 safety shortcut.

## Earlier records retained
# SDK-V102-SPARSE-COOLING-01 (2026-11-22)

- Same task-20261122-v102-model-resource-closure / session-v102-model-resource-dev-20261122 / isolated branch and writer. af0/40ee artifacts and source commit remain historical immutable evidence. Independent HostQA changes_requested and SE brief confirm a manufacturing blocker; Model2M Host partial pass is retained, not counted as a new resource failure.
- First correction, initial round0: CoolingBuffer parse and apply use a shared strict emitted-physical-to-logical conversion and active membership; current state/configuration stay logical. PressureEqualizer gets the planner's already-logical initial ID and final active materials, resolves emitted tools with the same inverse map, and bounds material cross-sections. No changes to physical output, filament_map, Spiral/FanMover algorithms or resource caps.
- Permanent actual-Core regressions use unequal fan/slowdown/bridge/support parameters, sparse T4/T5, supportT3, identity six, in-range permutation, logical1 initialization, transitions and flush persistence; nonzero pressure slope and unequal diameters require real output oracles. Old af0 Core baseline shows logical1 fan S191/bridgeS229/supportS217/F240 replaced by logical0 S51/S102/S76 with sparseT5. Normal new Core build plus the integration executable passed (PID28472, 16 raw G-code files); PE really splits/adjusts, unequal/equal diameters differ and routing permutations preserve logical behavior. Initial compile/environment/fixture failures and raw outputs remain separately preserved; no independent correction round has completed.
- Resource coordination: respected root-owned Mobile COLD window without new execution; after its release normally rebuilt Core with dependencies enabled, preserving the original archive only as historical baseline. Root requested graceful own-build scheduling change to one compiler; no producer qualification uses dependency suppression. Source self-test is now stable: freeze once, then normally rebuild four actual producers/new immutable complete package/single-runtime provenance, different review then thirdHostQA. Do not reuse another checkout's objects or relabel old binaries. Android4K/16K/consumer/final integration gates remain pending and root-owned.
- Scope change: necessary repair of this flow's failed manufacturing regression; no separate task/renumbering to erase initial failure, no change to any Mobile six issue round or old Model2M scope.

## Earlier records retained
# SDK-MODEL-2M-BUDGET-01 (2026-11-22)

- task-20261122-v102-model-resource-closure; session-v102-model-resource-dev-20261122; branch task/task-20261122-v102-model-resource-closure; isolated writer, base1b01. Existing2M v1 admission gap is round0, separate from Mobile Java heap prep failure.
- Implement actual streamed accessor/index storage and reserved dense geometry; preserve original double/world/appearance semantics and all CGAL checks. Inspect phase admission stays within768MiB; limited v1 repair keeps its previous conservative policy. No existingcap is raised and no v2 repair is used for inspect.
- Initial Windows development closed2M f943 inspection verified in10.109s at535281664B process HWM; final frozen-source regressions, exact-source Android/Windows producer bundle, independent review/third QA and Android4K/16K/consumer gates remain pending. Old SDK/active Mobile QA/phone/AVD/service state remains frozen.
- Return point: complete this narrow native resource fix, hand off stable commit/new immutable package, then root coordinates parent integration after original QA releases. No paused desktop algorithm work, push or production action is resumed.

## Earlier records retained
# MOBILE-COLOR-SDK-20261120

Mainline: isolated task-20261120-color-model-sdk, merged desktop reference f9d52e76ba via d6ba6e4153. User authorized mobile color workbench and native manufacturing implementation; no push, deployment or physical print.
This round: share the existing desktop Direct/CIEDE2000 core with transactional Model commands, authoritative native project export/rebind and native material config preparation; preserve current process and explicit model/support routing.
Open: independent review and different QA, final Android producer bundle/runtime qualification, real device/visual/physical loading and printing. Enhanced repair stays bounded; the separate full strict repair path is unsupported.
Next: finish sparse physical-tool G-code/file-readback and support regressions, freeze exact source/manifest, then independently review and accept the combined mobile consumer.
Plan change: original project remains unchanged; device/process/material configuration applies only to the derivative. Trial colors are preview/draft-only and require a new confirmed native match before manufacturing.

## Earlier records retained

## Latest desktop incoming records retained (7c7298ed)

<a id="windows-installer-v1.0.5-20261126"></a>

# DELIVERY/WINDOWS-INSTALLER-20261126 · 远端合并和 V1.0.5 Windows 安装包（已构建并核验）

用户授权先同步 `origin/codex/team/integration` 到本地，再修改产品版本和构建 Windows 安装包。当前分支 `codex/team/integration`，本会话单代理，复用 `.tmp/dev/build`。对照上次 V1.0.4 交付使用内部 x64 安装包流程。

## 同步结果

- 远端 `9e40c707f7b0bddda50f957659f5d1298fab4242`，原本地 `6589e706f1b8cfe15e4dd61244e78f3679717c2b`，合并提交 `fdddc4bb2bde9569f6851716649d5368b02d855c`。
- 保留两侧主计划和短状态内容。工作台六喷头容量提示放到现有耗材摘要中，继续使用设置入口。远端的配色对照卡片和工作台交接保留。首次合并编译发现换机保护仍引用旧导入字段，`5d43bcaed3` 改用覆盖到切片视图首帧的现有导入状态。合并差异和 AI 集成检查通过。

## 构建与验收

已将 `config/product.json` 更新为 `1.0.5`。使用完整源码快照构建，核对安装包与便携包的版本、内容及 SHA-256。实窗验证使用独立配置、模型副本和同版本二进制。证据位于 `.tmp/dev/evidence/windows-installer-v1.0.5-20261126/`。初次打包内容检查两项字段摘要与旧审核记录一致，固定全文件哈希因已合并的可变视角校验变更而过期。逐项核对安装包、源码和旧包后，仅更新该已审核文件变体的精确哈希并重新构建。设置 UX 的核心实窗证据和后续补验保持[原编号](#printer-settings-ux-polish-20261126)。

- Windows x64 内部 [安装 EXE](../../.tmp/dev/package-v1.0.5-20261126-r2/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-9720ae39b1_x64.exe)、[便携 ZIP](../../.tmp/dev/package-v1.0.5-20261126-r2/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-9720ae39b1_x64_portable.zip)、[来源与哈希清单](../../.tmp/dev/package-v1.0.5-20261126-r2/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-9720ae39b1_x64.exe.manifest.json)。源码基线 `5d43bcaed3`，完整快照 `9720ae39b1cc710bce91f7dded982a72443716aecc6de95a4110f2904e5dea67`。两份包的主 EXE 和 DLL 完全一致，文件版本 `1.0.5.0`。内容扫描和 EXE 完整性通过。
- 28 项模型库网页、236 项合并定向 C++、25 项内容扫描回归和打包流程中的 58 项 Python、75 项展示、259 项智能切片检查分别通过。各测试范围独立记录。
- 解包后的实际程序使用独立配置正常启动。导入 GLB、模型检查、四喷头容量提示及切换到荣耀六头通过。切换后模型与六槽可见，配置落盘。标准用户运行写入独立模型目录。系统弹出 Windows 防火墙许可提示，后续切片实窗和实际安装到 `Program Files` 的权限验收待补。[构建验收收据](../../.tmp/dev/evidence/windows-installer-v1.0.5-20261126/final-validation.json)。构建完成后在主计划及短状态补记结果。

---

<a id="advanced-2d-description-preview-alignment-20261124"></a>

<a id="printer-settings-v1-20261125"></a>

# 2026-11-25 设置窗口与打印机配置 V1

`UX/PRINTER-SETTINGS-20261125`。用户审批架构设计、开发方案及38项验收用例，授权实施与本机验收。工作范围为新设置窗口、原生打印机预设切换及必要的工作台适配。分支 `codex/team/integration`，基线 `4c0f59217d532ea4b599bb9c28499051454524e7`，当前会话单写者。高级创作原专项保留以下记录作为返回点。

| 阶段 | 状态及验收 |
| --- | --- |
| 设置窗口及预设目录 | 已接入常规、打印机和开发者。验证界面、首启与规格来源。 |
| 换机预检、记忆与回滚 | 已接入原生快照、实际引用检查和逐预设保存。验证空工程、跨盘、失败场景和重启。 |
| 工作台与语言保护 | 已接入应用后的耗材刷新、六实体喷头提示和撤销身份检查。按 2026-11-26 用户确认，新设置保存语言供下次正常启动加载。实窗覆盖原模型返回、套装显式应用、创作草稿和工作台底座保留。 |
| 本机验收 | Windows Release运行树已核对。定向自动回归622项通过，其中打印机专项10项。诊断日志额外8项通过。38项累计14项通过、24项部分验证。按用户最新安排完成核心主流程验收后收尾。 |

2026-11-26 整改前的实窗证据。四头工作台的荣耀六色容量提示当时可直达设置，切到 Honor Forge 后返回同一模型。首次设置使用默认耗材，手动应用萌宠六色后显示六个实体槽，工程可用 Orca 原生切片。跨盘6号槽降回四头被拦截。兼容工程成功切换后旧切片资格失效，显式重切恢复。独占锁定验收配置文件可复现保存失败，解除后显式重试成功。构建收据 `.tmp/dev/logs/20261126-005016-629/result.json`。专项测试 `.tmp/dev/logs/20261126-003710-472/cpp-tests.log`。工程及回归日志在 `.tmp/dev/printer-settings-v1-fixtures/`。

**语言实施与复验**　此前 `UI-05` 空闲确认切换语言触发原生同进程重建的唯一工作台断言。2026-11-26 用户批准新版设置保存语言、正常重启生效。新版用 `AppConfig` 保存待启动选择，在原生启动语言入口验证和加载。已复验取消、锁定失败回滚、解锁重试、法语和英语正常启动、不可用语言回退。保存前后相同工作台模型、底座、六槽、检查和创作草稿保留，独立 3MF 样本哈希一致。运行树 `.tmp/dev/logs/20261126-100726-784/result.json`，自动回归 `.tmp/dev/logs/20261126-100825-265/cpp-tests.log`，配置证据 `.tmp/dev/data/printer-settings-v1-language-next-start-qa/language-acceptance.jsonl`。

**续验与收尾**　2026-11-26 在匹配运行树复用 `622/622` 结果。新增诊断日志 `8/8` 通过，独占目标不可写时原 ZIP 哈希一致，取消不输出，重试后的包通过完整性与脱敏断言。`UI-03` 两种原生偏好均实测锁定深色。`SW-07` 工艺未保存与切片中成功拦截，处理或完成后重新预检并换机。合成压力样本在有设置窗和无设置窗时均出现预览首帧超时，程序保留 G-code。证据在 `.tmp/dev/printer-settings-v1-fixtures/resume-20261126/`。产品与测试源码沿用同一已验证快照。

**剩余验收**　用户确认核心主流程过后可顺延非核心，本轮结束。原生导入或发送中换机、真实生成或下载中保存语言、智能及高级真实历史资产联测在下一轮优先验收。高 DPI、原生深链、外观对照和更多预设组合延后。高级创作专项保留其原返回点。

<a id="printer-settings-ux-polish-20261126"></a>

**设置 UX 整改（核心实窗验收通过）**　2026-11-26 用户确认实施六张截图所列的设置 UX 整改，批准一并撤掉工作台的「更换」按钮、其旁新增机型文字和容量不足时的「配置打印机」按钮。设置内语言以及确认、结果弹框去掉 `Orca Slicer` 文案。工作台保留耗材摘要、容量文字及「Orca 原生切片」。统一从齿轮进入「设置 → 打印机」。沿用本会话、分支及基线，修改范围为设置外观、设置弹框及日志结果、工作台新增入口和对应的维护文档。

- 设置使用紧凑文字页签、黄色下划线和勾选态、固定的底部操作区。标签与控件按列对齐，日志下拉和导出按钮同宽同高。Windows 实窗用滚轮显示全部六槽并拖动深色滚动条返回顶部。语言确认、换机确认和日志结果弹框没有标题横线，图标和正文垂直居中。深色禁用项仍勾选；原生浅色偏好保留。
- 在独立配置导入本地 GLB 副本。ZR Ultra 四头选萌宠六色显示容量文字。齿轮换 Honor Forge 六头后回到同一模型，保留检查通过和套装候选，耗材摘要恢复六槽。显式将模型色卡导入耗材，再通过原有「Orca 原生切片」完成六色预览。设置保存英语时继续使用中文，正常重启后配置加载英语，待启动项清除。被占用的日志 ZIP 哈希相同，解除锁后另存重试成功且归档可读。
- Windows Release 完整运行树收据 `.tmp/dev/logs/20261126-134406-275/result.json`，实窗 PID 17732，重启 PID 24016。定向 C++ 18/18 通过（打印机 10、日志 8），AI 集成和架构同步检查通过。截图、SHA256、配置和归档断言位于 `.tmp/dev/evidence/settings-ux-20261126/`。前序 38 项中的 14 通过、24 部分为原专项口径。本次未重跑全部用例。鼠标切页通过，鼠标点选后直接用方向键切页未观察到切换，纯键盘焦点和 DPI 组合顺延。真实供应商任务联测、原生导入与发送中的保护沿原返回点保留。

**本地提交**　2026-11-26 用户授权将新版设置、打印机配置与换机保护、工作台耗材联动及相关翻译、测试和维护文档形成本地 Git 提交。本轮代码记录以本节所在提交为准。与 Windows 验收构建 `20261126-134406-275` 的清单核对，62 份源码、测试和翻译文件一致。沿用实窗及 18 项定向回归结果，AI 集成与架构同步检查通过。非核心用例保留在原验收返回点。

# 2026-11-24 当前焦点：高级模式2D描述与预览（实施完成，112条中85通过／27部分）

用户于2026-11-25确认[四格及单大图视觉整改](#advanced-2d-card-ux-verified-20261125)，随后确认[预览垂直居中及浮层星芒补修](#advanced-2d-vertical-center-and-header-star-20261125)。

前序授权：用户明确要求严格按已交付架构／详细开发方案实施并完成测试用例验收，并再次明确“现在继续自动验收”。单代理沿本分支完成D1～D4及D5可达验收；剩余27条缺所需实窗条件且连续验收未解除，前序目标曾标记受阻，用户随后清除该目标。本专项新预算为2D不限、YOYOClaw不限、Tripo新生成累计不超过10次，当前累计Tripo5/10、YOYOClaw 3D6、2D48次（至143为16，144～180新增9，181～199新增全局2＋停止的局部1，228～238新增局部1＋全局4，280～289新增全局4，299～303新增局部1，479～481及500～503两次全局各4，620～625及637～643的Grid／Single局部双击发送各1）；全局润色另1次。失败的新创建请求同样计数，不与旧专项预算混用，不因恢复上下文重置。实现与证据按定向离线→匹配运行树→实窗保留；不提交／推送／PR。产品与测试实施从此授权开始，下文设计交付时“未实施／未授权”保留为当时事实，不代表当前停止点。

实施增量（本会话／本分支，2026-11-24）：D1～D4代码已实现，D5验收112条中85通过／27部分，尚未达到全部完成条件。全范围显式all_inputs；严格single_view及独立局部字段、原回执直提；Session候选事务／同窗异步模型计划；四格／单图预览、缩略图hover、两种模式星芒／精简浮层；主图上传三层门禁。10份SVG逐SHA复用已核验原件。方案A通过RedesignMessageDialog可选内容及最终guard接缝实现，普通／智能未设置时保持原行为。

- 2026-11-25 高级模式2D四格样式补充评估（仅讨论）：已从Figma `1322:48688` 读取卡片260×350、四格间距8、圆角16、蒙层纵向渐变含六个色标 `1322:49537`、星芒24×24／距左下各12／黑底45% `1322:49538`，以及标题52×24／上距12／水平居中／黑底65% `1322:49590`。现有wxWidgets卡片绘制、后台位图准备及局部描述浮层可承接。按可用空间保持卡片比例，悬停只刷对应卡片，保留现有图像和生成状态。性能为源码评估，改后实窗未测。产品、测试及Figma设计均只读，本评估未授权实施。前一验收目标已清除，85通过／27部分及其证据保留。

- 2026-11-25 星芒外观诊断。Figma原导出、源码及验收资源SHA一致。用工程同版NanoSVG在图形高度14及28像素复现，原SVG遮罩内的白色路径被绘为实体并盖住大星渐变，隔离副本仅去掉空遮罩组及定义即恢复紫色。底块另有两项差异。代码以黑65%在子控件清出的背景上绘制，目标稿 `1322:49538` 为黑45%叠在图片上。定位为距左18／距底46 DIP，目标为各12。对照证据保留于 `.tmp/dev/evidence/advanced-2d-ux-alignment-20261124/card-star-raster-tztvt_zb/comparison.json`。本次范围为诊断。

<a id="advanced-2d-grid-ux-confirmation-20261125"></a>

#### 2026-11-25 四格样式和星芒修改清单（与单大图一起确认实施）

- 四格参照Figma `1322:48688`。中栏水平居中，空间足够时单卡260×350、四格528×708、间距8、圆角16，无描边。空间不足时缩小卡片并维持比例，保留四槽及可读、可点的标题和入口。图片按建议等比铺满、居中裁剪，仅改变四格预览构图。槽位沿用主／左、后／右。
- 标题位于卡内上方水平居中，上距12，52×24、圆角8、黑底65%、白字12／行高18。采用现有Windows中文字体。建议撤掉成功卡旧底栏及重复“设计图”字样，等待、生成中、失败、待重新生成等状态继续可见。建议无图时沿用占位状态，有图且有必要提醒时在图内右下显示状态，与左下星芒错开。
- 悬停有图卡片时叠加 `1322:49537` 六色标纵向渐变。退出恢复常态，鼠标移到同卡星芒或标题区域时保持悬停，浮层按原生命周期处理。有图的失败卡按相同悬停规则显示。没有当前图但具备补生成资格的失败卡沿用可见星芒入口及原状态反馈，空图面保持占位样式。
- 四格星芒为24×24、圆角6、距左下各12，黑底45%直接与卡片已绘内容合成。图标保留原形状、可见尺寸约12.86×13.71及 `#3F52FF` 到 `#9E7CFF` 渐变。仅适配这份SVG内NanoSVG误绘的空遮罩，四格和共用图标的单大图同时修正紫色。单大图按钮位置和悬停展示按本节下方的合并方案。
- 点击星芒使用现有页面内局部描述浮层和当前卡片方向，沿用原生成资格、直接发送、结果回执和关闭规则。卡片仍以双击查看原大图，星芒单击只打开局部浮层。全局生成目标、设计图版本、首次跳转、3D选图与供应商路由、历史和持久化由现有业务模块负责。Hover只更新相关卡片，复用缓存位图。
- 验收拟使用已有的完整四图、缺图、可补生成失败卡和现有3D状态。核对尺寸、圆角、渐变和按钮合成，覆盖正常／窄窗及可用DPI，快速移出／跨卡、星芒开关及方向、单大图及3D回归，并比较同样本的悬停响应。用户确认清单后才进入产品修改；前序112条结果独立保留。

<a id="advanced-2d-single-ux-confirmation-20261125"></a>

#### 2026-11-25 单大图样式补充（与四格一起确认实施）

[单大图与四个缩略图开发方案](ui-redesign/2026-11-24-advanced-2d-description-preview-development-design.md#single-preview-and-thumbnail-development-20261125)已细化坐标、窄窗排布、窗口状态及事件、后台位图和验收。

- Figma `1322:50478` 为同尺寸渐变层。其所在1440×960画板 `1322:49631` 的图片区 `1322:50477` 位于(512,92)，548×740、圆角16、无描边、FILL，画板内水平中心x=786。当前单大图按中栏可用矩形铺开，图片在卡内留边并等比完整显示。建议显示上限548×740 DIP，窄窗及高DPI按比缩小，沿用四格建议的等比铺满与居中裁剪，双击继续查看原大图。
- 顶部名称 `1322:50533` 52×24、顶部12、居中、圆角8、黑65%、白字12／行高18。星芒 `1322:50484` 24×24、左／下12、圆角6、黑45%叠在图上，可见图形12.86×13.71，紫色 `#3F52FF` 到 `#9E7CFF`，小星透明度60%。两种2D模式共用星芒资源的空遮罩修正、标题和卡内合成样式。单大图成功态收起底部重复“设计图”字样；其他状态沿现有资格与反馈，提示避开缩略图和星芒。
- 缩略图 `1322:50566` 位于(708,784)，图内水平居中，底距12。四个36×36、间距4、总156×36、圆角8、FILL。当前方向白色内描边1，其他白色内描边0.5。悬停缩略图上叠黑40%，眼睛14×14、白色80%、笔画约1.167。气泡 `1322:50479` 52×33（主体52×28、圆角6、箭头10×5），距缩略图上方2，背景约 `#121212`，白字12／行高20，文案使用现有视角名。当前代码把缩略图和模式开关排于同一页脚，气泡间距为4，非当前描边为半透明白。
- 模式组 `1322:50534` 位于(752,908)，68×36、圆角8、底色 `#1F1F1F`，两按钮各32×32，四周留2。稿件距画板底16、距大图底76为参考布局。建议将缩略图移到大图内部，模式组单独在中栏底部居中并与大图同轴，随可用空间适配。现有首次进入主视角、往返记忆及缩略图只切预览沿用。
- 单大图稿件展示悬停示例，该组图层无悬停原型配置。建议名称及四个缩略图常显，有图时对卡片悬停显示与四格相同的六色标渐变及有资格的星芒，缩略图悬停按其自身效果反馈。无图时显示原占位，原可补生成失败入口仍可找到。星芒使用现有局部浮层，顶部与图底的其他独立操作按既有入口使用。
- 四格和单大图共同复用缓存位图及单卡绘制。缩略图、星芒和卡片预览各自接收按键，保留原双击隔离和业务资格。验收按同一真实样本核对图内定位、普通／窄窗及可用DPI、跨缩略图悬停、局部浮层、模式往返、空位和图像比例，核对3D选择及生成数据由原业务链路提供。用户于2026-11-25确认合并实施及实窗验收。

<a id="advanced-2d-card-ux-verified-20261125"></a>

#### 2026-11-25 四格及单大图视觉整改实施与验收

用户确认四格和单大图同步实施并实窗验收。单代理沿 `codex/team/integration`，在既有 `ADV-2D-05`／`06` 范围完成预览布局、星芒修正、悬停与命中。采用现有会话投影和浮层。沿原方向及当前版本获取图片，鼠标跨卡不重排或重载缩略图。实窗发现不能补生成的无图失败卡仍有星芒，经原资格投影限制显隐后复验通过。

- Windows最终运行树收据 `.tmp/dev/logs/20261125-110915-699/result.json` 五步通过。源码身份 `38611c68f7b70fd6a334abb3923e7367a32ef998853f5bb7e2b042d6e7391927`，原生身份 `b7bea62707e82e89a032cba421daf08009f0265abec4f950704930a4afc4d06b`。56份代码／资源／测试按构建前清单匹配，139份原资产逐SHA一致。两次独立QA的PID 15064、39476均正常退出，18764无监听。
- AdvancedCreation 104/104，收据 `20261125-110450-482`。包括两项布局与原点击隔离。PreviewImage 3/3，收据 `20261125-110326-059`，覆盖原裁剪、居中裁剪、版本匹配和过期交付。独立展示套件的现有切片测试缺少头文件及OCCT库配置，本机从现有成功配置补入作用于测试进程的编译／链接路径后执行，失败日志保留。后续变动为卡片显示及命中，已核对三份位图测试相关源码SHA一致。
- 证据在 `.tmp/dev/evidence/advanced-2d-card-ux-20261125/`。200%系统缩放，最大化1560×992与窄窗1095×981为截图逻辑尺寸。首轮01～21验证四格／单大图、缩略图双击、浮层、原图查看、模式与Tab往返、原3D模型恢复及确认窗改选后取消。最终22～37验证空态、同一失败套图、缺图、换套图、两套完整卡片和已有3D加载。悬停区间31～33无布局或图片准备事件。另两次大图异步准备59.72、67.81ms，端到端延迟没有量化。
- 创作组、局部操作和草稿文件SHA一致，96份业务记录文件数量一致。旧智能历史的一份Job在启动读取时重写，按业务记录对照单独保留字节差异。新增2D／3D生成0。100%／125%／150%实机及跨屏环境仍待对应设备。此前112条验收的85通过／27部分保留原基线。

<a id="advanced-2d-vertical-center-and-header-star-20261125"></a>

#### 2026-11-25 用户自测补充，预览垂直居中与浮层星芒已通过本机验收

沿 `ADV-2D-05`／`06`。用户确认实施及实窗验收。四格及单大图沿原规则按可用空间等比计算尺寸，在顶部状态提示与底部模式切换之间平分余高。四格按整组定位，单大图连同缩略条一起定位。已打开的浮层按当前星芒坐标更新。

浮层左上用独立的 `advanced-2d-local-header-star.svg`，尺寸28×28 DIP、圆角6、黑底45%，图形15×16 DIP。产品、安装版和Figma原导出SVG的SHA一致。复用工程NanoSVG探针在16和32px复现白色大星，仅清理隔离副本的空遮罩及定义后中心恢复紫色，小星数值一致。该资源沿用卡片星芒的空遮罩处理方式，保留现有视觉标识和位置。证据见 `.tmp/dev/evidence/advanced-2d-card-ux-20261125/popover-star-analysis-g75_iy0m/comparison.json`。

补修沿当前 `codex/team/integration` 完成。浮层资源清理已复现的空遮罩，实际产品SVG经16与32像素栅格检查，大星为紫色，小星透明度与原样一致。更新原布局回归检查宽度限制、高度限制与标准尺寸。AdvancedCreation 104/104，收据`20261125-124002-488`。Windows完整运行树`20261125-124303-615`五步通过，源码身份`f700a812ac90b88ba92378d39cd2f76ba75f4446a8b51033ee3c1b327d15ca69`，原生身份`8728b8dfc30d4a7bd57c8853557b08f65e391e345a8222dcb5e1f1f36dfca2fd`。

200%系统缩放下使用真实历史套图和空态验收。最大化1560×992截图中，四格上下各50逻辑像素，单大图各34。窄窗1085×975中两模式上下留白差1逻辑像素。恢复窗口及四格切到相同方向的大图时，已打开的浮层随星芒调整位置。点击另一方向后旧浮层按既有规则关闭。四格、单大图、最大化与窄窗的浮层均见紫色大星。独立验收实例均已退出，窄窗使用的QA窗口几何已恢复。

本次代码和资源的差异仅为2D布局、浮层星芒资源及对应布局测试。56份受测文件与最终构建清单一致，139份原资产逐SHA一致。新增2D／3D任务0，96份QA业务记录的文件集合一致。既有智能历史的一个Job有字节差异，与上一轮独立核对保留同一条记录。完整截图与收据见`.tmp/dev/evidence/advanced-2d-card-ux-20261125/vertical-center-and-header-star/verification.json`。其他DPI及跨屏沿原未验项。


- 2026-11-25 用户确认高级模式2D页面视觉验收成功，并授权将本地改动形成本地提交。提交纳入本专项实现、测试、资源和维护文档，共44份文件。33份变更代码、测试和资源均与Windows运行树`20261125-124303-615`的构建清单逐SHA一致，完整清单核对56/56。复用该版本实窗和匹配的AdvancedCreation 104/104收据，前序112条用例的85通过／27部分按原证据保留。后续3D页统一预览的请求另列为分析事项。

<a id="advanced-complete-design-preview-20261201"></a>

#### 2026-12-01 高级模式设计图完整预览

沿 `ADV-2D-04`／`ADV-2D-05` 在 `codex/team/integration` 本地实施，基线 `14fd22a47f`，复用本机 Windows 构建目录。用户确认恢复单图外框和原卡片控件布局，最终变更落在 2D／3D 中栏共用的 `ViewCard` 图片准备与绘制。`ViewCard` 用原卡片控件位置计算可用图片区，复用现有等比居中绘制。四格和单图按原基准尺寸、比例和居中规则布局。星芒、渐变、缩略图、勾选和状态按原卡片规则显示。Session 持有建模方向，Host 按选图版本准备确认计划。

使用同一张1672×941跑车设计图对照1.0.5安装版。200% DPI下四次卡片坐标逐项相符，单图外框均为1096×1480物理像素，修复后图像按原比例显示为1048×590。标题和缩略图位置、3D勾选、星芒、双击和缺图均有实窗证据。补验竖图、方图及窄窗。布局3/3与位图4/4定向测试通过。本机当前仅识别200%屏，100%实窗和双向跨屏待设备条件。[本轮实窗](../../.tmp/dev/evidence/advanced-preview-retain-frame-20261201/result.json) · [上一轮宽框记录](../../.tmp/dev/evidence/advanced-full-preview-20261201-110139/index.html)

返回点为原实窗回归试点。夜间历史导入诊断保留原记录。

<a id="advanced-3d-shared-design-preview-20261125"></a>

#### 2026-11-25 高级模式3D设计图预览与选图

本地提交 `10b59a69de626132ab7b44b0e0831e7b7a298dbe` 在 `codex/team/integration` 保存用户验收的2D实现、测试、资源和相关文档，共44份文件。对应Windows运行树`20261125-124303-615`及AdvancedCreation 104/104收据已经核对。本轮用户授权实施和Windows实窗验证 `ADV-2D-04`／`05` 的3D输入预览补充。`AdvancedCreationWorkspace` 已将输入阶段的两页统一到已验收的中栏预览，并按用户追加确认移除3D卡面及缩略图悬停蒙层。原任务视图接管生成、加载、停止、失败和已有模型。

- 两页共用同一次创作的四格／单大图和当前预览视角。在3D输入阶段，四格保留260×350 DIP、间距8和整组居中。单大图沿用548×740 DIP、图内缩略图和居中。两页使用同一个可视预览区及底部模式栏，避免状态提示或模式栏显隐改变图片坐标。首次自动跳Tab也读取当前预览模式。3D显示输入时也可切换展示模式，返回2D时保留模式与方向。3D生成、加载、停止、失败及结果按现有任务视图显示，已有模型后的改选继续走方案A原确认窗。
- 3D四格沿用点卡片选中辅助方向、双击看原图，套用新卡片样式并保留选中描边和右上勾选。3D单大图在每个底部缩略图右上角常显独立勾选框。点缩略图主体切换大图，点勾选框只切换该方向是否参与建模。白色缩略图描边用于当前正在查看的方向，带勾状态用于建模输入。2D用原预览操作和局部星芒。主视角可用时勾选锁定，缺失时显示占位及原提示，辅助只能加入可用图。仍处于已选状态的失效辅助可以取消。
- 落点在 `AdvancedCreationWorkspace`，把卡片外观与点击权限分开。新版卡片的图片区域目前缺少3D单击分支，直接放开3D的新版布局会丢失选图。`AdvancedCreationSession` 持有建模选择和资格，两个预览模式用同一选择投影，显式勾选以原选择动作更新。原首次默认选中可用图、用户已有偏好、确认计划的版本校验与Tripo／YOYOClaw的单多图路由继续由现有链路处理。
- 主要风险为36 DIP缩略图的两个命中区、四格单击等待系统双击以及图像状态和选中状态错位。缩略图勾选范围固定且优先命中，勾选和预览分开防连点。四格保留原双击保护，单大图角标用显式点击即时显示勾选。只在图片、尺寸或DPI实际变化时准备位图。验收覆盖同一套图两种模式的手动与首次自动切Tab、空图／失效图／只读、大图预览与勾选隔离、双击、窄窗／DPI、1～4图确认的实际方向及当前版本、已有结果与方案A取消。

实施状态为本地已实现，完成本轮UX的定向实窗验证。运行树收据 `20261125-144710-521`、C++收据 `20261125-150025-902` 的源码身份相同，`AdvancedCreation` 105/105 通过，AI集成锁校验通过。源代码和测试在 `codex/team/integration` 工作树，基线为 `10b59a69de`。改动在Workspace、预览几何、Session选图入口、测试及维护文档。

- 独立配置中用真实历史套图检查四格和单大图跨Tab保持位置和视角。对最大化与窄窗截图做区域配准，两模式的图像位置均无偏移。3D悬停图像亮度保持，2D保留渐变与星芒。3D四格单击改选、双击查看原图，单大图角标双击仅切换一次勾选。缺图角标仍捕获点击，缩略图主体可查看失败占位。窄窗实测截图1085×975。
- Tripo、YOYOClaw分别验证仅主视角和主／左／后三图的实际确认范围，四次均取消。历史模型加载和方案A改选取消通过。验收时段的本地日志只有计划准备和正常退出的POST，未创建新3D任务。对比的28份组记录、42份操作记录、76份设计版本记录一致。16份旧Job中，另有一份无关的历史Tripo Job在窄窗启动时重写了JSON，未获得可精确重建的改写前内容。详见 `.tmp/dev/evidence/advanced-3d-shared-preview-20261125/verification.json` 和同目录截图及像素对比。
- 本轮未发起新设计图生成，首次真实生成后的自动切页由既有导航逻辑和定向测试覆盖。实窗未重跑该路径、跨屏DPI和新3D任务执行。原112条验收覆盖的85通过／27部分作为前序记录保留，本轮新增 `A2D-PRE-06a`～`06c` 的证据单独记录。已更新需求第7、8节、架构状态表、开发设计和测试用例。

<a id="advanced-2d-legacy-view-eligibility-20261125"></a>

#### 2026-11-25 高级2D历史四图与星芒反馈自测

`ADV-2D-02`／`ADV-2D-06` 分析完成。用户截图为历史四图套图，11月17日仅以主视角原图生成了四个方向，现有效原图仍只有主视角。11月25日15:21的四次左栏全范围计划都只有主视角，日志为准备计划。截图对应套图的当前四份设计版本仍来自11月17日的首次任务。当前按已确认的原图方向定范围，左栏的行为符合第5节。局部发送同样要求图片模式有该方向原图，见第9.2节。

星芒反馈缺口已定位。有历史设计图的卡片悬停仍会绘制星芒，但缺对应原图时 `local_enabled` 为假，点击无法到达已有资格提示。四格和单大图共用该条件。基线 `10b59a69de` 已有此行为。本轮登记待评审的验收分支：仅有主视角原图但存在四张历史设计图，核对左栏确认范围、辅助星芒不可用原因和主视角局部入口。产品代码维持本轮分析前状态。

<a id="advanced-2d-prompt-label-and-local-star-20261125"></a>

#### 2026-11-25 去除描述标签并扩大星芒可用范围

用户授权修改 `ADV-2D-01`／`06`，取代固定「全视角」标签和局部图必须有同方向原图的旧要求。描述框保留文本和原字节计数，左栏批量范围继续由本次原图或纯文字输入确定。历史四图的辅助设计可直接作为本方向编辑基础。失败卡用本方向原图或可用的主视角参考，纯文字无参考时用有效的全局或局部文字重试当前方向。空白未生成卡不进入局部请求。已有辅助原图却缺主原图时，发送阶段仍提示补主图。保持单方向、单次生图上限和原命令及回执保护。

单代理在 `codex/team/integration` 工作树交付。`20261125-161114-874` 的Windows运行树与 `20261125-160716-320` 的AdvancedCreation 106/106收据源身份一致，应用侧车也核对了文件内容。142项高级多视角Python离线测试通过。真实主窗口的独立配置复核了无标签描述框、无对应原图的历史左视角四格浮层及右视角单大图浮层，还有无后视角原图的失败卡浮层。批量确认只列实际上传的主、左视角，取消后未执行生成。实际供应商生图未在本轮验收，单次调用和目标冻结由离线用例覆盖。证据见 `.tmp/dev/evidence/advanced-2d-local-star-20261125/verification.json`。需求、架构、开发方案和用例已同步。

<a id="advanced-2d-supplier-recovery-block-20261125"></a>

#### 2026-11-25 高级2D局部任务待核对后无法继续生成

`ADV-2D-06`／`A2D-SAFE-01` 自测分析完成。11月25日16:21:55（北京时间），截图对应套图的主视角局部计划准备成功，本地侧车受理操作 `65391bc8-2175-4b66-9384-386359bf63c5`（202）。16:22:16，图像请求在约22秒后记录TLS连接中断（`SSLEOFError`、`image_connection_failed`）。任务记录无供应商请求ID或暂存结果，主视角当前图保留。侧车将视角保存为 `ambiguous`、操作保存为 `recovery_required`，并释放活动任务指针。16:24同组的三次计划返回409。证据为本机侧车日志第284～308、311～313行及对应Operation记录。供应商实际处理状态未知。

局部发送在Session判为待核对，批量生成在Application准备计划时拒绝。卡片将待核对显示为「生成失败」，仍允许打开星芒浮层。界面「核对本次请求」只绑定本地待受理回执。已受理的操作进入供应商结果未知时，已有的按视角恢复方法未绑定到界面，且现有恢复只处理可取得的结果或本地回执，当前纯 `ambiguous` 记录仍会保留。相同门禁和界面条件在扩大星芒范围前已存在。本轮留在分析阶段，接受条件为区分可直接重试的明确失败和待核对、待核对可见对应恢复或结束路径、保留原任务及旧图。前序星芒实窗验证仅覆盖开浮层，供应商异常恢复仍待专项验收。

##### 请求参数复核与显式重试方案（待用户确认）

11月25日追加核对了两次星芒任务。桌面向本地侧车提交当前设计版本、视角、草稿和局部描述，执行请求用计划ID查找已保存输入。按原操作的冻结数据及同一运行树的组装逻辑离线重建请求。16:21:55主视角使用当前主设计图和主原图，重建3,698,739字节。16:50:23左视角操作 `a87ff5df-a66e-49e5-bcc3-66f7e9c03e10` 使用当前左设计图，该方向没有原图，重建2,035,238字节。参考图与记录校验一致，重建大小各与本机侧车日志第286、318行一致。两笔均为 `gpt-image-2` 的 `/images/edits` 单张输出，空用户描述由系统编辑提示补足。第307～308、339～340行均记录约21.8秒后TLS连接中断，未记录HTTP状态或供应商任务ID。两组都已结束本地执行，无该次暂存结果。供应商是否收到完整请求及断开位置仍待其记录确认。

建议在高级2D星芒与左栏入口使用同一失败处置。明确失败时用Toast显示原因并恢复点击。实际中断、结果未知且本地执行已结束、没有可恢复回执或图像时，Toast说明原请求结果未知，用户可在原套图显式发起新任务。保留原任务、旧设计图及失败证据。存在可恢复结果时优先用原任务取回或发布结果，明确恢复失败时恢复用户重试。执行期间应用原防重复检查，仍按原入口确认方式，保持每次局部仅一方向。新任务受理后用任务ID、输入版本和设计版本限制晚到写入。原远端状态未知时，再次显式发起可能产生另一笔供应商任务。实现与验收以用户确认为前置。验收范围为两份现有待核对记录、普通失败、已有结果恢复、双击防重复及旧结果晚到。

##### 同日智能与星芒成功请求对照

11月25日16:59:43智能模式Job `225af207-e47b-4ec2-bb3c-65f7f2613e28` 通过同一侧车进程、GPT配置和 `/v1/images/edits` 地址生图，22,390毫秒后HTTP 200。它用 `image` 字段上传一张442,623字节的PNG，整个请求459,219字节。随后同一进程在17:07:57、17:08:36和17:12:53分别受理历史套图的后、左、主视角星芒任务 `d64f9406-5adc-4401-9c66-9ea336213b1a`、`42b84f6d-2cb4-4f1b-a8f2-b3b16883805c`、`4e89f577-165a-4e1f-a852-b14e7cee5cdd`，三笔HTTP 200并分别发布新版本。对应日志为第346、361、621、641、648、671、677、705行。主视角星芒的第二张参考图与智能模式归一化PNG的SHA一致。

用安装版的组包逻辑和五笔任务保存的输入离线重建，大小逐笔与日志一致。星芒的模型、`n=1`、`size=auto`、`background=opaque`、`input_fidelity=high` 和 `image[]` 字段一致。质量设置在同一侧车进程中读取，日志未单独记录该字段。成功和失败来自不同套图，实际图像和全局描述不同，局部描述均空。失败的主／左请求大小为3,698,739／2,035,238字节，成功的后／左／主为2,054,520／1,887,799／2,513,978字节。成功覆盖单参考图、双参考图及大于2,035,238字节请求。11月24日21:07:09独立实窗同地址上的 `6a03a0a3-ec6c-4c2f-b7a5-eb5e674e7a29` 两处用户描述为空也成功，3,604,975字节，HTTP 200。证据保留于前序QA日志第2676、2698行。

故障阶段补证：两次异常链均为 `URLError` 内含 `SSLEOFError`，日志 `_ssl.c:2427` 对应 CPython v3.12.13 `Modules/_ssl.c`（源文件blob `aae4dc323dd6467307f8092ee3f47e61a022c1f7`）中 `SSL_write_ex` 失败后抛错的位置。安装版 `Lib/urllib/request.py` 与相同版本上游一致，原始 `OSError` 在发送请求的调用内封装，读取HTTP响应在该调用之后。两次均可定位到HTTPS写入中断，未记录已写入字节或远端接收状态，请求差异未支持将故障归因到某个字段。此轮复用用户实窗成功和失败记录及离线重建，原两套失败记录仍在待核对。显式重试方案继续按用户确认后实施。

<a id="advanced-creation-ux-follow-up-20261125"></a>

#### 2026-11-25 高级创作五项整改和 Windows 发版巡检

本会话在 `codex/team/integration`（基线 `10b59a69de`）复用 `UX/ADVANCED-MULTIVIEW-20261107` 记录。用户明确长度项只换显示文案，并确认实施五项。以下保留方案及实施证据，前序验收缺口照原编号追踪。

1. `ADV-2D-01`／`A2D-LOC-07` 描述长度仅在界面显示中将「2000 字节」改为「2000 字符」。现用路径八条，高级三条（计数悬停、框下超限、中央输入提示），智能两条（计数悬停、润色前超限），共用生成 Toast 一条，以及润色平台请求、结果超限提示各一条。旧界面分支另有计数单位和悬停两条。侧车返回的超限提示可由桌面按原错误码映射文案。计数值、UTF-8 2000 字节阈值、原超限校验及提交口径均沿用，再次验收中英文混排的边界和保留原输入行为。剩余风险是「字符」容易理解为实数文字个数，建议计数提示保留以容量计数为准的说明。此前放宽到 2000 个 Unicode 码点的建议由此决定替代。
2. `ADV-2D-04` 已有模型后点击「重新生成」的 3D 确认框，缩略图下方只显示「主视角(必选)」「左视角」「后视角」「右视角」，取消名称后的状态尾注，图内空位、主视角锁定和辅助图资格沿用。说明区改为按折行内容排版，最后一行和底部按钮建议留约 16 DIP。验收 Tripo／YOYOClaw 的单图与多图，覆盖 1～4 张、准备中／可确认／错误、长模型名及高 DPI；确认摘要、选图及按钮状态匹配实际请求。
3. `ADV-2D-06` 星芒浮层空框打开即显示现有提示文字，输入或粘贴后隐藏，清空时恢复。提交中稳定绘制，避免焦点切换或禁用编辑框造成提示闪现。占位文字与实际输入分开。空局部描述仍按原规则可直接提交，成功受理后关闭，校验或提交失败保留正文。验收中文输入法、粘贴、清空、空框发送、失败后继续编辑。
4. `A2D-PRE-15` 双击设计图的大图弹窗支持滚轮缩放和左键拖动。打开时等比居中并适应窗口，滚轮以光标位置为锚点，建议上限为适应窗口大小的 4 倍。放大后可拖到各边，缩回适应尺寸时复位。后台解码和缓存仅服务当前设计版本，交互只重绘。验收四格／单大图入口、横竖图、连续滚轮和拖动、调整窗口、高 DPI 及拖动中关闭或失去鼠标捕获。
5. `ADV-2D-06`／`A2D-SAFE-01` 同一套图在高级 2D 失败后可重试。明确失败以 Toast 告知并恢复符合原输入条件的星芒／左栏入口。结果未知时，仍在执行的维持防重，有原回执或图像的优先恢复原结果，本地已结束且无可恢复结果的提示原结果未知并开放显式重试。既有星芒仍直接提交当前方向，左栏仍走原批量确认；新任务只由用户再次提交产生，原任务、旧图及失败证据保留，晚到结果按任务和版本隔离。风险是远端可能已受理旧请求，显式重试可能产生额外用量。两份原待核对记录、明确失败、可恢复结果、执行中防重和晚到结果纳入验收。现有失败和成功的对照指向 HTTPS 写入中断，当前 API 请求格式沿用原实现。

确认后先补失败恢复的定向用例，再实现五项并用完整匹配的 Windows 运行树和独立配置实窗核对。真实供应商调用按本节确认的上限。

2026-11-25 用户确认统一实施和独立 Windows 实窗验收。五项验收后，对高级模式主流程做版本前体验巡检并单列问题。该附加环节仅记录问题，由用户决定新增修改。本轮 Tripo 三维生成调用上限为 5 次，其他模型按验收需要调用。负责会话为当前会话，保留同分支已有未提交工作。

定向回归通过。最终 Windows 收据 `20261125-191633-497` 为 PREPARED，源码身份 `0921a9231d7804bdf5541207eae747fb80e029b31995c175a13486bffca81ba5`，与 C++ AdvancedCreation 106/106 收据 `20261125-191749-058` 一致。交付时逐文件核对，验收后仅六份方案／验收文档内容发生变化，原生与侧车代码均与实窗版本一致。Python 高级定向 110/110、侧车合同 82/82，集成锁检查通过。初次 C++ 用例中的旧门禁预期已按确认行为更新。初次 Windows 静态覆盖层未显示占位，改为在原生编辑框内绘制后，空框、中文输入、清空、空提交均复测通过。

独立配置实窗由 PID 39388 与 49292 完成。长度混合输入的 2001／2000 及新文案、2000／2000 可确认且取消未提交均已观测。3D 重新生成框核对 1～4 张的名称、主视角锁定、YOYOClaw 长模型名及摘要。四格和单大图均能双击，四格实测等比显示、滚轮定位、拖动和复位。两个原待核对组在副本实窗分别经星芒与左栏成功提交，另补原左视角星芒精确单张。两份旧失败回执保留原字节，副本所对应的六份原记录逐 SHA 一致。内部异常恢复、迟到覆盖和执行中防重另由定向用例提供证据。高 DPI／跨屏、真实中文输入法组合态和逐帧闪烁尚未独立实窗验证。

真实生成 Tripo 2/5、YOYOClaw 2 次，四条 3D 路径均 ready。Tripo 主图 task `01d9b88c-c747-4ceb-8855-020012244283`、四图 `9cc4aeef-89e1-40a9-8047-dc7b2de64baf`。YOYOClaw 主图 `1517129016829583360`、主加后 `1517128057051193344`。Tripo 两条均记录模型轮廓点云。GPT 设计图 10 次，包含两套历史重试、普通失败回归、全新纯文字首次 4 张、双原图 2 张及纯文字后视角双击发送仅受理 1 次。

发版巡检确认，新建纯文字在前三张成功时仍停 2D，全部成功后自动 3D，四格默认勾选四张。四格卡片和单大图的缩略图复选框均可改选，返回 2D 后再局部生成仍留 2D，手动回 3D 保留模式、当前方向和原两张勾选。双原图的主左两张实际成功且无后右产物，替换左原图只清空中央左设计图，主图版本不变。YOYOClaw 单图成品进入工作台，原生检查通过并返回高级创作；多图成品可从历史重新加载。实窗截图、任务身份和原件校验见 `.tmp/dev/evidence/advanced-ux-retry-20261125/verification.json` 及同目录 `window-steps.jsonl`。

巡检遗留问题仅登记。① 首轮和最终版均在高级 3D 成品页退出时异常终止，最终版的 Windows 转储已定位到页面销毁回调。② 有主原图且仅左视角结果未知时，批量成功只更新主图，左卡仍未确认，既有 3D 资格仍拦截，需在失败方向用星芒。页面提示可改得更明确。③ 四格的卡身点击等待本机 500ms 的双击判定，实窗首帧未变化、随后更新，单图复选框直接更新。未测出用户曾描述的约 2 秒持续延迟。④ 历史列表缓存为空时只显示占位，打开套图后图片补齐。替换左原图后历史列表还保留旧左缩略图，点击刷新立即消除，中央预览和持久版本已正确清除。

##### 两项高优先级发现的原因

退出异常。首轮独立实例 PID 39388 在 19:15:54 记录访问违规，Windows 转储与应用栈一致。最终实例 PID 49292 在 19:52:18 也异常终止。上一轮只查了应用日志，补查 Windows 转储确认两次退出均异常。最终转储使用 GUID 和 Age 236 相同的 PDB 定位，`wxWindow::~wxWindow` 销毁高级页面时仍进入绑定了裸 `Impl` 指针的隐藏回调。`Impl` 成员已经析构，现有 `shutdown()` 未解绑这两处 `wxEVT_SHOW`。调用链进入 `set_presented(false)`、`close_local_popover()` 和 `LocalDesignPopover::clear()`，最终在失效输入框的 `ChangeValue` 中触发纯虚函数调用并终止。首轮对应 PDB 为 Age 235，原栈的九个窗口消息和事件分发帧与最终版按模块地址偏移对应。当前基线已经含该绑定和析构顺序。证据在 `.tmp/dev/evidence/advanced-ux-retry-20261125/exit-analysis/49292-exit-stack.txt` 及 `verification.json`。

重试后不能建模。原套图只上传主原图，左视角旧图仍有效，但最新局部请求 `a87ff5df` 因连接中断留下 `ambiguous`，活动任务指针已清空。左栏 `all_inputs` 按原图仅计划主视角，`3c614887` 成功后左视角最新尝试仍指向原记录。桌面 `Session::eligibility_for` 遍历整套四个方向，禁用 3D 生成及重新生成。侧车 `AdvancedMultiviewModels.prepare` 同样遍历整个方向集合，即使只选主图也会拒绝。此终态无可恢复图像，界面不会提供核对原请求入口。左视角的星芒操作 `790346a3` 成功后刷新此方向的最新尝试，原回执保持不变。按终态未知、实际活动和可恢复结果三个场景区分后续验收。

本轮仅进行原因核实和证据更新。两项修复仍待授权。

<a id="advanced-model-admission-audit-20261126"></a>

#### 2026-11-26 高级模式 2D 成功后 3D 准入复核

沿 `UX/ADVANCED-MULTIVIEW-20261107` 与 `ADV-2D-06` 记录。分支 `codex/team/integration`，源码 `5d43bcaed3`。本轮为诊断，保留 Windows 安装包验收和高级创作原专项的返回点。

- 局部补图。现场 V1.0.5 是 GPT 失败后切换 YOYOClaw，主图发布成功但组级提交快照仍为 GPT。离线复核了修改全局描述与风格后仅补主图的分支，主图已使用新输入，其他方向保持待更新，仅选主图仍返回 `draft_changed`。[本地侧车准入](../../tools/ai/advanced_multiview_models.py#L87)
- 草稿格式。已有套图只改描述，保留首尾空白，再按全范围重生成。离线复核四个新版本都发布成功且输入批次标识不变。侧车去除首尾空白后可准备建模，桌面当前会话仍保留原文并报 `draft_changed`，重新打开同一已保存套图后通过桌面准入。[桌面草稿合并](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationSession.cpp#L300)
- 风格切回。成功出图的风格 A 改成 B 并保存，再改回 A 并保存，两次之间未生成。离线复核四张图的成功版本未换，草稿已与原提交一致，但待生成标记仍包含主图，两端继续阻塞。[保存草稿](../../tools/ai/advanced_multiview_application.py#L53)
- 恢复边界。已成功的主图仍会被未选辅助图的 `result_saved` 或 `result_pending` 阻塞。现有需求及测试明确保留有可恢复结果的整组保护。已终止且没有可恢复结果的辅助图可取消勾选。[恢复保护用例](../../tools/ai/test_advanced_multiview_models.py#L226)

验证使用现有 Python 多视角离线 fixture 和按当前 `AdvancedCreationSession.cpp` 单独编译的 Windows 状态探针。未发起真实生成或进行实窗验收。后续若实施，需覆盖实际选中的成功版本、草稿规范化、风格回退和选中旧视角的拒绝用例。修复未授权。

##### 按当前选中的设计图提交 3D（方案评估）

用户提出在高级模式中，首次「生成 3D 模型」与已有成品后的「重新生成」使用同一规则。当前套图有已发布且可用的主设计图即可单图建模，也可加入已勾选的辅助图。2D 描述、风格、供应商和模型选择用于下一次出图。上述字段的编辑、保存和组内待重生成标记拟从 3D 准入移出。该规则可覆盖现场供应商切换、描述空白、风格切回以及只补主图的四类误拦截。

- 进入高级 3D 页时，尚无选图记录的套图默认勾选当时所有可用的设计图。主视角锁定为必选，左、后、右可分别勾选或取消。同一套图在 2D 和 3D 页面间切换时保留用户的选择。已有模型可在「重新生成」确认窗内改选，提交以最终确认的勾选为准。
- 3D 供应商请求已经由确认的图片文件和 3D 选项组成。实施时桌面两入口、侧车计划及计划回执校验须同步。首次建模现在以前置保存 2D 草稿开始，确认窗还比较组修订和草稿字段，需要避免无关草稿变更误报为设计图变化。2D 待更新信息有自己的出图、历史与引导消费者。3D 以本次确认的视角、版本与内容校验值保留历史来源。
- 继续核对所选版本和文件、3D 供应商可接收的图数、在途请求和重复提交。确认期间实际图片变化时重新确认选图。替换或删除上传原图会清空对应当前设计图，此时按现有可用图选择。旧主图与新辅助图混用可能影响成模效果，由现有选图与确认交互给用户决定。
- 已结束的未选辅助图有结果待恢复，目前仍触发整组阻塞。建议评估按所选视角限制建模，并保留原回执。2D 恢复入口当前只检查活动 2D 操作，若放开整组限制，应覆盖恢复与 3D 任务同时开始、晚到结果发布、原任务可恢复和防重。待核对受理与真正执行中的状态继续由任务保护处理。

2026-11-26，`codex/team/integration`／`5d43bcaed3`。检查当前源码和六项现有 Python 离线用例，6/6 通过。结论为方案评估，实窗和实施待续。

<a id="advanced-3d-selected-design-approval-20261126"></a>

##### 高级 3D 按实际选图生成审批清单（已审批）

沿 `UX/ADVANCED-MULTIVIEW-20261107`／`ADV-2D-06`，适用 `codex/team/integration` 本地源码 `5d43bcaed3`。本轮交付审批清单。之前的 Windows 安装包、设置和高级创作实窗验收各沿原返回点。

**需求修改点**

| 操作 | 新规则 |
| --- | --- |
| 进入「生成 3D 模型」页 | 当前套图有已发布、可读取、版本已核对的主设计图就具备选图条件。首次没有选图记录时默认勾选所有可用的设计图。主视角锁定为必选，左、后、右可独立选中和取消。仅主图走单图建模，主图加辅助图走多视图建模。 |
| 切换页面、重画某个视角 | 同一套图往返 2D 和 3D 时保留用户的勾选。按已有习惯，某个视角首次可用时默认选中，已经手动取消的方向即使重画也保留选择。确认窗按这次打开时的选图进行确认。 |
| 修改描述、风格或生图供应商／模型 | 这些字段保存后用于下一次 2D 生成。3D 可用页面上已有的成功图，无需先保存这份 2D 草稿或清除 2D 待重生成标记。即使新图和已有图属于不同批次，也由用户决定如何勾选。 |
| 首次「生成 3D 模型」与已有成品后的「重新生成」 | 两个入口共用同一准入规则。首次沿用 3D 页的选图，已有成品可以在原确认窗改选。一次确认锁定所选方向、图片版本和 3D 参数，最多提交一笔新 3D 任务。取消确认回到此前的选择。已有 3D 历史仍关联生成它时使用的图片。 |
| 替换或删除上传原图 | 当前行为会清除对应的设计图。3D 只使用当前还有效的图。若主设计图已被清除，需要先得到新的主设计图。未受影响的其它图仍可按规则选用。 |
| 查看待恢复或做到一半的套图 | 建议收窄旧规则。若只有已结束且未选中的辅助图待恢复，保留这张图的恢复入口，允许用其余有效图片建模。暂存结果要成功发布后才能作为新设计图使用。同一方向保留的上一张成功图需要仍是页面可选且能核对的当前版本。实际仍在生成、停止、恢复或请求受理待核对时，继续应用现有等待和防重保护。 |
| 找不到主图或所选图片有变化 | 提示缺少可用的主设计图、具体哪张图片无法使用，或请重新确认变更后的选图。3D 服务可用性、供应商支持的图数、工作台只读和任务身份继续校验。 |

依据为[选图状态](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationSession.cpp#L343)、[重新生成确认过程](../../src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp#L2874)及[3D 实际输入](../../tools/ai/advanced_multiview_model_workflow.py#L41)。手动进入 3D 可以使用部分视角。2D 首次成功后自动引导切页沿用现有策略，提交 3D 仍由用户确认触发。

**现有缺陷与限制**

| 现象 | 代码原因与证据 |
| --- | --- |
| V1.0.5 现场 GPT 失败后换 YOYOClaw，主图重生成成功仍报「输入已修改」 | 单视角生成不更新整组提交记录。桌面和后台却拿整组旧供应商和模型核对新草稿。现场日志及离线检查见[本次诊断](#advanced-model-admission-audit-20261126)。 |
| 改全局描述和风格，只补主图成功，单图建模仍失败 | 与上项使用相同的整组校验。离线复核主图已使用新输入并发布，后台仍报 `draft_changed`。 |
| 整组成功后，描述首尾空白导致误报 | 离线复核四张新图均发布成功。后台去除首尾空白，桌面仍逐字核对输入原文，重新打开同一套图后通过桌面准入。 |
| 风格 A 改为 B 并保存，再改回 A 并保存，原图仍被标记待生成 | 离线复核原图片版本和风格都已匹配。两次保存留下待重生成状态，导致 3D 再次拦截。 |
| 后台尚有辅助图待恢复，未选它也无法建模 | 当前桌面和后台明确按整组拦截。这是旧恢复规则，拟按新需求收窄。本地任务已结束但结果未知，与仍需核对是否受理，是两种状态。 |
| 只修改 2D 草稿也可能干扰 3D 选图和确认 | 源码显示首次建模先调用草稿保存，确认还比较草稿、整组修订和输入批次。无关保存或修订变化可导致拒绝、要求重新确认或误报「输入已修改」。这是额外的源码风险，暂无本轮实窗记录。 |

**拟删除及合并的代码**

| 文件与位置 | 计划调整 |
| --- | --- |
| [AdvancedCreationSession.cpp](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationSession.cpp#L415) | 从 3D 视角可用性和建模准入删除对整组草稿、整组上传列表及风格待重生成标记的判断。继续按当前视角的真实失效状态、图片文件、可见版本、可用主图和选图数量判定。首次建模和重新生成复用这一判断。 |
| [AdvancedCreationFeatureHost.cpp](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationFeatureHost.cpp#L821) | 删除首次建模必须先保存 2D 草稿的步骤。复用两个入口的选图、3D 参数、建模计划请求和计划校验。草稿照常保存，建模确认只依赖本次套图、选图版本、3D 参数和执行状态。无关草稿保存导致组修订变化时，可在相同图片仍可用的前提下刷新计划。 |
| [AdvancedMultiviewClient.cpp](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedMultiviewClient.cpp#L35) 与 [advanced_multiview_models.py](../../tools/ai/advanced_multiview_models.py#L66) | 删除 3D 请求对当前 `draft` 的依赖、侧车的整组草稿比对及确认回执与当前草稿相等的判断。把 `pending_views` 的 2D 补图标记与实际已失效的图片区分。按精确选图和 3D 参数校验准备及执行两个阶段，收窄仅因无关草稿修订或输入批次变化而拒绝的逻辑。 |
| [advanced_multiview_runtime.py](../../tools/ai/advanced_multiview_runtime.py#L92) 与 [3D 恢复限制](../../tools/ai/advanced_multiview_models.py#L59) | 待审批的恢复范围在桌面、准备及执行阶段同时收窄。若已结束的辅助图待恢复时允许另外建模，2D 恢复入口也要检查同组 3D 活动，避免当前仅靠整组限制形成的互斥失效。保留原回执和待恢复文件。 |
| [高级页状态文案](../../src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp#L3234) 与 [共享提示](../../src/slic3r/GUI/AI/ModelGeneration/GenerationActionFeedback.hpp#L44) | 清理高级 3D 入口因改 2D 草稿而出现的重生图提示及失去调用方的分支、参数和导入。3D 卡片按当前图片可用性显示。2D 页继续显示真实出图状态。共享提示仅在核实全部消费者后清理。 |

`latest_submitted_draft`、`pending_views`、`input_epoch`、`inputs_match_results()` 与自动保存仍服务于 2D 任务范围、草稿恢复、上传失效和首次引导。继续读取现有历史及 3D 图片快照。新建模任务以实际图片版本为来源依据，兼容所需的旧任务描述字段取自可追溯的生成记录。前端与侧车一并更新。智能创作、工作台导入和切片各走原有业务入口。对应的测试更新原先强制先重生图的预期，同时覆盖选图和并发保护。

**交互与兼容风险**

| 风险 | 验收时应看到的行为 |
| --- | --- |
| 新主图和旧辅图造型不一致 | 用户在原有预览和确认界面看到本次方向和张数，可以取消辅助图后直接用主图。混用可能影响成模质量，选择由用户决定。 |
| 切回页面或结果刷新时覆盖手动勾选 | 同一套图保留勾选，已取消的方向重画后仍保持取消。确认期间不静默加入图片。 |
| 画面暂留旧缓存，但后台的当前图片已变 | 按视角核对版本及文件摘要。只有无关草稿变化时继续处理。所选图实质变化时请用户重新确认。已存成品按自己的原图快照展开。 |
| 2D 恢复、3D 提交或双击同时发生 | 检查准备、执行和恢复入口的忙碌与任务身份。重复确认只关联同一任务，晚到的 2D 图片不覆盖已确认的 3D 输入。 |
| 2D 自动保存、首次引导或旧历史回归 | 用已存历史核对草稿、2D 按钮、首次引导和旧 3D 重开。匹配版本实窗核对智能创作与进入工作台，出现需要更改共享业务的影响时单独提请审批。 |
| 桌面与本地服务版本混用 | 安装或升级时同时更新桌面和本地服务。用既有历史套图及成品检查读取与重开。 |

**核心验收**

1. 用主图和主图加辅助图验证首次建模、默认勾选、主图锁定、辅助改选和跨页保留。已有成品验证重新生成时改选及取消。
2. 重放切换生图供应商、全局描述或风格只补主图、首尾空白和风格切回四个场景，能进入 3D 确认并冻结实际选中的图。另测修改 2D 草稿尚未保存时使用已有图。
3. 验证只有辅助图、主图损坏或来源已清除、选中图在确认时变化、供应商不支持本次图数等真实拦截。确认一笔 3D 任务冻结精确的视角、图片版本、摘要和参数。
4. 验证未选辅助待恢复、仍在运行和受理待核对三类状态。检查恢复和提交并发、双击防重、历史模型重开及工作台交接。

此前的六项离线测试用于确认旧版本行为。本轮审批清单据源码复核编写，新规则的实施和实窗验收以审批为前提。

2026-11-26 已补交[开发方案](ui-redesign/2026-11-24-advanced-2d-description-preview-development-design.md#a2d-selected-design-model-development-20261126)和[转测核心用例](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#a2d-selected-design-model-core-tests-20261126)。本次转测以 4 条连续实窗和 3 组定向离线回归为验收范围。沿用 V1.0.5 并以新构建标识区分。用户于 2026-11-26 回复「开始实施」，授权按方案推进，实单上限为 1 次 2D 加 2 次 3D。已实现桌面首次生成和重新生成的共同校验、侧车按所选版本校验及同组恢复互斥，正在执行定向回归。

2026-11-26 实施完成，Windows x64 转测候选已生成。桌面两入口使用同一套选图、计划和提交校验。侧车新计划按已发布的图片版本和摘要建模，旧计划及历史快照继续读取。已结束且未选的待恢复辅图不阻塞建模，同组执行与恢复互斥。

- C++ `AdvancedCreation` 107/107，Python 高级多视角 149/149，AI 集成及打包校验通过。首次编译时补充了维护文档，源码身份检查要求复跑。固定快照后完成验证。C++ 首轮发现旧门禁和旧计划格式断言已不适用，按新规则更新后 107/107 通过，保留缺图、换图、过期和任务保护的断言。
- 源码快照 `8acd762233c42db44424c598f1210d9fc86721f5abc588eac7134bb57c87d70b`，EXE 的文件及产品版本均为 `1.0.5.0`。[Windows 安装包](../../.tmp/dev/package-advanced-selected-views-20261126-r1/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-8acd762233_x64.exe) · [便携包](../../.tmp/dev/package-advanced-selected-views-20261126-r1/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-8acd762233_x64_portable.zip) · [验证记录和哈希](../../.tmp/dev/evidence/advanced-selected-views-20261126/validation.json)。包内桌面 EXE、DLL 和三份侧车模块一致。
- 自动审批拒绝了复制候选程序到隔离目录并启动的命令，返回「blocked by policy」。四条核心实窗和标准用户安装验收仍待执行。真实供应商调用为 0。测试数据副本在 `.tmp/dev/data/advanced-selected-views-20261126`，原样本和正式安装保留。后续在可运行候选的独立 Windows 环境补验。

<a id="advanced-3d-job-state-save-failure-20261126"></a>

2026-11-26 用户现场反馈（诊断完成）。安装版 EXE、DLL 和相关侧车模块与候选 `8acd762233` 一致。北京时间 19:56:22 主设计图发布，19:56:27 单图计划 v3 返回 200，19:56:34 本地任务 `f6e77a11-571b-444a-a64b-151f0a87130e` 返回 202。所选主图、原设计版本和冻结输入的 SHA-256 一致。后台在排队状态、开始执行后 12 毫秒报告 `The job state could not be saved.`，此次在写提交回执时结束，Tripo 调用未开始。现场覆盖核心-02 的主图发布、选图和本地受理，3D 成品未取得。

同一后台此前已成功写入该任务的受理和排队状态，失败状态也已落盘。`model_job_repository.py` 将 `job.json.part` 写入或替换 `job.json` 时的 `OSError` 转成通用消息。Windows 临时样本使用实际持久化函数复现了读取占用导致替换返回 `WinError 5` 的路径，释放句柄后写入成功。现场日志没有保留原始异常，具体失败操作和占用进程仍未知。本轮查日志、记录和离线样本，产品源码及现场资产保持原样。

2026-11-26 用户补充新套图首单立即失败，同图重试成功。两次不同套图的本地任务 `f6e77a11-571b-444a-a64b-151f0a87130e` 与 `a5f80b7f-1562-4d73-b393-401a219181a0` 都在排队阶段报任务状态保存失败，分别在 19:56:34 和 20:19:36 开始后约 12–13 毫秒失败。第一组同版本重试 `57a0406e-e83b-4351-a355-7a101c17204b` 获得 Tripo 任务后停止。第二组同版本同 SHA-256 重试 `356e92a4-4344-404a-b4bc-be500bac3c23` 于 20:28:50 完成，成品 `model.glb` 已保存。时间为北京时间。

两次失败的桌面日志均显示，收到本地 202 后约 1 毫秒开始准备等待动画素材。高级桌面给动画传入可变的 `job.json`，用 `boost::filesystem::ifstream` 读取冻结主图的校验信息。同一时段侧车必须先替换 `job.json` 保存提交回执，再调用 Tripo。Windows 隔离样本使用 Boost 1.84 的真实读取句柄和现有高级建模工作流验证。句柄在替换时打开会返回 `WinError 5`，复现 `advanced_model_failed`、进度 15 和供应商边界调用 0 次。句柄关闭后再写可以通过保存并到达离线供应商替身。另测同一机器仅增加 `FILE_SHARE_DELETE` 仍会拒绝替换，校验读取独立快照时可正常替换。复现确认代码中存在这处读写竞态。旧现场日志未记录具体失败句柄和原始系统错误码。建议高级等待动画使用确认计划或独立冻结快照提供的主图摘要，保留文件校验和提交前的持久化保护。现场成品由用户重试获得，本轮使用本地临时样本完成诊断。

2026-11-26 版本溯源。等待粒子动效提交 `d36337eccf`（2026-11-17 11:25:18，北京时间）同时增加了高级宿主给动画传入 `job.json` 和动画打开该文件读取冻结主图摘要的代码。`ecce6e92df`（2026-11-19）经 PR #79 将其带入集成主线。当时的动效方案要求图源不可用时回退到 Logo 并让生成继续。首单失败来自展示层和后台使用同一个会被替换的文件。旧安装包 `9720ae39b1` 和选图候选 `8acd762233` 均基于已含这段代码的 `5d43bcaed3`。本次选图改造调整了首次确认和选图门禁，任务受理后的动画观察入口、动画文件读取与后台状态写入一致。本机 2026-11-26 17:41:07 的旧 v2 主图任务已有 GLB 成品。当前日志能确认的首笔保存失败出现在 19:56:34，新 v3 选图候选。尚未做两个版本的同条件并发概率对照。业务选图方案继续沿本专项执行，修复落点为等待动画的数据来源及其并发回归。

2026-11-26 已补交等待动画读写冲突的[修复方案](ui-redesign/2026-11-24-advanced-2d-description-preview-development-design.md#advanced-3d-first-submit-race-design-20261126)和[单图、多图首单用例](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#advanced-3d-first-submit-race-tests-20261126)，待用户审批。拟在高级桌面用已确认的主图摘要驱动动画。转测重点是两个新套图均从 2D 直接生成可预览 GLB，并以定向用例验证原读写冲突和任务保护。拟审批真实调用上限为 3 次 2D、2 次 3D。

2026-11-26 用户已批准修复和两条实窗用例，实单上限 3 次 2D、2 次 3D。须先通过单图及多图首次建模功能验收，再构建 V1.0.5 Windows 安装包。留在原分支，复用现有增量构建。

<a id="advanced-3d-first-submit-race-verified-20261126"></a>

2026-11-26 修复和两条核心 Windows 实窗验收通过。高级创作从确认计划取得主图版本和 SHA-256，按套图、会话及任务 ID 核对受理结果，等待动画从该任务的冻结主图取材。旧路径用实际 Boost 读取句柄复现 Windows `WinError 5`，修后单图及主加左两种方式均可保存任务状态并受理。C++ 141/141、Python 150/150、AI 集成检查通过。实窗使用 [Windows 运行树收据](../../.tmp/dev/logs/20261126-211401-953/result.json) 对应的 EXE、DLL 和侧车。

- 主视角单图首单 `5a1e195e-379d-4661-9739-5705e5a538e1` 走 Tripo 单图入口，主加左首单 `272eb7ce-0835-4389-81c5-1a33ce2e0ffd` 走多视图入口。两笔均达 `ready`，从主窗口打开并拖动旋转 GLB。确认计划、发布图、任务冻结图和实际提交的图片摘要一致。共 3 次生图、2 次 3D 提交。[实窗收据及截图索引](../../.tmp/dev/evidence/advanced-first-submit-race-20261126/qa-core-result.json)
- 复用单图首单成品完成历史恢复和工作台交接。工作台显示模型并通过检查。[工作台截图](../../.tmp/dev/evidence/advanced-first-submit-race-20261126/qa-history-model-workbench.jpeg)
- 两条实窗通过后完成 V1.0.5 Windows x64 内部包。基线 `5d43bcaed3`，源码快照 `bbc8e3b2eaf55f3c4483dca1beb7e1166d32d037a0267c8bdf409436cec01c14`。包内程序版本 `1.0.5.0`，两包的原生程序、侧车文件和 SHA-256 校验通过。打包集成检查 0 项问题，Python 守护测试 58/58，模型生成展示 75/75，智能切片 259/259。智能切片测试打印过喷嘴信息读取错误，已独立解出两包的对应 JSON 并验证可解析。安装包的 7-Zip 完整性检查通过。[安装 EXE](../../.tmp/dev/package-v1.0.5-20261126-r3/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-bbc8e3b2ea_x64.exe) · [便携 ZIP](../../.tmp/dev/package-v1.0.5-20261126-r3/Honor_Forge_Studio_Internal_V1.0.5_20261126-5d43bcaed3-snapshot-bbc8e3b2ea_x64_portable.zip) · [打包校验收据](../../.tmp/dev/evidence/advanced-first-submit-race-20261126/package-receipt.json)
- 标准用户在 Program Files 安装后写入用户模型目录的验收待独立 Windows 环境。本机已有正式安装。原专项未覆盖分支沿既有验收记录恢复。[原转测用例](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#a2d-selected-design-model-core-tests-20261126)

2026-11-26 按用户授权在 `codex/team/integration` 提交 V1.0.5 版本配置及高级模式建模修复。已核对产品文件与验收后构建的 `bbc8e3b2ea` 快照一致。安装包仍以原快照标识和 SHA-256 校验，不将本地提交当成一次新构建。

<a id="advanced-creation-exit-model-gate-plan-20261125"></a>

##### 两项高优先级修复及验收

本会话沿 `UX/ADVANCED-MULTIVIEW-20261107` 原编号及 `codex/team/integration` 工作树，交付审批用方案及[测试用例](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#a2d-exit-model-gate-tests)。用户已确认「实施并实窗验收」，沿本节明确的范围和调用预算执行。

**1. 高级模式退出崩溃（关联 A2D-SAFE-10）**。高级工作区负责释放它注册的回调。在 `Impl` 或子控件析构前进入同一个可重复调用的关停入口，先终止新的页面回调，再解绑两处 `wxEVT_SHOW`，同时收口本页 DPI、计时器、顶层窗口以及异步完成回调的释放次序。在 `Impl` 存活时设置关停状态，停止计时器和刷新，撤销回调的有效资格，再交给窗口析构。把普通隐藏时的星芒清空与关窗释放分开，进入销毁阶段后回调不再访问输入框。现有顶层窗口事件解绑和各异步任务的归属继续参与关停。风险在普通隐藏、最小化和恢复共享同一套事件，需验证不把这些操作误当成真正关窗。

**2. 辅助视角结果未知时仍能用已确认设计图建模（关联 A2D-MODEL-01／04）**。建议只放开「本地已结束、没有可恢复结果且未选中的辅助视角」。桌面 Session 和侧车在准备及最终提交时使用同一规则，分别以当前选图或已确认计划冻结的选图为准。

| 条件 | 拟执行行为 |
| --- | --- |
| 未勾选的辅助视角处于终态 `ambiguous` | 其他条件满足时允许用主图，或用主图加已选的有效辅助图建模。 |
| 已勾选的辅助视角处于终态 `ambiguous`，包括仍显示上次设计图的情况 | 该选择不可提交。现有提示指明方向，用户可取消勾选，或回 2D 点该方向星芒重新生成。 |
| 主视角处于终态 `ambiguous` | 主视角继续必选，提示去 2D 重新生成主视角，可用旧图继续预览。 |
| 有活动中的 2D 或 3D 任务、受理待核对的回执，或有 `result_pending`／`result_saved` 可恢复结果 | 继续走现有等待、核对或恢复流程，直到满足建模资格。 |

首次 3D 在现有四格和单大图复选框改选。已有模型时，允许进入原「重新生成」确认框取消受影响的辅助图，即使当前偏好包含它。保持已选项由用户主动调整，取消确认不保存候选。出现受影响方向时复用 3D 页状态、Toast 或确认框说明区。辅助图提示例如「左视角的上次生成结果未确认。请取消勾选左视角，或返回 2D 点该视角的星芒重新生成。」主视角提示用户返回 2D，用主视角星芒重试。组修订、冻结的方向和版本、图像校验值、模型张数能力和提交幂等都继续核对，准备后发生变更需重建计划。2D 左栏范围仍按原图，星芒仍提交单方向，历史结果和旧任务证据保留。

两项分别建立针对性回归，再验证一套匹配的 Windows 运行版。退出验收复用已有模型。端到端验收拟用历史问题副本，提交一次原左栏主图重试，再用两家供应商各完成一次主图单图建模。拟新增最多 GPT 生图 1 次、Tripo 1 次、YOYOClaw 1 次，按前序已记录的 Tripo 2 次计入同一 5 次上限，合计最多 3 次。多图选图和分派执行定向回归和实窗确认前验证。

<a id="advanced-creation-exit-model-gate-verified-20261125"></a>

###### 2026-11-25 实施与 Windows 验收

本会话在 `codex/team/integration` 的 `10b59a69de` 工作树完成两项高优先级修复。高级工作区在析构子控件前解除显示、DPI、计时器等回调，并取消页面异步预览。桌面 Session 和侧车在建模计划及提交时按选中的视角判断终态未知。可恢复图像、未决提交与在途任务继续应用整组保护。

- 独立主窗口实测 6 次正常退出，覆盖 3D 成品页三次、四格星芒空浮层、单大图星芒有未提交文字、历史模型解析期间关窗。用过窗口 × 和 Alt+F4。六个 PID 的退出码均为 `0`，无对应 Windows 应用错误、WER、转储或残留进程。2D／3D 往返、智能／高级往返、最小化恢复、浮层重新打开、历史套图和已有草稿恢复均通过。冷加载用例对独立 PID 短时施加 CPU 限制，截图确认关闭时仍在解析，限制已解除。
- 原故障套图副本 `6ef95e5e-899d-4bb5-b2d9-df581172018b` 的 GPT 主图重试 `37225318-b33a-4e59-8f78-ca01a9485305` 成功。左图仍显示上次结果未确认，勾上左图时拦截，取消勾选后可用主图或主加后视角。已有成品的改选实测用副本复现旧偏好。取消确认后重开仍读到原偏好，验收后已恢复副本初值。主图未知的另一历史副本仍能看旧模型，3D 重生成被禁用并指导返回 2D 重试主图。
- Tripo `2031a470-b6ed-4906-a62d-f0f28cd0db43`（供应商任务 `818f53f0-5f5a-4613-884c-3060bfbc063d`）和 YOYOClaw `6917fcca-2c7a-4e64-a09e-8ead6a7a8877`（供应商任务 `1517165233730265088`）均由主窗口确认提交、出模并重开。两笔均冻结主视角版本 `1b6b8387-5159-4bbc-a88c-37104c26285b`，输入文件 SHA 相同。两家多图覆盖实窗主加后视角确认和离线分派。本轮新增 GPT 生图、Tripo、YOYOClaw 各 1 次。累计 Tripo 3/5。原始组与回执 4/4 逐项 SHA 一致，故障副本的原左图回执也逐字节匹配。
- Windows 运行版收据 `20261125-213104-384`，源码身份 `95015fa6bb7d91d70a246d005e1498d466a07ca8ae7a856af20273267d4f0c31`。构建清单中 40 项生产文件仍匹配，4 份安装侧车模块及运行 EXE 对应源码或构建产物。构建后代码差异限于测试断言和测试 CMake 依赖。C++ `AdvancedCreation` 107/107（`20261125-213743-790`），`UiLifecycle` 57/57（`20261125-220538-574`），Python 高级多视角 147/147。测试目标补齐现有切片标签用例传递依赖后，原生窗口的晚到事件回归通过。
- 本专项 11 项的验证方式和结果见[验收用例](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#a2d-exit-model-gate-results)，截图、任务、前后 SHA 与各次退出收据见 [final-acceptance.json](../../.tmp/dev/evidence/advanced-exit-model-gate-20261125/final-acceptance.json) 和 [Windows 事件复核](../../.tmp/dev/evidence/advanced-exit-model-gate-20261125/final-windows-event-review.json)。巡检其余问题和原验收缺口继续按原编号登记。
- 按用户要求，将相关本地代码、测试与维护文档并入最后一笔本地提交 `feat(ai): add advanced 2D previews and per-view regeneration`，原提交 `10b59a69de` 由本节所在提交替换。纳入的 22 份代码和测试文件与最后一次测试的源文件清单逐项匹配。

<a id="installed-gpt-image-transport-20261126"></a>

###### 2026-11-26 安装版 GPT 生图失败日志核查

用户报告本机 Honor Forge Studio V1.0.5 生图间歇失败。查看本机 `%APPDATA%/Honor Forge Studio/log/orca-ai-sidecar.log` 的 16:37 至 17:38（北京时间）记录及对应本地任务。配置的 GPT 网关 `/v1/images/edits` 共 11 次调用，8 次失败、3 次 HTTP 200 并保存图片。8 次失败均由本地 AI 服务正常受理后在发送带图请求或读取响应的过程中报错，7 次为 TLS 意外断开，1 次为读取超时。失败没有记录到可用的 HTTP 错误响应或远端请求 ID。

高级模式 17:20:35 左栏请求失败，17:36:36 星芒请求成功。同一主原图及规范化副本通过 SHA 校验，两次按主图首次生成，模型、全局描述和风格相同，局部输入为空，请求体均为 459,826 字节。智能模式 17:21:32 与 17:32:32 的请求使用相同原图内容和任务参数，两次请求体均为 515,245 字节，前者连接中断，后者返回 HTTP 200。当前证据定位到本地 AI 服务与 GPT 网关之间的 HTTPS 调用。具体中断节点和网关上游是否受理仍需网关侧记录确认。本轮为日志诊断。

- 2026-11-25最终完整性收尾：原139份资产逐SHA139/139、产品源码／资源相对r10构建前清单50/50一致（新增helper计入50）；文档后续更新不改变产品构建身份。112个用例ID与文档112项一一对应，242份测试绑定及2200条精确断言行、460个被引用截图编号和全部专项记录路径核对无缺失；15份未跟踪交付文件另查空白／末尾换行通过。`r10-audit-integrity.json`、`r10-original-assets-final.json`、`r10-product-source-final.json`保存完整结果；首轮检查器漏写ROUTE类别造成的8项假缺失另存`r10-audit-integrity-initial-checker-error.json`，修正表达式后复核通过，未改用例状态或产品。`git diff --check`通过，文档同步advisory无errors，REVIEW_NEEDED仅提示尚无PR声明，不冒称远端门禁通过。未重复未变的388项Python、未新增构建或生成。剩余27条沿`acceptance-audit.json`各自remaining保留：现有工具仅支持同窗drag，辅助文件跨窗拖入未验；100／125／150%及跨屏条件未具备；普通失败／恢复和精确竞态缺所需实窗前置；旧无design_request任务及OBJ分支缺现有可见操作入口。上述条件已在连续r8／r9／r10验收中保留，不能以源码／离线断言、伪造任务、增加UX或被拒故障入口替代。当前可达验收已收尾，待对应操作、设备或故障前置具备后按原编号恢复；不取消剩余用例、不标记整体完成。

- 2026-11-25 r10复验：PRE-16补修仅隔离2D模式按钮及缩略图的同位置快速点击序列，首击及异位点击立即响应；新增`AdvancedPreviewGesture.hpp`及两项行为回归，未改布局、3D卡片、业务状态或持久化。定向2/2及同一测试程序AdvancedCreation102/102通过（`20261125-024247-068`、`cpp-advanced-creation-final-102.log`），242份准确测试绑定已更新。完整运行树`20261125-024609-308`五步PREPARED，source identity `9d6482ab8cabf1c9431d134ddbf3ad321d39e8c58fc6ca4a1ed05f5406676e65`、native identity `195942d8f6ffe8c7b2873993720c08d2003ae6288edfbca5abbec221b41d944c`。630～648实窗证明首次双击仍Single+F、缩略图双击只切R、往返模式保留R、两模式星芒／关闭不穿透；Single发送双击仅一次R operation `d75e1a5d-5344-4aa9-a92a-c8669ca18027`成功，非目标views／LocalDraft／Jobs保持，3D辅助勾选及主图必选保持且原F+B偏好已恢复。PRE-16转通过，原r9两次失败及624标签纠正保留。112条当前85通过／27部分、无当前失败，不宣称全部完成。`r10-preview-gesture-gui-evidence.json`及`r10-single-double-send-evidence.json`保存实际证据。自有PID43480正常关闭，随后核对该PID、sidecar子进程及18764监听均消失，刷新窗口列表亦无验收窗口；无活动本地生成。本专项预算Tripo5/10、YOYOClaw 3D6、2D48、润色另1；集成锁ok、map145锚点／3029文件／29能力及README CURRENT，最终完整性／diff收尾继续。

- 2026-11-25继续自动验收：r9自有PID4120沿原确认窗提交方案A YOYOClaw F+B Job `257cde23-e1bc-43c2-bfeb-4ebb73730624`／task `1516873710639661056`，原停止按钮使本地Job stopped、仅一次attempt；冻结F/B文件SHA匹配，默认面数／标准质量／GLB保持，2D全views／LocalDraft／operations不变。原停止语义只取消本地轮询，供应商task身份保留，MODEL-18仅余普通失败分支（611～619，`r9-model-A-stop-evidence.json`）。Grid空局部双击发送仅创建R单图operation `55829420-2b70-4156-ad81-6345e10d5c12`并成功，无其它方向／草稿／Job变化，Tab往返无旧浮层（620～625）。本专项累计Tripo5/10、YOYOClaw 3D6、2D47、润色另1。
- 同轮PRE-16发现真实失败：Grid模式按钮双击后，首击切Single并移动导航，第二击误中同位置新出现的L缩略图，首次Single错误为L；单击对照为F，624／629两次复现，原证据和624标签纠正保留。审计暂84通过／27部分／1失败，不能沿旧84/28宣称无失败。补修限定2D预览导航的同一位置快速点击序列，首击及异位点击立即处理，不改控件布局或3D业务。新增两项行为回归，待定向编译、匹配运行版及双击实窗复验；产品运行树在此之前仍为r9。PID4120已正常关闭，无活动本地生成；未提交／推送。

- 2026-11-25本轮收口：沿r9自有PID45932补341d组真实普通failed R在Single下的状态，显示右视角／生成失败且无旧current，切3D／返回2D及同组重开均保持Single+R；Group／LocalDraft／Jobs三项完整JSON不变。仅有效F可进入YOYOClaw单图建模原确认，取消零生成，ALL-09只余主图失败阻断辅助分支；PRE-08闭合（603～610，`r9-single-right-ordinary-failure-evidence.json`）。112条最新84通过／28部分，不宣称全部验收完成。
- 只增加有意义的异步回归，未改产品逻辑：原测试文件及HTTP探针补合法PNG字节响应，真实Host／Client挂起旧图下载、跨`new_creation`后交付，结合原Session快照接缝控制新组全可用状态；1～4目标×旧图完成前／后8时序均保持新组／epoch／版本／建模偏好，初始引导仅在新目标全部可用后消费一次，零operation／model-job POST。该回归不冒充真实首轮供应商链W。定向AdvancedInitialGuidance11/11、同一新测试程序完整AdvancedCreation100/100通过（收据`20261125-021815-064`，source identity `a39115159dab434c3b8b65b1345b39e0f7348e5540c55ff74715f43420da68ac`，`cpp-advanced-creation-final-100.log`、`r9-late-image-guidance-regression-evidence.json`）；240份准确测试绑定已按当前行号重建。ALL-12／SAFE-10的精确实窗缺口继续保留，不因自动回归闭合。
- 本轮最终139份原资产及49份产品源码／资源逐SHA139/139、49/49一致（`r9-original-assets-final-84.json`、`r9-product-source-final-84.json`）；产品运行树仍为r9收据005920-550，未重建应用。仅测试程序新增上述回归并重编，无新增生成调用，专项预算仍Tripo5/10、YOYOClaw 3D5、2D46、润色另1。自有PID45932／sidecar46948正常退出并确认进程消失，无活动新生成；原5e受理未知、GPT右图拼图观察及历史拒绝边界保留。剩余28条主要为指定普通失败／恢复和精确时序、文件拖放、原只读参数分支及多DPI／跨屏条件；已有历史中未找到纯文字主图失败前置，不伪造状态、增加UX或绕过拒绝补验。继续沿原用例和有效条件推进，当前goal active，不自动提交／推送。

- 2026-11-25继续自动验收：仍沿r9收据`20261125-005920-550`及source identity `a93198f045c8edfea2400c20d339e5359b77cc38a34ae80c21e2fba8e01ec461`，产品／测试源码未改、未重建。未提交局部文字正常重启后清空（570～574，`r9-unsent-local-normal-restart-evidence.json`），完整Group／LocalDraft／operations／Jobs均不变，SAFE-13只余旧无design_request记录的既有可见重试入口。301b组关联模型正常重启恢复后再补2D失败卡点击对照（576～580），PRE-14原结论保持。方案A中未选普通failed辅助图不可选入、主图不可取消；经一次确认仅F的Tripo Job `f2ae1634-411d-4495-b55f-3febe2a8f3a9`／task `f01b17ec-68ae-4851-a445-37eecc4a6f40`真实ready且仅一次attempt，冻结文件仅`inputs/front.png`且逐SHA一致，GLB 30,530,608字节／SHA `73ef812e4a74d9444940023783897954cd0c4765856836e97686e18e6b94ee54`，下载副本一致；2D操作／views／草稿不变，MODEL-10闭合（582～588，`r9-ordinary-failed-aux-A-model-evidence.json`）。
- AI关闭的普通工程流程实窗通过：仅独立子进程环境关闭重设计及AI自动启动，使用完整r9运行树、独立配置`advanced-2d-ai-off-20261125`／PID29300。原生主窗口导入20mm STL副本、保存新3MF、新建空工程后重开，模型仍20×20×20mm／8000mm³／12面；Honor Forge 0.4、六槽WonderMaker PLA Basic、0.20mm Standard及PEI热床均保持，未隐式切片。3MF包含模型及配置、无G-code，18764无监听且无AI sidecar子进程；原始输入SHA一致。589～601及`r9-ai-off-native-project-evidence.json`／`r9-ai-off-runtime-check.json`保留全过程，594为原生文件框拒绝正斜杠路径的操作失败，595纠正Windows路径后596才导入成功，不将594误当通过证据。Alt+F4正常退出及进程消失已确认，SAFE-16闭合。112条当前83通过／29部分；139份原资产及49份产品源码／资源本轮仍逐SHA一致。预算Tripo5/10、YOYOClaw 3D5、2D46、润色另1。随后同一高级QA配置重启自有PID45932继续可达失败分支，不操作用户实例。

- 2026-11-25最新补验：沿r9匹配运行版补旧v1四图及旧智能单图历史，完整关联来源旁车后在真实主窗口打开模型并完成原生检查，未创建供应商任务或隐式切片，SAFE-14闭合（528～549，`r9-legacy-history-evidence.json`）。复制75份真实旧资产；GUI后74份副本SHA一致，唯一变化为可变列表缓存`library-summary-cache-v1.json`，原始差异保留，原件75/75一致；不声称工作台返回会自动恢复旧输入框。又以无模型341d组及已有模型301b组的真实普通失败记录补2D卡片单击对照，完整Group／LocalDraft／Jobs均不变，无勾选／选中描边及业务保存，PRE-14闭合（553～557，`r9-explicit-failure-cards-evidence.json`）。112条当前81通过／31部分；产品／测试源码未变、未重建，预算仍Tripo4/10、YOYOClaw 3D5、2D46及润色另1。下一步补新single未提交文字重启及AI关闭时普通工程实窗；旧无design_request任务重试须核对既有可见入口，不另加UX或用接口调用冒充W。

- 2026-11-25本轮续验：r9完整运行树收据`20261125-005920-550`，source identity `a93198f045c8edfea2400c20d339e5359b77cc38a34ae80c21e2fba8e01ec461`，独立PID49032；49份产品源码／资源逐SHA49/49一致，含空态optional补修。第二删除前置operation `ddca0179-d7ed-40ca-a2ac-e16a0ee8bf3d`四次均成功，无重复提交。484～527及原326～332组成L/B/R×Grid/Single六组：删除立即清空对应current，非目标整个view不变；切模式／Tab／同组重开均不复活；六份历史图、旧模型F+L冻结输入及产物SHA匹配，Job集合不增，UP-04闭合（`r8-aux-delete-matrix-evidence.json`）。112条当前79通过／33部分；旧r8证据身份保留，r9只补空态保护及对应99项回归，不将旧截图重标为新版本。原139份资产此前r9逐SHA139/139一致。预算2D实际46，Tripo4/10、YOYOClaw3D5、润色另1。UX-05已有全部当前／非当前hover矩阵、UX-06已有最大化／窄窗，审计仅保留确未执行的精确DPI／跨屏分支。

- 2026-11-25最新接续：两家图像供应商各8种含主图上传集合、首次／后续共32组全局确认矩阵完成，方向／张数／供应商均与plan一致，全部取消且operation集合不增加，ALL-03闭合（`r8-global-scope-confirmation-matrix-evidence.json`）。旧P3含pending B/R的4ba组可进入A并取消两失效辅助，同窗重新prepare冻结F+L，YOYOClaw Job `8b7493c6-7cdf-4c21-96a5-52b7570c708b`／task `1516845456235184128`经主窗口一次确认真实ready，仅一次attempt；冻结输入文件集合及逐SHA、下载副本与36,841,508字节产物SHA一致，2D operations及views不变，偏好保存F+L，MODEL-11闭合（`r8-invalid-aux-A-submit-evidence.json`，464～473）。112条审计当前78通过／34部分；先前49份产品源码／资源一致性核对及236个自动断言绑定保留于`r8-delivery-source-identity.json`，其后仅本段所述Session补修改变产品源码。设计索引README已同步“实施及验收中”。
- 本轮diff复核发现方案A资格入口在无group时仍读取`pending_views`的空optional路径；尚未观察到实窗崩溃，不能写成已复现崩溃。Session仅增加已有group检查，维持`missing_current_view`及原文字生图资格，无新增UX。新增Session初始／新建／加载前及Host空态／重置入口零请求回归，定向AdvancedModelSelection11/11通过（`.tmp/dev/logs/20261125-005225-713/result.json`，source identity `6df40dbcf2a2abf2ac4d177ccddc31d51afb9a6760651c1dad47e90627e5f684`）；同一二进制完整AdvancedCreation99/99通过（`cpp-advanced-creation-final-99.log`）；新运行树复验待续。r8当前PID22108仍为补修前运行版，不能冒充新补修实窗验收。
- 辅助删除矩阵继续：为具备B/R有效设计前置，经原主窗口全局operation `3efd9322-01b0-4954-bdd5-b678d9dca35e`四次2D均成功，481仍在2D；确认后一次工具刷新返回`no monitor found for window`，核对持久operation已受理后只刷新、未重复提交，479保留说明。本专项最新累计Tripo4/10、YOYOClaw 3D5、2D42，润色另1；原38＋本次4，后续新请求另计。删除矩阵尚未完成，不提前闭合UP-04。

- 2026-11-25接续（仍沿20261124专项证据目录）：r8实窗304～315补最大化／窄窗及浮层操作；318～324证明方案A中已选pending辅助可取消、取消后不可重选，重新prepare精确回显F+L两图，取消后LocalDraft／Jobs未变，未提交新模型（`r8-model-A-pending-aux-cancel-evidence.json`）。325～332从Grid删除L后，Single+L／Tab往返／同组重开均为空，F整个view保留（`r8-grid-left-delete-evidence.json`）；其余辅助和模式矩阵仍待补。333～359已补GPT后续含主图8子集的全局确认，全部取消；计划方向／张数一致，operation目录集合未增加。YOYO及首次组合继续取证，不将部分矩阵冒称ALL-03全过。
- 新增Host／Client缓存及时序测试，产品代码未再修改。旧cache失败不能影响较新局部／A命令及Host销毁，完整AdvancedCreation96/96通过（`cpp-advanced-creation-final.log`）。连续替换／删除测试初轮`235513-170`错误地期待Host并发save，实际后台保存串行；修正为可达时序后`20261125-000040-644`定向8/8通过，同一二进制完整AdvancedCreation97/97通过（`cpp-advanced-creation-final-97.log`，source identity `653d6ad04dee0861fd9663bc8398f316d84d405575970daef4b2a3abd61a6840`）。旧save返回及挂起cache失败均不确认新revision或复活已删除L，最新删除保存后同组重开仍空，UP-10闭合；该初轮失败不是产品缺陷。另一次旧cache测试因fixture刻意残留未知回执影响同目录后继分支，调整独立分支执行顺序后通过，原失败`233932-344`保留。
- Python高级最新107/107（`20261124-233044-904`），与未变模型34及其余247共388项分收据通过；不能称同次388。SAFE-08补两家single受理／发布持久边界后闭合，112条当前76通过／36部分；SAFE-10新增I证据但精确W及其它并发组合仍缺。139份原资产SHA复核139/139一致（`original-assets-integrity-r8.json`）。r8产品仍匹配`230303-383`身份，后续仅测试／证据变化；完整集成锁／README／文档diff收尾继续，预算仍Tripo4/10、YOYOClaw 3D4、2D38，润色另1，无新生成。

- 最新r8实窗264～303：完整运行树收据`20261124-230303-383`五步PREPARED，source identity `5d1d505cb73fce8b324464631647f715590b2c9061ba77dc351ad4cbba40dfa3`，自有PID22108；r7已正常退出。持久组4ba删除最后原图后四current清空、文字保留，下一次原确认回四图且取消零生成，Single空位及旧模型重开均不复活current，ALL-07闭合（`r8-last-reference-delete-persistent-evidence.json`）。随后四原图全局operation `7582c0fd-c374-4540-b2b5-4a069fe3b3f4`恰四次成功；显式同内容替换B／R只清对应current，F／L保留、Single+R及Tab／同组重开仍R空位（`r8-back-right-replace-evidence.json`）。局部L operation `36e8a7b0-2c8a-494e-86ce-4a156cd28350`在B／R pending时恰一次成功，F／B／R整个views及全局基线不变，生成中切R预览不改变目标；不能将受理后切预览当prepare在途的证据。112条审计现74通过／38部分，原普通失败／精确竞态／DPI缺口保留。系统设置经官方sky启动未暴露可操作窗口，刷新后仍不可用，未改系统缩放（`r8-dpi-settings-unavailable.json`）。最新集成锁完整Git检查ok、map145锚点／29能力／3028文件CURRENT；原资产最终SHA复核及README／文档／diff收尾继续。
- 最新验收增量至263：r7完整运行树收据`20261124-224448-359`、source identity `293d3035cd83167707eb9ac75ae37c67ef1084f8f2fdf0a28fa976f5355d80a7`，自有PID34264。241～245无模型四图分别单击后，完整Group／LocalDraft／Jobs三项未变；247～256四方向当前／非当前悬停及移出矩阵补齐，PRE-13闭合。257～262两模式星芒双击、关闭双击、模式双击及浮层切Tab无串旧浮层／业务写入；精确亚秒竞态仍未穷尽。246／249元数据偏差已在原观察及证据纠正，未据未核变化修改产品。139份原资产逐SHA仍139/139一致。
- 本轮新增single回执写失败补测先红后绿：`20261124-224723-383`证实零POST但内存pending残留，阻止显式重试；Host仅在single的发送前保存失败出口清未发送回执，已发送503仍保留未知受理保护。定向AdvancedLocalDesign3/3（`20261124-225127-473`），完整AdvancedCreation95/95（`20261124-225625-328`）通过。LOC-15先前新增fixture漏current字段及复用group身份已纠正，原失败`222959-235`保留。MODEL-13补齐version／SHA／epoch／换组失效后重新prepare精确回显断言并闭合。准确测试名绑定已重建，112条现为73通过／39部分，无失败或未运行；SAFE-08中间持久边界等剩余缺口保留。r7尚不含single补修，正常关闭后准备完整r8再继续可达实窗；本轮新增供应商调用0。

- 首轮C++编译及116/116定向回归通过，收据`.tmp/dev/logs/20261124-163731-100/result.json`；首轮7组Python377/377通过，收据`.tmp/dev/logs/20261124-163357-292/result.json`，其中高级96项。后续空白局部文字、未决保护及复核补修已使相关结果需补测，不能将旧96冒称当前新增测试通过。
- 复核补修：单图计划核对基底／模式；方案A核对精确版本／SHA／输入纪元／参数；仅支持四图的能力不被入口按单图误拦截；孤立局部受理恢复不推进全局提交基线。补测C++118/118通过（`.tmp/dev/logs/20261124-165541-823/result.json`），高级Python98/98通过（`.tmp/dev/logs/20261124-165415-167/result.json`）；其余六套Python281项沿首轮未变源码收据复用，合计379项分收据通过。按恢复点清理候选准备代次。`verify_ai_integration.py --json`首轮ok，后续文档／映射同步继续。
- 红框细节复核补齐：局部发送图标按截图朝右、关闭及发送整体80%不透明、缩略图按8DIP裁圆角；原始SVG保持SHA不变，仅高级控件适配。此后业务源码未变，118项业务回归可复用；视觉调整需Windows运行树编译及实窗确认，不以旧结果替代。
- Windows运行树首轮已准备（`.tmp/dev/logs/20261124-170247-049/result.json`），尚未启动。静态复核发现局部直提前save_draft网络／无group／非法group失败缺少提交结果回调；原UI刷新已有解锁兜底，未证实持续卡住。已通过原Host保存／摄入回调补齐仅高级可选失败出口，保留文字并明确通知失败。新增真实Client的本地socket注入回归，三类失败均重复显式提交验证，属于LOC-14／SAFE-08，不另建服务冒充GUI。补修后C++119/119通过（`.tmp/dev/logs/20261124-171141-764/result.json`，新增case含3参数分支）；当前准备更新运行树，无真实生成。历史缩略空位主方向简称同步为“主”。
- D5进行中，112条产品验收尚未逐项闭合，Windows实窗与本专项真实供应商任务仍未执行，Tripo0/10、YOYOClaw0、2D0。独立实窗数据`.tmp/dev/data/advanced-2d-preview-20261124`由原真实测试资产复制，来源139份文件SHA保存在忽略证据目录；原资产不修改，商店版用户PID43748保留。
- 下一步完成最终架构与diff检查、准备完整Windows运行树，使用真实主窗口收集112条分层证据及两家各1～4图代表矩阵；不复用历史生成预算或旧用例通过数。
- 最新运行树`.tmp/dev/logs/20261124-171649-161/result.json`五步PREPARED，覆盖上述Host补修和红框细节，未启动。离线覆盖复核把原全范围测试从三个输入集合扩展为两家2D各纯文字＋含主图8个输入子集（18分支），仅测试文件变化，产品源码／产物不变；当前补跑高级Python后进入实窗。

- 高级Python最新补跑98/98通过（`.tmp/dev/logs/20261124-172223-583/result.json`），覆盖两家各文字＋8个上传子集的18分支；连同未变六套281项仍为379项分收据通过。运行树171649-161在独立datadir实窗启动，用户操作后已于文本答复“现在可以继续”交回验收。GPT文字四图真实成功：group `ce405454-045b-4bf6-8b19-3b85bcc10487`／operation `dab71521-81cc-4584-8a83-629be4fd7cae`。首次原确认取消无operation执行；确认受理、逐图更新期间Single+R保持，全部成功后自动进入3D，四图默认勾选、主图不可取消；返回2D仍Single+R。空白／空白符门禁、三个辅助上传点击门禁及预览证据见`.tmp/dev/evidence/advanced-2d-preview-20261124/gui/observations.jsonl`。这些是已观察分支，不冒称112条全部完成。
- 实窗发现范围内两处补修：辅助上传拦截提示错误声称“已上传”，统一为“请先上传主视角图片”；局部星芒点击后输入框已创建并获得焦点，但浮层在Single及Grid均未显示（证据025／026）。已为高级grid与卡片／浮层加入子窗及同级裁剪并在定位后请求重绘，待匹配Windows运行树验证；不是改成独立弹窗或增加UX。PID17748及sidecar28712已正常退出，暂无活动供应商任务。产品视觉补修后119项旧自动结果不代表该实窗问题已修复；后续重建并补验，Tripo0/10、YOYOClaw0、2D4。

- 恢复增量：GenerationClickFeedback定向10/10通过（`.tmp/dev/logs/20261124-174109-912/result.json`）；r2完整运行树`.tmp/dev/logs/20261124-182109-395/result.json`五步PREPARED，source identity `30833f8f6369f2e007fd3169a978962461941fff1fc9fcab6dcd89e7f3d33b3f`。主图门禁文案实窗正确；剪裁补修仍未使局部浮层可见，035／036为失败证据，不记修复通过。现改用工程已有wxPopupWindow控件承载和屏幕锚定，保持页面内外观及非模态交互，待新运行树复验；补修未改3D卡片样式。
- Tripo首次双图真实成功：group `ce405454-045b-4bf6-8b19-3b85bcc10487`，Job `42f3509e-3778-4d17-b5ac-2519b7cb2ae3`，task `97530c5f-643b-49b9-8c35-6bf35c5b0fb8`，v2冻结为front＋right，ready模型在主窗口显示，未自动进工作台；038确认、039轮廓点云、040完成。方案A候选取消及主图必选实窗通过对应分支（041～044）：候选仅F显示单图，取消后重开仍F＋R，点击F不能取消；未创建新任务。冻结文件逐SHA与最终产物证据待整理，其它代表矩阵仍待验。
- 自有r2 PID19492及sidecar已正常退出，当前无活动任务。本专项累计Tripo1/10、YOYOClaw 3D 0、2D4；下一步编译popup补修并继续112条分层验收，不把119／379自动回归计为产品用例全过。

- r3运行树`.tmp/dev/logs/20261124-184312-973/result.json`五步PREPARED，source identity `3797323af149b50536ffa53e234a31942e87ff38de7347c29550d91a76721bd5`。实窗046～049证明浮层完整可见、可输入、关闭不提交且重开清空；焦点内原hint隐藏、失焦出现，沿原控件行为。GPT空局部直提右图成功，operation `c3767335-229d-4ce9-8bcf-c6e49bc065cd`，无二次确认，受理即关闭；053～055及`gpt-empty-local-right-evidence.json`逐字段证明只有R新attempt，F／L／B记录及三份全局基线、pending均未变。Tripo2图冻结文件与产物逐SHA已整理至`tripo-2-first-evidence.json`；139份原资产仍139/139一致。
- r3实窗新增发现并已按原设计补修，待下一运行树：050四格R浮层切首次Single后画面F但浮层仍绑定R；051～052同组历史重开误重置Single＋R。现仅在真实创作身份变化重置预览，同组epoch更新只清局部未提交展示；模式切换隐藏原目标或原星芒入口失效时清浮层。已发送请求仍由Host收尾，不改供应商／3D规则。架构锁ok、map145锚点／29能力／3028文件、README_CURRENT；源码diff无空白错误。累计Tripo1/10、YOYOClaw 3D 0、2D5，112条仍分层验收中。

- r4运行树`.tmp/dev/logs/20261124-185719-211/result.json`五步PREPARED，source identity `515dc6680ad254cea3ba2f3d91bd09699dd0418cd84e8e407367b6d817b35703`；独立PID1580，`launch-r4.json`保留身份。057证明隐藏方向浮层切Single后清理，058～059证明同组重开保留Single＋R。方案A三图Tripo已由主窗口确认提交（060～061），等待阶段可见主体轮廓，结果及逐SHA待核；本专项累计Tripo2/10、YOYOClaw 3D 0、2D5。另发现同组重开可能使模型方向偏好回全选，尚未建立本轮改选后重开的完整对照，待该任务完成复核；不先记为已证实回归或修改额外UX。

- r4后续实窗060～071：Tripo方案A三图F+B+R（Job `6e4edb01-bacd-464c-a755-b0cfcad88d06`／task `eb0d5353-2cc0-492e-b7a4-16be47d5e8b9`）及单图F（Job `267e8a73-63f1-4a8b-8d21-698cf0df3939`／task `870888ee-3faf-47a9-ac29-b41037bc7bc5`）均真实ready、各一次attempt，等待均见主体轮廓；`tripo-3-A-evidence.json`／`tripo-1-A-evidence.json`核对精确冻结文件集、逐SHA、任务和下载副本产物SHA。两图首次证据同样已整理为`tripo-2-first-evidence.json`。069～070证明已有模型场景Single点击／双击大图不改变草稿。累计Tripo3/10、YOYOClaw 3D 0、2D5。
- 同组重开偏好缺陷已由对照证实：`ce-before-same-group-r4.json`中F+B+R在历史同组重开后变全选，064／066保留失败证据。原因是`begin_open`保留旧group但重置模型偏好，加载publish先将重置状态写回checkpoint。Host已在同组begin_open后、publish前恢复原LocalDraft；保持原状态所有者及UX，属于MODEL-15／SAFE-10恢复修复。新增回归覆盖same-group／换组的加载中及shutdown保存。首两次定向119/120的失败为新增测试数据／生命周期问题：无效UUID（191226-962）及进程级输出目录与Catch generator临时目录不一致（192038-242），原收据保留；已修正测试，不冒充补修验收通过。r4 PID1580已正常关闭，无活动供应商任务；下一步重跑后准备r5，优先复测重启／同组／跨组偏好及取消候选，再继续8条真实矩阵和112条分层审计。

- 最新C++120/120定向通过（`.tmp/dev/logs/20261124-193103-261/result.json`），含新增同组／换组加载中和shutdown checkpoint保护回归。Host补修未改Python或供应商契约，98及281分收据保留。开始准备r5完整运行树；自动通过不替代MODEL-15的重启／同组／跨组实窗复验。

- r5运行树`.tmp/dev/logs/20261124-193337-491/result.json`五步PREPARED，source identity `0aea4fdf4ee210b131a0261cdec71eb16cd8e1f49639a5bfbc0d1d2343683512`，自有PID43952。072～079及`r5-preference-restore-evidence.json`证明重启、同组重开、跨组返回均恢复仅F的已确认偏好；A内改候选后取消，LocalDraft逐字节不变、Job集合不变。同组恢复补修的MODEL-15实测分支通过，不扩大为其它失败恢复用例全过。080～082经原主窗口提交Tripo首次四图Job `00fc11ef-9b10-43fe-bef6-5df573e34a2d`，等待阶段主体轮廓已观察，结果待核。累计Tripo4/10、YOYOClaw 3D 0、2D5；下一步完成此Job及YOYOClaw四条代表矩阵和剩余2D／边界验收。

- r5后续080～109：Tripo首次四图Job `00fc11ef-9b10-43fe-bef6-5df573e34a2d`／task `9e8297ce-ffef-4ef9-b34d-9b5f4d5c7043`真实ready，085实窗完成、冻结与下载副本SHA一致。YOYOClaw四条代表路径均真实ready且各一次attempt：首次单图`bcc132fd-7776-4c3a-b4b5-eeb43462466d`、方案A双图F+B `51bc5d75-5189-4a59-b1e9-5620d4cbecff`、首次三图F+L+R `9a2c42fa-1a47-4e99-a76d-ce0706f54fc9`、方案A四图`44e2ba25-3d74-446b-86af-fe6b23853790`。8条真实代表模型全部ready；各`*-evidence.json`核对精确冻结方向／文件集、逐SHA及task／产物关联，窗口恢复补证仍在继续，不能由ready直接推定每条W完备。四图109已在主窗口恢复显示且下载副本SHA匹配。
- 新建YOYOClaw文字四图group `40e7154a-e81d-45cc-8a06-c933b1cc7477`／operation `19c9528a-4326-4a4e-b539-b9b83006ac94`，4次真实2D均成功；091～098证明新建回Grid、提交后切Single+B保持，2／3张成功仍留2D，全部4张可用后自动3D并全选。方向质量未作全面评估，路由成功不替代相机方向视觉结论。
- 恢复时5e组原图与current实际已全空，104仅保存这一实际状态，未捕获“仅删除F仍保留L”的中间帧，不据此宣称UP-07通过。105～108从主窗口重新上传JPEG主图和PNG辅助三图，旧current未复活；全局原确认显示四方向，已受理operation `5b548666-f522-456a-9a6a-527ef952cabd`，用于四图前置及后续主图删除分支。一次输入动作返回`no monitor found for window`，刷新及记录核对确认请求已受理，未重复提交。当前仍D5验收，不改源码、不重建或新增3D调用。

- r5实窗110～143补验：YOYO单／双／三图最终画面及下载副本SHA已补齐，8条代表模型均ready。5e组四原图operation `5b548666-f522-456a-9a6a-527ef952cabd`四次调用全部成功；删除F只清F并保留辅助，缺主时全局／3D及辅助新增／替换受阻，辅助仍可查看／删除；Single+L删除L保持L空位，补静态WebP主图不复活旧设计。随后仅F+R原图的全局operation `3b01121a-d73a-49e0-af53-112dcc640819`仅两次调用，F成功、R为`image_connection_failed`结果不明，状态`recovery_required`；窗口仍2D，再次全局被`provider_task_ambiguous`阻止，Job集合未变。保留未决原记录，不隐式重试。证据`upload-delete-main-gates-evidence.json`。124文件框正斜杠路径被Windows拒绝已追加纠正，125改用Windows绝对路径才成功，不归为产品Bug。
- 新创作上传边界131～140：JPEG接受，动画WebP／损坏PNG／小于64px／超过20MB／BMP均拒绝且有效主图保留；删除最后主图保留文字、不自动生成，下一次原确认回到四图，取消零生成。此分支未建立持久组，不冒充已有设计保存重开。YOYO空局部L operation `b3114279-195e-4d88-b553-11175fd2192b`一次真实调用成功、无二次确认、受理即关闭；仅L更新，F／B／R整个views及全局三份基线、pending均不变，证据`yoyo-empty-local-left-evidence.json`。当前补验局部字节边界及逐项审计，112条仍未闭合；本恢复轮未改产品／测试源码或重建。

- r5实窗144～180：ASCII／中文／emoji的2000 UTF-8字节均真实受理，2001均本地拒绝并保留文字；局部蓝色头盔优先于全局绿色，其它方向及三份全局基线保持。两模式四方向星芒、缩略图切换、关闭清未提交文字均补证。YOYO全空白局部双击发送仅产生一个operation及一次调用；GPT全空白局部也成功，F单图不合并另一个pending L。分别见`local-*-boundary*-evidence.json`、`yoyo-whitespace-double-submit-evidence.json`及`gpt-whitespace-local-evidence.json`。167先前把左上传误认成主替换的判断已在原观察追加纠正，不据此计UP-06；173～174才为隔离同内容替换L的有效证据，revision17→18、uploads同SHA复用而L current清空，F／B／R逐字段不变，重开不复活。两次两原图全局成功分别为`bc3f5f12-42ce-4548-9797-f7857783ab49`和`48cf72df-43b5-484e-9ac0-6272efc5c5cc`，均仅F+L两次调用，B／R零attempt。
- r5实窗181～185：同一路径改为不同内容，仅L原图SHA及输入纪元改变、L旧设计立即隐藏，F／B／R整个views不变；跨组返回后仍空。全局确认恰为F+L两图，operation `7178396c-9023-4170-bb90-c0341d794a72`两次调用成功后新L才显示。`same-path-changed-content-evidence.json`及`same-path-changed-content-result-evidence.json`绑定前后记录，未修改组内不可变原件。
- SAFE-03～06补测时复现恢复缺陷：single_view已保存候选、current提交失败后的恢复虽安装新图，却残留该方向pending／changed_upload标记。现复用正常`_commit_candidate`发布事务并重载其持久修订，仅清理成功方向，不推进局部的全局提交基线、不新增供应商请求。新增5项行为测试覆盖两家局部命令幂等／冲突、受理前／排队／取得结果后停止、负向reconcile及两种已保存结果恢复。原失败收据211352-669为开发依赖Python缺PIL未执行；211436-709为真实pending残留；212131-761为首版复用发布后未重载修订导致6个参数分支revision_conflict，均保留。修正后高级103/103＋模型消费者34/34通过，收据`.tmp/dev/logs/20261124-212316-236/result.json`；其余未变五套247项及C++120、反馈10分收据复用，Python合计384项，不将自动总数视为112产品用例通过数。集成锁完整Git检查ok，架构README_CURRENT；原子能力说明同步恢复语义。
- r6由正常退出的自有r5 PID43952刷新而来：`.tmp/dev/logs/20261124-212651-584/result.json`的Sidecar两步PREPARED，仅更新Python，完整运行树及依赖核验通过，source identity `1f491c3ce61379ee24efc7d7ed1706c803561f3d04d1840b5c82fb1a62323320`；沿同一独立datadir启动PID40432，186～199记录实窗。单图停止operation `e4661136-6889-4ec4-b823-a14e81afe8fd`一次创建，晚到结果只保存不可变候选、不替换current，其它方向／全局基线不变。A显示当前新L设计，取消L再关闭不改LocalDraft或Job集合。显式进入工作台完成原生检查，未进入切片；返回高级2D／3D只读页，上传／局部／再生成受保护而预览可用，显式返回AI创作恢复编辑。证据`r6-local-stop-late-result-evidence.json`、`r6-A-current-design-and-close-evidence.json`、`r6-workbench-readonly-evidence.json`。139份原资产SHA仍139/139一致。112条仍待逐项分层审计；恢复磁盘故障只由原离线接缝验证，未绕过被拒绝的实窗故障注入，5e未决原记录继续保留。

- 本轮恢复增量200～227：r6原PID40432正常退出后，沿同一完整运行树及独立配置重启PID3688。217～219及`r6-normal-restart-evidence.json`证明Single+B／未提交局部文字不跨重启恢复，重开回四格、浮层空白；目标group／LocalDraft、另一已提交局部记录和Job集合四项完整JSON均未变。220～227及`global-scope-preview-and-model-selection-evidence.json`证明首次建模前P3仅F、Single+R时全局确认仍四图；取消确认、往返3D仍仅F及Single+R，group／LocalDraft／Job集合均未变，未确认执行、无新生成。112条逐项审计已建立于忽略证据`acceptance-audit.json`，初审60通过／52部分，正在据新增证据复核；不以自动总数替代产品验收。
- 新增直接Host／Client传输及single_view恢复回归时证实方案A的发送前保存失败缺陷：pending receipt先写内存，保存失败后残留门禁；LocalDraft失败还会negative reconcile消耗未发送plan。现仅在明确尚未POST的三处失败清理本地回执，保留候选、plan和原P3，目录恢复后允许同窗显式确认；已经POST的未知结果仍按原回执核对，清理失败仍保留保护。架构及详细设计同步。原失败收据215801-362保留；修复定向7/7通过（220443-620），随后完整AdvancedCreation标签92/92通过（221436-247），含F+L→F→F+R逆序plan、确认前版本／SHA／epoch／参数／能力／过期复查、错误局部plan零execute及旧响应不清新创作锁。与未变点云33项分别取证，不冒充同次125项。
- single_view新增两项Python测试含两家共6参数分支，通过真实Gateway接缝覆盖submitting无保存响应、submitting／result_pending仅恢复原下载，保留局部文字与全局基线，零重复创建。高级105/105通过（222234-101），与原模型34及其它247项合计386项分收据；221453-217因共享build.lock未执行，222134-396因默认开发解释器缺PIL未启动测试，均保留并区分于产品失败，使用原运行树解释器顺序复跑通过。当前运行r6尚不含上述原生Host保存修复，需正常退出自有PID3688后准备新完整Windows运行树。预算仍Tripo4/10、YOYOClaw 3D4、2D28；无新模型请求。

- 最新实窗228～238：首次建模前P3仅F，GPT局部F operation `3d81b983-0043-4f4d-b09c-5bd62892e2a1`仅一次调用成功，另三方向及全局三份基线逐字段未变；返回3D仍仅F。随后Single+R全局operation `e964f19f-a47b-49ce-9e5f-476f516f881f`四次调用全部成功，预览方向及P3保持，不新增模型Job；验收后通过原3D卡片恢复进入前全选偏好。证据`first-model-preference-through-local-update-evidence.json`与`full-generation-after-front-only-local-update-evidence.json`。本次GPT右图返回四视角拼图，原响应和236／237画面保留为独立质量观察，不把路由成功等同方向视觉通过，不扩展提示词或供应商参数修改。
- 新增回执及停止失败Host回归后，首轮94项中93项通过，失败收据222959-235保留：新测试恢复fixture缺少`current`字段，参数分支还复用创作ID。补齐合法响应并隔离四参数身份后，AdvancedLocalDesign2/2通过（223827-820），完整AdvancedCreation94/94通过（224117-670）。真实Client覆盖原局部POST不明／错误回显、正负reconcile后的关闭时机与零重发；stop503后仍可显式重试原请求。没有据fixture失败新增产品修改。
- 审计按准确测试名重新绑定行号／断言，纠正上传门禁、局部迟到计划及复制失败引用，新增217～238及Host／Gateway证据后为71通过／41部分；112条定义不变。MODEL-13仍缺失效后重新prepare的新版本回显，LOC-19仍缺仅预览变化的prepare时序，其它实窗失败／竞态／DPI缺口保留。自有PID3688已正常退出，准备含原生Host保存补修的完整运行树，暂无活动生成；Tripo4/10、YOYOClaw 3D4、2D33。

此前需求对齐及文档交付记录（保留当时状态，以本节最新授权／实施增量为准）：

用户在本地提交`10b47141bb5521cb9faa56a48d197f79d8770815`后提出新需求，先逐项对齐，随后于2026-11-24明确“确认需求清单，根据需求文档，编写软件架构设计和详细开发方案以及测试用例”。本轮是原`UX/ADVANCED-MULTIVIEW-20261107`范围内的新方案，编号`ADV-2D-01`～`06`；单代理，沿`codex/team/integration`。用户已采用A、接受局部描述／预览／主图删除及红框细节，单视角局部重生成以最新直接提交、无二次确认为准。[详细需求清单](ui-redesign/2026-11-24-advanced-2d-description-preview-requirements.md)已整体确认，无已识别未答需求问题。本轮完成源码核对及三份配套文档，仅维护文档与索引，不因上一轮实施／提交授权开发本轮新方案；产品／测试源码未改，不构建、启动应用或调用生成。

本轮文档交付：

- [软件架构设计V1.0](ui-redesign/2026-11-24-advanced-2d-description-preview-architecture.md)：状态所有者及依赖、全范围／严格单图、局部记录隔离、A候选事务与冻结、预览临时状态、异步及旧数据兼容。
- [详细开发方案V1.0](ui-redesign/2026-11-24-advanced-2d-description-preview-development-design.md)：实际文件／函数落点、拟新增高级字段／接口、主图上传三层门禁、局部直提和回执、同窗候选plan、D1～D5实施与定向验证入口。
- [112条测试用例V1.0](ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md)：ALL12／UP12／PRE16／LOC22／MODEL18／ROUTE8／SAFE16／UX8，全部待执行定义。两家3D各1／2／3／4图，离线覆盖含主图全部16组合；8条真实代表路径单列，执行仍受有效授权及预算约束。

源码约束落实于设计：新单图计划必须回显明确语义、严格一方向，不合并pending或隐式补主图；局部上下文不覆盖saved_draft／latest_submitted_draft。已有模型A先建立候选并准备匹配plan，最终确认才保存偏好和提交；失效辅助旧选择不阻挡改选入口，全局未决保护不放开。预览重置按逻辑创作边界，不因首次建立group_id误重置。现有Tripo／YOYOClaw单多图协议和v1／v2冻结快照保持。

本轮文档核验通过：112个唯一连续用例编号及各组数量一致，7份当前文档范围内72处本地链接／锚点有效，表格列数／代码围栏／提及的现有测试入口及diff空白检查无错误；全部7项工作区改动均为Markdown。核验不属于112条产品用例执行。实施尚未授权，旧回归数字／真实任务不计入本次新验收。下一步在用户明确要求实施后沿D1～D5推进，必要额外影响先说明；不自动提交文档、不接管历史队列。

| 编号 | 用户明确要求 | 现状核对与已确认方案 |
| --- | --- | --- |
| ADV-2D-01 | 左栏描述固定面向全视角，只显示“全视角”，取消动态标签 | 当前Workspace按`effective_views()`／`selection()`显示标签，Host按有效2D选择提交目标；本次需同时调整展示和左栏生成范围，不能只改文案。拟由Session／Application提供全范围生成语义，预览焦点和3D选择不决定左栏范围 |
| ADV-2D-02 | 无原图时文字生成四图；有原图时文字只辅助已上传方向，不补未上传方向 | 当前`design_targets()`已有图片方向集合／纯文字四图规则，继续作为目标边界；全视角指本次输入允许的全部方向。无图且无有效描述仍不满足生成输入；删除／替换原图立即隐藏对应设计图的原规则保留 |
| ADV-2D-03 | 原图必须先上传主视角 | 当前点击／拖入接受函数未检查主图先后，仅Session生成资格及Repository／Application生成入口拒绝缺主图。本轮已确认应落到上传入口，无主图时拦截辅助上传；删除主图但仍有辅助原图后的保留／操作约束见下方已确认细节 |
| ADV-2D-04 | 2D中央卡片取消单击选中／取消；已有模型后仍须能改选下一次建模用图 | 用户已明确采用A：原“重新生成”确认弹窗承接选图，保留已有模型后的改选能力。3D主页面、首次建模卡片选图及原建模规则保持；B左栏常驻区／C独立按钮未采用。已确认2D去除选中描边和勾选角标，3D原选中效果保持；需求已对齐，尚未实施 |
| ADV-2D-05 | 2D支持原四格和单大图两种模式，底部按钮切换及单大图视角导航 | 用户本轮对第3项答复“按建议”，已确认默认四格，固定四方向空位；单大图以底部缩略图切换，未生成方向显示状态占位。当前预览方向仅为展示状态，切页／模式切换不改生成目标或3D偏好；保留原双击弹窗预览 |
| ADV-2D-06 | 每张设计图左下角新增星芒按钮，弹出针对该图的局部描述和重生成入口 | 用户最新确认按截图左下角定位，替代此前“视角名称旁”的表述，保留现有视角名称位置。四格和单大图均提供。当前图为编辑基底，保留全局描述／风格约束，叠加局部描述且不回写左栏；严格仅本方向，必要输入不足提示，不隐式补其它方向。失败图输入满足时可补生成，图片模式无对应原图则禁止。点击发送后校验通过即直接提交1张，无二次确认；受理后关闭，校验／提交失败保留文字 |

Figma文件`RT3UGdgNumKCUfWKJ2hhLO`已通过官方工具只读查看：`1322:48688`为四格、`1322:47634`为四格中弹框、`1322:49631`为单大图及底部缩略图；`1322:51436`仅为名为`image 393`的548×740背景图层，不包含完整交互。原图导出保存在忽略目录`.tmp/dev/evidence/advanced-2d-ux-alignment-20261124/figma/`；临时资源URL不写入维护文档。引用只限用户点名的预览切换、单视角描述重生成和上述2D行为；不纳入设计稿的下载／点赞／更多工具／推荐语／图片直接建模／其它页面、布局及风格变更。系统方向名继续用“主视角”，不沿用设计稿中的旧命名。

红框补充（2026-11-24）：用户要求列出全部已对齐需求，并只实现圈定的UX。官方Figma高精度子节点复读及12份SVG原件已核对，入口24×24、标题星芒28×28、关闭24×24、输入344×100、发送20×20、模式组68×36、缩略图36×36／间距4及颜色、圆角、字体参数见详细清单第2～3节。忽略目录`red-frame-review/asset-identity.json`保留原始尺寸和SHA；未将资源接入产品。用户逐项确认：①四格／单大图均有重生成入口，截图二未圈的星芒为已确认例外；②左下位置替代名称旁位置；③页面内浮层只保留星芒、关闭、输入及发送，去掉未圈工具／推荐语后收缩，提交成功关闭、校验／提交失败保留；④缩略图眼睛和名称气泡仅悬停显示，当前方向以描边区分。浮层精简高度164由已接受内容及原间距计算，原稿286含未规划推荐区不照搬；现有描述上限实际2000字节，不改计数语义。截图中背景图层参数不套用到控件。没有新增未圈的设计稿功能。

代码影响：状态与生成范围仍归`AdvancedCreationSession`／`advanced_multiview_application.py`／原Repository，Workspace负责2D展示及输入适配。当前Application的`edit`会把请求目标与`pending_views`合并，因此新单视角入口不能直接复用该语义后声称只重画一张；局部描述也不能直接覆盖组级`saved_draft`／`latest_submitted_draft`，避免污染全局描述和原3D资格。实施时按已确认规则设计原接缝中的显式范围／局部请求及对应冻结记录；保留异步过期、确认、失败、停止和恢复保护，不在UI另建业务真值。原3D主图必选、单／多图分派、模型冻结输入、点云及历史规则不主动改动；已有模型后选图入口已确认由方案A承接。

用户已接受原问题②单视角生成规则及③预览规则，见上表。经“首次用F+L建模、下一次想仅用F”的解释后，明确要求保留已有模型后的改选能力，并于本轮答复“采用方案A”。首次建模前继续在3D页现有卡片上选图；已有模型时由原“重新生成”确认弹窗承接改选。新设计版本仍按现有生成资格、确认和冻结规则处理，不把方向偏好等同旧图片版本。

| 已有模型后的候选入口 | 用户操作 | 比较及状态 |
| --- | --- | --- |
| A，已采用：现有“重新生成”确认弹窗中选图 | 点击原“重新生成”→弹窗查看当前设计图缩略图／勾选→确认生成 | 选图与现有生成确认在同一窗口；3D主页面／首次选图及建模业务规则保留，仅调整已有模型的重新生成确认交互 |
| B：3D左栏增加常驻选图区 | 先在左栏勾选，再点“重新生成” | 未采用，不纳入需求 |
| C：“重新生成”旁新增“选择设计图”按钮 | 点击新按钮改选，之后按原按钮生成 | 未采用，不纳入需求 |

A已确认规则：回显当前创作保留的3D方向偏好，不每次重置全选；展示当前设计版本。主视角必选；不可用辅助图不能选入，原已选后失效的辅助图仍可明确取消，原未决／忙碌／只读／缺主图及输入版本保护保留。勾选变化同步显示1张单图／2～4张多图，供应商沿原选择，Tripo／YOYOClaw能力和历史冻结输入规则不改。弹窗取消不改变原3D偏好、不发起生成，最终确认才按新选择提交并保存下次偏好。首次建模前原卡片选择流程保持。需求已对齐、尚未实施，不表示已实现或已取得新的付费生成授权。

源码约束已核对：`model_confirmation()`目前只确认已冻结的plan，Host在准备plan前还会检查既有选择资格。因此不能只在旧确认回调里添加勾选控件并继续提交旧plan；实施A时，应在原Session／Host接缝中先取得并校验本次选择，再冻结／确认匹配的plan。失效辅助图的旧选择不得阻断用户进入改选入口，真正提交仍复查所有原门禁。异步准备期间的输入／版本／组切换须使确认失效或重新准备，不能上传与弹窗不同的图；不扩散修改共用智能模式确认窗口。需求已收敛，实施设计仅细化上述已确认流程。

用户本轮补充边界：修改仅限已对齐的UX和业务逻辑，未讨论／未确认的修改不得自行实施，可能涉及的关联调整须提前说明。以下六项已按四组文本问题取得逐项答复：局部描述、预览状态和删除主图规则均接受建议；单视角局部重生成原先接受保留确认，随后用户明确改为直接提交，替代此前“描述弹框之后再弹生成确认”的规则。首次设计图生成已有确认，因此局部重生成不要求重复确认；左栏原有生成确认流程及3D方案A的模型确认流程保持现状。当前无已识别的遗留需求问题，不追加未讨论的产品行为：

| 细节 | 用户已确认规则，尚未实施 |
| --- | --- |
| 局部描述为空／冲突／上限 | 允许留空并按当前描述和风格重生成；与全局描述冲突时仅本图以局部描述为准；输入上限沿用原描述框规则 |
| 局部文字保存范围 | 仅本次使用，关闭弹框后清空；已提交文字随生成记录保留，不自动新增跨创作／重启草稿记忆 |
| 单视角局部重生成提交 | 描述弹框点击“生成”，输入与状态校验通过后直接提交当前方向1张；不再弹第二次生成确认。点击生成前关闭弹框不提交；原忙碌、缺输入、输入版本及异步过期保护保留；首次设计图生成及3D模型原确认流程不变 |
| 2D选中效果 | 取消2D选中描边及勾选角标，3D选中效果原样保留；不因共享ViewCard改动扩散到3D样式 |
| 预览状态记忆 | 同创作切Tab／更新结果保留模式及当前方向；新建／打开另一创作／重启回四格；首次切大图为主视角，其后四格／大图往返记住上次方向；缩略图描边仅为预览焦点，眼睛／名称气泡仅悬停显示 |
| 删除主图但仍有辅助原图 | 仅清空主图及其设计图，保留辅助原图／设计图；补主图前暂停生成和辅助新增／替换，允许查看／删除。全部原图清空后沿既定纯文字四图规则 |

需要提前说明的实现关联范围：①原Session／Application中的全范围与严格单方向计划、局部描述输入及生成记录，可能新增仅高级模式使用的请求／记录字段，并保持旧数据可读；②A的候选选择、版本校验与计划冻结／确认顺序；③共用卡片及确认控件中仅高级模式对应上下文的适配；④上述行为的相关测试及维护文档。以上是已对齐行为的实现支撑，不新增独立产品功能，已随本轮交付向用户说明。若发现需要改变公共契约、影响智能模式或其它页面、改变供应商参数／历史资产／工作台规则，或另修范围外问题，须先说明具体原因和影响并取得用户确认，再做对应改动；不得借必要重构扩大范围。当前仅需求已对齐，未授权实施。

返回点：上一轮代码已提交，原92条86齐全／6部分、新增24条11通过／13部分及点选分析事实见下方原记录；不把本轮新需求讨论记成原用例全部通过。旧2D改选入口已由方案A承接，后续设计／用例须标明对应规则的替代关系；3D单击等待的优化仍未授权，不借本轮修改。原Toast D5及其它历史队列、预算、平台拒绝边界保留。本轮无新增生成额度消耗，不自动续跑旧缺口或提交文档。

<a id="advanced-flexible-views-review-20261124"></a>

# 2026-11-24 此前：高级模式可变视角及补修本地提交

当时有效指令：用户已确认实施V1.2的M1～M3及补充24条验收用例；完成本步骤开发和验收后，再分析高级模式设计图点选约2秒延迟及与此前版本的差异。第2步授权为分析，未授权提前改变点选交互。沿现有Session／只读点云消费者／Workspace实施，不新增UX；不自动恢复原六项条件缺口、Toast D5及其它历史队列。

### 用户授权本地提交（2026-11-24）

用户在获知本轮开发、验证结果及验收缺口后，明确要求“提交代码，形成代码提交记录”。沿用`codex/team/integration`，以`d7f04859f65ddbb180b15094f196c242f5cbe586`为父提交，将本专项尚未提交的高级可变视角业务、首次完成导航、独立建模选择与草稿恢复、两家单图／多图分派、M1～M3补修、验收中已修正的原生日志用户路径脱敏及相关测试／构建登记／维护文档纳入同一本地提交。提交标识以本节所在Git提交为准；不推送、不创建PR或发布版本。

提交保留验证事实：C++109/109、Python188/188、原LogPrivacy 5/5及Windows完整运行树已有通过证据；两家单图／多图4路代表任务均ready。原92条86齐全／6部分、新增24条11通过／13部分仍分别保留，不能因提交记作全部验收通过。点击延迟8次采样及候选优化记录随文档存档，优化代码没有实施；提交不新增生成、构建或全量测试，也不恢复历史队列。收据沿本节下方原路径保存；本轮逐SHA核对完整运行树构建前清单中的56份源码／测试／资源文件，56/56一致，本次33份变更代码及测试文件全部在清单中，据此复用对应验证结果。`git diff --check`通过；文档同步范围提示无errors，`REVIEW_NEEDED`仅作范围提示，不作PR门禁结论。

文档同步范围：`Docs/AI_ENGINEERING.md`同步高级模块导航，`Docs/architecture/PLATFORM_ARCHITECTURE.md`及`Docs/architecture/review-map.json`同步状态归属、冻结输入兼容、展示消费者与日志输出职责；`tools/ai/README_atomic_capabilities.md`同步供应商张数／单多图契约。两份2026-11-24设计／用例文档及旧高级文档索引随代码纳入，主计划与短状态保存进度和返回点。这里只创建本地Git记录，不冒称PR文档声明或远端门禁已通过。

### 本次已授权执行（2026-11-24，M1～M3）

- 状态：M1～M3代码及本轮可达验收执行已收尾，新增24条按完整分支口径11条通过、13条部分覆盖；未覆盖条件详见下表，不宣称24/24。第2步只读分析已完成源码对照及3种上下文共8次实窗采样，确认约半秒双击判定等待，未复现持续2秒；点击交互未改。单代理，按上述最新授权形成本地提交，不推送。
- 验收：补充PAR 8、AUX 10、NAME 6，共24条，实际通过与缺口逐层记录，原92条定义及其86齐全／6部分审计独立保留。两供应商各8个合法集合采用离线矩阵；新实窗任务按已确认方案为Tripo单图／多图各1、YOYOClaw单图／多图各1，同4任务复用选择／名称／点云／完成／历史证据，不重计为8次。
- 预算：本轮4个代表任务均已ready，各供应商单图／多图各1次；本专项Tripo累计10/15，YOYOClaw累计13次（12 ready、1 stopped）。此前预计YOYOClaw15次为算术错误，11＋2应为13。本轮2D实际7次、5个operation；不为瞬时截图或故障分支额外制造付费模型任务。
- 返回点：第2步结论、测量边界及候选优化见本节“点选延迟分析”。持续2秒的用户现场尚未复现，不将其判为正常或断言新方案回归；若实施响应优化，待用户明确确认该新增修改范围。自有PID3608已正常退出，原Toast D5与其它主线保持原状态。
- 恢复核对：HEAD `d7f04859f65ddbb180b15094f196c242f5cbe586`，已有36个跟踪改动及4个未跟踪交付文件保留；开始实施前无Orca实例或活动构建。最新执行记录接续本节，以下待确认文字为此前阶段事实。

#### M1～M3本轮执行与验证（2026-11-24，本轮执行收尾，条件缺口保留）

三项产品修改已落地于原接缝：点云读取器严格识别v1四图／v2含主图合法子集并保留冻结身份、路径、版本和SHA检查；Session允许明确取消仍投影为已选的失效辅助图，保留pending与其它资格门禁；Workspace统一使用“主视角”标题。新增相关回归，未修改点击等待交互。

- C++定向109/109通过（AdvancedCreation 76、GenerationParticles 33），收据`.tmp/dev/logs/20261124-104202-052/result.json`。首轮108/109中的空上传删除fixture前置错误已补齐并复跑，原日志`20261124-103622-860`保留。
- Python定向188/188通过（高级模型34、模型网关31、YOYOClaw39、高级工作流84），收据`20261124-104522-209`；通用解释器缺PIL／requests的两次环境失败另保留。完整Windows运行树五步通过，收据`20261124-104622-978`，源码身份`637d94c1f9b11d3dafe043eb7f206bd2480ec41bafb0a499454b55b9329c53f4`。
- 用户正常关闭原PID12484后，使用原独立QA配置启动匹配版本PID38364／sidecar3820；运行身份及验收截图在`.tmp/dev/evidence/advanced-flexible-views-20261124/supplement-20261124/`。原262份不可变文件摘要已登记；未覆盖用户工作区。
- w01～w32完成部分命名、辅助图局部重绘及选图分支。w20先明确F+L成功且均已选，w24～w26真实重绘后F成功、L普通失败且旧版本保留；w27～w28两图仍选时拒绝建模，w29～w32明确取消L后仅F单图计划成立。原L参考图的临时本地故障已恢复且SHA一致。此前w11的L本来未选，不能当作已选失效取消证据。
- 4个代表任务均从正式主窗口确认并完成，均仅1次attempt；冻结输入的方向、版本、实际SHA与任务回执一致。单图均仅F，多图均F+B+R，失败且pending的L未上传。各任务等待阶段均有主体轮廓及原生日志`method=local_foreground reason=ready points=8000`、`shape=subject`；4次准备耗时分别472.934、297.395、278.727、284.931 ms。未抓到几百毫秒内的初始Logo帧，PAR-08该分支保留缺口，不以ready代替动效证据。

| 本轮真实3D路由 | Job／task | 产物与可见证据 |
| --- | --- | --- |
| YOYOClaw单图F | `adc0e7d7-f2fe-4229-b9a0-9ce8b687d790`／`1516638939607236608` | ready；GLB 37,119,124字节；w32～34确认／等待轮廓，w62～63历史可见 |
| Tripo单图F | `10062160-916b-410a-a189-a4f1e371d882`／`9d6eeb09-33d4-447f-867f-eb4c18db1e90` | ready；GLB 31,553,132字节；w66～67确认／等待轮廓，w89～90历史可见，w153正常重启后恢复 |
| YOYOClaw多图F+B+R | `96d01672-d508-4360-8175-068b553482c7`／`1516642265065357312` | ready；GLB 32,759,856字节；w57～59确认／等待轮廓，w76～77历史可见 |
| Tripo多图F+B+R | `e77441f5-b158-45fd-b70d-1fd3b8dd54c2`／`ea9344ca-25ca-4a87-b179-a728375b6376` | ready；GLB 32,069,100字节；w80～83确认／等待轮廓，w87完成模型，w148～149历史重开，w157～158正常重启后恢复。w85／86实际仍在checking_model，不作为完成截图 |

本轮2D实际7次、5个operation，分别为`8bfbc081-7e89-4e11-95c2-d38855dbb96c`、`da88e031-ceef-4c24-80f3-f98ebbc6da56`、`ccf85812-e671-42db-9eaa-1bd92545f4a2`各1次，`ffa7a972-2510-4533-a04c-37b3100fa063`、`346e2102-777b-41a8-a4a7-4d474eaa511e`各2次；事实为`design-operation-facts.json`。L本地参考图失败未调用供应商；B曾真实连接失败且状态ambiguous、R曾停止，随后经原窗口明确恢复B／R，无隐式模型重试，原失败证据保留。所有暂移参考图均恢复且SHA一致，无遗留hold文件；正常重启后原262份不可变资产逐SHA仍262/262一致，见`original-assets-integrity-after-restart.json`。

正常关闭本轮PID38364／sidecar3820后，于11:50用同一完整运行树、同一独立配置启动自有PID3608。w154与w159分别确认重启后仍仅F及F+B+R，L取消偏好保留；确认均取消，无新增任务。`restart-route-identity.json`核对Job数25→25、4个本轮任务仍各1次attempt、原task／冻结版本／SHA一致；`preferences-after-restart.json`的两组选择分别`[true,false,false,false]`、`[true,false,true,true]`。`restart-job-integrity.json`另保留完整可变job.json字节摘要发生变化的原始观察，不能宣称所有回执字节未变；不可变资产及任务业务身份按前述独立证据核对。该实例完成延迟诊断后于12:09正常退出，未覆盖运行树。

#### 新增24条逐项验收结果（2026-11-24）

下表“通过”指用例规定层次和分支已有证据；“部分”明确列出本轮未执行条件，不等同发现新Bug。L／I沿109项C++及188项Python定向收据；W／G只取上述匹配运行版及`supplement-20261124/`内实际截图／任务事实。原92条86齐全／6部分独立保留，不累加成116条已通过。

| 用例 | 本轮实际结果 | 状态／保留缺口 |
| --- | --- | --- |
| AF-PAR-01 | 旧v1四图冻结主图读取及SHA保护L通过，原件未改 | 通过 |
| AF-PAR-02 | 两家各8个合法v2集合均从本Job冻结F得到非空主体 | 通过 |
| AF-PAR-03 | 未知schema、非法集合／模式／方向等拒绝L通过 | 通过 |
| AF-PAR-04 | Job／snapshot／路径／版本／文件／SHA错误绑定拒绝L通过 | 通过 |
| AF-PAR-05 | 冻结来源及4任务精确版本／SHA保持；未改用当前组图 | 部分：当前F更新／清空且旧任务仍在等待的同场W未补 |
| AF-PAR-06 | 生命周期与来源保护L通过，W已切组、切Tab并恢复历史 | 部分：未命中主体准备交付瞬间的取消／隐藏／换组竞态 |
| AF-PAR-07 | 不可解码／不可靠前景拒绝L通过；4个合法W对照均见主体 | 部分：本轮未在正式UX制造不可用图片的Logo回退W |
| AF-PAR-08 | 4路真实任务的等待主体、最终模型与历史均有证据 | 部分：4路初始Logo瞬时帧均未截到；不新增任务补截图 |
| AF-AUX-01 | L参数化L／B／R、两选择上下文及普通失败；I计划保护通过。W代表L先成功已选、重绘失败、阻止建模、明确取消后仅F | 通过；W代表证据w20～32 |
| AF-AUX-02 | display_error／asset_pending等L允许移除、拒绝重入 | 部分：本轮W为普通失败，未单独制造缓存读取／解码／asset_pending故障 |
| AF-AUX-03 | 已有模型后2D明确取消L，3D仅F+B+R；2D重绘确认仍含pending L且取消无调用 | 通过；w38～57 |
| AF-AUX-04 | L／I覆盖空位、隐藏与失败图资格，w28仍选无效L拒绝、w31拒绝重新加入 | 部分：删除／替换后隐藏图的全部W分支未在本补修版重跑 |
| AF-AUX-05 | 主图必选与缺有效F保护L／I通过；大图W不改变选择 | 部分：主图缺失／失败／替换后逐种W未补齐 |
| AF-AUX-06 | L恢复／同方向成功仍保持取消；W Tab／跨组／正常重启后偏好保留 | 部分：本轮明确取消失效L之后，再重绘L成功的完整W链未执行 |
| AF-AUX-07 | 无模型时仅L局部重绘；已有内容后明确改选映射3D，普通Tab往返保留 | 通过；w15～18、w39～57、w84～85、w154／159 |
| AF-AUX-08 | L／I原保护矩阵通过，W忙碌时原锁定保持 | 部分：只读／工作台／未决提交等全部组合的W缺口保留 |
| AF-AUX-09 | L修订／旧确认／延迟上下文与双击保护通过，W大图关闭不改选 | 部分：未命中旧计划准备期间改选及重复生成的精确W竞态 |
| AF-AUX-10 | L／I两家各8集合通过；W／G四个代表任务只冻结并上传所选有效图且ready、历史可恢复 | 通过；4任务复用PAR-08，不重复计费 |
| AF-NAME-01 | F、F+辅助、全部范围的标签及生成／刷新／Tab／新建空态均保持新名，正文保留 | 通过；w01、w06～11、w105～125、w151 |
| AF-NAME-02 | 主图空位、生成中、成功及选中卡片的新名已见 | 部分：未专门补主图生成失败状态W，不为文案制造新生成 |
| AF-NAME-03 | 新主图与历史主图的大图外／内标题正确，L／B／R标题正确，关闭不改选 | 通过；w03、w93～101、w162～163 |
| AF-NAME-04 | GPT／YOYO图像、Tripo／YOYO模型各1／2／3／4图确认均显示新名、张数／模式正确；确认取消无新增任务 | 通过；2D w09／45／106／110／114／117／121／124；3D w32／57／66／80／131／135／139／143 |
| AF-NAME-05 | 主文件框“选择主视角”、左辅助文件框正确，均正常取消 | 部分：替换／拖入／移除全部操作W未在本补修版重跑；原用例证据独立保留 |
| AF-NAME-06 | 简繁及转义完整旧名源码扫描无残留；新建／历史W、内部front及请求身份、用户正文与原资产保持 | 部分：独立只读入口W未补；源扫描不替代该分支 |

第1步本轮执行结论：M1～M3已实现，定向自动及完整Windows构建通过，4路真实代表任务成功，新增24条11条完整通过／13条部分覆盖，未发现本轮可见回归；不能写成“全部验收通过”。条件缺口按原编号保留，不以mock、篡改回执或重复付费提交补齐。第2步已按以下范围完成诊断，未修改点击交互。

<a id="advanced-click-latency-analysis-20261124"></a>

#### 第2步：高级模式设计图点选延迟分析（2026-11-24，分析完成，未实施优化）

范围与身份：沿上述完整运行树、独立配置及自有PID3608，启用已有`ORCASLICER_UI_LATENCY_TRACE=1`，只执行原卡片选择、Tab及历史查看，无新增生成。对照当前高级模式相关文件与HEAD `d7f04859f65d`，没有执行历史被拒绝的smart-slicing最新源码比较。状态仍由AdvancedCreationSession拥有，Workspace只消费投影，FeatureHost负责原草稿保存；未新增UI状态所有者、测试程序或产品诊断代码。

源码结论：

- `AdvancedCreationWorkspace.cpp:64`在Windows读取`GetDoubleClickTime()`；本机`HKCU:\Control Panel\Mouse\DoubleClickSpeed`为500。卡片LEFT_UP经`Session::click`保存pending，计时器为系统双击时间＋5 ms，`flush_click`到期才真正改选；双击清除pending并打开大图。HEAD已有相同的延迟判定，因此半秒等待并非本次可变视角新增。
- 新方案在成功flush后增加`host.changed()`，`publish()`在通知界面前同步调用`save_local_draft()`，用于保留3D偏好及输入失效事实。相同JSON跳过写入，变化时写`.part`并原子替换。本轮偏好文件约702～1381字节；3D及下一次建模改选确实落盘，结束后两组本地草稿内容均恢复原值。同步文件I/O处于反馈前，是需留意的条件风险；现有日志未独立标记序列化、写入和重命名起止，不能将mtime当作保存耗时，也不能据此宣称它导致了2秒。
- `changed()`中的650 ms草稿保存计时器不叠加到选中反馈上；`save_draft()`在草稿未脏时立即返回。单纯选图不改变输入dirty，本轮这类点击无需等待HTTP保存；不能把500＋650 ms或网络时间相加解释2秒。
- `ViewCard::display()`只在路径／内容修订变化时请求图片；选中状态变化沿已有bitmap重绘。AsyncPreviewImage命中相同key直接复用，解码／缩放由后台执行。RefreshScheduler沿CallAfter提交，没有额外2秒刷新计时器。

实窗测量：2026-11-24 12:04～12:08，3种上下文共8次。主度量为原生日志中“单击后首次提交”到“到期后选中状态提交”的两个**提交末尾**时间差，覆盖等待及其间主线程工作。它不是精确鼠标松开→屏幕像素显示时延；现有日志没有输入事件、独立保存阶段或paint完成埋点。工具点击／截图往返耗时不用于产品延迟结论。

| 场景 | 样本 | 两次提交末尾间隔 | 选中状态提交耗时 |
| --- | --- | --- | --- |
| 无模型，2D选主图／选辅助／取消辅助 | p04、p06、p08 | 518.597～531.144 ms | 2.4382～3.6661 ms |
| 首次建模前，3D取消／重新勾选辅助 | p10、p12 | 520.260～521.248 ms | 0.4632～0.5367 ms |
| 已有模型，返回2D改选有效辅助／取消失败辅助／恢复建模范围 | p16、p18、p20 | 517.752～524.120 ms | 5.5532～16.8933 ms |

8次相关提交的queue_ms为0.0146～0.5771，均未出现秒级提交。源码和本轮采样一致支持“目前单击有约半秒的双击判定等待”；未复现用户描述的持续2秒，不将其判为正常，也没有证据把它定性为本次方案造成的秒级回归。旧版这里只做源码对照，未重建／实测旧版二进制，不能声称新旧性能完全相同；本轮空闲采样也不覆盖用户当时所有负载条件。

候选优化（仅建议，尚未授权实施）：由原Session统一处理单击即时选中反馈及双击只预览的规则，维持现有卡片样式，并确保双击、快速跨图点选、切Tab／换组、主图必选、失效辅助取消及生成确认不会读到错误范围；将本地草稿持久化移出选中反馈关键路径，同时保留失败提示、正常退出保存及重启偏好。后续若实施，应增加输入／判定／保存／提交／绘制分段计时，在同一Windows主窗口验证普通与负载场景，并复核原有双击及提交保护。不能只缩短系统双击时间或删除偏好保存来消除等待。

证据位于既有`supplement-20261124/`：`latency-samples.json`记录工具前后时间及文件观察，`latency-metrics.json`保存8次原生日志配对，`latency-native-log.txt`保留对应原日志；p01～p21截图反映实际卡片状态，`latency-preferences-before.json`及`latency-preferences-after.json`核对偏好恢复。12:09通过原窗口正常关闭，窗口与PID均已消失，原生日志记录正常析构。此步骤只增加忽略目录中的诊断证据及本计划／短状态，不修改产品源码、构建输入或新增生成预算。

主线：`UX/ADVANCED-MULTIVIEW-20261107` 范围内补充，`ADV-FLEX-01`～`ADV-FLEX-03`。本会话单代理，`codex/team/integration`／`d7f04859f65ddbb180b15094f196c242f5cbe586`。用户已明确授权开始实施并完成规划的92条用例；本专项新生成预算为2D不限、Tripo累计不超过15次、YOYOClaw不限，失败新增提交同样计数，累计调用与任务结果见下方“实施执行”。用户补充YOYOClaw实际使用混元3D，多视图允许2～4图且必须有主图；需核对官方契约及既有代理字段，真实接受仍按用例验证。两份设计／测试文档由本计划索引，不新增任务台账。业务范围仍为原页面、卡片、选中效果和入口，不新增UX；已有模型后复用2D页选图已接受。此前Toast D5剩余28项部分覆盖及旧Tripo3/5保留为独立返回点，本专项预算不与旧账混算，不复活旧质量纠偏方向。

### 用户实测补充：等待点云未切换（2026-11-24，ADV-FLEX-03，已定位、未修复）

本轮用户要求查看刚才Tripo生成时始终显示公司Logo点云的日志，仅进行只读诊断及本计划记录，不扩大为产品修复、重建、自动续跑剩余验收或新增供应商生成。当前普通配置实例31436运行本checkout的r5完整运行树；用户任务`4f78be42-0987-4f86-b54e-20d8bb62f6ce`使用Tripo、F+L两图。09:32:32.741729的原生日志记录`method=decode reason=invalid_or_unavailable_image canceled=false points=0`，09:32:32.778777记录`source=1 shape=logo-fallback`。该任务09:35:21完成，收据为ready／100%，`model.glb`为31,739,968字节；冻结主图为1199×1312的PNG、2,076,108字节，实际SHA与原收据完全匹配。证据摘要见[本轮诊断](../../.tmp/dev/evidence/advanced-flexible-views-20261124/particle-reference-v2-diagnosis-20261124.json)，不复制用户图片或完整收据到源码。

根因是展示消费者遗漏新版快照兼容：`advanced_multiview_model_contracts.py:12`的新任务使用`approved-multiview-input-v2`；`GenerationParticleImage.hpp:101`～`:105`仍只接受`approved-multiview-input-v1`，在读取图片与前景推理前即返回空形状，`InlineModelGenerationView.cpp:463`～`:467`随后保留Logo。Host已经正确传递本Job冻结的`inputs/front.png`及原`job.json`，不应改用组中后来的图片。共用展示校验入口意味着所有使用v2快照的高级单图／多图、Tripo／YOYOClaw均受该条件影响；本轮实际定位任务为Tripo F+L，不把其余分支写成实窗复现。状态归属为只读展示模块，生成资格与任务真值仍归原Session／Application。

既有`test_generation_particles.cpp:363`的冻结主图回归只构造v1快照，未覆盖此次v2变更；原92条审计的86条证据齐全仍是原定义的覆盖结果，不表示等待动效无缺陷。后续补修应在既有展示校验中兼容合法v1／v2，保留Job身份、冻结主图版本、路径与摘要约束，并补新旧快照、合法选图集合及拒绝错误绑定的定向回归；再独立核对Logo到主体点云的真实展示。当前未修改产品／测试源码、运行产物或92条定义。原6条部分覆盖、Toast D5及其它返回点保留；本轮没有新增生成调用，用户手动任务不混记为代理专项调用。

### 本地改动复核（2026-11-24，ADV-FLEX-03，2项确认、未修复）

评审身份：`codex/team/integration`／`d7f04859f65ddbb180b15094f196c242f5cbe586`加本地未提交改动。范围为31个变更产品／测试／构建文件及相关原有消费者，逐文件SHA见[复核收据](../../.tmp/dev/evidence/advanced-flexible-views-20261124/local-change-review-20261124/review-receipt.json)。沿输入、Session选择／资格、首次导航、桌面投影、Python计划与冻结输入、两家单图／多图网关及历史恢复检查。本轮未修改产品或正式测试源码、未重建产品、未启动GUI，也未新增供应商调用；下列新增问题的证据是当前源码离线复现，不能记为真实窗口已复验。

| 优先级／问题 | 触发及用户影响 | 根因与建议修复 | 本轮证据与状态 |
| --- | --- | --- | --- |
| P1：已选辅助图失效后不能取消 | 原F+L设计成功且默认勾选；更换风格重绘时F成功、L普通失败并仍待更新，用户不能取消L后只用成功F建模。原先选中的辅助图缓存读取／解码失败也会锁住所选范围；影响Tripo和YOYOClaw共用选择入口 | `AdvancedCreationSession.cpp:372`～`:379`保留有原版本的辅助图勾选；`:394`又对所有不可用图同时拒绝选入与取消，资格因此持续报`design_regeneration_required`或`missing_current_view`。建议允许移除已选的失效辅助图，仍拒绝加入不可用图、取消主图或提交包含无效图的任务；不自动缩减用户选择，不改变UX | 当前`Session.cpp`独立编译探针复现两条分支，均为取消无效、L仍选中、F单图建模不可用。[C++结果](../../.tmp/dev/evidence/advanced-flexible-views-20261124/local-change-review-20261124/selection-probe-results.jsonl)。受控Application产生相同“旧L保留且pending”状态；后端prepare只选F受理image计划、选F+L正确拒绝，实际模型提交0、供应商调用0。[后端结果](../../.tmp/dev/evidence/advanced-flexible-views-20261124/local-change-review-20261124/backend-selection-probe-results.json)。已确认、未修复，GUI待补修后验证 |
| P2：合法新任务快照被等待点云读取器拒绝 | 使用v2冻结输入的高级任务等待时始终Logo，覆盖两供应商单图／多图共用消费者；用户实际Tripo F+L任务已完成且主图无损 | 写入端改为`approved-multiview-input-v2`，`GenerationParticleImage.hpp:104`仍只认v1。建议在原消费者兼容合法新旧格式并保留冻结主图身份／路径／SHA校验，补v2及错误绑定回归 | 真实用户任务日志、冻结主图摘要及现代码分支已确认，详见上一节；未修复。其它供应商／张数由共享代码推及，不冒充分别实窗复现 |

新增P1的漏测原因与点云问题不同：`tests/slic3rutils/test_advanced_creation.cpp:422`的失败辅助图用例一开始就清空该视角，因此它从未进入3D选择；没有覆盖“原来成功且已选中→重绘或缓存失败→用户手动取消”的连续状态。后续补修需覆盖普通失败／停止后的选择移除、缓存失败、Tab往返、同视角恢复仍保留偏好、主图仍必选及两供应商后续单图／多图计划。既有粒子用例则只构造v1冻结快照，未覆盖本次v2契约的原有消费者。

本轮未确认第三项同类明显回归；此结论限于上述评审与离线探针，不代表全量无缺陷。原92条仍保留86条证据齐全／6条部分覆盖；六项是验收条件缺口，不作为六个已确认Bug计数，不因新增缺陷静默改写原定义。下一步等待用户确认这2项的统一补修范围；源代码与正式测试保持当前状态，原Toast D5及其它返回点不接管。

### 三项补修方案与用例交付（2026-11-24，待用户确认实施）

本轮补充属于原`ADV-FLEX-03`范围：M1修复等待点云新旧冻结输入兼容；M2修复已选失效辅助图无法取消；M3统一系统视角显示名为“主视角”。文档为[开发设计V1.2／第12节](ui-redesign/2026-11-24-advanced-flexible-views-development-design.md#12-v12待确认补修方案)及[测试用例V1.2／第12节](ui-redesign/2026-11-24-advanced-flexible-views-test-cases.md#12-v12补修测试用例24条待确认)。规则新增R13～R15；原R01～R12及92条定义不改号、不替换。

命名源码盘点：`src`、`resources`、`localization`、`tools`、`tests`中旧简体／繁体／Unicode转义名称只命中`AdvancedCreationWorkspace.cpp:50`的旧title()常量；central_title()已经为“主视角”。旧title()被描述框标签初始及刷新、2D／3D生成确认范围、上传文件选择框、大图外层对话框及内层卡片共同消费，因此仅改中央标题不能覆盖用户反馈。拟归并显示名入口，所有系统视角名称统一；保持内部`front`、ViewId、输入路径、供应商字段及历史原件，保留用户描述原文、自定义创作名和原“全部视角”聚合语义。没有改布局、控件或删除描述框。

M2进一步核对既有模型路径：`AdvancedCreationSession.cpp:346`的pending保护会在DesignForNextModel调用toggle()时提前拒绝取消。因此方案须同时覆盖首次3D卡片和“已有模型→2D明确改选→3D原重新生成”；不能只修Model分支。此项仍归原已确认选择缺陷的消费者覆盖，不新增第三个已复现Bug；该路径本轮为源码分析，未冒充实窗或编译探针已验证。拟在原Session按上下文承接明确取消，并保留普通2D待重绘计划、主图必选、无效图禁止选入及未决／只读／忙碌／确认修订保护。

补充用例24条：PAR 8、AUX 10、NAME 6；与原92条合计116个定义，参数化分支另计。新增24条均为待确认／未执行，前轮缺陷复现不是补修通过。原86证据齐全／6部分仍仅对应原92条，原六项条件缺口不因本轮文案补充自动续跑。用例覆盖两供应商各8个合法集合的点云／选择／冻结路由离线分支，及Tripo单图／多图、YOYOClaw单图／多图各1个新Windows版本真实代表任务；同4个3D任务复用选择、命名、动效与历史，不重复计算为8次，不为文案新增生成。后续执行仍受原专项剩余额度约束，不扩大Tripo15次上限。

本轮只更新两份方案／用例及主计划／短状态，产品／正式测试源码与原构建产物保持原样，未启动GUI、运行产品测试或调用供应商。文档核验通过：原92条＋补充24条ID唯一连续、15条规则追踪齐全、62处本地链接／锚点有效、表格／围栏完整，34个已复核源码／测试／构建文件SHA未变，`git diff --check`通过；[核验收据](../../.tmp/dev/evidence/advanced-flexible-views-20261124/local-change-review-20261124/supplement-design-validation.json)。交付用户确认后再按同一范围实施；不提交、推送或接管其它返回点。

下表保留设计基线核对；当前实现和验证结果见下方“实施执行”，新发现的两项回归及本轮文案补充以以上记录为准。

| 编号 | 用户目标 | 设计基线核对与原状态 | 对齐后验收方向 |
| --- | --- | --- | --- |
| ADV-FLEX-01 | 上传N张原图，只生成对应N张设计图，不再固定补齐四视图 | `advanced_multiview_application.py:102`首次仍固定`VIEWS`；已确认最多四槽位、纯文字保持四图；删除或替换原图均立即清空对应设计图显示和3D候选，新图成功后才显示；未实施 | 图片输入1／2／3／4张的计划、调用和结果一一对应；未上传方向不隐式补生成；纯文字保持现状；刷新、重开及失败回退不得恢复已失效旧图 |
| ADV-FLEX-02 | 每次空白创作及“新建创作”后的首次设计完成，自动切到3D Tab；用户返回2D后不再自动切换 | `AdvancedCreationSession.cpp:126`～`:166`已有Unarmed／Pending／Consumed与新建重置，Host在新组请求受理后启动一次引导；Workspace`:2223`消费。用户明确本次目标必须全部成功才跳转；旧反馈无版本信息，改由后续用例复现，未实施、未实窗验证 | 按本次目标N张判断完成，同一创作最多引导一次，新建重新开始；部分失败不自动跳；用户返回2D后保持；旧回调和历史打开不抢页；跳转不提交3D任务 |
| ADV-FLEX-03 | 3D页默认全选已生成设计图，主视角必选；选1张用单图接口，选多张用多图接口，覆盖Tripo与YOYOClaw | `AdvancedCreationFeatureHost.cpp:671`未提交选图集合；`advanced_multiview_models.py:58`及`approved_paths`固定四图。已确认复用现有中央卡片选中效果；辅助图失败后允许手动按成功图建模；已有模型后在2D页明确改选再用于下一次3D，未实施 | 默认全选可用设计图、主视角不可取消；普通Tab往返保留选择，同视角更新不重置；现有卡片按上下文消费2D／3D选择；精确冻结所选版本，1／2／3／4张路由、恢复和历史一致 |

源码证据：`src/slic3r/GUI/AI/ModelGeneration/AdvancedCreation{Session,FeatureHost}.cpp`、`src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp`、`tools/ai/advanced_multiview_{application,repository,models,model_contracts,model_workflow}.py`、`tools/ai/{model_provider_gateway,tripo_client,yoyoclaw_provider_gateway,yoyoclaw_client}.py`及现有`test_advanced_creation.cpp`。Tripo底层客户端已允许主视角加至少一个辅助视角；2026-11-24补取Tripo官网多图正文及腾讯云专业版接口正文，主图必填／辅助具名可选与当前设计一致。官网新版任务示例不触发本项目现有generation网关迁移；YOYOClaw仍沿原代理字段。部署接受与实际成功按真实矩阵逐条验证，来源范围见设计8.3。

### 已确认的需求口径（含本轮补充）

1. **输入和数量**：保留主／左／后／右四个上传槽位，最多四张。图片创作按实际上传槽位生成对应设计图；纯文字创作暂时保持现有四图能力及描述框。用户提及后续版本移除高级左侧描述框，仅记录为未来方向，不纳入本轮实施范围。
2. **自动跳转**：初次空白创作及每次“新建创作”后，本次应生成的全部设计图成功、结果可用后自动进入“生成3D模型”Tab。部分成功、部分失败不自动跳转；用户主动返回2D后，同一创作不再自动跳转，新建重新开始一次性规则。跳转只导航，不自动提交模型生成。
3. **移除或替换原图**：删除、直接替换某个视角原图采用统一规则，立即清空中央对应设计图的图片内容并退出3D候选；替换后新设计图成功且可用才显示，失败或停止不回填旧图。清空沿用既有卡片和空位表现，不重排网格、不新增布局。保留原始文件、设计版本及已生成模型的历史证据；刷新、Tab往返、重新打开当前创作和晚到回调不得使失效旧图重新显示。若删除或替换主图，新3D生成因缺少可用必选主图而不可提交，不自动提升辅助视角为主图。删除全部原图不自动生成或恢复纯文字四图，后续显式生成再按有效输入处理。
4. **3D选图**：当前创作首次建立3D选择时默认勾选全部可用设计图，主视角固定勾选；用户接受Tab往返及同组更新保留勾选的建议。后续更新同一视角不覆盖用户此前勾选状态，新增可用视角默认纳入初始候选，移除或失效视角退出建模候选。仅主图走所选供应商的单图能力；主图加辅助图走其多图能力。2D重新生成范围与3D建模选择由原Session按动作管理，普通刷新／切页不互相覆盖；已有模型后用户在2D页明确改选供下一次3D使用，规则见下节。主图必选只约束3D，不扩大到2D局部重新生成。
5. **反馈处理**：用户无法提供旧版“不自动跳转”的具体版本和现场条件，不再将其作为需求对齐阻塞。后续设计并执行覆盖首次进入、新建后首次生成、连续新建、部分失败、返回2D及旧回调的用例；若发现问题再分析修复。此答复不把本轮“继续对齐需求”扩大为现在实施或调用供应商。

6. **部分失败后的手动建模**：用户接受建议；本轮操作结束、主图可用后，允许手动进入3D，只使用选中的成功图建模。首次自动跳转仍要求全部目标成功，两项门槛分开。所选图片需有效且匹配输入版本，活动任务、未决提交和只读保护保留；未选辅助图失败不阻断合法单图／多图请求。

### 复用现有UX的已确认方案

- **源码核对**：`AdvancedCreationWorkspace.cpp:1842`的`update_model_presentation`仅在3D Tab且`generation_view->has_content()`时隐藏中央设计图网格；首次建模前无3D内容，本来就显示现有设计图卡片。`:1572`的单击／双击事件、`:863`的黄色选中边框和`:901`的角落对勾可以复用。此前新增左侧缩略图勾选区的建议正式撤回，不实施该UX扩展。
- **首次建模前**：自动或手动进入3D Tab后，在现有中央设计图卡片上使用原单击选中／取消、双击查看效果。仅投影3D业务选择，默认全选可用图、主图不可取消，不新增复选框、锁图标、卡片样式或侧栏区域。
- **已有3D模型后的再次选图**：用户已明确接受“返回2D Tab，用原设计图卡片明确改选，再切回3D点击原‘重新生成’”的流程。本次明确改选用于下一次3D输入，主图仍必选；普通Tab往返、轮询、打开大图及自动状态变化不重置3D选择。不能仅凭2D自动selection revision变化判断用户主动改选，以免上传／风格更新或快照恢复覆盖人工选择。
- **2D与3D范围**：2D页仍可只选辅助图进行局部重新生成，不强迫2D包含主图。下一次3D从用户明确选择中的可用设计图确定范围并保持可用主图必选；2D未选时的原默认全范围仅解释为当前有效目标，不能重新带入未上传或已清空方向。3D已有明确选择时不因空选择或普通刷新回退全部四图。现有确认弹窗使用实际所选视角和张数，保持原样式与入口。
- **边界**：本轮仅调整业务资格、状态、输入范围和已有控件的数据投影；不增加按钮、选图区、布局、视觉样式或新的页面流程。新增选图状态归既有Session，选图确认与版本校验归Application／Job-v2；UX复用不等于照搬原“未选即固定四图”规则。

### 本轮文档交付

最新接续（2026-11-24，以本段为当前结论）：r7沿普通配置复用r5完整运行树，自有33072，未修改产品／测试源码或构建。AF-NAV-04在全新`59fc4c35`组通过原主窗口确认并提交唯一主图操作`f51a346c-c01b-49fc-8242-56f4c0f02fcf`。以允许全部共享的level-1 oplock暂缓新缓存partial的正常写入；后台已succeeded、current版本`4ff0320c`存在，但最终缓存尚不存在时，实窗保持2D且主图仍加载。竞争I/O实际等待53.844438秒；显式解除后同一次写入成功，最终缓存与服务版本SHA一致，partial消失，未切Tab、改草稿、手工重取或再次生成即自动3D。该证据覆盖下载完成路径的本地缓存等待，不声称HTTP限速或解码器耗时，亦不复用此前独占锁写入失败冒充纯等待。见`r7-nav04-successful-cache-wait-audit.json`。AF-NAV-04闭合，审计现为86条evidence_complete／6条partial，仍未宣称92/92。

r7操作文件SHA及全部21份模型Job逐SHA不变；无新增3D调用，本轮2D新增1次。当前42个operation／60次2D调用，见`r7-design-call-budget-audit.json`；Tripo仍8/15、YOYOClaw3D仍11次（10 ready／1 stopped）。自有33072及sidecar3280经原窗口正常退出，缓存等待辅助27240已释放并退出，全部组无活动operation，见`r7-cleanup-state.json`。原200%缩放、普通配置及已存在资源保持；两份V1.1交付定义不变。剩余六项为SEL-13精确快速操作、SEL-14备用可用模型、ERR-01配置／目录异常、ERR-07转换／拓扑分析、ERR-10只读参数／OBJ、COMP-08不可写安装资源W；原界面可达范围的文本问题及目录故障注入拒绝边界仍保留。

r7交付复核`r7-documentation-delivery-integrity.json`再次确认92个用例ID及九组编号完整、12项规则、19处本地引用和24块表格／围栏有效；两供应商各8条正向用例证据齐全。54项产品／测试／资源文件逐SHA与r5一致，本轮只补原NAV-04实窗证据、审计及两份协调记录，不重复构建或已通过的自动测试，不改变验收定义。

当前目标状态：剩余验收受阻，实施及86条证据齐全成果保留。原界面不可操作分支的口径问题与实窗条件缺口在r5／r6／r7连续保留；本轮已完成可独立推进的NAV-04，其余六项不能以已通过的接口测试、较慢连续点击、普通可写开发目录或原生解析失败代替规定实窗分支。恢复条件：取得已提出的现界面／接口分层验收问题答复，以及精确快速操作、转换／拓扑失败和不可写安装资源的对应可执行验证条件；目录网络故障注入仍受平台明确拒绝，不重试同一操作。此状态不表示用户暂停、取消或完整验收，不缩减92条，不自动接管Toast或其它历史主线。

此前r6接续（2026-11-24）：沿普通配置启动自有49640，复用r5完整运行树，未修改产品／测试源码或构建。真实YOYOClaw图像任务`ac2eb706-ede6-4ab4-af67-c36848e14174`在`a33a41d7`组经原主窗口确认、提交、停止；在左／后／右设计图为空时切3D，原生成按钮禁用并实际点击。点击前后后台`active_operation_id`仍指向该操作且`stop_intent=true`；点击后观察早于终态写入3.873977秒，终态为stopped，迟到候选未安装，原主图版本保留。21份模型Job文件逐SHA未变，无新3D提交，见`r6-err08-stopping-guard-audit.json`。AF-ERR-08闭合，当时审计为85条evidence_complete／7条partial，未宣称92/92。此前r4及本轮较早GPT截图均晚于各自终态，不计入该精确停止中证明，原证据保留。

本轮两次2D调用均已计入预算，当前41个operation／59次2D调用，`r6-design-call-budget-audit.json`；Tripo仍8/15、YOYOClaw3D仍11次（10 ready／1 stopped）。最初按历史卡片位置推定44e74852不准确，实际打开并测试的是a33a41d7，已在时序审计更正，未将错误组查询当作活动状态证据。49640及sidecar34644均已正常退出，所有新操作均已终态，无活动生成或未恢复故障。Windows缩放保持原200%。SEL-13的L证据已细化为三个选择上下文、异图双击结算、同图双击不改选、提交前结算和新建取消；精确阈值内W仍待补，不能用要求观察／单次输入／刷新之外的批量输入制造证明。

文档复核`r6-documentation-delivery-integrity.json`确认两份V1.1仍为原92条定义，12项规则、19处本地文件引用及24块表格完整；Tripo／YOYOClaw各8条正向用例的证据均齐全，54项产品／测试／资源SHA与r5一致。本轮不重复构建或已通过的自动测试，`git diff --check`通过，文档同步范围提示errors为空且仍为REVIEW_NEEDED，不冒称PR声明检查完成。

本次接续核对（2026-11-24）：`YoYoClawConfig.from_environment()`仅采纳非空环境值，空值回退各内置默认配置，`configured`按字段非空判断；因此清空环境值不能证明YOYO缺配置的实窗分支，不能为测试擅改配置政策。关于现有可达实窗与备用模型／只读参数／缺配置接口分层验收的问题仍待用户文本答复，未缩减92条定义。本轮尝试启动目录网络错误隔离实例时，启动命令在执行前被自动审批审查拒绝（`blocked by policy`）；基线写入、端口检查及实例启动均未执行，不存在由此产生的r6进程或待恢复环境。该目录故障注入不得换工具、代理、入口或改写命令重试；不能将未执行的预期证据文件计为存在。普通配置下的现有运行树实窗验证与该被拒绝操作分别记录。

最新接续（2026-11-24，优先于下方r3／r4状态）：r5完整运行树收据`20261124-083045-932`的catalogs／build／install／runtime／Python五步通过，源码身份`487a86cb1085578528ea0a6b3001187ccc268d9f467730201b220d35b4d1c108`，身份记录`windows-runtime-identity-r5.json`。核心LogPrivacy 5/5通过，收据`20261124-082900-587`；集成检查包含Git且零错误，`r5-verify-ai-integration.json`。Tripo缺配置的F及F+R实窗拒绝已完成，原环境恢复，`r3-err01-missing-config-injection.json`为restored。自有r4实例4204及r5实例49428均已正常保存并退出，无活动生成或未恢复故障，DPI保持原200%。

日志缺陷复验完成：r4首版4/4与完整运行树仍保留，收据`20261124-075332-737`／`20261124-080441-037`。沿独立OBJ副本完成检查、耗材色映射、项目保存及正式切片后，普通日志最终36行脱敏、2行`create missing sub_path`紧接Windows盘符遗漏，失败证据`r4-comp08-native-log-privacy-audit.json`未覆盖。补修仍在原核心formatter，不改业务状态或UX；r5真实重开隔离工程、另存、正式原生切片及保存退出后，12,810行新普通日志中48行用户目录被脱敏，包含实际触发的无分隔符路径；所列凭据／图片正文／私人用户前缀模式命中0，22行备份与216行slice相关日志证明非空验证，见`r5-comp08-native-log-privacy-audit.json`及`r5-privacy-native-workflow-audit.json`。此结论只覆盖扫描模式，不宣称通用隐私内容穷尽；r2的70行及r4的2行原失败保留。COMP-08仍因不可写安装资源W而partial。

补验ERR-08新增right单图2D操作`21188c64-7351-449f-ab02-72a75d6451f8`，最终stopped、迟到结果未安装，右图仍空，全部21份原始模型Job文件SHA保持。停止请求截图早于终态，但3D按钮禁用截图晚于后台终态约1秒，不能证明精确“停止中＋缺图”；修正审计声明并保留partial。本专项当前39个operation／57次2D调用，Tripo8/15、YOYOClaw11次不变；日志回归不产生供应商生成。92条仍84齐全／8部分。设计8.3进一步区分官方编码前6M、图片合计8M与本地20MiB限制，不把6M字节误写为像素。

最终文档复核`r5-documentation-delivery-integrity.json`确认92个唯一连续用例ID、9组数量、12项规则、19处本地引用、24块表格／围栏、69条不同自动引用及8份自动收据完整；54项产品／测试／资源文件逐SHA与r5一致。`git diff --check`通过；文档同步脚本为范围提示、errors为空，因本轮未创建PR且无PR声明，状态保留REVIEW_NEEDED，不冒称PR门禁通过。两份交付文档仍为V1.1，用例定义和验收范围未缩减，无自动提交／推送／打包。

最新接续（2026-11-24，本段为当前状态，下方较早计数保留作证据）：r3已完成catalogs／build／install／runtime／Python五步，收据`20261124-053925-262`，源码身份`7b1282f1d80c642712f354088fae4c957b0c4b46308be07fcddfcac7962fdfe1`，当前自有实例47700。审计已吸收实际100／125／150%DPI及未决回执夹具重启，现为84条evidence_complete、8条partial，全部证据引用存在，未宣称92/92。r3实窗已补齐INV-06文字四图、NAV-07仅重画成功F仍保持2D／补齐失败L才自动3D、NAV-06首次停止后晚到结果不安装／不跳转；NAV-12仅保存输入变更不导航，新明确计划完成才导航；PLAN-03／05沿原模态保护，取消后按新选择重算，未提交模型。COMP-01旧四图组／Job及COMP-06旧智能单图Job均真实重开；智能结果沿唯一工作台完成原生检查后返回，模式独立。SEL-10已有模型后仅双击未选L查看，下一次计划仍F+B+R。上述证据均已纳入审计。

本次完成COMP-04未决分支：在独立验证数据的44e74852组／3ed35707操作中构造F-X持久化未决回执，右图保持缺失；真实窗口在重启前后均显示原“存在未完成的请求，请先恢复原任务结果”保护，点击3D生成无确认或新提交。正常关闭49360后，以同一r3运行树及专项datadir重启47700，再沿原历史入口打开；18组及20个Job的全部操作、attempt、provider request／task及冻结输入关系与重启前一致，见`r3-comp04-unresolved-restart-relationship-audit.json`。这是实窗持久化夹具，不声称真实供应商出现提交不明。两个原文件按原字节及SHA恢复，收据`r3-err08-unresolved-injection.json`为restored，重新切组加载后原普通右图失败恢复为可按主图建模。ERR-08已吸收未决叠加缺图证据，仍保留停止中叠加缺图分支。本轮零新增2D／3D生成、无产品或测试源码改动、不重复构建；开发设计8.3按本次官网正文修正不同版本辅助图片格式说明，未改变统一PNG及2～4图含主图的本次契约。

本轮文档复核：92个用例ID唯一连续、9组数量及12项规则完整；两份正文19处本地文件引用、24块表格／代码围栏、67条不同自动引用及6份自动收据核对通过，见`r3-documentation-delivery-integrity.json`。新增恢复核对`r3-comp04-restoration-and-no-generation-audit.json`再次确认原SHA、38个operation／56次图像调用及所有模型attempt不变；文档检查只证明文档与证据引用完整，不提升其余8条部分覆盖状态。

本次继续补齐五项：NAV-10设计生成中跨模式／跨组／离开创作页，结果完成后均不抢当前页面；新建保存／解码竞态仍明确由L／I补充，R已完成后才新建的旧截图不算该W竞态。NAV-11从2D打开44e74852右图失败套图，轮询后仍2D，保留原失败operation `3ed35707`且零新生成。INV-01分别以四张设计图为前置删除L／B／R，中央即时清空，原四设计文件SHA及原模型链接字段全部保留，见`r3-inv01-original-assets-preservation-audit.json`。INV-09连续A→B→C替换的input_epoch及upload revision依次变化，图保持空，仅C显式生成；C／A／B乱序回调在既有L／I断言验证，不冒充三次并发真实生成。SEL-07单独使用文件框单选及原“打开”按钮，明确L=false前置，替换／成功恢复后仍false，下一次建模确认仅F；选中B失效／恢复保持true已有独立实窗事实。此前文件框双击造成的一次2D改选不计为偏好保留证据。

当前38个本专项operation的`new_image_calls`合计56，排除复制旧组，见`design-call-budget-audit.json`；Tripo仍8/15、YOYOClaw11（10 ready／1 stopped）。旧智能工作台的本地原生修复衍生Job不算供应商生成POST。所有审计证据均在`.tmp/dev/evidence/advanced-flexible-views-20261124/`；当前实例位于44e74852原右图普通失败组的3D页，Tripo／100万面、有效范围F，无模态、活动生成或未恢复故障文件。与r3身份记录逐SHA比较的48项产品／测试／资源文件一致，`r3-current-source-match-audit.json`；本次只补证据及文档，不重复构建／已过自动测试。

此前补验：COMP-05实际切换Windows缩放100／125／150%，逐档核对首次3D卡片／三个空位、主图不可取消、双击大图及已有真实模型；结束后恢复原200%。NAV-04通过独占缓存`.image.part`验证服务成功但图片不可用时仍停2D，解除后沿原草稿保存触发本地重读，恢复原空描述后自动3D；期间没有点击3D Tab或再次生成。此注入发生缓存写入错误，不能冒称纯慢下载／解码，其精确W分支仍保留。ERR-07在独立验证副本分别制造原模型读锁及无效GLB，原“重新加载预览”均恢复；原GLB事先备份并按相同SHA恢复，Job／task／受理记录／冻结输入及生成计数不变，见`r3-err07-parse-recovery-no-generation-audit.json`。当时COMP-04精确比较正常关闭43056、重启49360前后全部operation及受理记录一致，停止任务`1516525617574592512`仍stopped且输入不变；本轮再补的未决夹具重启见上方最新记录。

ERR-10补齐现有Tripo100／200万面选项，200万面在F单图及F+L多图确认中保持2000000并投影精细几何；恢复100万面投影标准几何，切YOYO恢复供应商默认面数及数字最新版模型。全部取消确认，`r3-err10-no-new-generation-audit.json`逐任务证明零新增生成。原几何／贴图／输出格式只读、没有独立3D模型版本选择器；关于这些分支按契约验证并界定实窗范围的文本问题仍待用户答复，未将无答复视为同意改变正式定义。

COMP-08完成独立数据目录3402文件清单及6份普通日志的脱敏模式扫描，证据`r3-comp08-asset-privacy-audit.json`只记录分类、计数、相对文件名及行号，不复制敏感值。发现旧r2原生工作台备份／切片诊断有70行用户临时目录绝对路径；当前r3及sidecar日志未命中所检查的凭据／图片正文／用户路径模式。该原生旧路径日志问题明确开放，未因属于既有流程而豁免或宣称隐私用例通过，也未在本次业务改动中扩大修改通用日志系统。

本轮沿AF-COMP-08处理上述已观察缺陷：状态所有者仍是libslic3r现有日志输出，脱敏在原文件／控制台formatter内完成，不让内核依赖GUI的DiagnosticLogs，也不改变业务状态、输出目录、日志级别或UX。新增小型路径脱敏辅助及定向核心测试，覆盖Windows／Unix用户目录、带空格用户名、JSON转义、公开路径与任务ID保留；相对资产定位信息保留。源码范围限定`utils.cpp`、新`LogPrivacy.hpp`及源清单、核心定向测试和维护文档。旧日志保留为失败证据；补修后须刷新完整Windows运行树，复验原生工作台／切片及新普通日志。不可写安装资源W与其余七项不由此豁免。

r6结束时未结七项：NAV-04纯最后下载／解码延迟（后由上方r7正常缓存等待闭合）；SEL-13双击阈值内连续操作；SEL-14备用可用模型；ERR-01的YOYO缺配置／catalog检查中点击／错误／空列表／下架；ERR-07转换／拓扑分析W；ERR-10现UX不可编辑的参数／OBJ分支；COMP-08不可写安装资源W。ERR-08停止中叠加缺图已由上方r6真实时序证据闭合。已发现的原生临时路径日志问题由r5修复并实窗复验，不能代替COMP-08其余分支。自动及真实服务证据不替代这些W分支，不新增UX制造测试入口。后续继续核对正式界面可达范围及异常注入条件，原UX不可编辑分支口径仍待文本答复；此前Toast D5及其它主线仍为返回点。

接续状态（2026-11-24，以本段优先于下方早期计数）：开发设计及92条测试用例V1.1已交付，两供应商各8种合法选图组合均真实成功并逐个历史重开。Tripo累计8/15；YOYOClaw累计11次（10 ready、1 stopped），最新单图Job `3cd88694-2fc3-47d8-80e0-95ce116cf5ac`／task `1516550041120047104`，GLB 37,999,532字节。审计当前65条证据齐全、27条部分覆盖，不等同92/92通过；完整明细在`.tmp/dev/evidence/advanced-flexible-views-20261124/case-coverage-audit.json`。2D调用待按operation的new_image_calls复核，未以attempt条数代替真实调用数。自有r2实例37532已请求正常关闭，无活动生成。

接续补修及待验：真实删除全部上传后显式文字生成只计划F（AF-INV-06），Repository／Application修复后84/84离线通过，收据`20261124-051519-334`，尚待新运行版四图实测。首次F+L中L普通失败后手动F单图建模，以及返回2D显式补L保持2D（NAV-05／09）已验证；另组未手动进入3D时补齐L后自动跳转（NAV-07正向）通过。只重绘已成功F仍有失败L的分支新增回归；补修要求Host传完整`frozen.design_targets`，Session同时检查当前完整目标。最新`20261124-052211-183`编译成功、76/77通过，失败为原测试在仍有L上传时人为缩小目标的不一致前置，现已改为真实删除L并显式受理新操作，待重跑，不抹去失败收据。新增Tripo原task GET恢复／耗尽／停止、未上传方向拒绝及局部O不能缩小完整T断言待运行。构建期间冻结跟踪文档与源码；完成定向C++后刷新完整运行树，再补实窗缺口。

补修复验：`20261124-053241-345`中84项设计图＋15项网络测试通过，Tripo仅沿原GET恢复／耗尽／停止及图片目标越界拒绝断言均实际执行；`20261124-053315-898`中72项AdvancedCreation通过，包含纠正前置后的删除／新计划与首次成功图局部重绘回归。另以真实临时文件系统阻塞`.part`写入，验证本地草稿保存失败保持旧检查点、失效图仍隐藏且内存保持dirty，恢复写入后可持久化；`20261124-053701-350`中11项AdvancedDraftInput通过。旧四图高级Job、旧智能单图Job及旧组按逐文件哈希复制到独立验证目录，原件未改，`legacy-assets-copy-verified.json`。本专项24个operation的`new_image_calls`合计37，排除复制的旧组，`design-call-budget-audit.json`；后续真实调用另续记。完整运行树刷新及实窗补验继续。

实施执行（2026-11-24）：D1～D4首轮源码已贯通：图片目标只取上传方向；输入删除／替换原子清空current，明确同路径重选同样失效；Session分别维护2D与3D选择、受理目标／epoch的一次性引导；Host保存本地草稿和失效检查点，确认绑定选图修订与精确可见版本；Job-v2嵌套快照v2只复制所选1～4图，兼容严格四图v1；Tripo／YOYOClaw按1图或2～4图分别分派。无新增UX控件／布局。D5及D6进行中，尚未构成92条完整通过。

自动验证：最新高级Python110/110通过，收据`.tmp/dev/logs/20261124-012753-459/result.json`；供应商／Tripo客户端／参数／网络五组245/245通过，日志在`.tmp/dev/evidence/advanced-flexible-views-20261124/`，与前次100项不累加。修正后Windows定向编译及156/156项通过（AdvancedCreation69项，含历史／工作台／路由等相关消费者），收据`.tmp/dev/logs/20261124-013234-309/result.json`，保留首轮66/68失败收据`20261124-012158-792`。共享集成检查包含Git且零错误。新增矩阵逐个核对方向与图片内容，不只断言数量。此前网络读取失败保留；随后成功读取腾讯云官方SDK、腾讯云专业版接口正文及Tripo官方多图页，设计8.3已记录来源范围及当前代理协议边界，证据`official-web-contract-evidence.json`。部署接受不能由源码或官方能力声明代替。

Windows运行版：首版`.tmp/dev/logs/20261124-013713-624/result.json`及确认说明补修版`.tmp/dev/logs/20261124-020245-863/result.json`均完整增量构建／install／原生runtime／随包Python检查通过。自有实例46704正常退出，补修版实例46300继续使用独立目录`.tmp/dev/data/advanced-flexible-views-20261124`。源码、运行树哈希及过程证据位于专项证据目录的`windows-runtime-identity{,-r2}.json`和`windows-actions.jsonl`；应用内branding提交值不作为本轮源码身份。

离线缺口补测：模型测试扩至32/32通过，收据`20261124-022020-004`；新增对两供应商及1～4图的幂等冲突、计划过期／能力下架、复制／持久化／队列失败、缺失／超限快照文件，以及当前输入变更不破坏旧模型的行为验证。复用未改的2D83项，当前高级合计115个不同测试项，不与此前110重复累加。默认开发Python缺PIL的环境失败`20261124-021655-689`与新fixture参数／显式基图前置失败`20261124-021727-851`、`20261124-021900-644`均保留；使用已配置的Codex完整Python并修正合法测试前置后通过，未因此修改产品规则或重建运行版。

供应商错误分支补测：既有网关测试覆盖全部7种多图子集逐位置上传失败、YOYO测试覆盖全部8种子集逐位置缺文件，断言不提交部分模型、不自动重试。Tripo网关31/31通过，收据`20261124-022713-182`的test-0；同收据test-1因测试解释器缺requests失败，保留原失败。使用匹配运行树Python后YOYO39/39通过，收据`20261124-022752-445`；函数数未变，不与此前245重复累计。

创建响应异常补测：两供应商测试扩展各8种选图组合，覆盖创建POST响应损坏、空／非字符串task ID；YOYO另覆盖连接断开与超时。所有分支断言只创建一次、ambiguous保留且无自动重试；Tripo兼测原text路由。31＋39项通过，收据20261124-023747-624；函数数未增，不重复累计。产品运行树未改。

客户端异常及版本校验补测：Tripo断连／超时／截断JSON／缺任务ID覆盖8种选图组合，13项通过，收据`20261124-023950-189`。模型非法版本场景补齐合法epoch前置，并分别验证错误epoch、版本键集合、SHA和版本，32项通过，收据`20261124-024313-002`。两组仅补强测试前置和断言，未修改产品规则；不与已记录测试总数重复累计。

AF-PLAN-07链接越界补测：本机缺文件符号链接创建权限，使用真实NTFS目录junction，不改安全设置。两供应商各8种集合的输入内容／SHA保持原值，解析后路径位于Job目录外；完整／仅结构校验、新v2／四图v1均拒绝，未提交供应商任务，坏输入对应原始Job回执字节保持，加载不将其当有效Job。模型33/33通过、无跳过，收据`20261124-025840-597`；当前高级为83＋33＝116个不同测试项。保留首轮链接权限与subTest跳过后队列未清理的fixture失败`20261124-025520-991`，及第二轮未将坏路径持久化拒绝作为预期的断言失败`20261124-025726-966`；最终断言明确要求拒绝且保留原回执，未放松产品校验或修改运行树。

任务后段失败补测：两供应商×1／2／3／4图×轮询／下载／转换／分析四阶段，断言各分支仅创建一次，failed及原task／冻结输入持久保留，reconcile不重发，resume沿既有规则拒绝而要求新明确操作。最新模型34/34通过，收据`20261124-030734-728`；高级为83＋34＝117个不同测试项，不与旧结果累加。仅补测试，运行版未变。

AF-COMP-04重启参数化补测：两供应商各8种集合×running／stopping／stopped／queued／awaiting_confirmation／failed六状态共96分支，恢复后不提交／分析，不把高级单图当智能任务；原task、attempt、具名输入、版本及内容保持。模型34/34通过，收据`20261124-031807-549`，函数数保持117，不重复累加。

AF-ERR-10参数传递补测：两供应商×1／2／3／4图，共56个合法参数分支；Tripo覆盖30万／100万／200万面、模型切换、几何／纹理和GLB／OBJ，YOYOClaw覆盖三种旧面数输入均规范为供应商默认0及GLB／OBJ。逐项比对计划、Job、网关请求及重开后的精确输入，重复确认不增加任务，2D调用为0；YOYO面数偏差不产生目标告警。模型34/34通过，收据`20261124-033810-327`，高级不同函数总数保持117。首轮`20261124-033616-428`因测试误读group不存在的operations键失败，改为直接观察设计图生成Port后通过；未改产品规则，未重建运行树。

真实2D已成功6次：仅F初次与返回2D重绘各一次；新建F+L各一次；随后只生成新增B、只生成新增R各一次，正式operation与方向见`design-service-facts-03.json`。首组`1500e130-6f17-4ce5-a21e-5688639c0b7d`全部成功后自动切3D，返回后重绘不再跳；新建组`1218b33b-4196-4742-8284-9fd9024e5268`在F完成、L仍生成时保持2D，两图成功可用后自动切3D，当前条件下未复现原反馈。默认全选、主图单击保持必选、取消L后新增B／R默认加入且L仍取消均有实窗证据。无新增UX控件／样式。

真实3D均从正式主窗口确认。YOYOClaw模型为3d-model-library/Hy-3D-3.1-PC-YOYO，Tripo为v3.1-20260211；已就绪结果的冻结版本、输入方向及SHA均匹配，只包含所选图。Tripo8/15，8种集合全部成功并逐个历史重开；`tripo-real-matrix-audit.json`核对各Job一次attempt、正确模式、精确输入文件及SHA、有真实task和产物。YOYOClaw累计8次，前6种集合成功，第7次F+R被新建操作停止、第8次F+R已由w123确认、w124提交；F+B+R尚未提交。2D累计21次全部成功，新增F+L+B初次3张及删除L后的F+B风格重绘2张均已完成。其余矩阵及W／G分支继续，不能记92条全部通过。最新完整模型事实`model-service-facts-41.json`、设计事实`design-service-facts-10.json`；原确认、生成及恢复截图见下表。

| 供应商／输入 | Job／task | 实测及证据 |
| --- | --- | --- |
| YOYOClaw F+B | 56939a0a-a82a-4de5-b363-88edd6224cc7／1516501500221603840 | GLB 36,981,980字节；预览、正常重启及历史恢复通过，w19～w26 |
| YOYOClaw F+L+B | 18c808df-6e2b-4c43-a26d-ec400215119e／1516504538122592256 | GLB 36,821,716字节；原2D明确选L+B后重新生成、预览通过，w27 |
| YOYOClaw F | 64bb673c-916d-43b0-9246-5c97de101a4f／1516505909483839488 | GLB 37,433,692字节；单图确认和预览通过，w28／w29 |
| Tripo F | 1a637ba6-a7f3-4f1a-bc55-6c2f22d633dd／d81baab9-3554-44c4-aa8b-119367755ca2 | GLB 32,018,260字节；预览及跨组历史恢复通过，w30～w32 |
| Tripo F+L | 77821373-6959-4bc8-b6fe-1953d1e5a430／4cb25158-9baf-413b-a3e0-567a670e927f | GLB 31,691,836字节；预览及历史重开通过，w33～w36；忙碌时禁用2D点击无新提交 |
| Tripo F+B | a79cbecd-06d8-400d-a06a-0e459d652ac9／60a37f11-fb0c-4bdc-9089-410862160dcd | GLB 32,227,884字节；预览及历史重开通过，w37～w39，model-service-facts-18.json |
| Tripo F+R | 21ab5a44-8ce3-4538-9455-a8d01bfd2d55／a2c06962-a1b6-41d6-af66-4d92c258e3a1 | GLB 31,274,252字节；预览及历史重开通过，w40～w42 |
| Tripo F+L+B | f09aad7b-73ff-4f2c-a84c-c9ba36de8aeb／230ca8ba-46ef-4c72-94dd-5b593e113cbf | GLB 31,980,956字节；预览及历史重开通过，w43、w46～w47 |
| Tripo F+L+R | 2cf51c05-259d-41df-b218-725a2312271f／06d90dc0-5666-4232-ac87-faedce62b3fb | GLB 31,951,304字节；预览及历史重开通过，w48～w51 |
| Tripo F+B+R | dabfa887-2e49-4982-8622-2603bb5deae1／b766cac6-0aea-4bbc-9451-95d40feabd95 | GLB 32,651,108字节；预览及历史重开通过，w54～w58 |
| Tripo F+L+B+R | 7392c9d6-1e26-4ce5-8066-db0be91bb8fa／b6332085-6b2d-4b05-a5ee-eb194378185c | GLB 31,581,696字节；预览及历史重开通过，w59～w63 |
| YOYOClaw F+L+B+R | a38185ca-9f23-4ccf-a430-865c15cdcdfd／1516519055762169856 | GLB 36,852,152字节；w64确认、w65提交，后台完成后未抢新建组页面；w76～w77历史重开及实际预览通过 |
| YOYOClaw F+L+R | ed415243-622f-4de0-86a5-3ef6983ed32c／1516522104828231680 | GLB 36,217,336字节；w78～w81明确改选及提交一次，w88历史重开及预览通过 |
| YOYOClaw F+L | f5d07f4c-730f-40fa-94fa-206b454b73de／1516523974330187776 | GLB 36,847,340字节；w89确认、w90提交，w97～w98历史重开及预览通过 |
| YOYOClaw F+R 首次 | 779e9efd-ee6c-4d0d-8921-3e984838bbf9／1516525617574592512 | w103确认、w104提交；w106新建沿原逻辑停止上一创作，provider_cancelled且原task保留，无产物，不计正向通过；w121～w122重开原组保留F+R偏好且不自动重发 |
| YOYOClaw F+R 新明确操作 | 41922268-761e-4586-b9c6-95ad068f4940／1516528134962315264 | GLB 37,250,636字节；w123～w124明确提交，w137～w138历史重开及预览通过 |
| YOYOClaw F+B+R | d9b650ac-cf17-4173-814b-de51e7fe2142／1516530312183562240 | GLB 36,904,208字节；w143～w144明确提交，w166～w167历史重开及预览通过 |

2026-11-24接续实测更新（以上较早阶段计数不作当前余额）：Tripo仍8/15，8种合法集合全部成功并历史重开；YOYOClaw前10次为9 ready、1 stopped，8种集合也全部成功并历史重开。w334～w335新提交第11次YOYOClaw单图，Job `3cd88694-2fc3-47d8-80e0-95ce116cf5ac`，用于首次辅助图普通失败后手动使用成功主图建模，结果尚待观察，不能提前记成功。完整事实`model-service-facts-52.json`。

w259～w281补齐F+R初次完成、空选择仅F+R确认、只重绘R、取消R后同方向更新仍取消、已选R同路径不同内容替换后失效／恢复保持偏好。w284～w291补齐GPT与YOYOClaw三目标确认取消，无新增调用；两家1～4目标确认取消矩阵已齐。w297～w300发现AF-INV-06缺陷：全部原图逐个删除且文字仍有效后，显式文字计划被旧pending选择缩为仅F，已取消错误计划；定位Repository切换image→text时的pending范围，待活动构建结束后修复并补行为回归，不能把该项记通过。

w303～w315覆盖本地草稿写入失败、服务原子保存失败，以及服务未确认但本地dirty已保存后的正常关闭／重启。重开后F仍空、R保留、两次建模点击拒绝，模型任务未增加；解除全部文件锁后输入保存恢复，显式重绘F成功且保持2D。证据`service-save-failure-local-dirty-{before,after}-restart.json`、`service-save-recovery-local-clean.json`、`model-service-facts-50.json`～`51.json`。w319～w326用自有副本的可恢复参考图暂移区分普通局部重绘失败保留旧图与明确替换后失败保持空白，两次均在供应商调用前失败，原文件已按原SHA恢复。w329～w332首次F+L中F真实成功、L本地普通失败后保持2D，手动3D只选成功F；当前第11次YOYO任务承接该用例。对应设计事实`design-service-facts-26.json`～`30.json`。

定向C++构建／测试`20261124-035746-641`仍进行中，复用唯一构建目录，未修改产品源码；两条生成前置Toast文案补修已在待构建源码中，旧运行版的缺图Toast仍为“四视图”，不把它冒充新版本验收。运行版仍r2，重启自有实例37532；所有故障注入文件锁已释放，暂移资产均已恢复。92条逐项审计仍需吸收上述证据及失败，旧56 evidence_complete／36 partial只是旧审计快照。

实窗发现并修正：原高级3D确认框的105 DIP正文区截断面数及任务数量，滚轮未能显示尾部（w23／w24）；仅该入口使用既有确认框内容适配参数105／240，补修版w26完整显示7行，无新增控件／样式。已有模型提示中的“四视角版本”改为“设计图版本”，避免与可选张数矛盾。三图人工偏好经正常关闭、重启、重开组后仍为F+L+B，旧确认取消未提交任务。上述是用例执行中的补修及证据，92条定义数保持。

| 用例／分支 | 本轮Windows／真实服务证据 | 尚待覆盖 |
| --- | --- | --- |
| AF-IN-02；NAV-01的1／2目标；NAV-02 | w01～w11；F初次及新建F+L计划、逐张完成、全成功后导航；仅F的结果／调用方向一致 | IN-03其它两图组合；3／4初次目标见下行补证 |
| AF-NAV-08 | w04～w06、w13～w18：主动返回后仅F／B／R重绘均保持2D；w93～w96按F+B+R当前全部有效目标重绘成功后仍保持2D | 其它规定失败／恢复分支 |
| AF-SEL-01／02／04／06／08／11 | w02／w03／w11～w18：首次可用图全选、F单击必选；L取消后Tab往返及新增方向保留；2D只选R计划不含F | 各条其余参数化／双击／同视角更新分支；不能按本行合并计为全部通过 |
| AF-SEL-09；COMP-02 | w23～w26、两次模型Job；已有模型后L+B明确改选映射F+L+B；重启恢复人工3D偏好 | 三图产物及其余隐藏／跨组恢复分支 |
| AF-YOY-03 | w19～w22、w25～w26；两图真实受理、产物、可见预览、历史重开；精确版本见`model-service-facts-04.json` | 确认尾部补修已在同样参数入口复验；其余正向矩阵分别验证 |
| AF-ERR-08；COMP-01／04 | w21：模型忙碌时2D输入／生成禁用；w25历史重开不自动切页／提交 | 其它忙碌／只读／失败／旧schema分支 |
| AF-COMP-06 | w44～w45：高级后台生成期间切智能，输入独立草稿；高级结果完成未抢智能页面；w52再次返回智能，原59字节草稿完整；w53返回高级原组四图保持 | 智能既有结果恢复等其余分支 |
| AF-SEL-02／14；NAV-10 | w64换YOYO保留四图选择；w66切F历史组；w67～w68双击F可查看且仍必选；w69新建后旧组四图完成未抢当前三图输入／确认页 | 其余上下文／迟到回调分支仍按各条定义补验 |
| AF-IN-04；NAV-01的3目标；NAV-02／03；SEL-01 | 新组01ca06dc，operation8b1ceff2，epoch184e4865；w70～w74三图初次计划仅F+L+R，3次成功后自动3D并默认三图选中、B空；无自动模型任务，design-service-facts-04.json | IN-04另两种三图集合；NAV-03确认前连续新建分支 |
| AF-IN-05；NAV-01的4目标／04 | w82～w85新建四上传图并确认；w86 F+L可用、B仍生成、R排队时保持2D；w87全部成功可用后自动3D且四图全选，无自动模型提交 | NAV-04最后下载／解码延迟的独立分支继续按L与实窗证据核对 |
| AF-INV-01的L分支；IN-04的F+B+R分支 | w91删除L后中央立即清空；w92 3D仅F+B+R可选；w93～w96改雕塑风格只重绘F+B+R且全部成功，L始终空。operation 042f695c-c2c9-40c0-ac93-a0099d7a2233 | 删除B／R／F、直接替换及IN-09精确F+L+B删L→F+B分支待覆盖，不由本行替代 |
| AF-IN-04的F+L+B；NAV-02／03 | w106～w113新建后上传F+L+B，确认3张并全部成功后自动3D，默认三图全选、R空；group c855a522-f371-4eca-a65b-5ce65323be6f，operation 600aef9c-f4b2-4c94-9565-4da8ac53538e | 3种三图集合已有真实成功；NAV-03连续新建的确认前取消分支仍待覆盖 |
| AF-IN-09；IN-03的F+B；NAV-08 | w114主动返回2D，w115删除L立即清空；w116～w120改风格，确认与实际operation 44a2f46b-1798-4899-9d93-661824c8f504仅F+B两图并全部成功，L保持空、页面保持2D。2D累计21次成功 | IN-03的F+R仍待实际生成；其它失效分支保留 |

文档V1.1交付复核：92个用例ID唯一连续，9组数量准确，两家各8种合法方向集合均列明；两份正文19处本地引用目标存在，表格列数及代码围栏完整，`git diff --check`通过。该项证明文档完整性，92条执行仍按上述证据与缺口继续，不把文档检查作为产品验收。

以下为初次文档交付记录（历史）；其“未执行”描述截至初次文档交付，不覆盖上方实施执行状态。

- [软件开发设计V1.0](ui-redesign/2026-11-24-advanced-flexible-views-development-design.md)：R01～R12业务规则、源码落点、状态所有权、有效目标与选图、输入清空及保存、一次性导航、新旧快照、能力投影、两供应商单／多图协议和D1～D6实施顺序。所有新增契约均为拟实施，不宣称源码已存在。
- [测试用例V1.0](ui-redesign/2026-11-24-advanced-flexible-views-test-cases.md)：92条定义，IN10、NAV12、INV12、SEL14、TRI8、YOY8、PLAN10、ERR10、COMP8；Tripo和YOYOClaw各8种合法子集，分别覆盖1／2／3／4张成功路由与精确方向／版本，另有供应商错误及失败恢复。全部未执行，参数化分支另计；原12组草案只作需求对齐提纲，不叠加计算为104条。
- 原详细设计和验收页增加本增补入口，保留旧固定四图设计及结果为历史基线。本文档范围共6个Markdown文件，无产品／测试代码改动、构建、GUI或生成。
- 文档核验通过：92个用例ID唯一且连续、9组数量准确、12项规则追踪齐全；6份文档的27处新增／变更本地引用及锚点有效，两份正文表格列数和代码围栏完整，git diff --check通过。检查只证明文档完整性，不是产品测试通过。
- 未结：产品实施、自动／实窗／真实供应商验证全部未执行；YOYOClaw两／三图真实协议与接受能力仍须核实，拒绝提示不能代替正向通过。后续生成预算需匹配用户当时明确授权，不承接Toast额度。

### 需求对齐阶段验收提纲（12组，已由正式92条用例展开，未执行）

| 用例 | 核心断言 |
| --- | --- |
| ADV-FLEX-T01 | 图片输入1／2／3／4张，输出方向、张数、计划确认和实际请求一致，未上传方向无隐式生图 |
| ADV-FLEX-T02 | 纯文字输入及原描述交互保持四图；删除全部原图不会自动恢复旧图或启动生成 |
| ADV-FLEX-T03 | 首次空白创作全部成功后跳转；已完成过一次后点击新建，再次首次全部成功仍跳转，连续新建不丢失资格 |
| ADV-FLEX-T04 | 自动进入3D后主动返回2D，刷新、重新生成及Tab往返不再抢页；新建后重新开始一次性规则 |
| ADV-FLEX-T05 | 部分失败／停止不自动跳；失败后补齐全部目标的行为与一次性导航一致；操作结束且主图可用时，手动按成功所选图建模，不受未选辅助图失败阻断 |
| ADV-FLEX-T06 | 删除和替换原图统一立即清空对应设计图及3D候选，替换成功后显示新图、失败不回填；刷新／重开及晚到回调不恢复旧图；原文件和已生成模型历史保留 |
| ADV-FLEX-T07 | 缺主图时不能提交新3D任务；主图可用后固定勾选且无法取消，不自动用其它视角代替 |
| ADV-FLEX-T08 | 默认全选、人工取消、Tab往返及同视角结果更新保持选择；新增／移除视角按明确的候选规则更新 |
| ADV-FLEX-T09 | Tripo与YOYOClaw分别覆盖选1／2／3／4张，只提交所选方向和精确版本；单图／多图能力路由正确，供应商不支持时明确反馈、不隐式补图或换服务 |
| ADV-FLEX-T10 | 确认期间选图、输入或版本变化使旧确认失效；历史读取及模型恢复沿真实选图快照，不因新规则误判既有四图记录 |
| ADV-FLEX-T11 | 首次建模前直接使用3D Tab现有设计图卡片；已有模型后返回2D明确改选、切回3D重新生成使用新范围；普通往返／双击查看／轮询不覆盖人工选择 |
| ADV-FLEX-T12 | 不新增UX控件、布局或样式；沿用原黄色边框、角落对勾和双击行为；3D主图不可取消，同时2D仍能仅选辅助图重新生成 |

后续状态所有者仍沿既有Session／Application／Job-v2，Workspace展示选择与导航，供应商网关适配单／多图；需要同步计划确认、按选图能力投影、输入版本保护、持久记录及历史恢复消费者。用户答复、现有UX接缝、软件开发设计及92条正式用例已登记，产品规则无剩余确认点；YOYOClaw两／三图协议与真实服务仍是后续技术验证项。初始文档交付不代表产品已经实施或验收通过；用户随后已授权实施及测试，当前范围与证据以上方“实施执行”为准，不自动提交或推送。

---

<a id="smart-generation-click-feedback-20261123"></a>

# 2026-11-23 此前焦点：生成按钮前置错误Toast实施与验收（已授权，剩余验收保留）

主线：`UX/SMART-GENERATION-CLICK-FEEDBACK-20261123`。本会话单代理，`codex/team/integration`。用户已明确要求先提交高级“进入工作台”修复，再按本详细方案实施并验收全部用例。独立修复已提交为`7b113a2728a7427a62a5cdbe6193a53cfa68bf44`（实现、4项回归及架构说明三个文件），与此前62/62通过的修复源码一致；本次Toast以该提交为基线。以下为已批准规格；实现、267/267定向回归及真实三条生成链路已完成，TG-01～TG-40逐项覆盖与剩余缺口见第11.1节，完整验收尚未闭合。真实生成仍遵守第6节预算边界，2026-11-24用户授权先将当前Toast改动形成本地提交，见第11.3节。

## 1. 已确认范围和交付目标

| 入口 | 本次范围 | 沿用的业务 |
| --- | --- | --- |
| 智能模式“生成3D模型” | 配置／输入不满足时可点击，校验失败显示具体错误Toast并返回 | 原GPT输入准备→3D连续流程 |
| 智能模式完成区“重新生成” | 与主生成按钮共用校验和反馈 | 原新一轮生成语义 |
| 高级模式“生成2D设计图”及同入口再次生成 | 同一套点击前置校验交互 | 原当前模型、选择范围、版本、依赖和确认计划 |
| 高级模式“生成3D模型”及完成区“重新生成” | 同一套点击前置校验交互 | 原四视图完整性、版本和3D计划确认 |

AI润色、上传／移除图片、停止生成、进入工作台、返回创作、历史、重新加载预览等非生成操作保持原交互；单独的图像设计页面不扩大纳入。按钮原有名称、位置、大小、显隐阶段及只读时切换为导航动作的语义保持。已撤回的四项模型信息面板继续取消，高级“进入工作台”修复及其4项回归保留。

目标是将“是否接受点击”和“是否可以启动生成”分开：配置／输入条件只影响后者；忙碌、只读、业务占用、防重复提交及原本的请求核对保护继续约束前者。Toast只负责本次点击的说明，不承担业务状态、任务恢复或自动重试。

## 2. 当前实现、状态所有者与依赖

| 当前实现 | 问题及本次接入点 |
| --- | --- |
| `RedesignShell.cpp:2718`以输入／选项同步、`can_generate_design`及供应商资格控制智能按钮 | 配置／输入失败与忙碌混用使能条件；需要消费独立点击资格 |
| `RedesignShell.cpp:3423`先同步当前控件，再调用智能Host | 同步失败和请求失败目前可静默返回；需报告本次错误，不能用同步失败前的旧输入继续提交 |
| `ModelGenerationPanel.cpp:118`、`DesignGenerationAvailability.hpp`及`ModelGenerationSubmission.cpp:143` | 智能业务资格与启动边界；应在原所有者内提供可点击资格和具体原因，成功条件保持等价 |
| `AdvancedCreationSession.cpp:315`的`Eligibility` | 已维护2D／3D业务资格和原因；保留原规则，补充独立的交互保护投影及必要的输入原因细分 |
| `AdvancedCreationFeatureHost.cpp:317`、`:603`、`:637` | Host叠加命令／停止／轮询／回执／只读保护，启动前再次校验；失败需反馈给当前操作的调用方 |
| `AdvancedCreationWorkspace.cpp:1520`、`:1525`、`:1530`、`:1867`、`:2296` | 2D、3D、完成区重新生成接同一业务命令，按钮改用点击资格；不能遗漏完成区，也不能改变只读导航 |
| `GenerationCompletionToast.hpp/.cpp`、`RedesignCreationModel.cpp:133` | 已有成功Toast、3000ms计时及窗口事件处理，可增量支持错误内容；不是已有通用错误Toast |

智能资格仍归`ModelGenerationPanel`／`ModelGenerationFeatureHost`，高级草稿／组／四图资格归`AdvancedCreationSession`、请求和额外保护归`AdvancedCreationFeatureHost`。Workspace／Shell只消费投影、传递点击及显示Toast。Toast不依赖供应商、不回调生成；不向libslic3r、Python服务或Contracts增加UI依赖。

## 3. 点击资格和命令处理设计

### 3.1 资格投影

在原资格结果中补充三项语义：**允许交互、允许生成、拒绝原因**。允许生成继续使用原`can_generate_*`／`generate_*`结果，不能把它改成“按钮可点击”，否则会影响智能流程自动衔接、其它消费者及服务保护。允许交互由原有实际保护条件直接计算，不能通过“当前第一个reason是否为忙碌”猜测，因为缺图／输入原因可能掩盖更后面的工作台锁。新增投影字段若进入`ModelGenerationUIState`，同步维护`same_content`，避免服务／配置变化后按钮或原因不刷新。

| 当前情况 | 按钮交互 | 点击后的处理 |
| --- | --- | --- |
| 空输入、原长度／风格规则不满足、必要参考图缺失 | 可点击 | 原校验拒绝，错误Toast，结束本次操作 |
| 已知服务／供应商／模型配置不满足、原参数组合不合法 | 可点击 | 使用具体配置／能力原因提示，不新增生成 |
| 高级3D设计图不齐、待更新、与当前草稿不匹配 | 可点击 | 说明需要先生成对应设计图，结束本次操作 |
| 生成、停止、下载／模型加载、历史恢复、输入图片解码、参数保存或其它原业务占用 | 按原规则禁用 | 排队旧事件到达时仍在命令边界复查并拒绝 |
| 只读编辑锁、工作台冲突、原命令锁／提交待核对保护 | 按原动作规则保护 | 不启动新生成；同位置的返回／导航动作保持原语义 |
| 所有原前提满足 | 可点击 | 原预检、计划、确认和生成 |

高级请求保护按原动作区分：原本禁止3D的`recovery_required`继续禁止3D；已经结束的旧2D不明确结果不因此新增全局2D禁用条件。活动回执／真实忙碌仍依原规则处理。不得把某一动作的保护扩散到所有生成按钮。

### 3.2 一次点击的执行顺序

1. 按当前页面、模式和动作进入原入口；复查忙碌、只读和防重保护。保护失败不提交。
2. 沿原流程同步本次控件输入／选项；高级保持原待处理视角单击的结算顺序。同步失败必须保留草稿并反馈，不能继续使用Host中的旧值。
3. 原业务所有者校验本次生成资格；明确的配置／输入拒绝，通过同步返回的原因或局部拒绝回调传回UI，由Shell显示错误Toast并提前返回。
4. 只有资格通过才进入原生成路径。校验失败不调用该次生成的create-group／prepare-plan／model-job提交，不创建新flow／任务、不替换旧图或模型、不进入生成中页面；原来独立运行的自动保存／轮询不计作这次点击启动生成。
5. 原计划／确认／提交过程中仍执行原二次校验、取消和请求身份检查。确认取消不是错误，不显示错误Toast；成功接受请求后沿原规则置灰和推进进度。

不全局替换`show_input_hint`或Host的异步`error()`：它们还服务参数保存、下载、恢复和供应商异步错误。仅将本次生成前置拒绝接入Toast。缓存已有配置事实用于反馈，不读取凭据、不额外联网探测；仅在原预检／HTTP阶段才能获知的错误保持原处理，不承诺配置未知时“任何HTTP都不会发生”。

### 3.3 错误选择和文案

先落实原保护，再沿各动作原校验优先级选择一个阻断原因，一次点击一个Toast；用户修正后再次点击再判断下一项。细分`invalid_input`时共用原有效性判断，不在UI重新维护另一套规则。以下为待审批中文文案，服务未配置与暂不可用按现有catalog／capability事实区分，不能把超时或能力未知误报为“未配置”。

| 原拒绝类型 | 建议提示 |
| --- | --- |
| 智能GPT 2D确认为未配置 | 请先配置GPT 2D模型。 |
| 当前2D／3D供应商或模型确认为未配置 | 当前2D／3D模型未配置，请先完成配置。 |
| catalog检查中／不可用／无可用模型 | 正在检查模型配置，请稍后重试。／当前模型服务不可用，请检查配置。／当前服务没有可用模型，请更换配置。 |
| 无图且描述不满足原要求 | 请上传参考图或填写模型描述。 |
| 描述超过原2000字节限制 | 描述超过2000字节，请缩短后生成。 |
| 自定义风格缺失或超出当前模式原限制 | 请填写自定义风格描述。／自定义风格描述过长，请缩短后生成。 |
| 高级只有辅助视角、无主参考图 | 已上传辅助视角，请补充主参考图。 |
| 高级3D缺少可用的当前四视图 | 请先生成完整、可用的四视图设计图。 |
| 上传／风格等有待更新视角 | 图片或风格已修改，请先重新生成对应设计图。 |
| 输入与当前设计结果不匹配 | 输入已修改，请先生成对应设计图。 |
| 当前2D模型不支持本次生成方式 | 当前2D模型不支持本次生成方式，请更换模型。 |
| 当前3D模型不支持四视图 | 当前3D模型不支持四视图建模，请更换模型。 |
| 原有效参数检查拒绝 | 使用原规则对应说明，例如“200万面需要选择精细几何。” |
| 原流程要求的耗材色板未就绪 | 当前耗材色板不可用，请选择有效色板。 |
| 本次输入／选项同步失败 | 显示已有具体拒绝原因；无法细分时“当前输入或模型配置未能同步，请检查后重试。” |

保持现有长度单位和限制，包括描述2000 UTF-8字节、智能自定义风格同步240字符与高级自定义风格1000字节；不为统一Toast而统一它们。`invalid_model_options`等路径只有在原链路实际提供该资格时才适用，本轮不顺带启用原先未接入的校验。未知拒绝不放行生成，已知为配置／输入拒绝才放开交互；不向用户显示原始英文响应、凭据、私人路径或堆栈。

## 4. Toast设计参数和生命周期

已于本轮通过Figma MCP重新读取用户指定画板`RT3UGdgNumKCUfWKJ2hhLO`／`1322:54091`，并读取实际错误节点`2177:16614`的完整design context、截图、metadata和variables。只取错误Toast，不取同画板模型信息面板或其它页面元素。下表前半为设计值；自适应和事件处理为本方案补充规则，待用户审批，不冒充设计稿已有规定。

| 项目 | 开发规格 |
| --- | --- |
| 参考外观 | 节点2177:16614“模型生成失败 · 提示”；示例229×48逻辑像素 |
| 背景／文字 | #000000／#FFFFFF |
| 圆角／内边距 | 圆角12；左右16，上下12 |
| 图标／间距 | 20×20，使用Figma原错误图标；图标到文字8，不替换成现有成功或警告图标 |
| 文字 | 14逻辑像素、常规字重、行高24；沿用户决定使用项目当前字体和`smart_creation_font(14)`换算，不新增PingFang字体包 |
| 阴影 | Figma原effect：#00197E1A，offset(0,2)，radius20，spread0；参考代码CSS blur10与Figmaeffect半径表述不同，以原effect及截图为核对基准 |
| 错误Toast位置 | 与画板整体水平中心对齐；参考画板上沿y=74。方案按Shell主内容客户区水平居中、气泡主体上沿74 DIP定位；阴影留白不计入主体位置 |
| 正常／长文案适配 | 最小229×48；按项目字体实测文字宽度自适应，上限为560 DIP与客户区宽度减32 DIP的较小值；超出换行，行高24，左右至少16 DIP安全边距，不截掉解决建议 |
| 极窄窗口／多语言 | 以实际客户区及显示器可见区约束宽度和顶部位置；在支持的窗口尺寸内完整显示。普通中文采用短句，不拼接原始长诊断 |
| 显示时长 | 从本次实际展示开始3000ms；有效UI空闲时以录屏核对3秒关闭 |

最小实现沿用`GenerationCompletionToast`：保留原无参成功展示接口和默认成功布局，仅增加错误展示入口、消息、图标及对应尺寸／位置。Shell拥有一个实例，智能和高级通过当前操作回调共用，避免两个浮窗叠加；高级Workspace不创建自己的第二套Toast。

重复点击无效按钮时，同一实例更新消息并从最后一次点击重新计时3000ms，不排队、不叠加，也不自动重试生成。合法生成开始时关闭旧错误Toast；成功提示仍沿原接口展示。消息错误Toast关闭仅移除提示，草稿和状态由原所有者保持。

显示使用非模态、非抢焦点浮层，不新增遮罩、确认框或自动导航，不阻止正常输入。Shell移动／调整大小／DPI变化时重算尺寸、字体、图标和位置；离开创作页、智能／高级切换、只读导航、最小化、隐藏、关闭及shutdown时关闭并停计时，恢复不重放旧错误。处理弱引用和已排队事件，避免销毁后回调。现有成功Toast的外观、位置、时长和完成触发资格保持。

## 5. 预计修改文件和实施顺序

| 步骤 | 文件／模块 | 输出与验证 |
| --- | --- | --- |
| D1 原资格与错误投影 | `AI/ModelGeneration/DesignGenerationAvailability.hpp`、`ModelGenerationHost.hpp`、`ModelGenerationUIState.cpp`；`AdvancedCreationTypes.hpp`、`AdvancedCreationSession.cpp` | 保留生成资格语义，新增交互资格和具体原因；自动测试证明原合法／非法集合不变，保护与输入并存时不误放开 |
| D2 命令入口反馈 | `ModelGenerationPanel.hpp/.cpp`、`AI/ModelGeneration/ModelGenerationSubmission.cpp`、`ModelGenerationFeatureHost.hpp/.cpp`、`AdvancedCreationFeatureHost.hpp/.cpp` | 点击入口复查并返回／回调本次拒绝原因；可采用带默认参数的局部拒绝回调保留现有调用兼容；验证无效点击不进入生成副作用 |
| D3 两模式接线 | `Redesign/RedesignShell.hpp/.cpp`、`RedesignCreationModel.cpp`、`AdvancedCreationWorkspace.hpp/.cpp` | 主按钮和完成区重新生成统一接入；输入同步失败有提示，导航和其它操作不变 |
| D4 共用Toast | `Redesign/GenerationCompletionToast.hpp/.cpp`、新增`resources/images/inline_generation_error.svg` | 按Figma扩展错误变体，保留成功接口；图标在实施时按设计导出并本地化，不使用临时FigmaURL运行 |
| D5 自动回归与实窗 | 既有`test_ui_redesign.cpp`、`test_advanced_creation.cpp`、`test_model_generation_presentation.cpp`及必要的现有提交／工作台回归 | 添加行为测试，Windows增量构建后逐项真实主窗口验收；不另建GUI验收工具或mock服务冒充实窗 |
| D6 文档和diff复核 | 本主计划、短状态及既有创作页说明 | 同步使用方式／资格反馈说明，保留交接修复范围，给出实现身份、用例结果及缺口 |

文件以仓库根下`src/slic3r/GUI/`为前缀，测试位于`tests/slic3rutils/`。不预设新增通用通知框架或跨模块契约；只有实际增加源码／测试文件时同步相应CMake清单。若资格投影接缝改变，运行`python scripts/verify_ai_integration.py --json`；状态所有者和依赖方向维持时不为普通UX修改新建ADR或架构报告。实际改变映射再维护review-map及其生成区。

## 6. 验收前提、证据与执行方式

以下TG-01～TG-40为批准的验收定义，执行结果见第11.1节。A＝定向自动测试，G＝匹配Windows版本的真实可见主窗口，R＝真实服务生成；同项可含多个数据变体。自动测试复用现有fixture／原生测试接缝，不能用源码正则匹配代替行为验证；逻辑测试不证明视觉、计时和主窗口流程通过。

使用本checkout的`dev.ps1`及`.tmp/dev/{build,run,data}`，独立配置和已有资产副本；不改用户生产配置／原件、不终止用户实例，不跨工作树复用构建缓存。记录HEAD、相关工作树文件哈希、EXE／DLL／资源／sidecar身份和用例条件。已有62/62是此前交接修复回退版证据，本次源码改变后不能记为Toast通过。

本地前置拒绝验证要记录这次点击前后无新增flow／生成任务ID、无生成提交／create-group／plan请求，原成果仍在；已有后台轮询／自动保存单独识别。业务需要的计划预检仍沿原流程，不能把预检HTTP一律算作生成失败。验证3秒以实际展示时间为起点，空闲UI录屏观察允差±300ms，计时代码为3000ms；阻塞、缺录像或未覆盖状态如实登记，不能写通过。

真实服务成功路径按用户本轮明确预算执行：**2D调用不限，3D使用Tripo累计不超过5次，YOYOClaw调用不限**。各次调用仍经真实主窗口，保留任务ID和实际服务；首轮优先安排智能完整、高级3D及失败后主动新意图三条路径，Tripo计数从本轮首次提交累加，不因失败／恢复重置。不会购买额度；离线fixture或旧历史不能替代新版本端到端结果。

## 7. 功能与业务保护验收用例

| 编号／优先级 | 前置条件和操作 | 预期结果 | 方式 |
| --- | --- | --- | --- |
| TG-01 P0 | 智能模式有效输入，GPT 2D明确未配置，点击生成3D | 按钮可点击；明确提示GPT 2D配置；本次生成提前返回 | A+G |
| TG-02 P0 | 智能已有成功模型，缺GPT 2D配置，点击重新生成 | 与TG-01同口径；旧模型／完成区保留 | A+G |
| TG-03 P0 | 智能有效输入，当前3D服务／模型未配置或所选模型不可用 | 可点击并提示对应3D问题；不启动GPT准备或3D任务 | A+G |
| TG-04 P0 | 两模式相关catalog分别为检查中、未配置、空列表、错误／不支持所选模型 | 按现有事实说明原因，不误把服务错误全称为未配置；不提交 | A+G |
| TG-05 P0 | 智能无图且无描述，分别点击主按钮与同类再次生成 | 可点击；提示有效输入要求；原草稿不被清空 | A+G |
| TG-06 P0 | 智能描述分别为2000字节和超限，中英文混排；其它条件满足 | 边界沿原规则，超限可点击并提示；2000字节不因本次修改新增拒绝 | A+G |
| TG-07 P0 | 智能自定义风格为空或触发原240字符同步限制 | 可点击；具体提示；不沿旧Host风格提交 | A+G |
| TG-08 P0 | 智能原参数非法组合，如200万面／标准几何 | 按钮不因配置错误置灰；提示原规则；不沿旧参数提交 | A+G |
| TG-09 P0 | 智能启用原本要求的耗材色板但色板未就绪 | 可点击；提示色板问题；未启用该条件时不新增限制 | A+G |
| TG-10 P0 | 本次输入／选项触发原同步拒绝；Host仍保留上次有效值 | 本次点击给出错误并返回，保留当前输入；不得用旧值继续生成 | A+G |
| TG-11 P0 | 高级2D无上传且无有效描述，点击生成2D设计图 | 可点击；提示补输入；不创建生成组／计划／任务 | A+G |
| TG-12 P0 | 高级仅上传左／后／右辅助视角，无主参考图 | 可点击；准确提示缺主参考图 | A+G |
| TG-13 P0 | 高级2D描述超2000字节、自定义风格缺失／超1000字节及有效边界 | 使用原单位和规则拦截；按钮可点击；边界有效集合不变 | A+G |
| TG-14 P0 | 高级2D当前模型不支持原文字／参考图初始生成或已有结果编辑能力 | 可点击；提示当前方式不支持；更换有效模型后原确认流程可达 | A+G |
| TG-15 P0 | 高级3D无组或缺图，分别有不可用图、display_error、asset_pending、可见版本不匹配；无其它忙碌保护 | 可点击并提示完整可用四图要求；未因有四张占位／旧图而提交 | A+G |
| TG-16 P0 | 高级已有图，上传图或风格修改使pending_views未清 | 可点击；提示先重新生成对应设计图；旧图保留 | A+G |
| TG-17 P0 | 高级描述／输入已变，与当前四图结果不匹配 | 可点击；提示先生成对应设计图；不沿旧四图建模 | A+G |
| TG-18 P0 | 高级四图有效，但当前3D模型配置不可用或不支持四视图 | 可点击；具体配置／能力Toast；不请求3D计划和任务 | A+G |
| TG-19 P0 | 高级已有3D模型后，制造原配置／输入拒绝，点击完成区重新生成 | 与高级主生成入口同规则；保留旧模型、四图和历史引用 | A+G |
| TG-20 P0 | 两模式分别处于生成、停止、下载／加载、历史恢复、图片解码、参数保存及原业务占用 | 相关生成按钮仍按原规则置灰／隐藏；本次变更不放开 | A+G |
| TG-21 P0 | 配置缺失／缺图等错误与工作台锁、命令占用等保护同时存在 | 保护仍生效，不因第一个reason是输入错误就可点击／启动 | A+G |
| TG-22 P0 | 只读创作页，完成区同位置显示返回AI创作／返回工作台 | 保持原导航、文案和资格，不被错误接为重新生成 | A+G |
| TG-23 P0 | 高级存在原未决结果／待核对回执，分别测试2D和3D | 按原动作边界保护；3D不重复提交，原允许的已结束旧2D新意图不新增禁用 | A+G |
| TG-24 P0 | 有效条件下快速双击、鼠标与键盘连续触发生成 | 原防重有效，至多进入一轮原计划／提交，不产生重复任务 | A+G |
| TG-25 P0 | 页面已显示可点击，事件到达前切换为忙碌、只读或更新配置 | 命令边界按最新事实复查；保护时拒绝，配置错误时具体提示，不用旧快照提交 | A+G |
| TG-26 P0 | 有效输入进入原计划确认后取消；高级选择部分视角及未选视角各测 | 原确认内容、范围、张数及取消行为不变；取消不报错误、不提交生成 | A+G |
| TG-27 P0 | 智能完整生成、高级2D及高级3D正常生成；使用原支持的供应商组合 | 原流程／参数／视角顺序／任务身份／费用确认和结果显示正确；一次用户操作仍按原语义新建任务 | A+G+R，按第6节预算 |
| TG-28 P0 | 无效点击前已存在失败任务或成功资产，记录草稿、模型／图像、任务ID及历史 | 点击后只新增本次提示；不进入生成页、不创建新flow／组／任务、不覆盖旧成果；原输入同步语义保留 | A+G |

## 8. Toast、生命周期与消费者验收用例

| 编号／优先级 | 前置条件和操作 | 预期结果 | 方式 |
| --- | --- | --- | --- |
| TG-29 P0 | 任一确定的配置／输入拒绝触发Toast，保持UI空闲 | 实际展示后3秒自动关闭，代码计时3000ms；关闭不触发生成或修改草稿 | A+G录屏 |
| TG-30 P0 | 第0秒点击错误A，第2秒再次点击或改为错误B | 单一Toast，更新最新文案，从最后一次展示重新计时；旧计时不提前隐藏新提示 | A+G录屏 |
| TG-31 P1 | 使用Figma示例和实际短错误，100%缩放对照原节点 | 黑底白字、错误图标、圆角、间距、项目字体字号／行高、阴影、整体居中及上沿定位符合本方案 | G截图 |
| TG-32 P1 | 较长中文、英文／多语言及窄窗触发错误 | 自适应／换行完整可读，图标不变形，关键修复建议不截断，左右安全边距满足 | A+G |
| TG-33 P1 | Toast显示时移动窗口、调整支持的窗口尺寸、100%／125%／150%／200%DPI及可用跨屏切换 | 跟随客户区居中，按DIP缩放，图标／文字清晰，无裁切或旧位置残影；不可用设备条件记缺口 | G |
| TG-34 P0 | Toast显示时切页、智能／高级切换、只读导航、最小化／恢复、隐藏及关闭 | 立即关闭并停计时；恢复不重放，另一模式不显示旧错误，无销毁后回调崩溃 | A+G |
| TG-35 P1 | 触发Toast时光标在描述框，继续编辑、点击其它原可用操作 | 非模态、不抢输入焦点、不新增遮罩／确认框，不阻断正常操作 | G |
| TG-36 P0 | 错误修正后再次合法生成；另测原成功Toast | 以最新输入进入原流程，旧错误关闭；成功提示原外观／位置／触发／3秒时长保持，单实例不叠加 | A+G，成功可复用既有资产呈现 |
| TG-37 P0 | 枚举拒绝原因及未识别原因、异常服务消息 | 已知错误有可操作中文提示，未识别原因不放行；不泄露凭据／私人路径／原始堆栈，不以英文协议码直接作Toast | A+G |
| TG-38 P0 | 高级已有本地真实生成资产，进入工作台并返回；运行原4项准备身份回归 | 继续消费本次真实路径／SHA／统计，工作台可进入，既有修复代码不被覆盖 | A+G |
| TG-39 P0 | 智能已结束准备失败后同输入主动新生成；换图／换配置后再点击 | 沿现有新意图流程，失败诊断和历史不被错误重置；不自动恢复或重发旧请求 | A+G，新的真实调用受预算约束 |
| TG-40 P1 | 检查AI润色、上传／移除、停止、进入工作台、返回、历史、重新加载预览及独立图像设计入口 | 原显隐、使能、动作保持；本次未扩大到其它按钮或切片／打印流程 | G定向冒烟 |

## 9. 验证命令与通过门槛（实施后执行）

1. 增量编译并定向执行既有`slic3rutils_tests`相关标签：`UiRedesign|GenerationProviderAvailability|AdvancedCreation|SmartGenerationFlow|ModelGenerationSubmissionState|AdvancedModelPreparation|InlineModelGeneration`；用`dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel '<本次实际标签>' -Jobs 2`复用当前checkout，不以未匹配标签当通过。新增窄标签时同步实际标签，不自动跑全量。
2. 内部资格／反馈接缝的结构检查使用`python scripts/verify_ai_integration.py --json`，文档候选检查使用`python scripts/check_documentation_sync.py --base HEAD --worktree`，再查`git diff --check`。如未改变架构映射，不为通过检查而删除规则或增加空映射。
3. 使用本次完整匹配的Windows EXE／DLL／资源／sidecar和独立配置完成G类用例；GUI截图／录像与自动测试结果分开登记，实窗不使用独立mock服务。P0用例全部执行并通过、P1无未处置问题才可给出对应覆盖范围的验收通过结论。
4. TG-27真实生成预算／服务条件未具备，或指定DPI／显示器不可用时，单列待验范围。只能交付“本地实现及已覆盖验证”，不能宣布完整端到端全部通过。缺口不触发隐式付费、构建全量或另建报告。

## 10. 风险、控制与回退

| 风险 | 可能影响 | 控制与证据 |
| --- | --- | --- |
| 把可点击误当作允许生成 | 无效配置或输入创建请求，可能重复调用 | 保留原生成资格语义及命令边界，TG-01～TG-28核任务／请求副作用 |
| 仅按首个拒绝reason判断禁用 | 缺图掩盖工作台忙碌，保护被放开 | 从原事实独立投影交互保护，TG-20～TG-25 |
| 同步失败后读取旧草稿／参数 | 用户看到的输入与实际提交不同 | 先同步当前控件，失败Toast并返回，TG-07／08／10／25 |
| 泛化旧未决结果保护 | 高级2D正常新意图被错误禁止，或3D重复提交 | 保持每个动作原规则，不统一放开或锁死，TG-23／39 |
| 共用Toast改变成功提示或跨页残留 | 成功图标／位置变化、旧错误泄漏或崩溃 | 保留无参成功接口，单实例与生命周期清理，TG-29～TG-36 |
| 字体差异、长文案和DPI | 宽度／阴影／位置偏差、文字被裁切 | 项目字体＋实测排版，Figma值与自适应明确分开，实窗截图对照 |
| 提示过泛或错误事实混淆 | 用户无法修复，误把网络错误认作未配置 | 按现有catalog事实分类，中文短句，一次一个原因，TG-04／37 |

修改不涉及供应商策略、HTTP协议、持久化格式、libslic3r、预设、导入、切片或打印；主要影响面为本地资格展示、点击拒绝反馈及共用Toast。回退时只移除本次点击资格／拒绝反馈／错误变体和新增图标，恢复原置灰交互；保留原成功Toast以及高级“进入工作台”修复。回退前对照基线diff和文件身份，不进行整仓reset／clean。

## 11. 本轮实施、验证和剩余范围

用户已批准实施；高级交接修复已先独立提交`7b113a2728`，Toast改动的先行本地提交按第11.3节最新授权执行。D1～D4已实现：原所有者分别提供点击资格和本次拒绝原因；两模式主生成及完成区重新生成接入同一错误Toast，业务生成资格及原确认／提交边界保持。Figma图标已本地化；成功接口保留。下文保留各轮发现及修正过程，**最终身份、D5实测覆盖和D6交付状态以第11.1节为准**；不恢复取消的模型信息面板或扩大到其它按钮。

首轮Windows增量编译通过，定向回归262/264通过，[完整收据](../../.tmp/dev/logs/20261123-182240-703/result.json)。两个新增用例失败来自夹具先加载了可用图，再用同版本快照声明不可用；原会话正确保留已验证可见缓存，未构成真实缺图。现已改用首次加载缺图夹具，并保留“确实缺图”的断言。另修正同步拒绝后按钮刷新、重复展示旧计时事件及错误布局多算16 DIP；增加计时替换／取消及中英文换行行为回归。上述修正待最终定向复测，不提前记通过。

补修版增量编译及**266/266定向回归通过**，含新增9项点击反馈／计时／换行测试；[最终自动测试收据](../../.tmp/dev/logs/20261123-190622-188/result.json)。首轮失败收据保留，不以补修结果覆盖。实窗尚待最终匹配运行版。已准备独立配置和指定历史资产副本；原件8项哈希保存在忽略的`.tmp/dev/evidence/generation-click-feedback-20261123/protected-before.json`。当前仅一块200%显示器，其它DPI／跨屏条件待取得。用户已回复真实预算：2D不限，Tripo 3D最多5次、YOYOClaw不限；TG-27／TG-39按上述预算继续。分别记录自动、实窗、真实服务和缺口；不自动推送／打包，不接管此前切片、SS-01／SS-36、REQ-08返回点。

实窗首轮使用完整匹配运行树`20261123-191223-254`、独立数据目录`generation-click-feedback-20261123`及子进程缺GPT配置（保留Tripo）。TG-01发现无效点击已拦截，但GPT配置错误始终显示“正在检查”；智能页仅显示3D选择器，未获取隐藏的GPT角色catalog。补修在原Panel服务就绪时通过既有本地catalog端点获取一次GPT配置事实，断开后沿原缓存清理；该GPT端点只读本地配置、不访问供应商，不在点击时额外探测。补修版`20261123-192523-562`再次266/266通过，完整运行树`20261123-193041-168`实窗真实键入后准确提示“请先配置GPT 2D模型。”，约3003～3015ms关闭，保留草稿。初轮失败及连续帧证据保留，不将UIA只改值而未触发文本事件的旧截图计作真实输入验收。

该运行版智能完整生成已成功显示：flow `67341b4b-f865-42ee-9762-2875567b4106`、job `f581b91d-9288-4347-8417-dce193bec2e7`，Tripo生成任务`f0228259-30b9-4cb1-81ed-d92182deb5ca`；快速双击仅一份新job及一次attempt。当前新增2D 1次、Tripo **1/5次**、YOYOClaw 0次；逐次身份保存在忽略证据`generation-usage.json`，不因重启或失败重置计数。高级工作台交接及返回已实窗通过，工作台自动检查被显式取消，不推论模型修复／切片结果。

继续验收发现高级页错误Toast阴影区透出不透明灰矩形、本地模型加载阶段高级生成入口仍可点击。已补入Windows错误变体逐像素透明表面（成功变体保留原绘制）以及Host原monitor忙碌事实保护；增量编译及**266/266**回归通过（`20261123-200154-968`，源码身份`4d5625c18871eb245b77fe6749329144f33e646e31ad3a32a3fa3d275c79cdf3`），结构检查ok、errors空，待刷新运行树实窗。200%DPI部分规格已核，100%／125%／150%及跨屏仍无设备条件；TG-30准确第2秒替换尚未完成实窗计时，不能由相隔10秒的重复点击冒充通过。

高级2D真实确认取消后未启动生成，再次确认四视图生成成功并逐张显示：组`6beb3c56-68b7-450f-be51-62d614ebecfd`、operation `885d940b-339e-4e5f-922d-fd05783546bd`，正／左／后／右均succeeded。沿原确认阶段会留下未发布的候选组`8561eb94-6a70-46e5-8f09-5efff02288df`，不将其误记为错误点击创建组；未修改原取消语义。当前新增2D累计5次（智能1＋高级4），Tripo1/5次、YOYOClaw0次。独立实例已正常关闭，等待刷新完整运行版；未提交Toast改动。

完整运行树`20261123-201011-624`实窗确认错误Toast外围灰矩形已消失；高级3D沿原四图确认生成并显示，job `e3da450f-548e-4458-8c84-27f8bfa173ac`、Tripo `99b6c6d8-eab3-4b13-b0e2-238dec268965`，仅一次attempt。当前Tripo累计**2/5次**、2D5次、YOYOClaw0次，账本沿原文件累计。TG-20下载／Host准备阶段已置灰，但历史切换复验发现后续视口解析／首帧等待阶段仍提前恢复按钮，不能记为通过；失败截图`TG20-final-history-load-*`保留。现补接视口现有阶段的只读loading投影及changed刷新，仅约束高级3D页，隐藏视口不锁2D；新增当前帧、旧回调、失败、重试及失效行为回归。补修待增量编译、自动测试和匹配运行树复验。

视口补修首版267/267通过（`20261123-203007-742`），完整运行树已准备。diff复核发现通用start_guard也服务历史打开／重命名；因此将视口条件收窄为Host仅生成资格使用的generation_guard，保留原导航守卫，避免扩大到其它按钮。已有命令拒绝测试增加视口加载／解除情形；该收窄版待重新增量验证，首版通过不代替最终身份。

收窄版267/267再次通过（`20261123-204247-740`）。同接缝消费者复核还覆盖智能Shell：按钮与点击入口均消费视口loading事实，changed回调在首帧／失败后重算使能，继续保留AI润色、只读与命令占用保护；不改变输入编辑或历史导航资格。两模式完整补修版待最终增量验证和匹配实窗，Tripo仍2/5次。

### 11.1 最终实现身份与逐项覆盖（2026-11-23）

D1～D4实现及本轮D6同步完成，D5已执行相关自动回归、真实服务和可取得的主窗口验收，**仍有未闭合的G类变体，不能宣布40/40或完整端到端全部通过**。已覆盖范围未再发现未修复的功能失败；“未覆盖”与“实测功能失败”分别记录。原高级交接修复实现及4项回归文件与基线`7b113a2728`一致；Toast相关修改按第11.3节形成先行本地提交，未推送。

**2026-11-24数量核对（汇总11月23日已有证据，本次未新增测试）**：按编号要求的场景与验证证据齐备才计完整完成，TG-01～TG-40共40项，完整通过**12项（30%）**：TG-01、11、12、13、17、19、22、26、27、28、36、38；其余**28项为部分覆盖／待补验收**。TG-27完整结论限本轮GPT＋Tripo三条已执行链路，不外推其它供应商。其余28项均有自动回归或部分实窗证据，但至少一个原要求的变体或证据未闭合；不将它们全部称为未执行，也不计为通过。267/267是独立的自动回归统计，不能折算为40项业务验收完成数量。

最终增量编译及**267/267定向回归通过**：[收据](../../.tmp/dev/logs/20261123-204803-819/result.json)、[测试日志](../../.tmp/dev/logs/20261123-204803-819/cpp-tests.log)。实际标签为`GenerationClickFeedback|UiRedesign|GenerationProviderAvailability|AdvancedCreation|SmartGenerationFlow|ModelGenerationSubmissionState|AdvancedModelPreparation|InlineModelGeneration`；其中本次新增相关TEST_CASE为10项，267是所选回归总数。测试及实窗对应源码身份`1de80234db1fc1aebbcd856a46aea7baba2224027f7ccc5e362d039ad0c27a0c`，原生身份`f964179862cc33a1e0fd1c62a55917090572dc1d0d2939cb4958a0fd4dc711c6`。完整Windows运行树`20261123-205224-390`为PREPARED，EXE／DLL／资源／sidecar匹配；之后仅补验收记录，不改产品源码或重新构建。

结构检查`ok:true`、`errors:[]`且未跳过Git，证据为`.tmp/dev/evidence/generation-click-feedback-20261123/architecture-check-final-consumers.json`。文档候选检查退出0仅证明范围检查完成，不代表PR声明通过；最终diff和源码／运行身份核对保存在同一证据目录。维护文档实际更新`Docs/architecture/PLATFORM_ARCHITECTURE.md`的资格、拒绝反馈及视口消费者说明；状态所有者、依赖方向和业务阶段未改变，不新增ADR或空review-map条目。

所有下表G证据均位于忽略目录`.tmp/dev/evidence/generation-click-feedback-20261123/`，文件名前缀省略该目录；A对应上述已运行测试的相关断言。**相关A覆盖不等于该行所有变体或完整Host／HTTP／实窗链闭环**，不足处在最后一列保留。首轮UIA只改值、旧版本失败画面及不符合时序的操作不计最终通过。

| 编号 | 本轮已取得覆盖与结果 | 实窗证据前缀／剩余范围 |
| --- | --- | --- |
| TG-01 | A配置分类／点击投影；G缺GPT时可点击，准确提示并保留输入 | `TG01-typed-fixed`；当前缺GPT主入口已覆盖 |
| TG-02 | A共用资格及只读路由；G打开智能历史进入原只读／工作台路径 | `TG02-open-smart-history`、`TG22-smart-history-loaded`；缺GPT的可编辑完成区“重新生成”未独立闭合 |
| TG-03 | A供应商事实分类；G缺Tripo时拒绝，无GPT准备／新3D任务 | `TG03-TG06-smart-missing-tripo-boundary`；模型不可用的其它变体主要为A |
| TG-04 | A检查中、未配置、空列表、错误及所选模型不可用分类；G智能／高级缺配置 | `TG04-advanced-missing-gpt`及TG-01／03；其余catalog组合未逐一G构造 |
| TG-05 | A空输入资格；G智能空输入可点击并Toast，草稿保留 | `TG05-smart-empty`、`TG05-final-transparent-smart`；完成区同类空输入变体未单独G |
| TG-06 | A原2000字节边界；G真实键入超限拒绝，并核对边界输入 | `TG06-TG10-smart-overlimit`、`TG03-TG06-smart-missing-tripo-boundary`；2000字节且全部配置有效的提交链未单独G |
| TG-07 | A输入拒绝投影；G自定义空风格拒绝，输入241字时原控件只保留240字 | `TG07-smart-custom-empty`、`TG07-smart-custom-maxlength`；真实控件无法直接输入>240，不将MaxLength当作超限Toast实测 |
| TG-08 | A原选面数／几何质量兼容投影；diff保留原同步检查 | 正常UI选择200万面会自动选精细，未构造非法组合的G拒绝闭环；不为验收新增非法入口 |
| TG-09 | A色板未就绪拒绝及未启用时原资格 | 当前智能UI不暴露该配置，G色板变体未取得；不扩大UI范围 |
| TG-10 | A拒绝资格／高级命令无副作用；G智能同步超限后不沿旧输入启动 | `TG06-TG10-smart-overlimit`；其它选项同步失败分支未逐一G |
| TG-11 | A高级空草稿点击／生成资格分离，Host拒绝无组／命令／回执；G空输入拒绝 | `TG11-empty-advanced`，本变体通过 |
| TG-12 | A缺主参考图原因；G仅辅助图可点击且准确Toast | `TG12-TG30-auxiliary-reject`，本变体通过 |
| TG-13 | A2000／1000字节边界；G描述2001、自定义空／1001拒绝，描述2000及风格1000均可进入原确认并取消 | `TG13-advanced-2001-bytes`、`TG13-custom-empty-isolated`、`TG13-custom-1001-rejected`、`TG13-custom-1000-confirm`、`TG13-supplement-2000-typed`／`confirm`／`cancelled`；有效边界补测通过，未发供应商生成 |
| TG-14 | A原初始／编辑能力资格；G有效GPT正常确认流程可达 | 无不支持模型的G条件，能力拒绝的所有组合未实窗闭合 |
| TG-15 | A缺图、display_error、asset_pending及版本不匹配不授权3D；G无组／缺四图拒绝 | `TG15-final-no-group`；其它资产状态主要A，未手改持久化伪造G |
| TG-16 | A pending_views保护；G改变既有四图风格后拒绝，旧图和模型保留 | `TG16-TG19-pending-style-rejected`；上传变体未单独G |
| TG-17 | A草稿不匹配；G更改描述后重新生成拒绝，保留旧成果 | `TG17-TG19-draft-changed-regenerate`，本变体通过 |
| TG-18 | A配置／四图能力拒绝；G缺Tripo配置拒绝，未发3D计划／任务 | `TG18-TG19-advanced-missing-tripo`；不支持四图模型变体主要A |
| TG-19 | A共用高级入口；G完成区分别验证缺配置、描述变化、风格待更新拒绝 | `TG16-TG19-*`、`TG17-TG19-*`、`TG18-TG19-*`；旧模型／四图／历史保留 |
| TG-20 | A两个来源的解析、首帧、失败、重试及旧回调；G生成、停止／收尾和高级完整本地加载保护 | `TG20-viewport-fixed-*`、`TG40-stop-requested`／`settling`；智能解析／首帧瞬态未完整抓取，其它占用组合未逐一G |
| TG-21 | A缺图与工作台锁、active／model／history保护并存，点击投影仍禁用 | 全部并发组合未取得G；不按第一个reason放开保护 |
| TG-22 | A原只读导航；G智能／高级只读文案及返回保持原语义 | `TG22-readonly-creation`、`TG22-advanced-readonly`，已覆盖只读路径 |
| TG-23 | A ambiguous／result_pending／result_saved对2D／3D的原动作边界 | 未制造新的真实未决供应商请求，G回执全组合未覆盖 |
| TG-24 | A智能单次提交状态；G智能快速双击仅1个新job、1次attempt | `TG24-TG27-smart-start`及`generation-usage.json`；键盘混合触发、高级双击未逐一G |
| TG-25 | A当前Host只读／视口保护及解除、过期回调不授权 | “已可点击→事件到达前变化”各竞态未G注入，不把静态截图当作竞态验收 |
| TG-26 | A原选择结算／确认取消语义；G四视图、单选视角、未选择时原范围确认及取消 | `TG26-partial-confirm`、`TG26-no-selection-confirm`、对应`cancelled`；原确认前候选组单独识别，未发生成 |
| TG-27 | A相关业务回归；G+R智能完整、高级2D四图、高级3D均成功显示 | `TG27-smart-real-success`、`TG27-advanced-2d-four-real-results`、`TG27-advanced-final-real-success`，GPT＋Tripo组合通过；未声称验证其它供应商 |
| TG-28 | A拒绝不创建命令／组／回执；G已有成功模型下多次拒绝保留成果，旧失败原件哈希不变 | `before-negative-final`、TG-17～19、`protected-after-final`；原异步保存／轮询不算生成副作用 |
| TG-29 | A计时3000ms；G连续帧及真实日志约3001～3015ms关闭，补测窄窗日志3004.09ms | `TG29-final-frame-times`、`TG29-TG31-advanced-final-*`、`TG29-supplement-recording-*`；后者为带采样起止时间的连续截图，未冒充高帧率录屏，最终版本连续录像仍欠 |
| TG-30 | A精确第2秒替换、旧计时截止及取消通过；G重复触发仍只显示一个Toast | `TG30-final-repeated`；工具两cell往返约8～10秒；8763ms及补测10226ms均因已过期而未执行第2次输入，准确第2秒G替换仍未完成 |
| TG-31 | G在200%核对黑底白字、原错误图标、圆角、透明阴影、尺寸／位置 | `TG29-TG31-advanced-final-*`；100%参考规格截图尚未切换验证环境，不能统称硬件不支持 |
| TG-32 | A中英文混合和显式换行完整保留；G真实短中文及约990×755窄窗提示完整可读 | `TG30-supplement-narrow-first`；长多语言换行仍未取得G；原`TG33-narrow-window`未缩小的拖拽仍不算通过 |
| TG-33 | G约990×755、1193×777及最大化1560×992分别居中、无灰矩形，设备200% | `TG33-supplement-narrow-startup`、`TG30-supplement-narrow-first`、`TG33-windowed-error`、`TG33-maximized-error`；显示期间移动／缩放、其它DPI未覆盖；跨屏确实缺第二显示器 |
| TG-34 | A计时取消／旧事件保护；G真实最小化恢复、模式切换后无旧提示／崩溃 | `TG34-restored-no-replay`、`TG34-mode-switch-no-old-toast`；动作发生在3秒过期后，显示中即时关闭／销毁场景未闭合 |
| TG-35 | G触发后焦点仍在原生成按钮，无模态遮罩，随后原操作可用 | 显示期间描述框连续编辑／焦点保留未G覆盖；不能仅以AcceptsFocus源码宣称通过 |
| TG-36 | A计时及单实例；G修正后合法流程、真实成功Toast仍展示／关闭 | 智能成功日志3008.53ms，原298×48 DIP；合法确认取消和成功结果已覆盖，未把业务检查取消算生成失败 |
| TG-37 | A catalog受控分类及未知原因fallback不泄露诊断；G已触发配置、输入、风格及设计图拒绝中文文案 | TG-01／03／11～19；其余原因未逐条G枚举，不将原始服务内容直接展示 |
| TG-38 | A原4项高级准备身份回归；G本地真实资产进入工作台并返回，最终修复文件与HEAD一致 | `TG38-enter-workbench`、`TG38-workbench-loaded`、`TG38-return-editable`，交接路径通过 |
| TG-39 | A失败后新意图／只读恢复；G+R同一旧失败输入主动新建任务并成功显示，旧失败不自动重发 | `TG39-new-intent-identity-verified`、`TG20-smart-load-transition-28`；覆盖“保有失败历史→同输入新意图”，同活动会话准备失败后直接重试／换配置变体未G闭合 |
| TG-40 | G上传、历史、工作台往返、取消原检查、新建创作、高级2D停止及高级AI润色通过，原图保留 | `TG40-polish-second-start`／`second-response`／`accepted`补上润色忙碌保护、原确认与描述回填；重新加载预览、独立图像设计仍欠G，不扩大改动 |

真实任务及额度累计：**Tripo 3/5、GPT 2D 11次、YOYOClaw 0次**。智能花瓶flow`67341b4b-f865-42ee-9762-2875567b4106`／job`f581b91d-9288-4347-8417-dce193bec2e7`；高级小鸭四图组`6beb3c56-68b7-450f-be51-62d614ebecfd`／2D operation`885d940b-339e-4e5f-922d-fd05783546bd`及3D job`e3da450f-548e-4458-8c84-27f8bfa173ac`；TG-39新flow`7dc07529-c698-4926-ab5b-b927edc4a318`／job`66b1a80d-04f2-46c1-aff5-e52adc936d44`，Tripo任务`72cdd010-4a0d-4e1c-98b7-d7be1e2f22a1`，各3D均1次attempt、最终ready并真实显示。账本`generation-usage.json`保留逐次身份，不重置计数。

TG-39新旧输入文件SHA一致，style／custom_style／user_prompt一致；旧失败原件SHA仍`6cb21a9a45af9a1b039b72311d71d43a589812c002a5e4114b9d16a5a0e30c5b`。QA副本的`smart_stop_intent`被原业务更新，失败状态、旧flow和诊断保留；不声称副本字节不变。早期`TG39-new-intent-identity.json`相对路径校验错误，已由`TG39-new-intent-identity-verified.json`取代，前者不是产品失败证据。

高级2D停止验收额外组`7c867133-641b-4402-925f-4a5b03057de4`：首operation`9fd398e2-975d-49ba-a1a2-291a9b3b3915`在恢复上下文间完成四图，共4次；第二operation`9d749f0b-8054-4970-8fe5-219bed9e6de5`点击原停止按钮后，仅front发出1次，最终stopped／stop_intent，front为stopped_with_result，后三视角未发出供应商请求。停止收尾期间生成按钮禁用、收尾后恢复，旧四图保留。证据`TG40-stop-operations-verified.json`及`TG40-stop-requested`／`settling`；“生成失败”标签是原停止结果表现，不作本次Toast功能失败推论。

8项受保护原件最终SHA全部一致，见`protected-after-final.json`。首轮最终独立实例PID26856正常关闭、无该进程窗口残留，见`qa-normal-close.json`；补测独立实例及最新归因见第11.2节。保留所有生成资产与失败诊断，未终止用户实例。当前只有一块200%显示器；跨屏缺第二显示器，其它DPI尚未切换验证环境。短时动作的两cell观察／单次输入工具往返超过3秒，因此TG-30／34等不能用过期后的操作冒充显示中验收。后续回到本表补G缺口，沿已授权范围继续；在缺口闭合前仅交付本地实现及已覆盖验证，不自动提交Toast或消耗剩余Tripo额度补截图，不接管SS-01／SS-36／REQ-08。

### 11.2 用户追问后的补测与阻塞归因（2026-11-23）

用户追问未完成是否需要再次授权。结论：**无需新授权，实施、验收及原生成预算继续有效**。上一轮既有工具／设备限制，也有可继续用例提前收尾的执行遗漏；后者不能写作环境阻塞。没有收到本次本地验收的权限拒绝，Tripo累计仍3/5、图像2D11次、YOYOClaw0次，预算未耗尽。

本次仅继续匹配运行树的主窗口补测，不改产品／测试源码、不构建：

- TG-13真实输入`猫×666+ab`（UTF-8正好2000字节），显示2000/2000，进入原四图确认并取消；保留描述，未新增供应商生成。候选组`f69337c9-132f-449e-8366-8058248e5f9c`无operation，是原确认流程候选，不能误记为错误点击创建生成任务。
- TG-40高级AI润色真实输入`A blue vase`，请求中描述及生成按钮禁用；原“使用润色后的描述？”确认后回填111字节中文，按钮恢复。曾出现输入法接走自动化文本、UIA索引点击落点偏移，均通过刷新截图、重新聚焦及切换输入法恢复，不把未输入成功或早期无结果截图记作产品失败。共2次润色入口操作；这不是2次图像生成，未将其计入图像调用数。
- TG-32／33在独立QA配置中只调整`window_mainframe`启动几何，实际窗口约990×755；空输入错误Toast居中、文字完整。证据`TG33-qa-window-geometry`、`TG33-supplement-narrow-startup`、`TG30-supplement-narrow-first`。没有改用户配置，窗口其它区域原布局不属于本次修复范围；窄窗通过不代替长多语言或显示中缩放验收。
- TG-30补测两cell间隔10226ms，按时序保护未发第二次输入；不将过期后操作当第2秒替换。TG-29补采连续帧，实际采样间隔约0.6～0.9秒，记录每次采样起止时间；日志显示该次3004.09ms关闭。采样图不冒充高帧率连续录像。
- TG-02再次沿真实成功历史→工作台→返回创作，回到普通输入页，未得到可编辑完成区；该路径不能替代缺GPT完成区重新生成用例。取消的是原模型检查，未新增生成。

剩余按真实原因保留：①第2秒替换、Toast显示中立即切页／最小化／连续编辑等需要短于3秒的可复核操作证据，当前两cell往返无法稳定满足；②跨屏需要第二显示器，其它DPI属于尚未切换验证条件，不能宣称全部硬件不支持；③智能风格>240、200万面配标准几何等正常UI被原MaxLength／联动规则阻断，未为测试新增非法入口；④其它可达配置／并发／完成区及非生成冒烟变体尚未全部执行，仍为执行缺口，不伪装为权限或预算阻塞。原A结果保留，不能替代规划要求的G。

自有独立QA实例PID39716、2484均正常关闭，刷新窗口列表确认无残留，见`supplement-normal-close.json`；独立QA启动几何已恢复补测前值。`supplement-verification-receipt.json`确认8项原件SHA全部一致、产品／测试／资源源码仍匹配运行树，仅两份进度文档有变化，2000字节候选组无operation／model link。未关闭用户实例，未提交／推送Toast。下一步仍按第11.1节缺口推进；短时／跨屏实窗证据需具备相应操作或设备条件才能闭合。主计划范围与验收门槛未下调。

### 11.3 用户授权先行本地提交（2026-11-24）

用户在获知40项业务验收完整通过12项、其余28项部分覆盖后，明确要求“先提交修改的代码，形成提交记录”。本轮将智能／高级生成入口的局部拒绝反馈、3秒错误Toast、原忙碌／只读／防重保护、错误图标、相关自动测试及维护文档纳入同一本地提交；沿用`codex/team/integration`和交接修复基线`7b113a2728`，提交标识以本节所在Git提交为准。此决定只改变代码存档时点，D5剩余验收不取消、不降低门槛，不代表40/40或发布资格通过。

提交前复核本轮diff、`git diff --check`及文档同步候选范围；匹配运行树`20261123-205224-390/before.json`的56项文件逐项SHA-256核对，仅主计划与短状态有后续差异，产品／测试／资源源码未变，因此复用第11.1节的267/267定向回归、Windows构建及已有真实链路证据，不重复构建、启动GUI或调用供应商。文档同步实际维护`Docs/architecture/PLATFORM_ARCHITECTURE.md`的资格／反馈及视口消费者说明，本主计划和短状态同步授权与剩余验收；未新增架构边界、契约或状态所有者，不改review-map。提交说明保留12/40与267/267的不同口径；未推送、建PR或打包，生成累计仍Tripo3/5、图像2D11次、YOYOClaw0次。

---

<a id="advanced-workbench-handoff-only-20261123"></a>

# 2026-11-23 此前焦点：按项目会议决定，仅保留高级“进入工作台”修复

主线：`UX/LOCAL-CHANGE-REVIEW-20261123`的评审决定执行，独立保留原`MI-03c`交接修复。本会话单代理，`codex/team/integration`／`918c1373996aac8bc05c793c198eaa530c096b00`。用户明确要求“高级模型‘进入工作台’修复要保留，其它均不需要，代码回退掉”；该决定替代前轮等待正式版范围选择的状态。

本轮：以本地HEAD恢复面板涉及的`ModelPreview3D.hpp`、`InlineModelGenerationView.cpp`、`ModelWorkspaceSources.cmake`及测试CMake；删除面板cpp／hpp与13项测试、独立Windows GUI验收／取证脚本及其测试／用例／说明、未跟踪V1.0.4转测说明，共9个已盘点未跟踪文件。没有回退已经提交在HEAD内的功能。产品差异仅保留`AdvancedModelTaskMonitor.cpp`的准备资产身份修复，及`test_model_library_publication.cpp`的4项相关回归；架构说明只保留该修复的资产／历史投影边界。

保留修复：`AdvancedModelTaskMonitor`仍是本次准备结果与回调的所有者，完成回调保留实际解析模型的路径、SHA-256和统计；历史轻量条目只用于`ModelLibraryCommit`发布。避免历史回读丢失模型摘要或替换路径后，生成预览已成功而显式“进入工作台”被资格校验拦截。依赖方向、Contracts、供应商请求、持久化格式和切片业务均未改变。

验证：回退及范围静态核对已完成，保留修复和4项回归文件与回退前SHA-256相同，4个恢复源码／构建文件与HEAD一致，9个指定未跟踪文件已移除，面板源码／测试引用为0。复用本checkout的`dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel 'AdvancedModelPreparation|ModelLibraryPublication|ModelHistoryOpen|InlineModelGeneration' -Jobs 2`，增量编译与**62/62定向回归通过**（交接专项4项，历史发布13项、历史打开34项、共用展示15项；交叉标签不累加）。[本轮收据](../../.tmp/dev/logs/20261123-170115-616/result.json)的源码身份为`cfba2434d3dfd5d2174428d796ff2d2ce5f17dbd59741c7fb38ccec8e93f117f`，原生身份`c58eca9fa846153c629b5ba0e4240c50a8f3d3cb2cc6e0857bc19e597a9a663b`；编译期间未修改源码。既有修复版156/156及高级A／B真实资产工作台往返证据在[原自动回归](../../.tmp/dev/logs/20261123-144331-529/result.json)与[原实窗回执](../../.tmp/dev/evidence/creation-model-info-panel-20261119/mi03c-fix-20261123/acceptance-receipt.json)，是此前含面板版本的历史验证，不冒充本轮新实窗结论。本轮未启动GUI、刷新现有运行目录或打包。回退前本地diff和已移除文件副本仅保存在忽略的`.tmp/dev/evidence/advanced-workbench-handoff-only-20261123`，不属于产品源码或交付内容。

计划变更：`UX/CREATION-MODEL-INFO-20261119`（含左对齐、剩余24子例验收）按会议决定取消并回退；旧方案与证据仅保留历史来源，不再作为执行队列。`UX/SMART-GENERATION-CLICK-FEEDBACK-20261123`的“配置／输入不满足可点击＋3秒错误Toast、忙碌仍置灰”未实施，随本次其余范围取消，不续做。Windows验收工具及转测说明不再作为本轮交付。此前切片工作台、SS-01／SS-36、REQ-08等原任务不接管、不因本次选择改变状态。

未结／下一步：本次已授权回退与保留修复的定向验证完成，最终差异仅5个已跟踪文件（1个产品实现、1个对应测试、3份维护文档），无未跟踪交付文件、索引为空，`git diff --check`通过。交付源码范围，不自动提交、推送、打包、新增生成、刷新运行目录或续跑原任务；后续动作按用户明确指令执行。

---

<a id="advanced-workbench-handoff-log-20261126"></a>

#### 2026-11-26 测试日志复核：V1.0.4 未包含高级交接修复

用户要求分析 `HonorForge_Logs_20261126_192119` 中高级模型完成后“进入工作台”无反应的原因，本轮仅分析日志、包清单及对应源码，未修改产品代码。本会话单代理，沿用 `codex/team/integration`／`5d43bcaed3`；此前交付及各专项返回点保持。

- 运行身份：导出清单为 `1.0.4 (engine 02.08.01.55)`；当前 GUI 日志 `debug_Thu_Nov_26_19_18_56_6816.log.0` 标记 `dc76651`，侧车当前 PID 40724 标记 `20261119-dc76651724-snapshot-6a2ecdefd2`。与既有 `.tmp/dev/package-v1.0.4-20261119-r4/` 安装包 manifest 及 `.tmp/dev/evidence/windows-installer-v1.0.4-20261119/source-r4/manifest.json` 对齐，源码快照身份为 `6a2ecdefd2a2bc34ef175ab1246628dd1d11d482dc87a7173782ba4cfb646119`。快照覆写清单未包含高级交接相关文件，不能将当前 HEAD 的修复当作测试包已具备的能力。
- 日志证据：同一任务 `0354841b…` 于 2026-11-26 18:04:01（北京时间，侧车为 10:04:01Z）完成，状态 `ready`。19:19 重启后获取任务和 artifact 均为 200；19:19:15／18 两次 GLB 解析成功，992704 顶点、1884594 三角面、1 张纹理；19:19:21 出现有效模型 paint，后续渲染 `gl_error=0`。当前 GUI 日志没有 `[ModelHistoryOpen] accepted`／`[WorkbenchPresentation] preparing`，主线程持续处理备份至 19:23:41，故故障定位在交接受理前，生成失败或 GLB 解析失败不符合本次证据。
- 原因链：旧 `AdvancedModelTaskMonitor::prepare` 先取得实际模型路径及 64 字符的 `content_sha256`，随后以 `entry = entries.front()` 将其覆盖为历史轻量投影；该投影不填充 `content_sha256`。高级页面用此空值构造 `WorkbenchOpenRequest.sha256`，同时仅按预览 ready／`can_open_workbench` 启用按钮。`request_open_workbench_artifact` 要求摘要长度为 64，因而在打开事务前返回 false；`open_creation_artifact` 忽略返回值，没有用户提示，表现为按钮可点但无反应。与原 `MI-03c` 根因一致，原离线诊断已证明 prepared 摘要长度 64、历史投影长度 0，见既有 `.tmp/dev/evidence/creation-model-info-panel-20261119/mi03c-diagnosis-20261123/native-result.json`；不是本次重新执行的测试。
- 修复与边界：2026-11-23 的 `7b113a2728a7427a62a5cdbe6193a53cfa68bf44` 已保留准备结果身份，历史投影仅供发布。确认其为当前 HEAD 祖先、并非测试包基线祖先；现有 V1.0.5 `20261126-5d43bcaed3-snapshot-9720ae39b1` 包已包含该实现。建议使用同一已完成历史模型换包复验，不需新增生成。当前日志未记录点击／拒绝原因或运行时摘要，具体分支判断基于匹配包源码和既有复现；尚未在测试同事机器执行换包验收。本轮未构建、启动应用、调用供应商或更换测试机软件。

计划变更：在原高级交接修复 `MI-03c` 下补充旧包现场诊断及换包复验返回点，不启动新开发或重复生成。

---

2026-11-26 V1.0.5 本地提交在独立工作树的 `codex/task/v1-0-5-release` 同步集成基线 `1b268e3bfa`。两处协调文档冲突均保留双方记录。`bbc8e3b2ea` 仍是同步前的内部测试包标识，合并候选的检查另行登记。

<a id="mainline-bugfix-portrait-cancel-20261126"></a>

# MAINLINE-BUGFIX-001｜人像配色回退与取消（2026-11-26）

人物六色复用已校验的原生颜色分区。未识别到人像、识别不可用或没有可信区域绑定时应用近色匹配，配色区显示「近色回退」。校验失败时恢复此前配色。准备配色区域时使用「取消优化」，以当次绘制的字体居中。取消后丢弃本次未应用的结果，并保留原配色、耗材和检查记录。

实窗验收补充了窄窗进度卡留边和近色回退状态换行。固定 Windows Release 构建通过，已同步到原运行目录和快捷方式，164 项定向回归通过。200% 最大化和 125% 下的 900×700 窄窗均确认按钮文字居中，点击取消后返回工作台，日志记录本次分区结果已丢弃。200% 下还确认了「正在取消人像优化……」提示。狮子手办识别未命中，界面显示「近色回退」和 `5/6 色`，人像样本成功应用人物套装。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-portrait-cancel-20261126/validation.json)

运行中从 125% 改到 200% 时，进度卡曾异常放大。在 200% 下重启后恢复为 410×174。[实窗截图](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-portrait-cancel-20261126/cancel-200-after-dpi-change.jpg)

---

<a id="mainline-bugfix-workbench-first-palette-portrait-20261126"></a>

# MAINLINE-BUGFIX-001｜人像优化提示与默认六色首帧（2026-11-26）

人物六色从准备分区到人像识别使用「正在进行人像优化」。工作台入口在加载任务中为未配色模型准备默认六色，并在首帧前提交。历史配色沿用保存数据。首次使用原色证据匹配时，后续分区经模型身份和当前配色校验后更新色卡、映射及重置基准。

固定 Windows Release 和 244 项定向回归通过，覆盖冷分区、缓存、普通修复文案、历史和过期调色。在原运行目录确认带贴图 GLB 首帧已启用 AI 配色，六色减到五色后重置，六个色值及顺序一致。899×701、125% 实窗核对人物六色的识别进度与操作入口。原窗口已恢复 200% 与最大化。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-first-palette-portrait-20261126/validation.json)

---

<a id="mainline-bugfix-workbench-import-color-comparison-20261125"></a>

# MAINLINE-BUGFIX-001｜去切片配色不匹配卡片（2026-11-25）

`task/mainline-bugfix` 的去切片交接已独立本地提交为 `e0984a8b34`。本轮补充配色不匹配卡片，沿用「检查修复详情」与「模型信息」的浮层样式。表格显示缺少、已匹配和模型未使用的耗材色，实体槽与叠色来源取自本次核对。实际色块与中文名并列，长表正文单独滚动。配色操作沿用工作台入口。

固定 Windows Release 已同步到原运行目录。187 项定向回归通过，覆盖部分匹配、同名异色、叠色、耗材不可用和过期结果。实窗使用原入口和 16 色测试模型，125% 缩放下的 905×703 窄窗可以滚到最后一行再返回表首，表头和操作按钮始终可见。已核对「关闭」和 Esc，验收后恢复 200% 缩放与最大化。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-import-color-comparison-20261125/validation.json)

---

<a id="mainline-bugfix-workbench-slicing-handoff-20261125"></a>

# MAINLINE-BUGFIX-001｜去切片画面交接（2026-11-25）

`task/mainline-bugfix` 沿用基线 `f40e37345c`。从耗材核对开始保留当前工作台和进度卡。需要确认配色时回到工作台。提交工程后按最终窗口尺寸准备切片页，以请求、视口尺寸、DPI 和取景后的新帧确认显示条件。Windows 在同一批窗口更新中撤下保留画面与进度卡。主动切页撤销展示资格，提交后的视图重试复用已导入对象。

固定 Windows Release 已同步原运行目录并使用原配置启动，300 项定向测试通过。200% 最大化小模型录像中，第 108 帧仍显示工作台及进度卡，第 109 帧显示模型、打印盘和切片设置。日志核对该请求提交工程一次。用户接手实窗验收，狮子手办切页与 125% 窄窗待验证。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-slicing-handoff-20261125/validation.json)

---

<a id="smart-slicing-ai-time-20261202"></a>

### 2026-12-02 智能切片预计打印时间单行展示（已实施）

沿 `MAINLINE-BUGFIX-001` 与切片工作台 REQ-04／REQ-05。本会话在 `codex/team/integration`（`8114d94192`）核对截图并按用户确认实施。智能切片会话提供推荐值及试切状态，左栏显示层在试切失败时把有效估算换算为小时和分钟，在「预计打印时间」同一行标注「AI估算」。原生试切与正式统计按各自来源呈现。修改范围为 `RedesignSlicingDetails.hpp`、切片详情定向测试和 [工作台需求](2026-11-20-workbench-slicing-requirements.md#req-04-智能三档切换与试切)。

Windows V1.0.5 本地运行树 `1d46d4c385b4` 构建及启动检查通过，`SliceDetails` 8/8 通过。200% 缩放、约 1140 逻辑像素宽的实窗打开抽纸盒 3MF 副本，综合档为 14小时10分钟（AI估算），耗材 262.9 g。换速度档为 8小时38分钟（AI估算），再切回综合档恢复。英文语言设置下同一中文左栏的两列完整。可切片的双材料 3MF 原生试切和正式切片均显示 28 分钟，正式数据行显示「打印时间／实际耗材」。Windows 当前仅检测到一块 200% 显示器，100% 与跨屏待补。返回 Windows 实窗回归试点。[实窗与定向测试证据](../../.tmp/dev/evidence/smart-slicing-ai-time-20261202/acceptance.html)

<a id="smart-slicing-parameter-log-and-estimate-20261204"></a>

### 2026-12-04 智能切片参数日志与重复试切优化（Windows 验收通过）

沿 `MAINLINE-BUGFIX-001` 与 [REQ-04／REQ-05](2026-11-20-workbench-slicing-requirements.md#req-04-智能三档切换与试切)，承接[按档试切、同输入复用及拖塔复核](#smartslice-on-demand-acceptance-20261120)。本会话在 `codex/team/integration`（`bdf3b30782`）核对当前源码。用户要求测试部能看到智能切片成功后的完整参数和推荐值来源，并询问如何降低移动模型引发的重复试切开销。聊天原话和提议见本机 `ai-commit-report` 记录 `0ed007cc-dab0-4820-a75d-f2fdba33705f`。

- 参数日志建议在测试或诊断开启时使用正式任务冻结的配置。智能切片宿主关联当前盘、档位和输入，原生切片提供实际采用的配置。正式成功后异步写入用户数据 `log/smart-slicing/` 下的独立 JSON。记录基础值、推荐值、最终值及来源，覆盘时能核对机型、喷嘴、耗材、工艺、盘／对象／局部覆盖、变层高曲线和最终统计。日志沿诊断脱敏与保留期限处理。 [原生配置应用](../../src/slic3r/GUI/BackgroundSlicingProcess.cpp#L759) · [正式切片完成入口](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2426)
- 模型变换矩阵进入试切输入标识。输入变化会撤销旧估算，定时器可安排当前档位的原生试切，时间和耗材依赖生成及分析 G-code。建议在交互期间显示标注来源的估算，松手且输入稳定后合并为最新一项精算，优先复用匹配结果。纯视图操作复用当前结果，纯平移可优先复用几何分析，实际统计按完整输入身份校验。后台试切使用独立并发预算，正式切片和打印资格由当前有效校验决定。 [输入刷新和取消](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1594) · [原生试切取数](../../src/slic3r/GUI/AI/Orca/OrcaTrialSliceExecutor.cpp#L998)
- 方案验收以配置日志与实际切片配置一致、人工覆盖标注正确、拖动期间完整试切启动数为 0、稳定后仅处理最新有效输入为准。对轻件和重多色件分别测量拖动帧时间、试切 CPU、取消排空和精算耗时，并核对换档、换盘、越界、手动塔位、失败与取消。当前完成源码与方案核对，待确认后进入实施及实窗验证。

**问题 2 已确认的边界（2026-12-04）**

- 后台试切的计算并发有独立线程预算，验收以移动、旋转和缩放模型时的实窗响应为准。线程预算覆盖原生试切内部的并行工作，实际额度通过轻件和高面数多色件测定。
- 当前智能档位已具备可应用的推荐工艺时，试切仍运行或预计打印时间、耗材尚未就绪都允许点击「开始切片」。这一决定替代 REQ-04 原先等待匹配完整试切证据的启动条件。发起后优先处理本次点击并暂停派发后台试切，等正在运行的试切实际退出、释放计算资源，再走当前盘、档位和工艺的原生校验及正式切片。正式结果就绪后显示本次切片统计。
- 智能切片宿主持有切片请求和后台任务生命周期，UI 消费可发起及等待退出状态。实施落点拟为宿主的切片资格和取消后衔接，以及 Orca 适配器的工艺准备与原生校验。当前 `can_start` 和推荐工艺应用均依赖试切证据，变层高、人工覆盖和擦料塔等有效工艺信息需要由正式切片准备路径提供或复用。 [切片资格](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2275) · [工艺应用](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1789)
- 增补验收为后台试切运行中且预估为空时的一次点击、取消退出与正式启动的时间顺序、校验失败、等待中输入变化以及正式结果回填。问题 2 边界确认完成，线程预算和后续实施待安排。问题 1 参数日志继续待确认。

#### 修改方案和测试用例（已批准实施）

问题 2 按已确认的线程预算和启动条件拟定。问题 1 的完整参数日志单列为本次评审项。实现顺序建议先验证正式切片与后台试切的衔接，再接入正式切片参数日志。

**问题 2 · 切片任务调度和工艺准备**

1. 由 `SmartSlicingFeatureHost` 统一接收切片请求和管理试切生命周期，UI 从工作台状态更新按钮与进度。当前盘可切且当前档位的推荐工艺就绪时允许发起正式切片。预计时间和耗材可处于计算中、待更新或仅估算失败。推荐工艺无效、不可打印或存在必须处理的工程问题时显示原因。状态由宿主持有，既有原生切片接缝校验工艺和工程。 [当前按钮判定](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2275)
2. 一次点击绑定盘、档位、推荐来源和输入版本，暂停派发新的后台试切并异步请求取消现有试切。后台实际退出和释放试切对象、输入副本等资源后，再复核绑定并准备正式工艺。等待期间显示「正在停止后台试切…」，可用现有取消入口结束本次请求。重复点击归并为同一个请求。等待中改模型、配置、档位或换盘时使旧请求失效。处理状态要覆盖定时器、直接换档、比较摆放等试切入口，以及可抵达同一原生切片的工作台入口。 [试切取消与回收](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L871)
3. 在 Orca 适配器复用推荐参数转换、人工覆盖和变层高准备代码，形成正式切片可应用的工艺。与当前输入完全匹配的已验证工艺可直接复用。推荐工艺单独就绪时复用准备逻辑后进入正式原生切片。原生校验覆盖越界、耗材与喷嘴匹配和擦料塔，实际塔底冲突先区分自动塔和手动塔。自动塔沿实际塔底与既有补试预算处理，手动塔以用户的位置为准并提示冲突。需要用户确认的风险沿用工作台确认入口。推荐应用、失败或取消的回滚沿工作台事务。成功的正式结果提供预览、统计和打印资格。 [现有工艺应用](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1789) · [原生试切准备](../../src/slic3r/GUI/AI/Orca/OrcaTrialSliceExecutor.cpp#L616)
4. 后台完整试切串行执行，在试切执行器的任务范围内约束原生计算并发，覆盖网格处理和 G-code 统计。拟从 2 个计算线程和松开拖动后 0.8 秒的防抖开始测量，按低核与高面数多色样本确认额度。拖动时保留最新待处理输入，镜头变化复用当前证据，停手后匹配缓存或试切当前档。过期任务回执按输入版本拒收。预估未就绪时显示标明来源的 AI 估算或待更新，正式完成后使用本次正式统计。

**问题 1 · 正式切片参数日志**

测试版或诊断开启时，按任务在用户数据 `log/smart-slicing/` 输出独立的 UTF-8 JSON。宿主在正式任务应用时关联输入版本、选档和推荐来源，原生切片适配层提供实际配置及其对象／零件／层范围的覆盖信息。每个参数记录基础值、推荐值、实际生效值与来源，保存适用的变层高曲线、手动或自动塔位、耗材及最终时间／耗材。推荐值被覆盖时以最终来源标注。确认任务成功及结果身份后异步原子写入，同一次请求的自动塔补试归到最后一份成功结果。复用现有诊断脱敏策略，凭据、个人绝对路径和可执行脚本正文按诊断口径脱敏。测试版完成日志给出文件位置。同步工作台 REQ-04／05 并在实施时维护诊断说明。 [原生实际配置](../../src/slic3r/GUI/BackgroundSlicingProcess.cpp#L759) · [正式完成入口](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2426)

**风险和验收证据**

后台限并发会延长精算时间。分别统计交互帧时间、进程 CPU、工作集峰值、试切用时、取消至真正退出以及正式切片执行时间。交接的关键判据是日志中试切退出时刻严格早于正式启动时刻，两段任务运行区间零重叠。工艺一致性用输入指纹、有效配置及 G-code 层序和工具序列核对。日志以最终正式任务为准，写入异常独立提示并保留正式切片结果。基线采用同机同版同一模型副本和机型配置，阶段计时和 UI 采样分别记录。

| 用例 | 操作与输入 | 验收结果 |
| --- | --- | --- |
| SS-EST-01 预估空值发起 | 当前档位推荐就绪，分别在预估未开始、运行中、仅估算失败时点一次「开始切片」。 | 按钮可用。一次点击按当前档位生成正式结果，实际时间与耗材在完成时更新。 |
| SS-EST-02 串行交接 | 重多色件后台精算已开始且耗材为空，点击「开始切片」，等待提示期间连续点击。 | 界面响应并显示等待退出。任务日志记录一次有效请求和零试切／正式重叠。正式计算从后台资源释放之后起算。 |
| SS-EST-03 取消与过期 | 在停止试切的等待期分别取消、换盘、换档和修改摆放，注入迟到的试切回执做定向回归。 | 旧请求结束。当前盘和档位保持正确，过期统计和旧切片结果不会成为当前结果。可按新输入再次点击。 |
| SS-EST-04 拖动与缓存 | 连续拖模型、调整实际朝向、拖塔。单独旋转和缩放镜头。停手后回切已缓存的同输入档位。 | 拖动期间新增完整试切次数为 0。停手后仅处理最后稳定输入，自动塔的合法补试按既有预算计。纯镜头操作保持当前数据，匹配缓存直接出值。 |
| SS-EST-05 线程预算与流畅度 | 在 Windows 真窗口用轻件和高面数多色件，各对照空闲画布、现行默认试切和候选线程预算的固定交互。 | 试切实际计算并发符合设定值，记录连续鼠标操作的帧时间 P95、进程 CPU 与工作集。流畅度目标建议为活跃试切时 P95 相对同机空闲画布增长不超过 20%，具体以审批与基线数据为准。 |
| SS-EST-06 工艺与安全 | 对照等输入的已匹配试切路径和直接发起路径。样本含自适应层高、人工层高和支撑覆盖、多耗材、合法及非法的自动／手动塔位。 | 两条路径的实际参数、分层和塔位按相同规则。合法结果可预览和导出，越界、耗材冲突、手动塔冲突有明确提示。 |
| SS-EST-07 完成／失败与切换模式 | 分别完成、取消和触发原生校验失败，重试后从智能切片切到自定义切片。保存工程再打开。 | 本次实际结果控制打印资格，失败或取消按原事务恢复工程，可正确重试。两套工艺按各自来源恢复。 |
| SS-EST-08 正式切片速度 | 同机统一机型、档位和模型，记录无后台试切时的基线，并对照停止后台试切后启动的正式切片。 | 分别报告取消退出等待与正式切片用时。正式切片使用原生并发配置，建议用时中位数相对无试切基线的增幅在 10% 以内，阈值待评审及同机数据确认。 |
| SS-LOG-01 全量与来源 | 完成一次包含智能改值、继承值、明确人工覆盖和变层高的正式切片，逐项和原生任务快照对照。 | 生成一份可解析 JSON，日志对应同一盘、档、输入版本与正式统计。覆盖项的来源指向人工设置。 |
| SS-LOG-02 结果身份 | 切两盘和不同档位，覆盖自动塔重试、重复完成回调、失败和取消。 | 每个有效成功结果归档一次，失败／取消无成功参数日志，参数及时间、耗材关联到正确任务。 |
| SS-LOG-03 路径与失败 | 使用含中文的诊断目录和写入受限的测试配置，核对日志轮转和脱敏。 | 中文路径可读写。写入失败可定位，已完成切片可继续使用。共享诊断日志中敏感值按规定脱敏。 |

定向回归落在 `slic3rutils_tests` 的智能切片、工艺应用、切片详情和日志相关组。实窗回归沿 SS-35，并使用现有模型副本、独立配置及与源码匹配的运行树。用例覆盖本地和已可用的云端推荐配置，正式打印流程以软件内可用状态与导出文件取证。用户已批准全部 11 项用例。

本会话按既有 `codex/team/integration` 实施。两项需求均归入 `ai-commit-report` 原记录第 19 版。第一轮源码实现跨智能切片宿主、Orca 试切适配器、工作台按钮和参数 JSON 写入器。Windows 候选 `cc55cd79c1ad` 已构建和独立安装，测试版和已打开的用户实例各用自己的路径。轻件项目副本已在基线主窗口打开。候选两次启动均被 Windows 安全中心的公共／专用网络访问提示抢占前台，在点击切片之前中止。请用户关闭权限提示，然后以同一候选复跑。`slic3rutils_tests` 已恢复编译，继续覆盖 `SmartSlice|SmartSlicing|SliceDetails|DiagnosticLogs`，本次进程收据由 `.tmp/dev/logs/20261204-232047-633/` 记录。 [构建身份](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/build-receipt.json) · [候选实窗中止](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/small-direct-02/result.json)

AI 集成校验报告既有 `Plater.cpp`、`Plater.hpp` 差异超出门禁。该两份代码无本轮工作区改动。按本机内部验证范围保留门禁原结果。 [集成校验](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/ai-integration.json)

2026-12-05 补齐三个后台试切入口的同一线程预算，并验证外层任务仍保持自己的并发额度。参数日志轮转保留新写入记录和另外 39 份日志，覆盖系统时钟回退时的文件排序及无关文件保留。Windows 源码快照 `5d4997546ac4` 的 377 项定向 C++ 测试通过，应用和测试使用匹配快照。首轮编译期间更新主计划和短状态触发版本一致性检查，文件哈希确认只有这两份文档变化。冻结输入后复跑。 [C++ 测试](../../.tmp/dev/logs/20261205-000649-102/cpp-tests.log) · [版本检查差异](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/build-guard-diff.json) · [应用验收候选](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/build-receipt.json)

独立候选原生命令行完成双耗材导出和双盘重开复切。双盘夹具的旧桥接线宽 `100%` 未通过混合喷嘴校验，将副本桥接线宽修为 `0.35 mm` 后两盘出片。重开后两盘的手动支撑、变层高曲线、G-code 指令摘要、时间和耗材一致。最新候选继续正确拒绝原非法夹具。该部分补充 SS-EST-06／07 的原生配置与导出证据。 [双盘重开复切](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/native-cli-roundtrip-two-plates/result.json) · [最新候选双盘结果](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r2-native-two-plate/valid/result.json) · [夹具矩阵](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/fixture-matrix.json)

Windows 网络访问提示已关闭。实窗重件记录后台试切取消、退出、正式切片启动依次发生，轻件显示正式统计并写入 786 个全局参数。中文路径下的写入失败可定位，正式出片后「去打印」可用。重件发起时发现默认拒绝状态导致空白方案变更弹窗，直接切片完成后的层高口径也需从真实切片对象补齐。候选修正接收状态和原生工艺详情，后台完成参数 JSON 序列化并接入诊断日志导出。沿原 11 项继续验证。 [重件交接](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/heavy-during-02/smart-slicing-events.log) · [写入失败隔离](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/small-log-error-01/result.json)

**2026-12-05 实窗与取消恢复复验。** 源码快照 `817952ddbb32`、DLL `4707BE3DE7B5` 的实窗已验证重件试切排空后才启动正式切片、重复点击归并、取消等待和换档后的旧请求撤销。轻件实拖期间没有新增试切，松手约 1.14 秒后启动新输入一次，换回同输入档位命中缓存。越界手动塔提示后，拖回合法位置且新输入试切尚未启动即可完成正式切片。双盘综合档与速度档分别归档一份，参数、统计及任务身份一致。含中文的配置目录已实测成功写入与失败隔离。 [轻件拖动](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-geometry-cache-03/result.json) · [手动塔位](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-manual-recovery-01/result.json) · [双盘与中文路径](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-dual-preview-03-中文验收/result.json)

重多色件同机配对的活动画布 P95 帧间隔为 116.70 ms（基线）与 50.31 ms（候选），对应空闲为 50.47 ms 与 50.41 ms。进程平均 CPU 为 874.4% 与 285.2%，100% 代表一个逻辑核。候选运行日志记录计算预算 2。极轻样本每次试切约 0.3 秒，初次对照有效帧间隔不足，继续用有局部层高的小件同机采集。 [基线](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/measure-heavy-baseline-02/result.json) · [候选](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/measure-heavy-candidate-02/result.json)

正式切片取消后的原生事务回滚已在重件实窗观察到，原提示随后被回滚生成的新工程版本覆盖。宿主在核实回滚成功后将原生处理结果绑定到恢复版本，实际编辑仍使结果失效。Windows 源码快照 `890d9fdd8500`、DLL `AA4E5740E238` 已构建并完成 19,619 个运行文件校验，379 项定向 C++ 测试通过。该版本继续复验取消提示、仅估算失败、轻件流畅度、等待期间换盘和摆放、正式速度复测及自动擦料塔重试。 [构建](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/build-receipt.json) · [定向回归](../../.tmp/dev/logs/20261205-100726-393/cpp-tests.log)

<a id="smart-slicing-20261205-acceptance"></a>

#### 2026-12-05 Windows 验收结果

原定 `SS-EST-01～08`、`SS-LOG-01～03` 共 11 项通过。最终 Windows 应用快照 `acd292dd0f27`，DLL SHA-256 前缀 `91B267B14783`。已核对 EXE、DLL、资源、sidecar 在内的 19,619 个运行文件。补充重复完成回执用例后，同一原生源码的 380 项定向 C++ 测试通过。自动塔原生重试沿用用户选择的档位，并将档位、任务与日志绑定到挪塔后的输入版本。 [运行身份](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/build-receipt.json) · [定向回归](../../.tmp/dev/logs/20261205-105052-988/cpp-tests.log)

| 用例 | 通过依据 |
| --- | --- |
| SS-EST-01 | 合法塔位新输入未派发试切时可完成正式切片。重件试切中一次点击可正式出片。用独立试切临时目录注入写入失败，速度档仍可启动正式任务并显示实际时间及耗材。 [预估未开始](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-manual-recovery-01/result.json) · [仅估算失败](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-estimate-failure-03/result.json) |
| SS-EST-02 | 重件双击归并为一个有效请求。两次配对的试切退出发生在点击后 127～141 ms，原生正式计算开始于点击后 400～525 ms，两个计算区间零重叠。 [交接顺序](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-heavy-during-02/smart-slicing-events.log) |
| SS-EST-03 | 等待中取消、换档、换盘及撤销模型移动，旧请求均未进入正式切片。新的有效输入可重新发起。定向测试覆盖迟到回执。 [取消](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-cancel-handoff-01/result.json) · [换档](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-retarget-goal-01/result.json) · [换盘](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-retarget-plate-01/result.json) · [改摆放](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-retarget-geometry-01/result.json) |
| SS-EST-04 | 平移和旋转模型期间新增完整试切数为 0，松手后处理新输入。纯镜头操作复用输入，回切综合档命中缓存。手动挪塔保留手工坐标并更新待算状态。 [平移与缓存](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-geometry-cache-03/result.json) · [实际旋转](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-rotation-04/result.json) · [手动挪塔](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-native-invalid-manual-01/result.json) |
| SS-EST-05 | 试切计算预算为 2。轻件及重件活动画布 P95 均约 50 ms，与同轮空闲值相当，满足 20% 上限。重件基线活动 P95 为 116.70 ms。轻件基线记录到 15 个有效帧间隔，候选记录到 27 个。 [同机样本与资源数据](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/measured-viewport-comparison.json) |
| SS-EST-06 | 直接切片与预估完成后切片的 785 个全局参数、对象配置、区域、变层高及正式统计相同。非法手动塔位提示后可改回合法位置。自动塔从 `(165, 241.616)` 挪至 `(165, 228.8)`，第二次原生计算成功，可预览和进入打印。定向测试覆盖耗材与喷嘴校验。 [工艺对照](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/native-timing-paired.json) · [自动塔](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r5-automatic-tower-02/result.json) |
| SS-EST-07 | 正式取消显示原生取消结果，工程恢复后可重试。非法原生工艺被拒绝，修正后可出片。智能速度档与原生工艺可切换，保存重开和 G-code 导出正常。 [取消恢复](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-cancel-and-retry-01/result.json) · [原生校验](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r4-native-invalid-manual-01/result.json) · [保存重开](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-roundtrip-03/result.json) |
| SS-EST-08 | 同机同工艺两组配对。交接后正式切片中位数 56.08 秒，无活跃试切基线 57.13 秒，满足增幅 10% 的约定。试切退出等待独立记录。 [原始样本和中位数](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/native-timing-paired.json) |
| SS-LOG-01 | 正式结果 JSON 可解析。人工支撑、变层高、智能改值、原生实际值和来源均有记录，时间耗材与正式结果一致。 [参数样本](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-manual-detail-01/result.json) |
| SS-LOG-02 | 两盘不同档位各归档一次。自动塔两次原生计算归档一份，失败和取消的打印资格保持禁用。定向测试重放原生完成回执，当前结果保持成功。 [双盘](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-dual-preview-03-中文验收/result.json) · [自动塔重试](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r5-automatic-tower-02/result.json) · [定向回执日志](../../.tmp/dev/logs/20261205-105052-988/cpp-tests.log) |
| SS-LOG-03 | 中文数据目录成功写入和读回。日志目录受限时保留已完成切片的打印资格。定向测试覆盖轮转及脱敏导出。 [中文目录](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-dual-preview-03-中文验收/result.json) · [写入失败](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/r3-small-log-error-01/result.json) |

首轮交付为本地 Windows 测试版本。全仓 AI 集成检查仍报告既有 `Plater.cpp`、`Plater.hpp` 差异预算问题，两文件当前工作区与 HEAD 一致。 [集成检查](../../.tmp/dev/evidence/smart-slicing-handoff-20261204/ai-integration-final.json)

<a id="smart-slicing-sidebar-continuity-20261205"></a>

#### 智能切片侧栏连续显示（Windows 实窗验收通过）

本项补充 `SS-EST-04` 的侧栏验收。用户要求「左侧栏不要频繁闪烁，旧数据可以保留，新的数据计算出来了直接更新显示即可」。录屏中同盘模型平移会使推荐分析失效，左栏随空参数列表隐藏并重新布局。原 11 项验收记录保留其当前范围和结果。

- 同一工程、打印盘、模型、档位及推荐来源下，模型摆放变化时保留原位显示的三档及已有参数，包括上一组时间和耗材。在既有状态行说明更新或失败。已有正式结果因摆放而过期时，其数字按上次切片结果呈现，当前打印资格由当前结果决定。
- 匹配当前输入的新推荐结果就绪时原位更新该组推荐值。精确时间与耗材按同一次试切结果一起更新，显示文字相同时复用现有控件。沿用侧栏行和列宽，普通数值变化只刷新对应值。切换工程、打印盘、模型、档位、推荐来源或预设时按该上下文展示对应值或待计算状态。
- 复用 `SlicingParameterPresentation` 持有已有显示值，`apply_slicing_snapshot()` 按当前有效结果更新对应控件。宿主仍按实时输入版本校验试切回执、正式切片与打印资格。连续移动只允许当前输入结果更新显示。失败或取消且暂无新值时保留该上下文的上次可用值。

| 验收场景 | 通过条件 |
| --- | --- |
| 同盘平移并松手，重复操作 | 三档卡片和已有参数区持续可见，行位置与滚动位置稳定。移动、等待和数据返回时整块消失、整栏闪烁的次数均为 0。 |
| 推荐和试切先后就绪 | 新推荐直接更新对应参数，时间和耗材在同一次试切结果就绪时原位更新。新旧值相同的行保持原样。 |
| 连续移动时旧试切迟到 | 仅当前输入可更新显示，旧结果不会覆盖当前值。 |
| 取消或失败后重试 | 上次可用值持续显示，原状态行给出结果，重试成功后原位更新。 |
| 换盘、换档、换推荐来源或打开另一工程 | 取当前上下文的值或待计算状态，打印资格按当前结果判定。 |
| 估算未就绪时发起正式切片 | 当前工艺可用时一次点击启动交接，后台试切回收后才启动正式切片，完成后显示当前正式统计。 |

计划复用[侧栏显示逻辑](../../src/slic3r/GUI/Redesign/RedesignSlicingDetails.hpp#L55)、[侧栏行更新](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L2644)和[现有显示定向测试](../../tests/slic3rutils/test_ui_redesign.cpp#L140)，以录屏中的场景补 Windows 实窗验证。用户确认「实施并实窗验收」。

本轮交付由工作台侧栏显示逻辑持有旧值，以当前工程、盘、模型成员、工艺、推荐来源和档位约束显示归属。当前任务的精确输入继续用于推荐回执、试切、正式切片和打印判定。首轮实窗暴露数值控件尺寸导致值列空白，恢复数值控件的尺寸更新，并以数值列像素采样复验。

2026-12-05 Windows 运行快照 `3879468ed2a4`、DLL `EA052EEADBF2`。原录屏中的马模型复制导入后，旧版与候选共用同一份 3MF。三次平移和结果回填期间，旧版采样记录参数区消失 3 次。新候选 663 次采样记录区块消失和数值列缺失皆为 0，参数和按钮位置稳定。前两次试切撤销，最后一次输入的预估及正式切片分别核对了显示、统计和任务身份。故障注入、取消、恢复重算和切换打印盘、档位、工程通过实窗。推荐来源隔离由定向测试覆盖，实窗使用本地推荐。正式切片实测在试切回收后开始，最终打印入口可用。380 项原相关回归与本轮侧栏用例合计 390 项通过。 [实窗验收](../../.tmp/dev/evidence/smart-slicing-sidebar-20261205/index.html) · [C++ 结果](../../.tmp/dev/logs/20261205-130635-792/cpp-tests.log)

侧栏连续显示、试切调度和正式切片参数日志作为同一批本地提交归档。代码提交核对使用 `ai-commit-report` 记录 `0ed007cc-dab0-4820-a75d-f2fdba33705f` 第 21 版，关联本节 Windows 实窗、390 项定向测试及匹配的运行文件收据。

<a id="mainline-bugfix-workbench-manual-retain-startup-20261125"></a>

# MAINLINE-BUGFIX-001｜手动试色保留与启动首帧（2026-11-25）

手动试色和 AI 配色共用保留开关及落位规则。减色时保留行携带目标色与源颜色映射，旧色卡按可见槽位迁移。已保留的行可以直接换色。历史重开恢复保存配色和保留状态，重置恢复默认六色 AI 配色并清除保留。

Windows 首次显示主窗时，在最终客户区同步绘制加载页与工具栏，再解除 DWM 遮挡并关闭小启动图。带文件启动在发布工作区前等待目标视口提交首帧。DWM 不可用时先提交加载页，再显示其后的工作区。

固定 Windows Release 已同步到原运行目录，237 项定向回归通过。小模型实测同色行、颜色保留上限和浮窗关闭后减色。狮子手办实测第六行随减色落到第四行，以及默认六色重置。200% 最大化与 125% 窄窗逐帧核对首帧，补验小启动图关闭、加载页最小化与恢复，以及本地文件启动。实窗使用本机 DWM，同次拖动内回拉由定向回归覆盖。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-manual-retain-startup-20261125/validation.json)

本次集成提交以已合入 PR #85 的 `d8c2bfa7f4cf09fbbb15db9c562478e3bcc9e9cb` 为基线。提交范围包括下文的模型库四页、下载与原生导入，工作台修复及色卡，以及本节的启动首帧。集成基线与原本机验收基线的代码树一致。

---

<a id="mainline-bugfix-workbench-palette-picker-20261125"></a>

# MAINLINE-BUGFIX-001｜色卡换色、六色重置与加载弹框（2026-11-25）

「手动试色」可从色块和色值打开现有单色选择器，确认后按行更新目标色和预览，沿用当前区域映射。历史仍按保存配色打开。「重置试色」作废待处理的色数请求，切回默认六色 AI 配色，并清除试色保留状态。可区分颜色不足六种时显示实际色数。

加载弹框在读取、验证和准备视口期间沿用操作开始时的源视口位置，主窗口移动和缩放时随客户区调整。历史打开和工作台导入共用这套定位。

原目录 Windows Release 构建及 53 项定向回归通过。小模型从 16 色历史配色打开，换色更新选中区域，Esc 返回原位色卡。狮子手办从 7 色重置后，六个色值及顺序与基准一致。Windows 125% 的 894×700 窄窗复测选择器、滑杆和重置。载入狮子手办时，读取阶段和准备预览阶段的弹框位置一致。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-picker-20261125/validation.json)

---

<a id="mainline-bugfix-workbench-palette-reset-20261125"></a>

# MAINLINE-BUGFIX-001｜色卡重置与 Windows 任务栏（2026-11-25）

保留开关在原点击中更新。减色时，保留色按原相对顺序落在最接近原位置的行。重置恢复首次导入或对应历史版本打开时的配色状态，包括来源、色数、色卡、保留状态、映射与三维预览。过期调色结果由现有请求校验丢弃。

Windows 主窗口在应用工作区样式后设置任务栏样式、标题和 EXE 内嵌图标组。最小化恢复时，工作台浮窗重绘按钮及实际色块。窄窗关闭历史栏后回到左侧工具。

固定 Windows Release 构建通过。色卡改动通过 625 项定向回归，窗口修正后复验 54 项相关用例。模型库网页 28 项通过。125% 的 901×747 实窗验证保留反馈、6→4 排序、初次导入与历史恢复、狮子手办恢复原色，以及恢复窗口和收起历史栏。200% 下通过原桌面验证入口重新启动，打开色卡时仍显示主窗口品牌图标。系统运行中切换比例时曾显示通用图标，重新启动后恢复。原运行目录仍被旧进程占用，桌面入口改用同一 checkout 的固定 Release 产物，沿用原工作目录和配置。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-reset-20261125/validation.json)

---

<a id="mainline-bugfix-workbench-palette-20261125"></a>

# MAINLINE-BUGFIX-001｜色卡详情与实时调色（2026-11-25）

色卡详情沿用工作台浮层样式，打开靠右，从标题区域移动。窗口打开时可继续操作左侧色数滑杆。鼠标拖动中回显目标色数，调色计算保留最新输入，松手提交最终色数。计算结果核对模型与配色来源后，同时刷新试色和详情。

手动试色在同一次拖动中根据起始配色恢复对应颜色。保留和重置会使旧计算失效。切换模型、离开工作台或开始检查修复时收起详情。

固定 Windows Release 编译和 622 项定向回归通过。使用原配置核对小模型和 97.9 万面「狮子手办」，两者均记录到松手前应用配色。125% 的 891×699 窄窗验证标题拖动、长列表滚动、步进、保留、重置及完成或 Esc 关闭。历史切换会在保留过渡画面前关闭色卡。原运行目录仍有旧进程，本轮从固定 Release 产物启动实窗。验收后恢复了 200% 缩放。[实窗与构建记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-live-20261125/validation.json)

---

<a id="mainline-bugfix-model-library-20261124"></a>

# MAINLINE-BUGFIX-001｜模型库四页与下载交接（2026-11-24）

`task/mainline-bugfix` 从 `e098a95028` 续接。按 Figma 的选中页签接入公共分类及个人活动，完成模型详情和相似推荐。列表筛选与卡片同区滚动，保留可见卡片位置。宽窗右栏滚动时保留三维视角，窄窗详情上下排列。

已下载文件按模型、版本、文件及摘要恢复操作。下载按钮显示「已下载」并禁用，版本及附件从「版本与文件」选择。缺失原件可在详情重新下载。GLB/OBJ 走工作台和已有检查流程。3MF、STL、STEP/STP 的模型库入口采用默认几何导入选项，在页内显示可取消的读取进度。

固定目录 Windows Release 已采用原配置启动。网页 27 项、原生 148 项通过，原生另有 1 项符号链接用例因环境跳过。实窗验证约 1445×860、906×695 和 785×695，覆盖列表滚动与追加、右栏滚动、画布缩放、版本隔离、3MF 直达切片、STL 首次下载和缺失恢复。GLB 已从详情进入工作台并通过模型检查。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/model-library-20261124/validation.json)

读取中的实窗取消以及真实换号、上传、发表评论和关注写入待补验。两份实窗 3MF 样本均已进入切片准备，较大样本的文件读取约 1.2 秒。当前配置缺少已确认的测试账号。页内取消与登录代次隔离已有自动回归覆盖。

下载进度改为右侧详情卡片内显示。已写入量与所选文件清单大小保留一位小数，校验、登记和结果留在当前详情。收到文件数据即重置计时，连续 20 秒没有数据时报告传输中断。同账号续期保留详情和预览，被中断的传输使用新凭证复核并重试一次，本地登记继续等待扫描。

原固定目录与配置的 Windows 实窗完成 24.6 MB GLB 下载、窄窗对照、工作台打开、版本切换和 STL 缺失重下。网页 28 项和原生 183 项通过，另有 1 项环境跳过。

后台续期实窗使用 50.6 MB OBJ。第一次传输持续写入约 95 秒，右栏显示 `22.4MB/50.6MB` 时续期。客户端自动重传一次，保留详情、已选预览图和推荐区，并在原处显示 `50.6MB/50.6MB` 与「下载完成」。原件摘要与登记一致。关闭并重开后仍显示「已下载」，工作台和导入入口可用。「牧濑 命运探知魔眼」V1 的对照保留了版本、右栏滚动位置和三维视角。GLB 和 OBJ 样本都已显示在工作台，后续模型检查报错。[下载反馈验收](D:/TEST/artifacts/mainline-bugfix/evidence/model-library-download-feedback-20261124/validation.json)

Windows 125% 下复核两列列表的滚动与返回位置、窄窗推荐末项、三维缩放及操作入口，测试后恢复原 200%。「多彩小猫」和 15.3 MB 的「模型2」从详情进入切片准备，盘面显示模型。较大样本也经后台续期自动重传并登记。[实窗验收](D:/TEST/artifacts/mainline-bugfix/evidence/model-library-download-feedback-20261124/validation.json)

工作台安全修复将候选 OBJ 和外观伴随文件写到模型根目录下的 `downloads`。以「狮子手办」为例，临时文件完整路径从 280 缩到 167 个字符。原配置实窗修复、复检、自动登记和历史重开均通过，原始 GLB、修复版本与外观载体的摘要分别与各自登记一致。定向原生回归 260 项通过，1 项因环境跳过。原运行文件仍被退出挂起的旧进程占用，实窗由固定 Release 构建产物启动并使用原工作目录和配置。本轮验收到工作台历史重开为止。[修复验收](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-path-20261124/validation.json)

后续将修复暂存移至应用现有的用户临时目录，普通和带颜色修复共用短文件名和原子发布。浮层及状态栏在修复阶段显示「高级修复进行中」。Windows 定向回归 345 项通过，含超过 260 字符的中文路径、GLB 和 OBJ、同卷和跨卷、取消、保存失败、重试及历史重开。

采用原下载 GLB 的同摘要本地副本触发「狮子手办」实窗修复，`m.obj.partial` 路径实测 82 字符。新修复版本保存并从历史重开，原历史也重开显示「检查通过」。原件、修复版与外观载体的摘要均吻合。新版实窗使用固定 Release 构建产物、原工作目录及原配置。原运行目录的程序文件仍由旧进程占用。[实窗与回归记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-short-staging-20261124/validation.json)

后续在原运行目录同步已验收的 Release。退出挂起的旧 DLL 移到备份位置，原 EXE 的摘要与构建一致。运行文件清单、Python 环境和启动检查通过，新进程使用原配置，从历史重开本轮修复版并显示「检查通过」。[原目录启动记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-short-staging-20261124/validation.json)

检查修复详情复用「色卡详情」和「模型信息」的浮层样式。顶部、侧栏和详情共用简短状态，失败或取消时提示下一步。已提交的新版本显示修复前后面数，历史凭证显示当前面数。实窗复核「狮子手办」修复保存、历史重开、取消和失败，并确认 125% 窄窗可定位和关闭。最终 Release 通过 274 项原生回归和 28 项网页回归。旧进程仍触发运行目录更新检查，实窗使用固定 Release 产物及原工作目录和配置。[实窗和回归记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-details-20261124/validation.json)

模型库公开列表复测耗时 0.68–1.99 秒，基础详情 0.25–0.38 秒，两张 WebP 封面各 0.75 秒，一张 2.38 MB PNG 封面 15.54 秒。「狮子手办」实窗详情在 3.3 秒时仍在加载，到 5.1 秒已显示。客户端逐张请求封面，并在展示详情前串行等待浏览记录和互动统计。样本均返回 HTTP 200，线上网关的实际配置和日志待核对。[接口实测](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-details-20261124/model-library-http.json) · [实窗耗时](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-details-20261124/model-library-window-timings.json)

「检查修复详情」在结果和面数下展示精简拓扑明细。异常按发现项显示计数，另列连通组件和自交状态。手动检查结束保留一句结论与「查看详情」入口。修复保存后展示新版本的复检结果，历史重开读取对应检查凭证。详情和问题面定位共同核对当前预览摘要。

Windows Release 与 82 项定向回归通过。实窗验证重复面立方体从 13 面修复为 12 面并从历史重开。125% 缩放的 901×700 实窗显示多项异常与自交检测未完成，定位高亮和关闭均可用。最终 Release 从原配置重开「狮子手办」，手动重检和详情结果一致。系统缩放已恢复为 200%。[拓扑验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-topology-details-20261124/validation.json)

---

<a id="mainline-bugfix-workbench-round-base-20261124"></a>

# MAINLINE-BUGFIX-001｜工作台底座和模型信息（2026-11-24）

`task/mainline-bugfix` 从 `16b3108ad5` 续接。工作台预览与原生导入共用圆底座布局，保留主体几何和配色。3 mm 底座与主体搭接 0.2 mm，薄于 0.4 mm 时搭接主体高度的一半。组合范围用于取景、模型信息与打印空间校验。

「模型信息」按三列展示 X、Y 和高度，另显示主体三角面数。底部使用「关闭」，也可按 Esc。耗材列表紧接按钮。禁用原因通过悬停查看，主动操作失败的原因显示在顶部，重试后清除。

固定 Windows Release 与 304 项定向回归通过。实窗确认 40 mm 样本加底座后组合尺寸为 44.0 × 44.0 × 42.8 mm，0.2 mm 薄样本组合高度为 3.1 mm。带底座与无底座的 3MF 主体顶点和面级配色一致。实窗覆盖 192 DPI 和进程兼容模式提供的 96 DPI，故障测试确认提示在顶部且重试可恢复。桌面「Honor Forge 正式修复验证」已用原配置启动本版。 [验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-round-base-20261124/validation.json)

本地提交 `e098a95028` 已推送至 `task/mainline-bugfix`。PR #85 以集成分支 `918c137399` 为基线，中文说明覆盖本次底座及模型信息、历史色卡与缩略图、工作台与切片视角、19 项 Nightly 回补和前景分割依赖下载。GitHub 确认可合并，已运行的远端检查均通过，原生切片在当前提交补测 602 项通过。团队候选构建处于停用状态，等待非作者复核。 [PR #85](https://github.com/arsenaltj/OrcaSlicer/pull/85) · [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/remote-pr-20261124/validation.json)

---

<a id="mainline-bugfix-integration-20261123"></a>

# MAINLINE-BUGFIX-001｜同步团队切片工作台（2026-11-23）

`task/mainline-bugfix` 先以 `d3ef60b5a8` 保存历史色卡、缩略图、加载与导航改动，再以 `16b3108ad5` 合入集成主线 `918c1373996aac8bc05c793c198eaa530c096b00`。两份进度文档的冲突合并了双方记录。

固定目录 Windows Release 与 431 项定向回归通过，覆盖工作台、原生工艺、智能试切、擦料塔和 3MF。用此前的验收配置完成综合最优正式切片、前视和右视、工程保存及重开重切，切完后「去打印」可用。命令行重新导入切片工程并导出，产物均为 114 层。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/integration-918c137399-20261123/validation.json)

2026-11-24 更新原桌面「Honor Forge 正式修复验证」入口。旧窗口占用固定运行目录时，快捷方式指向已验证的合并版运行目录，启动参数继续使用原配置目录。保存并退出旧窗口后可通过该入口启动。 [入口核验](D:/TEST/artifacts/mainline-bugfix/evidence/integration-918c137399-20261123/validation.json)

---

# MAINLINE-BUGFIX-001｜工作台首帧导航（2026-11-23）

工作台模型按正面打开。沿轴观察时，导航将深度轴以点或叉标在角点外侧。底栏右侧由布局留出空间，导航与底栏底边对齐。视口缩窄且导航会碰到工具条时，导航移入模型视口右下角。

在原版窗口切换历史模型时，底栏重绘把导航截断在工具条上沿。Windows Release 增量构建和 12 项定向回归通过。用同一桌面入口和原配置打开两个历史人像，核对首次显示、来回切换和重开时完整的前视立方体与三轴，并验证导航点击和「正面视图」。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-navigator-first-frame-20261123/validation.json)

---

# MAINLINE-BUGFIX-001｜历史色卡、缩略图和工作台加载（2026-11-23）

历史版本恢复已保存的色卡类型、实际色数、顺序和保留状态。旧记录优先恢复耗材映射前的有效色卡，仅保存色值时使用手动试色，缺少色卡时展示模型原色。新生成模型首次交接沿用贴图减色，默认目标 6 色。在 AI 配色详情切换「保留」只更新当前行。重新推荐后优先占原位，减色时移出的保留色按原顺序填空。

缩略图短索引兼容旧索引和经过内容校验的 PNG。无可用图片时，在首帧可见后捕获并更新对应卡片。同版本重开和往返切换按已有内存预算复用验证过的几何、贴图和 GPU 资源。工作台继续复核模型、外观依赖、历史记录和检查凭证。逐批纹理日志改为按需诊断。

- 固定 Windows Release 构建和安装检查通过，定向原生回归 268 项通过、1 项环境跳过。两批验证使用同一入口和原配置，文件变更场景在临时样本目录进行。原基线 24 个模型文件的 SHA-256 一致。 [构建、日志和原件核对](D:/TEST/artifacts/mainline-bugfix/evidence/history-palette-preview-20261123/validation.json)
- 历史栏 22 个原有可见版本均记录了从点击到首帧与配色可操作的耗时。另两项是已删除任务的下载副本。首帧约 1.2–20.1 秒，中位数约 4.0 秒。6 个需要安全修复的版本约 3.3–4.2 秒显示首帧，约 56.0–67.3 秒可操作配色。原有安全修复流程合计保存 7 个派生历史版本。 [逐版本耗时](D:/TEST/artifacts/mainline-bugfix/evidence/history-palette-preview-20261123/逐版本实窗耗时.csv)
- 66.9 MB 版本的首帧从首次 10.9 秒缩短到同版本重开 2.0–2.1 秒，三次均命中。小模型往返三次切回均命中，首帧从 1.44 秒缩短到 1.03–1.18 秒。大型样本有一次切回缓存未命中，首帧 10.2 秒。
- 最终构建增加按需计时，单独记录贴图采样、渲染网格准备和上传驱动调用。贴图样本首次约 8.23 秒显示首帧，其中外观快照约 3.29 秒，贴图采样约 0.33 秒，上传驱动调用约 0.19 秒。三次重开 1.74–2.43 秒，均跳过解码与上传。
- 实窗核对手动 1 色、历史 AI 6 色、已保留第五色重新推荐仍在原位、取消保留、荣耀套装详情显隐、牧濑预览、缺图补建及取消与文件变更回滚。新生成首次交接由原生路径和回归覆盖，实窗使用既有资产及本地样本。

当前修改保留在 `task/mainline-bugfix` 工作树，桌面「Honor Forge 正式修复验证」入口指向本轮构建。

---

# MAINLINE-BUGFIX-001｜按打印盘拉手校正切片视角（2026-11-23）

本轮根据 Windows 实窗反馈，以荣耀打印盘拉手所在的 −Y 边定义切片正面。切片准备从拉手一侧上方 30° 取景，取景范围包含当前盘、模型和擦拭塔。前视、右视、导航立方体和快捷键沿用原生切片方向。同一工程进入切片预览时沿用当前相机朝向。

工作台使用 +X 为模型正面。新模型通过「去切片」交接时，原生放置阶段将新实例绕 Z 轴旋转 −90°，使模型正面朝向拉手。常规模型库直导沿用原生文件导入姿态，已有 3MF 沿用保存的工程摆放。

- 固定目录 Windows Release 定向原生回归 33 项通过，覆盖新实例方向、放置、导航和预览。运行产物、工程姿态与实窗证据集中记录在 [本轮验收](D:/TEST/artifacts/mainline-bugfix/evidence/slice-front-palette-20261123/validation.json)。
- 已复现 AI 配色详情初始显示设备槽颜色、缺少「保留」开关。按用户决定另轮确认单色模型和贴图采集、六色减色、映射的逻辑后处理。

---

# MAINLINE-BUGFIX-001｜工作台入口与默认正视（2026-11-23）

本轮按已批准的「精简工作台并默认正视模型」方案实施。普通工作台页头去除返回图像设计、返回 AI 创作和 3D 美颜工作台入口，左侧「AI创作」沿用原页面恢复流程。旧成果页的入口名称为「进入工作台」，3D 美颜编辑与草稿自动恢复暂时冻结，旧源码、草稿和历史版本保留。

工作台预览以 `+X` 为前、`+Y` 为右、`+Z` 为上的约定显示正面。首次加载、正面按钮和导航立方体共用相同基准，朝向只作用于预览层。普通切页返回、同一模型恢复和失败回滚保留原视角，模型切换清除只读问题面高亮。

- Windows Release 在固定目录增量构建完成，原生 198 项通过、1 项环境跳过。新增相机方向回归覆盖普通尺寸和薄模型。
- 实窗使用固定入口和隔离验证数据，完成非对称 OBJ 首帧正面、右视图、手动旋转后切页返回、资产切换、历史美颜版本普通查看、去切片和问题面只读高亮。问题面高亮通过手动重跑检查后核对，切换模型后已清除。
- 实窗截图、两个 OBJ 输入和运行日志保存在 [workbench-front-20261123](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-front-20261123)。源文件未改动，当前构建和运行目录沿用既有固定位置。

跨屏 DPI 和真实加载失败回滚保留为后续实窗补验项。本轮不修改虚拟打印机、G-code、切片工程、实体设备或用户模型。

---

# MAINLINE-BUGFIX-001｜虚拟打印机「上传并打印」回归（2026-11-22）

- 默认 Windows Release 在固定构建目录使用经 SHA-256 校验的 ONNX Runtime 1.20.1 和 U2NetP 资源完成构建。隔离实窗使用基于 `f9d52e76ba` 和 19 项 Nightly 回补的运行产物，EXE、应用 DLL、ONNX Runtime DLL 和模型的哈希均复核一致。 [运行产物](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-validation-20261122/default-runtime-validation.json)
- 在 Windows 实窗载入并切片 `nightly-1122-default-print.3mf`，通过原有「上传并打印」入口向回环虚拟打印机 0.2.2 提交。设备收到 310,205 字节的 G-code 并启动一次打印，约 37 秒后回报 100% 完成。客户端收到 `FINISH`，设备历史新增一条同名完成记录。 [客户端日志](D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix/.tmp/dev/validation/nightly-validation-20261122-default-data/log/debug_Sun_Nov_22_22_52_56_38500.log.0:52752) · [设备回执](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-validation-20261122/default-virtual-print-result.json) · [设备轨迹](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-validation-20261122/default-virtual-print-trace.ndjson)
- 本轮按用户指定以虚拟打印机回归验收。此前的隔离实窗启动拒绝已有本次成功运行记录。ONNX Runtime 空缓存下载已通过，U2NetP 已从原始发布地址分段下载并核对固定 SHA-256。使用最新续传代码的空缓存流程仍待验证。 [下载记录](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-validation-20261122/dependencies/u2netp-remote-receipt.json)

---

# MAINLINE-BUGFIX-001｜官方 Nightly 定向回补（2026-11-20）

- 本地 task/mainline-bugfix 从 f9d52e76ba 按官方 0c62aa085e 回补已批准的 19 项。 耗材映射沿用既有切片错误流程，输入失效时作废旧 G-code。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-backport-20261120/validation.json)
- Windows Release 定向构建、766 项原生回归、8 项 CLI、21 项模型库网页测试与 AI 集成检查均通过。 隔离运行文件身份已核验。两个正常输入各有 10,861 条非风扇 G-code 指令逐条一致，实际差异来自冷却风扇指令。界面资源、翻译、导航与布局通过源码对照。[G-code 对照](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-backport-20261120/gcode-comparison.json)
- 固定版 ONNX Runtime 下载超时。自动审批以 blocked by policy 拒绝隔离 GUI 启动，实窗对照待验。 定向构建关闭了原生前景分割，实物打印待验。改动在本地工作树，两份原有未提交文档内容逐字节保全。

---

# MAINLINE-BUGFIX-001｜同步团队主线（2026-11-20）

`task/mainline-bugfix` 从 `685449a3d2` 快进到 `origin/codex/team/integration` 的 `c50da0ef6e0148169ec65bc65c69a49b2f3166a5`。

- 主计划和短状态合并保留两边的进度记录。本地桌面账号、模型库和打印改动恢复到工作树，原始备份为 `757db23767fa4ae7a7d588a4e5d803aceaed700f`。
- Git 差异、架构检查和网页 20 项通过。Windows Release 编译与原生回归采用关闭原生前景分割的配置，208 项通过、1 项跳过。[原生回归日志](D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix/.tmp/dev/logs/20261120-133810-672/cpp-tests.log#L422)
- 固定版本的 ONNX Runtime 下载地址返回 404，构建开关已恢复默认值。默认 Windows 构建等待该依赖可用。桌面账号的真实授权和线上接口验收接续本地记录。[Windows 构建日志](D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix/.tmp/dev/logs/20261120-125318-302/result.json)

## 桌面账号头像

`task/mainline-bugfix` 通过平台资料确认账号头像。账户页、侧栏与本地或账号自有卡片共享头像。编辑保存后回读资料，回读失败可单独重试。

- Windows 固定目录 Run `20261120-144342-203` 完成增量构建及运行时检查。通过「Honor Forge 正式修复验证」入口和原配置，使用获准账号实测保存头像，账户页、侧栏、本地资产和自有云作品同步更新。已下载的他人公共模型仍显示作者头像。
- 网页 21 项和原生账号、头像与模型库回归 66 项通过。原生覆盖首次读取失败、保存失败、回读失败后的只读重试，以及退出和换号隔离。[原生回归日志](../../.tmp/dev/logs/20261120-150819-239/cpp-tests.log#L136)
- 在旧目录放置原头像对照，重启后仍显示后端测试头像。通过编辑弹窗恢复原头像，经后端回读比对 96×96 像素一致，已将临时对照图移出原配置。
- 实窗退出后账户页、侧栏和本地资产均回到访客头像。荣耀授权在客户端内加载，本次未收到扫码登录回执，窗口已回到登录入口。完整重登及切换到第二账号待补验。

## 本地提交与远端审查

- 本地提交 `207d768982` 和 `f9d52e76ba` 均已推送，源分支 `task/mainline-bugfix`。相对集成基线 `c50da0ef6e` 变更 69 个文件。相对远端源分支上一版 `685449a3d2` 同步了 41 个集成线提交，并追加两项桌面改动。源码、测试与维护文档参见 [PR #83 中文变更说明](https://github.com/arsenaltj/OrcaSlicer/pull/83)。
- Windows Release 定向原生回归两组 261 项和 18 项通过，构建记录分别为 `20261120-154757-909` 和 `20261120-155039-665`。网页 21 项、AI 集成校验、架构映射、差异检查和 PR 文档声明通过。FFmpeg 构建脚本已修复初次 ShellCheck 报告的 `SC2155`，远端复跑通过。
- 当时 PR 等待集成检查与非作者评审，后于 `516f19bc9e` 合入团队主线。线上重登和真实换号及其他设备验收仍按原记录执行。

---

<a id="wipe-tower-bounds-20261119"></a>

# MAINLINE-BUGFIX-001：V1.0.4 擦料塔预览与实际切片占地不一致（原因分析完成，未实施修复）

当前焦点：`wipe-tower-bounds-20261119`，承接 Windows V1.0.4 安装后测试反馈；本会话单代理，当前工作区 `codex/team/integration`／`8f1b7bbf98df0641f37cd18a8a1088b7725da5b4`。用户本轮仅要求分析截图与导出日志中的越界提示，未授权修复；修改范围仅为本主计划与短状态，不修改产品代码、用户配置或工程。

已确认的证据与归因边界：

1. 日志包 `C:/Users/mooreb/Downloads/HonorForge_Logs_20261119_175708/manifest.json` 标记应用 `1.0.4 (engine 02.08.01.55)`。主日志 `logs/debug_Thu_Nov_19_17_37_03_17044.log.0` 第 14028、15802 行，分别于 2026-11-19 17:45:18、17:45:44 报告实际塔底占地 `[160.636,228.601]-[193.364,285.5]`，可打印范围 `[0,0]-[300,270]`；Y 方向实际超过 15.5 mm。正式切片被引擎异常终止，不是仅有通知显示错误。
2. `SmartSlicingFeatureHost.cpp:1507` 把推荐参数写入当前盘，随后在 1517～1518 重新计算并同步塔位置；正式切片入口 2265～2278 确认消费这一流程。但 `PartPlate.cpp:6291` 的自动摆放与 `GLCanvas3D.cpp:4366` 的预览取全局完整配置，未叠加当前盘配置。`PartPlate.cpp:3907` 的估算器只从传入配置与对象覆盖求层高，不会替调用方合并盘级参数。日志 4718 行保留全局 `0.20mm Standard @Honor Forge`，12543 行正式切片为 `layer_thickness 0.12`，与截图质量优先 0.12 mm 一致；这是已确认的配置衔接缺口，可使预览／摆放低估实际所需占地。
3. 预估深度受层高、排料量及塔类型影响，底部还包含扩边／结构偏移。`Print.cpp:5815` 在塔实际生成后用完整底部多边形校验并抛出本次提示；`GLCanvas3D.cpp:4422` 在 `psWipeTower` 尚未完成时仍画估计塔，解释失败后看起来仍在盘内的显示差异。不能将 15.5 mm 全部定量归因于层高或单独归因于扩边。
4. 关键原生／摆放／预览文件 `WipeTowerEstimate.cpp`、`Print.cpp`、`PartPlate.cpp`、`GLCanvas3D.cpp` 的当前 Git blob 与安装包基线 `dc76651724` 相同。日志包不含故障工程 3MF，日志引用的自动备份目录已不存在；本轮未做同工程实窗复现，不宣称唯一触发条件或修复验收通过。

状态所有者与建议修复方向（建议，未实施）：原生 `Print` 保持实际几何及最终边界判断所有者，`PartPlate` 维护盘级配置与塔位置，智能切片入口负责应用方案，`GLCanvas3D` 负责展示。沿既有接缝统一有效配置（全局＋当前盘，保留对象覆盖和耗材映射）供预览、自动摆放与切片使用，并检查预估与生成后完整底部占地之间的剩余偏差及失败显示；保留真实越界检查，不通过移除报错放行。依赖方向不变，不引入第二套切片状态。

后续最小验证范围（未执行）：质量 0.12／综合 0.20／速度 0.26 切换，全局与盘级层高不同，带扩边／结构偏移的实际塔底，多盘各自配置，正式应用前后塔位置及失败后显示一致性。需要原故障 3MF 才能对同一工程完成精确复现与修复验收；本轮日志和静态源码分析不替代该验证。

返回点／计划变更：仅追加本安装后问题的分析，不扩大为修复实施。此前 Windows 包／提交／PR记录、原 62/64 结算及模型信息面板待评审均保留，不推断其远端最新状态。本轮只做日志、源码、版本身份与两份进度文档内容／引用／diff 核对，无构建、自动测试、GUI、实物打印或供应商调用，原生成预算不变；不提交、推送或打包。

---

<a id="smartslice-followup-20261119"></a>

## 智能切片三档复查与本地优化建议（2026-11-19）

本节续接 `MAINLINE-BUGFIX-001` 的擦料塔反馈。当前检视 `codex/team/integration`／`8f1b7bbf98`，本会话单代理。用户补充样本为 3D 历史列表第一项，并要求阅读当前实现、分析算法方案。本轮完成源码与已有日志复核，方案待后续实施。记录范围为本节和短状态。

### 本次操作与现行逻辑

- 2026-11-19 主日志中综合、速度、质量的试切分别用时约 15.0、12.5、23.7 秒，均为 `Ready`（5248～6345、9342～10284、10503～12107 行）。质量档正式切片于 12543 行使用 0.12 mm，14028 行实际塔底越界，正式失败后 15802 行同样越界。选中目标与正式层高一致。质量试切使用捕获时的模型副本，正式应用则重新计算并写塔坐标。原工程缺失，正式前后的具体塔坐标有待同工程复验。
- 三卡主要走 `analyze_workbench` 的轻量规则。`SmartSlicingEngine.cpp:274` 的喷嘴比率分别为 0.50／0.65／0.30，绝对起点为 0.20／0.24／0.12 mm。按两者取较大值后限幅，0.4 mm 喷嘴通常为 0.20／0.26／0.12 mm。同一设备参数下，换模型会改变风险和启用支撑等判断，层高仍来自同一组档位。试切为现有候选计算原生时间和耗材，三卡默认不走旧候选搜索与评分流程（`SmartSlicingFeatureHost.cpp:2103`）。

### 发现与处理方向

| 发现 | 可复核影响及拟处理方式 |
| --- | --- |
| 试切与正式应用输入不一致 | `OrcaSmartSlicingAdapter.cpp:313` 捕获当前塔位置。正式应用 `SmartSlicingFeatureHost.cpp:1517` 无条件重置塔位置，`PartPlate.cpp:6254` 从机器默认坐标起算，手动位置在合法时也可能被覆盖。多喷嘴正式切片还通过 `Plater.cpp:11724` 注入当前盘的耗材和喷嘴容积映射，试切采集用默认 `full_config()`。统一候选的有效配置、映射、位姿与塔位置，合法时保留当前位置。 |
| 失败状态与开始资格脱节 | `SmartSlicingFeatureHost.cpp:1886` 对轻量方案的开始资格不检查试切失败类别，`drain_exact_estimate` 在 878 行附近只传出诊断码。正式路径先提交盘参数及塔位置，再启动原生切片，启动拒绝或异步失败走结果更新，未自动回滚已写配置（2265、2278、2034 行附近）。建议确定性校验失败只阻止该方案，说明原生失败原因。超时或主动取消按可重试处理。失败时恢复本次事务写入的状态，或明确显示已应用且可撤销。 |
| 悬垂风险方向反了 | `SmartSlicingEngine.cpp:121` 计算相对向下方向的夹角 `acos(-normal.z)`，却按大于阈值累计。离开底板的水平向下表面为 0°，被漏计。近直立但向下的面接近 90°，被计入高风险。引擎支撑参数定义在 `PrintConfig.cpp:7656`，低于坡度阈值才覆盖更多悬垂。开启支撑后，速度档阈值 60°相对质量档 45°还可能增加覆盖。后续采用原生可验证的悬垂、底板接触、桥接锚点和支撑结果。 |
| 喷嘴层高限制读错类型 | `SmartSlicingFeatureHost.cpp:198` 按单值读取 `min_layer_height`／`max_layer_height`，`PrintConfig.cpp:5629` 和 5725 定义为浮点数组，类型不符会留在 0.05～0.28 mm 的算法默认值。应按参与打印的模型及支撑喷嘴读取有效限制，复用 `Slicing.cpp:131` 一带的原生约束。 |
| 变层高和参数详情与引擎有效值有偏差 | `SmartSlicingEngine.cpp:279` 质量档在近水平朝上面面积比例超过 10% 时提出开启，其数值甚至会因平顶而触发。`PrintConfig.cpp:4071` 的布尔选项未注册，`SmartSliceApplier.cpp:130` 也未构造逐高度曲线。详情取推荐布尔值与层高（`RedesignSlicingDetails.hpp:136`），引擎则可能实际按对象层高覆盖或 3MF 中已有曲线走（`PrintObject.cpp:4321`、4642）。质量分是几何与参数启发式，细三角边也被当作薄壁。后续显示已生效的对象配置和曲线，区分几何风险与实物质量。 |
| 多材料耗材克重错用第一槽密度 | `OrcaTrialSliceExecutor.cpp:663` 和 `RedesignModelWorkflow.cpp:286` 把总挤出体积乘第一槽密度。不同密度混打时会有偏差。`GCodeProcessor.cpp:1193` 已有使用实际耗材 ID 对应密度逐项求和的实现。方案比较应沿这套口径核算总耗材，单列支撑、清洗、塔及换料次数并检查分类是否重叠。 |

### 建议实施顺序

1. **先保证试切与正式结果可复现。** 由 Orca 原生层解析全局、当前打印盘、实际耗材与喷嘴映射、对象覆盖、模型位姿、层高曲线和塔位置。SmartSlice 只生成并比较候选。选中方案的有效输入与试切一致时沿同一配置进入正式切片。输入改变时使原试切证据失效。整套参数／塔位置在一个可撤销动作里提交，保留原生边界校验。先验证历史首个肖像的三档切换、失败恢复及多盘配置。
2. **在原摆放上做受限的层高和支撑对比。** 保留现有工艺作基线。从原生喷嘴允许范围、模型尺寸、沿 Z 的坡度与局部曲面细节筛选少量恒定层高。复用 `Slicing.cpp:319` 的原生自适应算法和对象 `layer_height_profile`，在台阶误差下降或能达到相同质量且节省时间时采用变层高。实际变层高与 Organic 树状支撑（含默认 Organic）有原生校验限制，带塔多对象可能要求共同高度区间层界对齐。第一阶段遇到无法满足这些条件的组合，保留合法恒定层高和原提示原因。原生支撑可试无支撑、普通、树状及仅从底板生成，依据桥接、悬空、可达性和接触面筛除不安全组合。
3. **把旋转做成可预览的备选。** 复用 `Orient.cpp:135` 的候选方向与底面接触、悬垂成本，结合现有候选输入与原生试切。`CandidateSearchPipeline` 和 `OrcaTrialSliceExecutor` 已有有限候选和位姿执行接缝。`OrcaCandidateSearchAdapter.cpp:166` 当前加入原位姿并消费外部已验证方向，三卡未接入可用的方向生产者。建议默认保留当前姿态，候选先考虑小倾角或稳定底面，同时检查底板接触、模型高度、边界、碰撞、支撑可拆、关键表面和层间强度。手工支撑、锁盘、已编辑层高、重要表面和用户摆放显式保留。肖像默认重视正脸与可见面，角度变化由用户比较后应用。
4. **把三个目标落到候选结果。** 综合档在质量和稳定性达标后取总耗材和时间的平衡，速度档在守住结构和表面底线后取原生估计最短，质量档优先控制台阶、支撑接触与尺寸风险。允许两档选到同一个候选。以当前姿态为基线先便宜筛选，少量候选才跑完整试切，各卡共享同一结果，并记录时间／内存上限与取消代次。若支撑减少但清洗、擦料塔或换色增加，比较总克重和总时间。耗材和时间以原生试切为证据，表面实际观感和强度须实物验证。

验证建议覆盖平面件、曲面手办、悬空水平面、可桥接件和厚壁高密网格。加上多色肖像原姿态与备选姿态、混合密度、非默认喷嘴上下限、手动层高或支撑、擦料塔越界和过期结果。用同配置记录层高分布、总克重及支撑／换料分项、时间、支撑接触和候选选择原因，回到实际项目核对正式应用与撤销。当前均为待执行验证。

制定方案可用现有本地算法和样本。逐项复现用户这一次的打印配置、耗材映射、擦料塔和摆放需要当时的工作台 3MF。保护正脸和人工设置、角度需显式确认是本轮推荐默认值。后续只有在产品希望改变这些优先级或者授权自动改姿态时才需另行决定。本轮沿用原交付与其它事项的返回点，进度为源码分析与待实施方案。

### 实施准备与建议默认规则

现有问题均有可实施的修改路径。先统一试切与正式切片的输入，修复喷嘴限制读取、悬垂判断、失败处理和多材料统计，再按模型选择层高与支撑，最后增加可预览的朝向备选。建议确定性试切失败时提示该方案的具体原因，正式失败时恢复本次应用的参数和塔位，保留正常撤销路径。

优化时以可打印性、结构稳定性和表面质量为约束，用原生试切的时间和总耗材比较方案。建议保留用户姿态、手工支撑和层高设置，旋转由用户预览后应用。当前暂无需要用户确认的需求取舍。这些规则是实施建议，状态为待实施。原始 3MF 用于同工程复验，通用回归可使用现有样本。自动开启变层高的收益阈值和耗材改善幅度由后续样本对照确定。

---

<a id="smartslice-implementation-acceptance-20261119"></a>

## V1.0.4 智能切片开发实施方案与验收用例（待审批）

本稿续接 `MAINLINE-BUGFIX-001` 的擦料塔问题和三档复查。方案依据为 Windows V1.0.4 现场日志、当前 `codex/team/integration` 的 `8f1b7bbf98df` 源码和已有测试接缝。2026-11-19 现场质量档试切成功，正式切片使用 0.12 mm 后，实际塔底越过 Y 边界 15.5 mm。原故障工作台 3MF 用于还原现场配置，现有模型副本和确定性夹具用于开发及通用回归。本稿及下列 **36 项核心用例均待审批和执行**。

### 一、审批范围与默认行为

| 顺序 | 开发范围 | 阶段验收 |
| --- | --- | --- |
| 第一阶段 | 统一打印盘有效输入，修正擦料塔占地、摆放和预览，贯通试切资格、错误提示、正式事务和撤销。 | SS-01～SS-12。先用确定性多色盘复验“综合 → 速度 → 质量 → 开始切片”。有现场原工程时补做同工程验收。 |
| 第二阶段 | 修正悬垂度量、实际喷嘴层高上下限、手工覆盖显示、多材料用量和建议与实际值的差异。 | SS-13～SS-20。先校准供候选决策使用的几何、耗材和有效参数。 |
| 第三阶段 | 在原姿态下按模型选择固定层高、按需启用变层高、比较支撑。使用真实试切指标为三档选择候选。 | SS-21～SS-28、SS-34～SS-36 中对应部分。 |
| 第四阶段 | 利用原生自动朝向给出可预览的备选姿态，校验支撑、接触面、稳定性和总耗材，支持有确认的原子应用。 | SS-29～SS-33、SS-34～SS-36 全部适用部分，连同前三阶段受影响用例回归。 |

工作台保留综合最优、速度优先、质量优先三个目标。默认以当前姿态和有效工艺为比较基线，优先保护人工摆放、手工层高、手工支撑、重要表面和模型配色。有收益的候选通过原生校验才参与推荐。姿态备选由用户预览并选中后应用。三档可选中同一候选，参数详情说明采用理由。综合档权衡耗材、时间、外观和稳定性，速度档在质量和结构底线内取最短用时，质量档优先控制外观、尺寸与可见面支撑接触。

### 二、架构、状态归属与代码范围

```mermaid
flowchart LR
    P["Plater 与当前打印盘"] --> I["Orca 适配层解析有效输入"]
    I --> C["SmartSlice 筛选候选与排序"]
    C --> T["Orca 在副本上试切"]
    T --> V["工作台展示有效参数和试切结果"]
    V --> A["确认当前方案并提交可撤销事务"]
    A --> S["Orca 正式切片校验并刷新预览"]
```

| 归属 | 拟改接缝及职责 |
| --- | --- |
| 原生工程与配置 | `Plater.cpp`、`BackgroundSlicingProcess.cpp`、`PartPlate.cpp`／`.hpp` 形成统一的当前盘配置解析和塔位提交入口。原生工程持有对象、配置、正切结果状态和撤销历史。 |
| 塔底几何与校验 | `WipeTowerEstimate.cpp`／`.hpp` 提供预估轮廓和位置搜索。`Print.cpp` 提供真实生成的塔底与可打印区校验，必要时补充可传给试切的结构化失败信息。`GLCanvas3D.cpp` 显示与当前盘及候选匹配的轮廓。 |
| 推荐策略 | `SmartSlicingEngine.cpp`、现有 `ModelFeatureSnapshot`、`CandidateSearchPipeline` 和 `CandidateSelection` 接缝承载几何度量、候选集合及目标排序。`GoalContract` 用于复核现有分项、约束和门槛。策略输入为冻结的数据，输出为可解释的候选与比较理由。 |
| 原生试切与应用 | `OrcaSmartSlicingAdapter.cpp` 捕获一次输入。`SmartSliceApplier.cpp` 解析方案差异及人工保护条件。`OrcaTrialSliceExecutor.cpp` 应用到副本并返回原生统计。`SmartSlicingFeatureHost.cpp`、`SmartSlicingWorkbenchState.hpp` 和既有正式应用接缝负责代次、结果选择及事务。 |
| 界面与数据兼容 | `RedesignModelWorkflow.cpp`、`RedesignSlicingDetails.hpp` 投影有效参数、诊断和可选姿态预览。变层高通过 `Slicing.cpp` 和 `ModelObject::layer_height_profile` 接入既有 3MF、撤销和原生工具。朝向复用 `Orient.cpp` 的候选生成。移动 SDK 的 `smart_slice_bridge.cpp` 也消费共享规则，桌面候选流程通过既有适配边界接入，共享变更需回归 SDK 入口和返回字段。 |

依赖从工作台进入业务用例和原生适配，原生核心保有塔底、支撑、实际层序和 G-code 的判定权。GUI 线程捕获 plate ID、版本和原生对象标识，后台持有只读模型副本和配置值。工作台沿现有状态展示结果，正式提交和回滚回到原生工程所有者。

### 三、第一阶段开发步骤

1. **统一有效输入。** 复用正式切片的配置组合顺序。先按当前盘的实际耗材及喷嘴容积映射解析全局配置，再叠加当前盘参数与候选差异。对象、体积修改器、层范围、首层与手工层高曲线继续由 Orca 按原生优先级解析。输入同时记录机型／喷嘴／耗材配置、底板与禁打区、对象变换、支撑涂绘、打印顺序和擦料塔位置及旋转。配置向量按实际索引访问，打印盘与塔底使用同一盘局部坐标系。
2. **形成可对照的候选身份。** 沿用 `WorkspaceRevision` 并把影响路径的有效配置、姿态、层高曲线和塔位纳入比较。试切结果携带输入摘要、打印盘、候选身份和代次。内容相同的候选可共用一份试切统计。界面选择及确认另绑定当前目标和候选身份。用户修改模型、耗材、塔位或手工设置后，旧结果失效。点击开始前重查身份，通过后按经试切的输入应用，原生打印再次校验。
3. **先保留合法塔位，再按实际塔底处理偏差。** 按候选的层高层序、排料和实际喷嘴估算塔底，考虑旋转、扩边、肋墙或锥形占地。先验证保存位置。估算不通过且实际占地尚未确定时，预算内先用副本取得原生判定，保留实际合法的位置。确认需移动时，复用现有候选位置搜索，逐点校验真实可打印轮廓与禁打区、模型及其首层占地。需要时在试切副本内读取原生生成的完整塔底并补校验。估算通过、实际塔底失败时，以实际轮廓重找最近合法位置，预算内最多补试切一次。记录试切校验过的同一位置供预览和正式切片。无可用位置时提示该盘空间不足并标出冲突，保留原生越界和禁打区保护。塔位变化由打印盘动作集中提交，绘制读取对应数据，保留正常拖塔及涂色后合法性检查。
4. **贯通错误和交互。** 试切中的卡片显示进度，匹配的试切成功后可应用。原生越界、空间不足、参数不兼容显示同一候选的具体原因。超时、取消和资源不足可重新分析，也可选择已验证的其它方案。正式切片成功并且当前预览就绪后开放打印。结果为空、已过期或失败时，界面提示当前需要处理的动作。
5. **事务只恢复本次修改。** 提交前绑定快照和当前输入，确认后将盘参数、塔位、原生层高曲线和已确认姿态合在一个工程动作。遇启动失败、异步切片失败或取消，核对快照、候选、盘与代次后恢复本次影响项，保留失败理由。发生后续编辑或切盘时，重新检查事务归属，只处理仍属于本次动作的修改。无法精确回滚时明确告知工程已变化，保护新修改和原撤销记录，旧回调按过期处理。正式切片只使用已校验输入，预览与打印按钮绑定成功的原生结果。有效的旧结果仅可按相同输入身份恢复。

### 四、第二至第四阶段开发步骤

**几何与统计修正**

- 用当前姿态的下向法线统一悬垂角度口径，向下的水平悬空面风险最高。排除贴床面，桥接和支撑需求以原生路径或经过验证的几何依据为准。网格法线、拓扑或壁厚证据不可靠时标注未知。细三角形密度只作网格特征，薄壁判断沿物理厚度和线宽证据。
- 复用 `Slicing::min_layer_height_from_nozzle` 和 `Slicing::max_layer_height_from_nozzle` 的原生索引及零值默认规则，按参与的模型与支撑喷嘴取有效区间交集。再通过 `SlicingParameters` 核对首层、候选曲线与实际 Z 层界。交集为空时给出参数冲突原因。详情从候选经原生解析后的效果取值，展示对象层高覆盖、变层高范围、支撑类型和限制原因。表面及结构风险以可检查的证据表达。
- 使用原生 `GCodeProcessorResult` 已解析的耗材 ID 和密度计算总克重。以 `total_volumes_per_extruder` 的每槽体积乘对应密度后求和，立方毫米换算为立方厘米。支撑、清洗、擦料塔与换料次数来自对应原生统计，分项与总量口径记录在证据里。预览称预计耗材，正式结果表明来自正式切片。

**固定层高、变层高和支撑选择**

- 建立原姿态基线，用模型高度、沿 Z 的坡度分布、细节和当前喷嘴窗口筛选少量可行厚度。三档在校验通过的同一候选集中取结果。综合档建议沿用现有候选排序的权重，按相对基线的外观与尺寸、可靠性、时间、总耗材改善量分别加权 0.45、0.25、0.20、0.10。速度档按用时排序，质量档按外观、尺寸及保护面排序。证据不足时保留合法基线和原因。先排除重复候选，同分时优先当前姿态与手工设置，再按稳定候选身份排序。
- 接入原生 `layer_height_profile_adaptive`。在对象副本中生成并验证曲线和实际层界，用真实 G-code 时间、耗材、台阶误差和尺寸风险和固定层高比较。有可测收益再推荐。用户手工曲线和层范围按原生规则保护。遇默认／Organic 树状支撑或多对象擦料塔兼容问题，以原生检查结果筛除组合，选择已校验的恒定层高或兼容支撑。试切和正式应用消费同一条曲线。
- 根据悬空面、桥接跨度、底板可达性、支撑接触位置和材料选择合适的无支撑、普通或树状候选。仅从底板生成的方案要有可达证据。质量和稳定性通过后比较总耗材、可拆性、关键接触面和用时。支撑克重下降、总耗材上升的组合按总量、时间和目标重新评分。

**姿态备选与资源预算**

- 首轮姿态优化适用于**当前盘单个可打印且未锁定的对象**。其它摆盘使用其当前姿态进行层高和支撑优化。复用 Orca `Orient` 的方向候选和现有摆放试切接缝，以稳定底面、小倾角为主。所有角度都对副本检查落盘、喷嘴可达范围、Z 高度、模型／塔／禁打区冲突、首层接触、关键外观和层间受力代理。对肖像优先保护正脸，已有保护面记录优先。人工曲线或手工支撑和旋转冲突时保留原姿态。
- 备选卡片显示角度、总耗材／支撑／换色和时间差，用户在预览中比较。确认后按原生对象 ID 和实例 ID 应用，保留缩放和配色，同一个撤销动作还原。输入变化使待确认姿态过期，需要用新输入验证后再选。
- 沿用 `WorkflowResourceBudget` 中每轮最多四个候选的口径，本稿建议把基线和补试切计入同一轮原生试切预算。一轮同一时间最多运行一个原生试切。先做几何筛选，缓存同一输入摘要的已完成结果，切卡优先当前选择。候选预算耗尽时发布已有的合法结果和原因，超时可重新分析。记录每阶段用时、峰值内存、临时盘占用和试切次数，临时文件由现有试切清理机制回收。

### 五、验收环境和判定口径

| 项目 | 执行与记录 |
| --- | --- |
| Windows 实窗 | 使用同一 checkout 的 Release 构建、匹配的 EXE／DLL／资源和隔离配置。保留模型原件，用副本保存工程。记录源码身份、运行身份、打印机／喷嘴／耗材、当前盘和样本摘要。 |
| 样本 | 现场原 3MF 可得时作为 SS-01。等价多色夹具用于确定性越界回归，先用原生引擎固定两个基准位置，分别验证 0.20 mm 的原塔位合法、0.12 mm 的原塔位失败且另一位置通过。记录板形、塔底和候选落点后再冻结样本。另选平整件、斜坡／曲面件、悬空平面、可桥接件、封闭空腔、不同喷嘴和耗材密度、多盘、人工支撑及层高、单个多色肖像。样本可用现有模型副本或程序化夹具。 |
| 三种对照 | 旧版本同一输入作行为对照。新版同一候选的试切与正式切片作一致性对照。新版当前姿态、原生合法工艺作算法收益对照。冻结样本、设备、耗材和阈值后横向比较。 |
| 数据判定 | 同一候选的实际模型变换、已解析打印参数、层界、换料次数和塔位应一致。建议同机同引擎的原生时间和总耗材差异容差分别为 1 秒、0.01 g，按原始统计比较。超出容差查明输入或统计差异后复验。超时、取消、无空间和原生拒绝各留对应证据。 |
| 效果判定 | 正向曲面样本须在实际层序看到薄层和厚层，并证明时间或台阶误差较基线改善，另一项满足目标底线。节料正向样本须在结构和外观约束内使原生总克重下降。平面件或收益不明确的候选验证保留基线。启用门槛按冻结样本标定，分别记录预测值与实物验收。 |
| 证据 | 以用例 ID 关联模型和配置摘要、输入与输出签名、失败码、边界或首层轮廓、原生时间／克重、截图和测试报告。每个用例按通过、失败或待验记账。同工程尚缺 3MF 时保留该项待验及已取得的等价夹具结果。 |

<a id="smartslice-acceptance-cases-20261119"></a>

### 六、36 项核心验收用例

| ID | 验证方式与操作 | 通过条件 |
| --- | --- | --- |
| SS-01 | **实窗**。用故障 3MF 副本打开历史首个肖像的工作台切片盘，依次选择综合、速度、质量，等待质量试切后开始切片。记录旧版失败和新版落点。 | 新版经校验的质量档进入正式切片，成功生成原生预览并可进入打印确认，含扩边的完整塔底落在可打印区。如果原工程实际空间不足，按 SS-05 验证保护，并在 SS-01 留下具体的空间核验结果。 |
| SS-02 | **引擎＋实窗**。构造 300×270 mm 盘上的多色工程，让原塔位在 0.20 mm 合法，换 0.12 mm 后实际塔底跨边，但盘内另有合法空位。 | 试切副本选出校验通过的塔位，预览、应用、正式切片使用同一位置。最终底面含扩边在边界内，原 0.20 mm 塔位与试切候选分别有记录。 |
| SS-03 | **实窗**。手工移动塔并设置非零旋转，使扩边和实际底面都合法。重复刷新、切卡、切片。 | 记录的 X/Y 和旋转保留，切片不创建无关塔位修改。 |
| SS-04 | **引擎**。塔身在盘内，扩边／肋墙／锥形轮廓跨异形盘边或禁打角。分别准备有余位和无余位样本。 | 逐项用实际底部多边形判定。有余位时新位置通过完整校验，无余位时明确不可应用。 |
| SS-05 | **引擎＋实窗**。用多个模型及首层支撑、扩边占满打印盘，再触发重新放塔。 | 当前方案提示空间不足，塔和模型保持原位，不产生可打印结果。 |
| SS-06 | **引擎＋实窗**。在两盘设置不同层高、耗材映射和喷嘴容积，来回切盘并分别试切。 | 每个盘使用各自有效输入、坐标及结果。另一个盘的塔位、配置和试切状态保持独立。 |
| SS-07 | **逻辑＋实窗**。让原生试切返回塔越界或确定性参数冲突，点击失败卡并选择另一张可用卡。 | 失败卡显示对应具体原因且禁止应用。可用卡通过自身校验后仍可正式切片。 |
| SS-08 | **逻辑＋实窗**。让选中方案试切超时或取消，再重新分析或使用已验证方案。 | 界面呈现可恢复状态，重新分析使用新代次，同一时间只运行一个原生试切。已验证结果按输入身份判断资格。 |
| SS-09 | **逻辑＋实窗**。分别制造正式切片启动失败、运行中失败及主动取消。比较动作前后的项目、塔位、姿态、层高曲线和撤销记录。 | 当前事务拥有的改动恢复，失败诊断保留，之前的用户改动和撤销项完整。打印资格只来自当前有效的成功结果。 |
| SS-10 | **逻辑＋实窗**。试切或正式切片期间切卡、切盘或编辑输入，安排旧结果在新状态建立后到达。 | 工作台只显示匹配当前候选的结果。旧回调与过期回滚均保护新输入、新结果和撤销记录。 |
| SS-11 | **实窗**。成功应用改变塔位或参数的方案，再执行一次撤销、重做和重新切片。 | 一次撤销恢复改动前的完整输入，一次重做恢复同一候选的输入。打印资格和预览按当前输入重新确定。 |
| SS-12 | **实窗**。普通 Orca 原生切片、手动拖塔、多色重绘、工程导入及 G-code 查看分别走一遍。 | 原生入口与交互按其自身规则运作。多色更新后塔位校验有效，G-code 查看状态正确。 |
| SS-13 | **逻辑**。给同一姿态的贴床面、水平悬空下表面、浅斜面和近竖直面设等面积。 | 贴床面排除。水平悬空面高于近竖直面的风险，斜率阈值与 Orca 的坡度语义一致。 |
| SS-14 | **逻辑＋引擎**。改变对象的旋转或镜像，另准备不可可靠定向的开放网格。 | 悬垂判断使用打印姿态和有效法线。证据不足时标注未知，后续候选按原生试切校验。 |
| SS-15 | **逻辑＋引擎**。给两组实际喷嘴不同的 `min_layer_height`／`max_layer_height`，覆盖非首槽打印、支撑喷嘴、零值原生默认及交集为空。 | 按实际槽位得到原生上下限。所有候选落在可用区间，交集为空时给出明确不可用原因。 |
| SS-16 | **引擎＋实窗**。在 3MF 中设置对象层高与盘不同，加入手工支撑和层范围。 | 详情显示有效值与人工设置来源。比较候选时保留手工内容，试切和正式输出的实际参数对应。 |
| SS-17 | **逻辑＋引擎**。输入两种耗材，原生体积分别为 1000 和 2000 mm³，密度分别为 1.20 和 1.25 g/cm³。再交换耗材槽位。 | 总克重 3.70 g。两组数据随槽位交换仍按配对密度正确计算，工作台与原生统计对应。 |
| SS-18 | **逻辑**。对同一厚壁形状分别使用粗、细三角网格，并与真实薄壁样本比较。 | 厚壁形状的判断在重网格化前后相符，细三角形无薄壁假警报。薄壁结论有可核的物理厚度依据。 |
| SS-19 | **引擎＋实窗**。对多色模型开启支撑与擦料塔，记录两种候选的支撑、清洗、塔和总材料。 | 试切、正式及详情分项口径一致，总量来自原生总挤出量，换料次数对应 G-code。重叠分类的体积只在总量中计一次。 |
| SS-20 | **定向回归**。覆盖共享 `AnalyzeAndPrecompute` 既有调用、移动 SDK 转换字段、云方案已有参数映射及本地离线切片。 | 原接口、字段、枚举和受影响的调用通过定向检查。桌面本地场景可独立完成分析、试切及正式切片。 |
| SS-21 | **引擎＋实窗**。在同一喷嘴和工艺下比较直壁平顶件与经挑选的细曲面件。 | 保留可比的原姿态基线。依据几何选出可解释的层高或曲线差异，平顶件采用满足目标的恒定层高。 |
| SS-22 | **引擎＋实窗**。对缓坡和陡壁并存的正向模型执行质量试切，保存工程重新打开并切片。 | 实际层序含不同高度，首层和上下限合法。曲线保存、重开、正式路径一致，达到时间或台阶误差的收益门槛。 |
| SS-23 | **逻辑＋引擎**。用直壁或收益接近零的样本试固定层高和变层高。 | 采用固定层高的合法方案。详情给出选择理由，实际层序对应展示。 |
| SS-24 | **引擎**。组合真实变层高与默认／Organic 树状支撑，另准备原生允许的普通支撑对照。 | 不兼容的变层高候选被筛除并显示原因。兼容对照按原生结果参与排序。 |
| SS-25 | **引擎**。同盘多对象开启擦料塔，分别给对齐和不对齐的层界，以及合法恒定层高候选。 | 依据原生共同高度区间层界校验选择方案。不对齐组合回到有证据的有效候选，正式切片继续校验。 |
| SS-26 | **引擎**。用贴床块、允许跨度内的桥接件和无可靠桥接锚点的悬空面作对照。 | 支撑决策与原生路径相符。悬空件的必要支撑满足可达，桥接件通过校验时保留较省的方案。 |
| SS-27 | **引擎＋实窗**。比较只从底板生成、普通和树状支撑，在有空腔的样本上验证可达性。 | 支撑策略覆盖所需位置，关键不可达组合被筛除。符合质量约束的候选按原生总耗材、时间及接触分项比较。 |
| SS-28 | **逻辑＋引擎**。提供低时长、高外观质量、均衡和无差异的候选数据，再在代表性样本核对选择结果。 | 速度档在有效候选中最短，质量档优先保护外观与关键尺寸，综合档按权重选择。相同输入及同分产生稳定选择，允许共用候选。 |
| SS-29 | **实窗**。打开姿态备选，来回预览、退出和重新进入。比较工程摘要与撤销栈。 | 浏览备选可见角度、接触与预计用量，工程姿态、塔位、颜色、参数和撤销历史保持原值。 |
| SS-30 | **引擎＋实窗**。用存在合法省料角度的单对象样本，对照原位姿和优选姿态，确认后切片。 | 备选在可打印、稳定和外观约束内降低总克重，试切及正式姿态指纹一致。一个撤销动作还原本次姿态和关联配置。 |
| SS-31 | **逻辑＋引擎**。分别设锁盘、关键可见面、用户手工支撑或变层高，再提供会冲突的旋转候选。 | 保留用户意图。备选在触碰受保护面、人工设置冲突或超高、越界时失去应用资格。 |
| SS-32 | **引擎**。准备两个合法姿态，一种用更少支撑但增加了清洗、擦料塔或换色总消耗。 | 用总克重、时间和当前目标比较，展示各分项差异。节料收益只在总量实际下降时成立。 |
| SS-33 | **实窗**。应用备选后保存 3MF 再重开，核对原生姿态、比例、颜色与塔位，再做一次普通切片。 | 工程用已有格式重开，姿态和非目标数据正确保存。切片与重开后的实际有效输入一致。 |
| SS-34 | **逻辑＋实窗**。快速切卡多次、候选同分、触发一次塔底补算，并分别超过候选、时间和内存预算。 | 单轮实际试切次数遵守预算，补算计入总数，单并发且同输入可复用。到达预算时保留有效结果或可恢复状态。 |
| SS-35 | **实窗性能**。同机同配置对照旧版与新版，分别运行轻件和高面数多色件，记录首轮、重复进入、每张卡和正式切片。观察拖动、切换、取消后恢复及临时文件。 | 后台试切仍运行时，连续切卡或取消可以更新选中状态或任务进度。取消后能发起新一轮，旧代次退出后临时文件回收。核对单并发和有效缓存命中，分阶段记录用时和峰值资源，按冻结的样本预算判断性能回归。 |
| SS-36 | **软件效果与实物记录**。以同机耗材对照曲面、可减少支撑和多色姿态正向样本，记录原生时间、总料、层序和接触分项。进行实物确认时对照首层稳定、支撑可拆、可见层纹与表面痕迹。 | 软件数据达到第五节定义的相应收益及约束。实物结果按对应样本另记。软件通过和实物待验分别标识。 |

### 七、执行检查与交付记录

- 审批后先锁定阶段范围、样本和阈值，同时收集旧版、当前原生基线和故障日志。把原始日志保留在本机证据目录，报告关联行号与输入身份。
- 增量构建和定向原生回归使用 `slic3rutils_tests` 和 `libslic3r_tests`。优先扩充现有 `test_smart_slice_engine.cpp`、`test_smart_slice_applier.cpp`、`test_smart_slicing_apply_guard.cpp`、`test_smart_slicing_trial_scheduler.cpp`、`test_ui_redesign.cpp`、`test_wipe_tower_estimate.cpp`、`test_wipe_tower.cpp` 和 `test_slicing.cpp` 的对应行为测试。按 `tests/AGENTS.md` 使用 Release 和受影响标签，确认匹配到实际用例。原生夹具核对真实层与实际塔底。
- 经相应阶段的自动验证后准备完整 Windows 运行版，按上述矩阵使用实窗和测试副本验收。记录输入、结果和验证局限。结束后汇总 36 项各自的通过、失败或待验及失败复核。运行身份、截图和日志链接写入本节或 `.tmp/dev/evidence` 下的对应证据。
- 实施涉及架构边界、契约或 runtime 时运行 `scripts/verify_ai_integration.py --json`。依赖或状态锚点变化同步平台架构说明、review-map 和架构 README。分支和共享消费者依照现有工程约定，跨平台验证结果按实际覆盖记录。

审批内容为四阶段范围、默认保护用户设置、显式采用姿态及上述用例。每轮最多四次原生试切、姿态候选首轮覆盖单对象、数据比较容差和标定方法是本稿的实施建议。

---

<a id="smartslice-model-matrix-20261119"></a>

### 八、六种模型的实测补充用例

每个用例从独立副本取样。在同一打印机、耗材和姿态条件下，使用当前工艺和综合、速度、质量方案比较。记录每项实际参与原生试切的配置、层高范围、层数、支撑类型、支撑和总克重、总用时、计算耗时、换料次数和原生诊断。通过软件数据判断所选方案的收益。表面痕迹、支撑拆除和强度需要打印样件验证。

| ID | 样本和设置 | 操作与通过条件 |
| --- | --- | --- |
| SS-37 | 人物。历史列表首个 100 mm 多色肖像，模型 SHA-256 前缀 `95cbed3c4173`。叠加一个独立的 Honor Forge 六耗材工程测塔和排料。 | 在隔离历史中打开肖像并进工作台，依次切换三档。核对实际耗材 ID、打印姿态、塔位与层序再开始正式切片。人脸侧的支撑接触和换色总成本随方案比较记录。现场原摆盘和配置须以 SS-01 的原故障 3MF 为准。 |
| SS-38 | 手办。100 mm 机器人，近 50 万三角面，形体有硬边、小尺寸凸起和悬空结构。 | 跑原工艺及三档。核对可打印候选是否守住外壁圈数和填充率基线，悬空处有必要支撑。按引擎时间测速度档，并保存细节区的层序或预览。 |
| SS-39 | 萌宠。100 mm 兔子，50 万三角面，耳尖和头顶局部曲率变化。 | 对照固定层高与实际变层高。检查曲线适配前后的首层、耳朵等曲面是否能保留细层，合法方案用实际时间和总料比较。检查手工层高与摆放优先级。 |
| SS-40 | 动物。100 mm 鸭子，约 96 万三角面，嘴与腹部为明显下向表面。 | 对照普通和树状支撑或原有工艺，核对支撑风险与原生必要支撑诊断。快速切卡观察状态，记录试切次数、响应和实际总量。 |
| SS-41 | 建筑。64×46×54 mm 钟楼，包含门洞、凹窗、悬挑屋檐和阶梯屋顶。 | 核对水平底面、近垂直墙和悬空屋檐的区别。检测门窗附近的桥接或支撑，比较可达位置。若变层高没有收益，按稳定的固定层高候选成交。 |
| SS-42 | 雕塑。100 mm 造型，约 50 万三角面，窄底座与连续曲面。 | 跑不同方案并核对薄层、支撑和工艺边界。若朝向替代有效，预览原姿态与备选，比较底部接触、Z 高度、总料、支撑和时间，验证只有选择并应用后工程发生变化。 |

### 九、2026-11-19 实施与已取得证据

用户批准实施原 36 项并授权直接启动 Windows 隔离窗口。补充 SS-37～SS-42 覆盖六种模型。沿 `codex/team/integration`／`8f1b7bbf98df` 单代理，回到原 3MF 复验仍为原编号。当前现场历史肖像源已从本地按日志文件名核对并复制，已另存重建摆盘。首次工程配置仍待原故障 3MF 核实。

- 统一 PartPlate 的有效配置与原生映射。试切捕获盘原点、塔位和耗材映射，复核生成后的实际塔底。正式应用从成功试切取参数差异、塔位和生成层高曲线，以精确撤销快照提交。修正悬垂角度、每槽克重和二维塔底校验。
- 规则按表面几何筛层高和支撑，Orca 原生试切比较候选。自动朝向在隔离副本验证，只有用户选择后才提交。Windows 构建 `20261119-215033-067` 已通过，完整运行文件核验通过，程序已从 `.tmp/dev/run` 直接启动，PID 34488。实测使用 `smartslice-qa-20261119` 独立配置。
- 该版在历史肖像复制工程中先记录原塔位 `(-42.1996,-23.1996)` 越界，质量档随后取得合法试切，但启动资格被旧配置的错误停住。保留原失败日志及现场重建工程。控制工程固定塔位 `(212,95)` 后，质量档以 0.08～0.20 mm 的实际层高正式切片完成，试切和正式界面都显示 32 小时 52 分钟及 252.17 g。试切日志含 1088 个引擎层记录和 9.77 g 支撑。实窗日志 `debug_Thu_Nov_19_22_00_33_34488.log.0` 第 27381、37152、37162 行。
- 自动定向首轮 345 项中 342 通过、3 失败。已修正两条详情行兼容失败及一项测试夹具缺少 `G92 E0`。实窗发现的旧塔错误门槛与速度候选淘汰问题亦已修正。以上修正等待增量编译及复验，完成前仍保留失败记录。

模型来源及 SHA-256、隔离项目副本、构建及实测日志保存在 `.tmp/dev/evidence/smartslice-implementation-20261119` 和 `.tmp/dev/logs`。六类样本使用五份本地历史资产和一份自建钟楼。当前未新增供应商调用，实际用例结算待补验。

---

<a id="smartslice-acceptance-results-20261120"></a>

### 十、2026-11-20 实施结果与验收记录

Windows 本地试用版以 `codex/team/integration` 的 `8f1b7bbf98df` 为基线。最终运行版 `20261120-022129-383` 通过 Release 编译、运行文件匹配与随包 Python 检查。对应源码的定向回归 349/349。此前同一原生塔、支撑、桥接及正式事务实现的相关回归为 456/456，两组覆盖有交叉。六种模型各做基线和三档候选对照，最终源码下共 24 次原生切片和 174 条断言通过。验收使用五个历史资产副本、一个本地钟楼及独立配置，新增模型生成调用 0 次。

- 擦料塔的参数、实际塔底、重新摆放和正式切片使用当前盘的一份输入。肖像边缘夹具在 Y=229 mm 时实际底面到 Y=305.2 mm，超出 270 mm 打印面。质量档使用验证过的 Y=193.8 mm，正式预览显示 33 小时 2 分钟及 252.17 g，与试切显示相符。原塔位非法的同一历史肖像副本也通过切片。实体占位导致无解时，界面显示具体原因并锁定切片及打印。
- 智能切片读实际喷嘴层高窗口、斜面几何、人工配置和原生分耗材用量。实际变层高和支撑路径进入试切，对照托底配置时检查已生成的支撑接触路径。多对象不同层高和不可靠的悬垂证据在详情中有专门显示。只把整体薄跨度用作可证明的厚度提示。
- 保留并复用验证通过的试切结果。用户在原姿态下比较候选，旋转备选由用户选择。倾斜样件验证了 26° 备选，正式切片 3.97 g，原姿态对照 5.15 g。取消预览后原姿态保留。正式取消肖像切片后，原塔位、支撑和层高曲线状态恢复，保存和预览状态已核对。
- 3MF 保存盘级工艺覆盖、有效塔位和对象层高曲线。在双盘实窗，确认第 1 盘保持 0.16 mm，而第 2 盘从 0.24 mm 应用为 0.12 mm，两盘手动耗材／喷嘴容积映射仍各自正确。保存的肖像重开后，试切和正式预览同为 252.12 g，塔位保持一致。与保存前相比的估计差为约 18 秒和 0.05 g。非零旋转的合法塔位由原生 CLI 核对，15° 和 X/Y 坐标贯穿输入及输出。
- 实窗关键路径使用了逐轮修订版，最终版 `20261120-001932-426` 另以实际悬空件完成试切和正式切片，两处显示 8.30 g。范围证据包括无空位、跨两盘、取消、保存重开和确认角度。工作台连续打开项目时的状态与收据在对应日志中保留。

#### 六类模型对照

以下为同机单材受控工艺试切。层高是该行候选的名义值。总料与时间来自原生工具路径。多色肖像的正式实窗数据见上文。

| 样本 | 基线时间及耗材 | 综合层高 | 速度档 | 质量层高 | 速度与基线对照 |
| --- | --- | --- | --- | --- | --- |
| 人物肖像 | 7 小时 50 分，56.38 g | 0.12 mm | 0.20 mm，7 小时 50 分，56.38 g | 0.12 mm | 保留基线 |
| 机器人手办 | 7 小时 42 分，54.66 g | 0.12 mm | 0.22 mm，7 小时 29 分，54.36 g | 0.12 mm | 缩短 2.8%，减料 0.5% |
| 兔子萌宠 | 4 小时 42 分，35.12 g | 0.16 mm | 0.20 mm，4 小时 42 分，35.12 g | 0.16 mm | 保留基线 |
| 鸭子 | 11 小时 55 分，97.01 g | 0.12 mm | 0.22 mm，11 小时 18 分，93.08 g | 0.12 mm | 缩短 5.2%，减料 4.1% |
| 钟楼建筑 | 4 小时 47 分，39.20 g | 0.26 mm | 0.26 mm，4 小时 40 分，37.48 g | 0.26 mm | 缩短 2.4%，减料 4.4% |
| 雕塑 | 3 小时 34 分，25.25 g | 0.12 mm | 0.20 mm，3 小时 34 分，25.25 g | 0.12 mm | 保留基线 |

<a id="smartslice-case-results-20261120"></a>

#### 42 项用例验收状态

此前记录 39 项通过。2026-11-20 正式配置直接导入复核后，当前为 36 项通过，2 项实测未通过，2 项部分覆盖，1 项等待原工程，1 项等待实物。

| 用例 | 状态 | 实测证据或剩余步骤 |
| --- | --- | --- |
| SS-01 | 等待原工程 | 同一历史肖像的重建工程已在安装版复现同一塔底越界，最高 Y=285.5 mm。补修版用这份工程保留合法塔位 (212,95)，试切和正式预览均为 252.17 g。原现场工程待验。 |
| SS-02 | 通过 | 边缘夹具在质量方案生成的实际塔底超出 Y 边后，塔位从 (191,229) 改为 (191,193.8)。正式通过，时间及总克重与试切显示一致。 |
| SS-03 | 通过 | 按原生工艺差异保存的 15° 塔位夹具已在实窗导入，手动拖动、切换三档并正式切片。输出另存坐标为 (229.188,57.1631)，旋转仍为 15°，试切及正式预览均为 252.12 g。 |
| SS-04 | 通过 | 原生塔底／打印区、旋转锥体、扩边、异形边及禁打区用例通过。实窗越界路径有实际生成塔底证据。 |
| SS-05 | 通过 | 实窗使用实体包围模型的占位夹具，已提示当前打印盘没有可验证的擦料塔位置，切片和打印禁用。原生无解布局回归通过。 |
| SS-06 | 通过 | 不同对象的两盘夹具分别试切。第 2 盘应用后从 0.24 改为 0.12 mm，第 1 盘保持 0.16 mm。全局 0.20 mm、两盘手动耗材及喷嘴容积映射、塔位原样保存在工程。 |
| SS-07 | 部分覆盖 | 同一盘的基线因必要支撑未启用被拒，合法候选仍能正式切片。无合法塔位的所有候选被禁用并显示具体原因。本地三卡共享合法候选，原用例要求的同盘可用卡与失败卡并列未复现。 |
| SS-08 | 通过 | 实窗取消分析后显示重新分析入口。定向测试覆盖超时、取消、代次和过期结果。正式取消可回到可重试方案。 |
| SS-09 | 通过 | 启动拒绝和快照身份由事务定向测试覆盖。实窗制造隔离工程的 G-code 写入失败，确认打印禁用并核对回滚后塔位、姿态、盘工艺和层高曲线。恢复写入后正式输出 5.15 g。主动取消恢复见原肖像夹具。 |
| SS-10 | 通过 | 实窗在多色模型分析中切档、打开工程选择框和新建空工程。新工程切片及打印禁用，另一个盘／工程不会使用肖像统计。过期正式回调按工作区版本与事务身份由定向测试投递。 |
| SS-11 | 通过 | 实窗应用后保存盘级 0.26 mm 与支撑参数，撤销后保存文件无该盘覆盖。重做后再次正式切片为 8.30 g，预览及打印资格恢复。 |
| SS-12 | 通过 | 合法塔位拖动、导入及原生出片已实窗通过。手工涂绘第 3 槽、切换原生预览并导出 9.19 g 的双耗材 G-code，预览可按工具路径查看。手动映射到不兼容喷嘴时亦验证了原生拦截。 |
| SS-13 | 通过 | 贴床水平面与悬空水平下表面获得不同风险。垂直面及曲面由法线和原生支撑检查验证。 |
| SS-14 | 通过 | 镜像和不可信输入经过原生测试。开放网格在实窗显示“悬垂风险：无法可靠评估”，取得原生试切结果后才开放正式切片。 |
| SS-15 | 通过 | 实窗以 0.40／0.35 mm 喷嘴配置和非首槽支撑确认推荐落在共同区间，综合及速度为 0.16 mm，质量为 0.14 mm，正式 13.52 g。层高无交集时给出中文原因并禁用切片。小喷嘴闲置时可用 0.26 mm 完成 14.41 g。原生默认与范围边界有定向回归。 |
| SS-16 | 通过 | 同一盘两个对象分别定义 0.16／0.24 mm，含局部 0.12 mm 层范围及支撑涂绘。实窗显示人工设置来源和 0.12–0.24 mm，试切与正式均为 9.11 g，3MF 保存后覆盖、层范围和涂绘保留。 |
| SS-17 | 通过 | 两耗材按各自密度逐槽求和为 3.70 g，交换槽位后结果相同。非法槽位和负体积返回未知。 |
| SS-18 | 通过 | 原生逻辑测试以真实 0.5 mm 厚度辨识薄件，五轮加密同一厚件的三角网格保持判断一致。判定适用于可证明的整体薄跨度。 |
| SS-19 | 通过 | 实窗六槽实际总量与原生试切相符，耗材表展示模型、支撑、塔和总量。原生分项、总量、换料相关测试通过。 |
| SS-20 | 通过 | 最终 SDK 桥接、云方案触点及本地离线定向回归通过。接口仍采用原有三目标字段。 |
| SS-21 | 通过 | 同一工艺下的平面／斜坡、原生曲面和六个模型得出不同层高。钟楼保留恒定层高，肖像及倾斜件在适用工艺使用实际曲线。 |
| SS-22 | 通过 | 肖像 0.08～0.20 mm 曲线和盘覆盖保存、重开及重新切片通过。重开后的试切和正式显示 252.12 g。 |
| SS-23 | 通过 | 平整形态及六类样本中收益不足的分支保留恒定层高。工作台显示实际采用的层序。 |
| SS-24 | 通过 | 原生测试以普通支撑生成曲线，并核对默认 Organic 组合安全使用固定层高。 |
| SS-25 | 通过 | 原生擦料塔分层套件覆盖多对象层界对齐、未对齐和合法固定层高。 |
| SS-26 | 通过 | 原生桥接、无支撑必要性回归通过。悬空样件在 Windows 按实际支撑切片。 |
| SS-27 | 通过 | 空腔原生对照中，仅底板 7.78 g 且缺少腔顶支撑面，普通支撑 13.66 g 且有接触路径。工作台选择保留普通支撑，实窗出片 14.41 g。六类模型另有普通／树状支撑对照。 |
| SS-28 | 实测未通过 | 排序单测及六类样本原生对照通过。正式配置导入六槽肖像时，速度候选未执行，三档发布同一个质量试切结果，综合档显示 33 小时 15 分钟。重新核对完整的目标候选与展示。 |
| SS-29 | 通过 | 实窗打开朝向比较、取消、再次打开，窗口确认前保留当前姿态和参数。 |
| SS-30 | 通过 | 26° 备选将倾斜件的 5.15 g 降至 3.97 g，支撑为 0 g。选择后再切片，正式输出与试切相符。 |
| SS-31 | 通过 | 原生回归覆盖锁盘、手工支撑、注册的保护面、超高及禁打区。轻量入口捕获保护面，待应用的姿态再次核验保护条件。实窗的人工层高与支撑保留见 SS-16。 |
| SS-32 | 通过 | 双料形状的原生两姿态对照中，侧放省掉支撑但增加铺塔路径，耗材由 7.84 g 增至 8.27 g，时间由 16 分 20 秒增至 27 分 59 秒。节料备选按总克重门槛筛选。 |
| SS-33 | 通过 | 已确认的 26° 变换和层高曲线经 3MF 保存并在实窗重开，用 Orca 原生切片成功。新版盘级覆盖的保存由双盘测试核对。 |
| SS-34 | 部分覆盖 | 四次试切上限、取消及回收已验证。直接导入时基线和质量各消耗 2 次，预算耗尽跳过速度候选，界面仍把三个目标都标为已可用。预算耗尽的目标覆盖和状态展示待复验。 |
| SS-35 | 通过 | 同机轻件、多色肖像完成 V1.0.4 和补修版实窗对照。约 1124×795 像素时仍可查看正式切片并操作。记录切卡缓存、重复分析、取消恢复、系统内存和临时文件。重件首轮计算开销上升，详见下方数据。 |
| SS-36 | 等待实物 | 软件已取得层序、支撑和姿态节料的对照数据。需要同机同耗材的打印样件验证首层、尺寸、层纹及拆支撑。 |
| SS-37 | 实测未通过 | 同一历史肖像在预置合法重建摆盘中正式切片通过。正式配置从历史模型直接进入切片页时，初始塔位 (-42.1996,-23.1996) mm 越界，右下角在试切前显示错误。直接导入的首次摆盘及三档交互复验未通过。 |
| SS-38 | 通过 | 机器人 4 种原生配置出 G-code，通过安全壁数和填充下限及用时比较。 |
| SS-39 | 通过 | 兔子 4 种原生配置出 G-code，排序保留已有最快工艺并提供较细质量方案。 |
| SS-40 | 通过 | 鸭子 4 种原生配置出 G-code。速度选择同时改善时间和总料，支撑分项有记录。 |
| SS-41 | 通过 | 钟楼 4 种原生配置出 G-code。确认固定层高可覆盖三目标，桥接、支撑和总量有原生证据。 |
| SS-42 | 通过 | 雕塑 4 种原生配置出 G-code。速度保留基线，质量方案使用细层。独立的姿态正向夹具已实窗通过。 |

同一个对象跨两盘的构造夹具重开后，曾需要在原生界面移动第 2 盘实例以重新绑定。独立对象的双盘夹具完成通过。涉及复用对象的归属行为可从两份夹具对照复验。专门用例 SS-01 依赖原故障 3MF，SS-36 的实物项依赖同机打印样件。本地共享候选的覆盖边界见 SS-07 和 SS-34。

#### 性能与复验记录

轻件 V1.0.4 每档原生试切约 0.92–1.12 秒，补修版三档同轮约 0.99 秒。多色肖像 V1.0.4 三档各约 15.43、13.45、25.00 秒，合计约 53.88 秒。补修版首次共同分析为 77.01 秒，已有正式预览时重新分析为 63.99 秒。相同输入切档复用同轮结果。多色首次试切的进程采样峰值约 2.86 GiB，正式预览约 4.24 GiB，保留预览重新分析时约 5.47 GiB，系统记录的进程峰值约 5.55 GiB。临时试切文件峰值约 97 MiB，末次采样已回收。观察到较重模型的首轮与保留预览重新分析的开销。上述内存为全进程数据，试切估算预算依据模型输入大小。

- 已安装的 V1.0.4 用重建肖像工程完成三档试切，质量档正式切片时自动改变塔位并越界。补修版使用同一个输入，保留 (212,95) mm，试切与正式原生统计均为 252.17 g、32 小时 51 分 44 秒。现场第一次报错时的工程仍归 SS-01。
- 补修版试切共享单轮截止时间。注册保护面及与禁打区、超高条件冲突的姿态失去应用资格。建议启用支撑会动用额外喷嘴时，重新按共同区间筛选层高。混合口径沿用原生外壁线宽，无共同层高时显示原因并禁用切片。

样本 SHA-256、源与运行身份以及逐项状态见 [最终验收记录](../../.tmp/dev/evidence/smartslice-implementation-20261119/final-validation.json)。旧版实窗日志、两姿态 G-code、实际回滚和性能取样见 [补充实测收据](../../.tmp/dev/evidence/smartslice-implementation-20261119/followup-validation.json)。运行版在 `.tmp/dev/run/Honor Forge Studio.exe`，最后一轮验收配置在 `.tmp/dev/data/smartslice-perf-followup-20261120`。

<a id="smartslice-field-import-20261120"></a>

#### 2026-11-20 正式配置直接导入反馈复核

用户于 09:26 提供六槽肖像截图。现场进程是运行版 `20261120-022129-383`，使用正式用户目录。09:24:33 原生摆盘校验报 `wipe_tower_x` 越界，09:24:34 启动智能试切。现场自动备份证实当前盘 X=-42.1996、Y=-23.1996 mm，热床为 300×270 mm，当前工艺为 0.20 mm、支撑关闭。模型位于打印盘内。日志、自动备份的切片字段和运行身份见[现场证据](../../.tmp/dev/evidence/smartslice-implementation-20261119/field-import-verification-20261120.json)。

`Plater::priv::set_bed_shape` 在写入真实热床轮廓前调用 `PartPlateList::reset_size`。尺寸从零初始化时，这个调用会按当时的包围盒计算默认塔位并写回项目。轮廓初始化后，工作台导入事务提交模型与耗材，直接调度原生校验，未重校正这个项目塔位。智能试切只移动副本里的塔，已通过试切的塔位由正式应用事务提交。导入后左侧显示副本试切的统计，右侧仍是当前工程的塔与越界提示。

同一轮调度依序尝试当前工艺基线、质量和速度。基线和质量各包含一次塔位补试，分别记录累计 2 和 4 次。基线补试后因需要支撑被淘汰，质量通过后耗尽本轮 4 次预算，速度候选未执行。三个目标随后收到同一个成功候选。0.12 mm 是同一质量方案的名义层高，实际使用 0.08–0.20 mm 层高曲线。119715 秒、253.547 g 和 1088 个模型层来自该质量方案的原生试切。界面按分钟及小数位显示为 33 小时 15 分钟、253.55 g。

前次六类样本测试逐一执行候选。六色实窗对照使用带合法初始塔位的重建 3MF 检查试切和正式一致性。前次验收没有覆盖正式用户配置启动后，直接导入即遇到负值塔位、基线需要支撑、两次塔位补试耗尽额度这一组合，也没有以速度候选执行及结果来源作为该入口的通过条件。此前验收 JSON 保留为旧记录。当前状态更新 SS-28、SS-34 和 SS-37。

续验需覆盖新会话从历史资产直接进入切片、导入后的初始塔坐标及原生通知、预算用尽时每档的实际验证状态、同一多色输入的时间和耗材对照。正式应用继续以原生塔底和实际 G-code 校验为验收依据。

<a id="smartslice-selected-goal-and-tower-20261120"></a>

#### 2026-11-20 擦料塔优先修复与按选中档计算需求复核

用户明确擦料塔位置错误优先修复，智能切片只计算当前所选目标。本轮范围为需求分析与验收条件，续接 `MAINLINE-BUGFIX-001`。按历史现场的「本地智能推荐」入口分析。

1. **优先修初始塔位。** 热床轮廓在 `reset_size` 之后写入，按空边界计算的塔位随导入进入原生校验。建议先按完整热床边界及实际耗材映射校验新建或失效的自动塔位，并在首次原生校验前同步工程与画布。保留用户手工设置的合法塔位。对真实无解的摆盘继续给出明确原因，最终由原生引擎按包含扩边的实际塔底校验。重点复验直接导入原现场肖像、合法手工塔位、无可用位置及切片结果，对应 SS-02、SS-03、SS-05、SS-37。
2. **本地三档按选中目标计算。** 当前 `start_exact_estimate` 会依次加入基线、质量及速度候选，完成后用同一组统计填三档。建议默认选中综合最优时仅计算综合档，点选速度或质量才启动该档。共享模型几何分析，当前档先出推荐参数，按需进行一次完整原生试切取得时间和耗材，必要补试限于当前档。相同输入下复用已验证结果。以单并发和选择身份约束异步回写，当前档预算耗尽或失败时如实显示本档状态。复验三档的执行记录、首个结果等待时间、回切缓存和过期结果保护，对应 SS-07、SS-10、SS-28、SS-34、SS-35。这一行为取代原方案在本地入口默认一次比较三档的调度方式。
3. **仅拖动擦料塔 X/Y 时复用推荐参数。** 当前塔坐标进入完整工程版本，定时器发现变化后清理推荐、试切缓存并重新分析。层高、支撑、墙数和填充取决于模型和工艺条件。只平移塔时，松手后核验新塔位与边界、禁打区和首层占地，保留已推荐参数，并将旧估时及 G-code 标为过期。需要更新精确估时时可只验证当前档，正式切片按新坐标重新生成并通过原生校验后开放打印。实际输入同时影响工艺时，按变更重算当前档。复验合法位置、冲突位置、拖动后开始切片、撤销及双盘隔离，对应 SS-03、SS-06、SS-09、SS-10、SS-11、SS-12。

独立[开发方案与 24 项测试用例审批稿](2026-11-20-smartslice-tower-and-on-demand-plan.md)已出。实施和用例执行以本轮审批为起点。

<a id="smartslice-on-demand-acceptance-20261120"></a>

#### 2026-11-20 获准实施及验收

用户批准执行[整改方案及 24 项用例](2026-11-20-smartslice-tower-and-on-demand-plan.md)。当前会话使用 `codex/team/integration`，基线 `8f1b7bbf98df`。实施范围包括 PartPlate 与原生塔位校验、本地单档调度、拖塔工艺复用、工作台展示及相关回归。保留上一运行版的完整对照运行文件，使用隔离配置和样本副本。源码已进入构建与实窗复验阶段，验收以逐项证据为准。

首轮 Windows 运行 `20261120-114342-170` 已走隔离历史列表的肖像入口。300×270 mm 盘初校将自动塔位调至 `(165, 241.616)`，原生校验零错误、零警告。综合档 `0.16 mm` 首试遇到实际塔底跨界，补试于 `(165, 228.8)` 验证成功，正式切片与试切同为 625 层、约 17 小时 42 分钟、186.13 g。随后点选速度和质量，分别得到 `0.22 mm` 和 `0.12 mm`。速度回切命中缓存。塔移至 `(155.851, 196.127)` 后保留速度工艺，旧统计显示待更新。模型冲突位置被拦截。撤销和重做对应各自坐标。回到合法位置直接正式切片，G-code 为 455 层、157.08 g，打印资格恢复。[首轮实窗事件](../../.tmp/dev/evidence/smartslice-on-demand-20261120/pilot-real-window.json) · [工程坐标](../../.tmp/dev/evidence/smartslice-on-demand-20261120/saved-portrait-coordinates.json)

相关 C++ 标签回归通过 350 项。云端三档离线回归通过 18 项。移动 SDK 边界核验通过。实窗复核发现切档分析提示仍称“三种方案”，已按当前档修正。最终运行版、逐项实窗与性能统计继续执行。


配对性能使用 `20261120-022129-383` 与 `20261120-124142-245`，各版每个样本三次，从成功的原生工程校验计时。轻件参数与预估中位数由 2.293 / 2.293 秒变为 0.921 / 1.988 秒。重多色件由 83.690 / 83.690 秒变为 1.757 / 22.754 秒。两组新版每轮各一次试切，旧版各三次。[12 次实窗数据](../../.tmp/dev/evidence/smartslice-on-demand-20261120/paired-performance.json)

角度覆盖的正确样本为 `20-portrait-process-angle.3mf`。原 `15-portrait-legal-rotated.3mf` 是人工改动整包配置的夹具，未登记工艺覆盖，原生按系统预设解析为 0°。正确样本在原生 G-code 保留 `(212,85)` 和 15°。智能试切发现 Organic 与保存的可变层高互斥，适配器已用普通支撑解决推荐冲突，保留手工曲线。旋转补修版 `20261120-131855-338` 在该工程一次试切成功，试切和正式结果均为 251.73 g，正式结果约 32 小时 45 分钟。 [原生 G-code](../../.tmp/dev/evidence/smartslice-on-demand-20261120/rotated-process-native.gcode) · [智能 G-code](../../.tmp/dev/evidence/smartslice-on-demand-20261120/rotated-process-smartslice.gcode)

该版运行文件核验覆盖 19598 项，源码身份 `e3f47770bdf23c56e7b83e061042d6ab436f79c7702d6c88aecfe4d2d2eaebf7`，DLL SHA-256 `0c6aa30485f226a4cca257b31851c6efd4cda756b9535e3e156fe6cc4dace36a`。与文件匹配的 C++ 回归为核心 92 项与智能切片及界面 496 项。工作区守卫无错误。[运行身份](../../.tmp/dev/evidence/smartslice-on-demand-20261120/accepted-runtime-state.json) · [核心测试](../../.tmp/dev/logs/20261120-124708-873/cpp-tests.log) · [智能切片测试](../../.tmp/dev/logs/20261120-130503-534/cpp-tests.log)

[换盘补修后回归](../../.tmp/dev/logs/20261120-141435-330/cpp-tests.log)通过 548 项，包含 SDK 配置转换。核心几何及 3MF 92 项保持通过，三目标侧车 18 项离线回归通过。最终运行版 `20261120-141944-261` 的完整文件已经核验，DLL SHA-256 `6819048605dce77aa134dc9aa33c288aabd369db13cd228e834ded47c69dee30`。最新换盘实窗和余下子场景需启动该运行版。平台拒绝助手自动启动最新补修版的命令，未提供具体规则。 [运行身份](../../.tmp/dev/evidence/smartslice-on-demand-20261120/primary-final-runtime-state.json)

[事务恢复实窗日志](../../.tmp/dev/evidence/smartslice-on-demand-20261120/transaction-retry-window.json)记录跨版本保存重开、写入失败和解除故障后的重试。原故障注入目录的清理命令被平台拒绝，独立工程改用可解除的文件锁完成双向验证。测试配置中的参数比较均取自隔离工程和模型副本。

2026-11-20 验收范围调整。用户确认涉及「Orca 原生」页面的用例本轮免验，该页面计划在下个版本移除。保留 SS-37-B、SS-16-A、SS-12-B 的编号和已有证据。智能切片中的原生引擎、工程导入和打印资格继续验收。页面移除作为后续版本事项。

| 用例 | 阶段结果 | 证据或剩余步骤 |
| --- | --- | --- |
| SS-37-A | 通过 | 原历史列表肖像，首次原生校验通过并正式出片。 |
| SS-37-B | 本轮免验 | 冷启动及实窗新增第二盘后由单色 STL 手工涂绘触发自动摆塔，移动后用原生路径出片。设备预设向导停在加载页面，换机子场景随原生页面用例免验。 |
| SS-02-A | 通过 | 肖像自动塔位实际底面验证后同档补试，正式使用该坐标。 |
| SS-03-A | 通过 | 原生和智能实际出片均为 15°。另存 `rotated-process-roundtrip.3mf` 后重开并完成正式切片，G-code 坐标 `(212,85)` 与角度 15° 保持。 |
| SS-04-A | 通过 | WipeTowerEstimate 几何回归及原生覆盖异形热床、旋转、预留边界和禁打区。 |
| SS-05-A | 通过 | 无空间实窗分别显示原生占地冲突和实际塔底越界，打印禁用。综合与质量各试切一次，保存塔位保持。 |
| SS-12-A | 通过 | 同机轻件试切与无塔旋转样本正式输出，多色历史模型含实际塔。 |
| SS-28-A | 通过 | 轻件和重多色样本冷启动只执行综合，其他档“待计算”。 |
| SS-28-B | 通过 | 历史肖像三档分别显示 0.16 / 0.22 / 0.12 mm，真实速度和质量档试切不同且彼此独立。 |
| SS-28-C | 通过 | 有效预设夹具固定 0.16 mm、5 mm/s，保留对象手工支撑及原生线宽。综合档一次完整试切，质量档复用综合档的等效原生工艺，回到综合档读取缓存。 |
| SS-07-A | 通过 | `portrait-quality-edge.3mf` 在相同保存塔位下质量失败、速度成功，未跨档回填。 |
| SS-34-A | 通过 | 标准版保留正常一次、自动塔位补试与手工塔位不补试的证据。实窗取消质量档后显示「已取消分析，可以重新分析」，同档重试成功并正式出片。8 秒临时验收版首次及手动重试均触发 `workflow_timeout`，提示可重新分析，切片与打印禁用。执行器限时与产物清理另行核对，标准版使用 30 分钟期限。 |
| SS-10-A | 通过 | 原速度线程结束后才启动质量，旧速度结果未发布。补修版再验证综合线程取消后才启动质量，以及速度档试切中关闭工程。旧线程返回 `trial_slice_canceled`，新工程为空，无旧统计和打印资格。 |
| SS-35-A | 通过 | 两版各样本三次及同档回切日志。 |
| SS-29-A | 通过 | 第二盘倾斜块单独试切 26° 备选，取消保持原姿态，确认后由 5.43 g 降至正式 4.12 g。同盘另有原生打印门禁仍需核对。 |
| SS-03-B | 通过 | 位置更新后一次位置校验、零追加试切，正式 G-code 新坐标 `(155.851,196.127)`。 |
| SS-04-B | 通过 | 原生拖到热床外时将塔限制在盘边内。载入保存的 Y=276 mm 越界塔位时正确提示并禁用打印。拖入真实禁打区或模型占地时禁止切片，回到合法区后恢复原工艺和切片资格，零追加试切。 |
| SS-10-B | 通过 | `20261120-163525-733` 质量档试切时连续拖塔，第一落点 `(134.45,106.096)`、最终落点 `(124.128,115.404)`。旧试切取消，侧栏与画布保持最后位置，预计时间与耗材显示待更新，手动重新分析前零追加试切。 |
| SS-11-A | 通过 | 实窗撤销和重做恢复对应塔位。另存后重新启动打开工程，正式 G-code 恢复保存的 `(155.851,196.127)`，打印入口可用。 |
| SS-09-A | 通过 | 正式切片启动门禁由定向回归覆盖。实窗分别验证输出文件锁、主动取消。取消后塔位 `(131.498,107.065)` 与原工艺凭证保留，去打印禁用，重试零追加试切并正式出片。该重件首次预览超时后重试预览，显示已存在的 G-code。 |
| SS-06-A | 通过 | 完整补修运行版 `20261120-163525-733` 实窗正式切片后往返切盘，无追加试切。第一盘保留 `(191,100)`、0.11–0.22 mm、89 分钟、15.48 g；第二盘从 `(40,68)` 移至 `(81.5898,83.6704)`，保持 0.16 mm、71 分钟、13.79 g。两个盘的预览和侧栏正式统计一致，去打印均可用。 |
| SS-16-A | 本轮免验 | 已复验既有曲线保留与推荐支撑互锁，拖塔后从原生页面修改对象层高、支撑和喷嘴或耗材的子场景免验。 |
| SS-20-A | 通过 | Windows 原生测试覆盖 SDK 配置转换与三目标。平面立方体验证 0.20 / 0.26 / 0.16 mm，细节模型覆盖几何差异。云端映射 18 项离线用例、SDK 边界和本地离线出片通过。 |
| SS-12-B | 本轮免验（此前通过） | 原生新建第二盘、普通 STL 导入、第 3 槽手工涂绘、拖塔、切片及导出均实窗完成。实际使用第 1、3 槽，0.20 mm、14 分 48 秒、5.46 g，G-code 中盘局部塔位 `(197.387,195.819)`。 |


原 24 项中 3 项按新范围免验，剩余 21 项均通过。运行版 `20261120-141944-261` 的原实窗记录见[双盘及后续用例日志索引](../../.tmp/dev/evidence/smartslice-on-demand-20261120/plate-and-input-window.json)。两处补修通过 [545 项 C++ 定向回归](../../.tmp/dev/logs/20261120-154015-143/cpp-tests.log)。本会话 `01a1f812-75f9-76a2-8f48-467e416f5aa1` 接续 `codex/team/integration` 上的 Windows 验收，标准运行目录补修版 `20261120-163525-733` 核验 19,598 项文件及随包 Python，使用独立配置和原样本副本。复验位置、参数、统计与日志行见[续验记录](../../.tmp/dev/evidence/smartslice-on-demand-20261120/resumed-window.json)。

四实例夹具 `00-long-multicolor-plate.3mf` 在旧版同塔位同档对照中，试切只处理 1 个打印对象，显示 30 小时 36 分钟、229.94 g。正式切片处理 4 个，显示 62 小时 5 分钟、502.39 g。导入时新对象仅向 `PartPlateList` 登记实例 0。修复由 `GUI_ObjectList.cpp` 的新对象入口逐个登记，供试切捕获当前盘成员。运行版 `20261120-165935-412` 重开同一夹具，塔位 `(144,110)`、0.12 mm 等高。试切及正式均处理 4 个对象，界面同为 46 小时 9 分钟、456.56 g。正式 G-code 783 层，打印入口可用。该版通过 [382 项定向 C++ 回归](../../.tmp/dev/logs/20261120-170244-174/cpp-tests.log)和 [AI 集成校验](../../.tmp/dev/evidence/smartslice-on-demand-20261120/verify-ai-instance-registration.json)。原始日志、G-code 哈希、临时超时构建和恢复标准运行版的身份记录在[续验记录](../../.tmp/dev/evidence/smartslice-on-demand-20261120/resumed-window.json)。

<a id="smartslice-field-qa-feedback-20261120"></a>

#### 2026-11-20 智能切片现场截图复核

接续 `MAINLINE-BUGFIX-001` 的[按需切片验收](#smartslice-on-demand-acceptance-20261120)，分支 `codex/team/integration`，基线 `8f1b7bbf98df`，会话 `01a1f812-75f9-76a2-8f48-467e416f5aa1`。本轮范围为源码、现场日志、已有 OBJ 的只读分析及主计划和短状态。现场原始日志位于 `%APPDATA%/Honor Forge Studio/log/debug_Fri_Nov_20_17_33_42_48500.log.0`。三档记录属于盘 11、输入 `6d13411eed444903`，速度档结果 42,208.6 秒、141.657 g 与截图 2 一致。

- **SS-28-A 卡片层高显示。** 当前 `SmartSlicingFeatureHost::ensure_local_goal` 用已取得的模型特征和设备、耗材配置按选档生成推荐。本地 UI 在卡片还没有轻量结果时显示「待计算」。日志 4594、7920、12744 依次生成 0.16、0.22、0.12 mm，随后才启动对应的准确试切。记录用户的显示建议，模型特征就绪后预先计算并显示各档的建议层高，准确的时间与耗材仍按选档试切。层高展示的调整挂原 SS-28-A。
- **SS-29-A 摆放角度提示。** 此入口用当前档工艺在模型副本上寻找备选角度。候选要通过几何门槛和原生试切，节省总耗材且支撑用料不能增加。确认备选后才交给正式切片应用。现场速度档角度搜索记录在 10899、10928，原生最优方向相对当前约 0.039°，低于备选角度下限约 2°。同一 OBJ 的包围盒和 985,424 个三角面与截图一致。按源码离线复算，后备倾角约 40.9°，0.20 mm 首层带的贴床投影约 0.47 mm²，门槛约 68.5 mm²。日志记录到几何筛选完成，离线结果指向贴床面积不足。此场景属于无备选，已验证的当前姿态保持速度档可切片资格。
- **SS-02-A 自动塔位的现场质量档。** 日志 4498 记录导入后自动塔位 `(165,241.616)`。综合、速度均在各自补试后成功。质量档 0.12 mm 在首次预检因塔位失败，使用估算轮廓求位并进入唯一一次补试。实际塔底为 `[160.632,235.399]–[193.368,314.798]`，超出 `300×270 mm` 热床后缘 44.798 mm，日志 12860、12861、14214、14216。第二次失败后按实际塔底求出了新的候选，诊断为 `trial_tower_position`。已用完补试预算的任务停在此处。截图的 83 分钟和 85.2 g 来自轻量参考。该现场子场景在当时版本记为实测失败，原 21 项结算保留其对应样本的证据。下一次复验需在同条件下核对用实际塔底求出的落点及正式切片保护，兼顾 SS-34-A 的完整试切次数限制和手工塔位。

2026-11-20 用户授权实施上述三项跟进。自动塔位在试切快照里先按估算底面修正和重新预检，实际塔底越界后用其求出的落点进行最多一次完整补试。模型特征就绪时提供三档建议层高。角度提示区分没有合格备选、收益不足和备选试切未通过。涉及现有 Orca 试切适配器、工作台宿主、侧栏显示与定向回归。后续取证沿用独立配置、既有肖像和原生安全门槛。


#### 实施结果与复验

- **SS-02-A 与 SS-34-A 现场质量档通过。** 旧运行版 `20261120-171744-440` 以隔离历史记录中的同一源肖像复现质量档塔底超出约 44.8 mm。补修版 `20261120-181912-511` 从同源肖像入盘，首次尝试内按估算预摆于 `(165,238.598)`。生成实际塔底后，用真实轮廓算出的 `(165,193.80)` 补试一次并通过。源码保留原生越界、禁区及模型冲突校验。试切和正式 G-code 均为 32 小时 58 分钟、252.12 g，正式出片后去打印可用。C++ 定向用例覆盖首次自动预摆、手工塔位、试切补试固定落点。
- **SS-28-A 现场卡片通过。** 同源肖像进入切片，综合、速度和质量直接显示 0.16、0.22、0.12 mm，完整试切只从综合档启动。最终运行版 `20261120-183820-862` 用双盘夹具另验工艺提交。新输入的三档层高刷新时保留正式 G-code 统计 1 小时 29 分钟、15.48 g 与去打印资格，刷新期间完整试切增量为零。
- **SS-29-A 无合格备选提示通过。** 同源肖像速度档角度搜索结束后显示「未找到符合条件的备选摆放，保留当前摆放」。速度档仍可按原姿态切片。实际试切失败与节料条件未满足使用各自提示。
- 最终 Windows 运行树核验 19,598 项文件及随包 Python。首轮 490 项 C++ 定向回归通过，自动摆塔正向补覆盖的 7 项通过，最终版 170 项原生试切与工作台定向回归通过。AI 集成与架构生成区校验通过。以上运行身份、原生事件行及 G-code 哈希见[现场续验记录](../../.tmp/dev/evidence/smartslice-on-demand-20261120/field-screenshot-followup.json)。旧现场 3MF 与实物验收仍按 SS-01、SS-36 记录。

<a id="smartslice-progress-and-check-review-20261120"></a>

#### 2026-11-20 切片工作台三项 UX（用户验证通过，已本地提交）

承接 `MAINLINE-BUGFIX-001` 的两张截图，补入顶部返回按钮文案。本会话单代理，分支 `codex/team/integration`，实施基线 `8f1b7bbf98df`。用户于 2026-11-20 确认按收敛后的范围实施。代码修改集中在切片页、通知布局和定向测试。现场 SS-01、SS-36 为返回点。

1. **右下角进度浮层左对齐。** 原布局使用 320 DIP 宽度和固定横向偏移，通知避让只处理纵向。现在从 `NotificationManager` 取得同一画布上的对象信息卡边界。卡片可见时，进度条左端对齐对象卡左侧色条，两块同宽，保留至少 8 DIP 的上下间距。阶段文字和百分比分占进度条两端。对象卡关闭后按画布边距回到右下默认位置。继续避让告警，空间不足时由侧栏呈现进度和取消按钮。[浮层布局](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L2153) · [通知边界](../../src/slic3r/GUI/NotificationManager.cpp#L3226) · [通知避让](../../src/slic3r/GUI/CanvasNotificationLayout.hpp#L45)
2. **移除常驻「检查修复」区。** 切片页现有检查只读扫描当前打印盘网格。移除标题、说明图标、「一键检查」行、状态徽标和进页自动扫描，同步清理该卡片的专用控件引用和调用。按需「检查当前盘」作为后续需求，等用户视需要另行决定。模型编辑页负责检查修复与导入资格，Orca 引擎负责正式切片校验。[切片设置](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L522) · [切换页面](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L986) · [编辑页修复](../../src/slic3r/GUI/AI/ModelGeneration/PostGenerationWorkbenchCheck.cpp#L174) · [正式切片入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L2781)
3. **顶部按钮改为「返回模型编辑」。** 将当前切片页侧栏按钮从「← 返回模型总览」改为「← 返回模型编辑」，沿用既有返回工作台的回调、切片期间的按钮可用条件和页面样式。文案修改仅覆盖当前切片页。Orca 原生模式页面的移除由用户后续另行安排。[当前按钮](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L435) · [返回路径](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L980)

##### Windows 主窗口验收标准

| 验收场景 | 通过标准 |
| --- | --- |
| 进度与对象卡同时出现，关闭对象卡，叠放告警，缩窄窗口或改变 DPI | 卡片同列同宽，进度条左端对齐，文本和百分比可读。对象卡关闭后位置有回退。告警可读可操作，切片结束或取消后进度浮层退出。 |
| 入盘后首次进入及再次进入切片页 | 页面直接展示切片设置。检查卡片及相关入口已移除，进页不启动盘级扫描。 |
| 已验证工作台模型、直接打开 3MF、切割后的模型 | 合法案例可完成正式切片并进入 G-code 预览。原生校验失败时给出对应诊断。 |
| 当前切片页返回模型编辑 | 「← 返回模型编辑」可见且无截断。空闲时点击回到原模型编辑视图，忙碌时遵循现有可用条件。 |

##### 本轮验证

- Windows Release 增量构建成功，`CanvasNotificationLayout|WorkbenchNavigation|SlicingRefresh` 共 20 项通过。测试和应用构建使用同一输入 `e9e8595122d9`，EXE／DLL 摘要分别以 `85cb ccee 3fb1`／`4811 88c5 89d8` 开头。AI 集成检查零错误。工程导航已同步布局和检查归属。[构建记录](../../.tmp/dev/logs/20261120-200213-294/result.json) · [测试日志](../../.tmp/dev/logs/20261120-195524-331/cpp-tests.log) · [工程导航](../AI_ENGINEERING.md)
- 当时已有旧 Orca 实例，准备使用隔离运行目录、配置及模型副本。平台拒绝执行准备并启动隔离运行版的命令，返回 `blocked by policy`。该次隔离启动未执行。[测试输入摘要](../../.tmp/dev/evidence/slicing-workbench-ux-20261120/fixtures.json)
- 用户于 2026-11-20 反馈三项改动验证通过，并明确要求提交代码。验收以用户反馈为证据，逐场景及运行版本未单独登记。
- 同分支本地提交 `63a1e3440159a806abe2711e398178f390940b02`（`fix: simplify slicing workbench controls`），包含三项 UX 源码、定向测试和工程导航，共 11 个文件。提交范围从已验证的开发工作树中提取。上方构建和测试身份仍对应原开发工作树快照。

<a id="smartslice-next-fixes-review-20261120"></a>

#### 2026-11-20 智能切片后续修复清单（需求已确认）

沿用 `MAINLINE-BUGFIX-001`、`codex/team/integration`，当前 HEAD `63a1e34401`，以本地智能切片改动为工作基线。用户确认采用新方案和现行开切门槛。所选档具备有效的原生试切证据后才可进入正式切片，塔位单独变化走现行位置复核。恢复快速开切的建议撤回。首批修复及配套功能按[切片工作台需求文档](2026-11-20-workbench-slicing-requirements.md)定稿。后续修复和优化的顺序见本节。[软件开发方案与测试用例](2026-11-20-workbench-slicing-implementation-and-test-plan.md)已提交评审。首批 REQ-01 至 REQ-07 对应 24 项，后续 REQ-08 单列 2 项。用户已批准首批实施与验收，范围限定为切片页及工艺、3MF、塔位和打印交接的必要接缝。

| 顺序 | 范围 | 拟修行为与验收 |
| --- | --- | --- |
| 首批 1 | 三档连续换档，关联 SS-28-B、SS-16、SS-22 | 智能三档从同一份智能工艺基线出发，与自定义标签的工艺独立。区分人工设置与智能切片上次应用的层高曲线、壁数、填充和速度。适合变层高的样本先正式切质量再切速度，速度档的有效工艺与相同输入直接选速度一致。覆盖反向换档、保存重开、人工覆盖和撤销重做。 [试切层高保护](../../src/slic3r/GUI/AI/Orca/OrcaTrialSliceExecutor.cpp#L622) · [正式切片后刷新](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L2475) |
| 首批 2 | 自动擦料塔来源，关联 SS-02-A、SS-03、SS-05-A、SS-11-A | 正式切片用试切验证过的坐标。换档、保存重开后识别系统自动塔位，并在实际塔底发生冲突时尝试重摆。保留人工固定塔位和无来源记录的旧 3MF 坐标。验证同一多色盘双向换档、重开后重摆、合法手工塔位保留及空间不足时的具体提示。 [应用塔位](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1849) · [3MF 加载](../../src/slic3r/GUI/PartPlate.cpp#L8542) |
| 后续修复 | 多盘缓存隔离，关联 SS-06-A | 对照当前盘成员及实际使用的共享配置判定结果是否过期。修改第 2 盘独有对象并切回第 1 盘，第 1 盘的验证结果、正式统计和打印资格仍有效，完整试切增量为零。涉及两盘的共享设置按实际依赖失效。 [输入版本计算](../../src/slic3r/GUI/AI/Orca/OrcaSmartSlicingAdapter.cpp#L645) |

后续优化按实测收益排期。

1. **验证档位收益。** 先为「速度优先」复用当前输入下仍有效的原工艺数据。原工艺更快且满足安全要求时推荐沿用，并展示收益。缺少可靠对照时明确数据来源。综合和质量后续根据实际层序、支撑接触及用时耗材取舍，表面和拆支撑继续用实物验证。 [候选对照证据](../../.tmp/dev/evidence/smartslice-implementation-20261119/native-model-metrics-final.json) · [现有测试排序](../../tests/slic3rutils/test_smart_slice_applier.cpp#L447)
2. **验证估算没找到位置的窄盘案例。** 用确认有合法点和确认放不下的夹具分别复验。优先用更准确的塔底与首层占地减少漏判。提示区分固定塔位冲突、当前搜索未验证出位置、以及已确认空间不足。继续用实际塔底做出片校验。 [求位实现](../../src/libslic3r/GCode/WipeTowerEstimate.cpp#L287) · [补试预算](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1024)
3. **减少等待并核对展示。** 所选档按需试切，切回相同有效输入时复用结果。用同机轻件和重多色件分开记录“看到三档建议”和“所选档可开始切片”的耗时。界面区分建议层高、实际采用的层高或范围、试切统计和正式统计。 [既有性能采集口径](#smartslice-on-demand-acceptance-20261120)

Windows 工作台验证覆盖首次选档、正式切片后双向换档、3MF 重开、手工覆盖、撤销重做和双盘。原现场 3MF 与实物验收仍分别跟踪 SS-01、SS-36。三项切片工作台 UX 结论见上节。

<a id="smartslice-native-process-tab-review-20261120"></a>

##### 2026-11-20 工作台「自定义切片」标签（需求已确认）

承接 `MAINLINE-BUGFIX-001`，单代理，沿 `codex/team/integration`／`63a1e34401` 本地工作树。用户确认现有「Orca 原生」标签改名为「自定义切片」。点击标签在当前切片工作台切换参数区。用户确认智能与自定义各自维护工艺参数，工艺关系以本轮独立维护方案为准。打印机发现、实际设备选择及发送确认统一在后续打印页面。移植控件采用当前窗口的 UX 主题与交互样式。该需求与上节工艺串档、自动塔位补修纳入首批。首版按全局工艺编辑，沿用工程已有局部覆盖。用户确认 3MF 同时保存恢复两套工艺。完整口径和验收场景见[切片工作台需求文档](2026-11-20-workbench-slicing-requirements.md)。

| 范围 | 首版规则与验收 |
| --- | --- |
| 手动编辑层级 | 提供当前工程的原生全局工艺，包括质量／强度／速度／支撑／多材料／其他分类。该全局工艺给继承它的打印盘和对象使用。已存在的人工盘级、对象级、零件或层范围覆盖按原生优先级生效。用双盘及对象覆盖的 3MF 验证实际采用值。盘、对象、零件及分层编辑入口作为后续需求评估。 |
| 参数显示挡位 | 提供「简单设置」「高级设置」「专家设置」三个挡位。首次打开「自定义切片」默认选中「简单设置」。挡位越高可编辑的参数越多。切换挡位保留当前工艺预设和已经输入的值。验收三个挡位的字段显示与往返切换。 |
| 工艺预设与搜索 | 按当前机型和喷嘴显示兼容的原生工艺预设。截图中的 `0.12 mm Draft` 是名义层高为 `0.12 mm` 的一整套工艺，名称末尾的 `0.2 nozzle` 标明适配 `0.2 mm` 喷嘴。切换预设载入该工艺的层高及其他参数，保留当前喷嘴配置。下拉框旁仅保留参数搜索。此前拟纳入的保存工艺预设按钮按用户确认移出本次移植范围。 [预设层高定义](../../resources/profiles/WonderMaker/process/fdm_process_wm_0.12_nozzle_0.2.json#L7) |
| 两套工艺 | 自定义页以用户在该页选定的预设和修改值为准。智能页使用自己的兼容工艺基线和三档试切结果。切换标签恢复各自参数，正式应用只读取当前模式的参数。共享的模型、打印盘、机型、喷嘴和耗材为两套配置的兼容条件。原有人工工程覆盖继续区分于 AI 产生的盘级参数和曲线。用同一工程自定义 0.20 mm、智能质量 0.12 mm 的组合双向切片并比对有效工艺与导出的层序。 |
| 3MF 保存和恢复 | 从任一标签显式保存工程时，记录自定义页所选预设和修改值，以及智能页已应用的工艺。重开后分别恢复两个标签的工艺，并按当前有效输入验证切片和打印资格。既有 3MF 延续原生参数与人工覆盖读入。 |
| 工作台与打印页 | 一个切片页承载两个标签。用户点击当前工作台的「开始切片」触发当前模式的校验和正式切片。智能使用已确认的试切门槛，自定义使用原生工艺校验。两种方式共用进度、取消、画布预览、用时和耗材统计。自动塔位按当前有效工艺与实际塔底校验。打印资格绑定当前盘与所用工艺的有效正式结果，「去打印」进入统一打印页面。 |
| 控件样式 | 工艺行为复用 `ParamsPanel`、`TabPrint` 与 `PresetBundle`。视觉和交互采用工作台主题，包括页签、字号、分组间距、输入框、下拉框及浮层、滚动条、选中／悬停／禁用样式和错误提示。用现有窗口主题以及紧凑宽度、高 DPI 场景检查表单可读性和可操作性。 |

`PresetBundle` 和 `PartPlate` 负责原生预设与有效切片工艺。原生工艺标题和内容已分别承载于旧侧栏，接入工作台要连同父容器、激活、编辑通知、预设联动校验和参数搜索一并处理。AI 应用覆盖与用户工艺区分来源后，手动页选择的全局层高才能正确进入正式切片，且工程中真正的局部覆盖保有原生优先级。默认建议只浏览标签时可查看最近一次已有效的预览，并标明来源。当前模式有效工艺变化后，用与该工艺匹配的正式结果恢复「去打印」。[原生参数控件](../../src/slic3r/GUI/ParamsPanel.cpp#L426) · [工艺定义](../../src/slic3r/GUI/Tab.cpp#L3018) · [原生有效工艺](../../src/slic3r/GUI/PartPlate.cpp#L3918) · [正式切片入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L2781) · [打印准备入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L1945)

<a id="workbench-slicing-acceptance-20261121"></a>

##### 2026-11-21 切片工作台首批实施及 Windows 验收

`MAINLINE-BUGFIX-001` · `codex/team/integration` · 基线 `63a1e34401` · 会话 `01a1f812-75f9-76a2-8f48-467e416f5aa1`。首批 REQ-01 至 REQ-07 形成 Windows 试用构建。修改集中于切片工作台、智能工艺及原生正式切片接缝、双工艺 3MF、擦料塔状态和测试。工作台预览缩略图负责选盘，正式切片使用共用入口。验收入口为当前切片工作台，打印交接核对到设备选择页。 [首批用例结算](2026-11-20-workbench-slicing-implementation-and-test-plan.md#workbench-slicing-acceptance-20261121)

首批用例 22 项通过、2 项部分覆盖。Windows Release 运行 `20261121-013005-955`，运行树核验 19,598 项，208 项定向测试全通过，AI 集成边界和架构映射检查通过。验收中修复了分类主题刷新、异常 3MF 扩展回读、工程装载后生成曲线失去对象关联及预览选盘绕过共用入口。两种工艺的实窗预览、打印交接和取消重试均已验证。 [构建记录](../../.tmp/dev/logs/20261121-013005-955/result.json) · [证据索引](../../.tmp/dev/evidence/workbench-slicing-20261120/validation.json)

剩余项为 TC-07 的耗材及映射实窗组合、TC-22 的多喷嘴共同可达区与禁打区组合。SS-01 等待原现场 3MF，SS-36 等待实物结果。REQ-08 保留后续多盘缓存隔离和现行验收口径。

<a id="workbench-slicing-ux-feedback-20261121"></a>

###### 2026-11-21 切片工作台试用反馈（实窗 9/9 通过）

- 第一轮实窗发现原生参数区挂载后被压成零高，以及 Tab 焦点跨出视口时左栏未跟随。最终修正版 `20261121-175319-667` 含两项修正。Windows Release 编译、19,598 项运行树校验及 11 项定向测试通过。验收实例使用独立运行树和配置。
- 用户取消网络访问提示后重启最终修正版（PID 41688）。UX-01、UX-02、UX-04 至 UX-09 通过。`dpi=2`（200%）下验证常规与紧凑窗口、单一滚动条、搜索、键盘、弹出列表滚轮以及 Draft 预设和 0.22 mm 自定义层高的编辑往返保持。两种模式均正式出片并进入设备选择页，工艺配置、完整层序、用时和耗材与同工程旧版基准一致。
- UX-03 在 100% 与 200% 缩放下覆盖常规大小和紧凑窗口的三个挡位。12 组的挡位下拉、工艺预设下拉和参数分类栏左缘最大偏差均为 0 个物理像素，满足 1 像素容差。实窗操作验证了工艺预设列表、参数搜索和层高输入。Windows 缩放已恢复 100%，验收窗口保留在「Orca原生切片」专家挡。 [缩放补测及证据](2026-11-20-workbench-slicing-implementation-and-test-plan.md#workbench-slicing-ux-dpi-20261121)

- 在 `codex/team/integration` 上形成「feat(slicing): 整合工作台原生切片并完善智能切片」本地提交，包含智能切片整改、切片工作台首批实现与 UX 修正，以及对应测试和文档。提交前核对的源码和测试与验收构建 `20261121-175319-667` 的输入一致。

<a id="workbench-slicing-business-review-20261121"></a>

###### 2026-11-21 智能切片与打印资格源码复核

本机 `codex/team/integration` 基线 `0fc72966b6`。两套全局工艺和智能生成层高曲线分别持有，模型与实际打印条件共享。正式切片由用户最近一次点击「开始切片」选中的页签和档位决定。已有实窗证据包括双向出片、三档换档、3MF 恢复、取消、写入失败和两类有效结果进入设备选择页。软件新启动的页签仍默认智能。 [首批验收](2026-11-20-workbench-slicing-implementation-and-test-plan.md#workbench-slicing-acceptance-20261121) · [最终版 UX 复测](2026-11-20-workbench-slicing-implementation-and-test-plan.md#workbench-slicing-ux-retest-20261121)

- 优先补齐同一智能档换推荐来源时的正式产物匹配。当前「去打印」比较模式及档位，本地与云端同档的有效工艺不一致时仍可接受旧结果。工艺详情已经有推荐与正式结果的对应校验，可沿用相同判定口径。原生同输入再次开切也需区分可复用的正式产物和启动失败。 [打印入口](../../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp#L70) · [正式结果对应校验](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L844) · [后台复用条件](../../src/slic3r/GUI/Plater.cpp#L11860)
- 缓存仍受非当前盘对象和原生预设影响。按 REQ-08 收窄到当前盘实际使用的对象、共享输入和智能工艺。同一有效智能输入往返时应复用证据。双喷嘴试切和正式切片读取槽位信息的条件不同，沿 TC-07、TC-22 补验离线、已选设备和实际耗材映射变化。 [试切修订输入](../../src/slic3r/GUI/AI/Orca/OrcaSmartSlicingAdapter.cpp#L650) · [缓存失效入口](../../src/slic3r/GUI/AI/SmartSlicing/SmartSlicingFeatureHost.cpp#L1593) · [正式切片槽位信息](../../src/slic3r/GUI/Plater.cpp#L11449)
- 自动塔位保留实际塔底校验和既有补试预算。估算加余量、保守凸包和有限候选会漏掉部分狭窄落点。区分未找到已验证落点和空间确实不足，按有解及无解夹具对照。 [自动塔位求解](../../src/libslic3r/Print.cpp#L5292) · [候选位置搜索](../../src/libslic3r/GCode/WipeTowerEstimate.cpp#L287)
- 档位优化优先核对相同打印条件下的真实 G-code 用时和耗材。以匹配输入的原工艺作对照，量化速度档有收益、持平及退化的比例。等待优化分别记录到三档建议出现、到当前档能开切、到正式产物就绪的时间和完整试切次数。质量档以 SS-36 实物核对。 [已登记优化](2026-11-20-workbench-slicing-requirements.md#已登记优化)

本节新增场景为源码复核结论，实窗覆盖待补。实施范围留待后续确认。

<a id="workbench-slicing-integration-20261121"></a>

###### 2026-11-21 切片工作台同步远端与 Windows 合并候选

用户授权同步集成、编译 Windows EXE 并提交 PR。会话 `01a1f812-75f9-76a2-8f48-467e416f5aa1` 在 `codex/task/workbench-slicing-20261121` 保留 `63a1e34401`、`0fc72966b6`，将远端集成 `516f19bc9e0323ef7be10c211b2f7d5afdec80bc` 合入。共享源文件集中在切片工作台、Plater 与原生试切适配接缝。打印门槛同时校验当前模式和挡位、G-code 有效性及预览转换状态。智能试切从当前盘兼容基线组装工艺和映射。主计划与短状态保留双方历史。 [同步前记录](../../.tmp/dev/evidence/workbench-slicing-integration-20261121/pre-merge.json)

合并提交 `d759b6b286` 的 Windows Release 已编译、安装至本机开发运行目录并通过运行树与随包 Python 核验。架构评审发现试切阶段图注超出固定宽度，短图注通过单图验证，详细规则见平台架构说明。后续实窗和 PR 结果记录在[本批验收证据](../../.tmp/dev/evidence/workbench-slicing-integration-20261121)。 [合并候选首轮构建](../../.tmp/dev/logs/20261121-225652-030/result.json)
---

# MODEL-SDK-DEFAULT-CMAKE-D1 (2026-11-20)

Mainline: task-20261120-model-sdk-default-cmake from d60d3a9; PR82 is now formally open by explicit user request. D1 repair round 1 fixes an absent LINK_LIBRARIES property without disabling default tests.
This round: default SDK-only MSVC configure/build succeeds; IO diagnostics asserts the CMake-declared RepairCore capability, exercising unsupported + file-read checks when OFF and the complete 52-case fault matrix when ON.
Open: final RepairCore build/test and independent review then different QA. No new Android bundle, GUI/real-device or manufacturing qualification.
Next: freeze the minimal build/test/docs increment, review/QA, then root-controlled ordinary update of PR82. No automatic merge or deployment.
Plan change: four-platform review D1 is accepted for repair; other paused algorithm and product work stays unchanged.

## Earlier records retained
# MODEL-SDK-PUBLICATION-20261120

Mainline: isolated task-20261120-model-sdk-pr-publication, from qualified SDK source 6aa69c2; explicit user authorization to submit this conversation's changes as PRs.
This round: normal merge of integration 8f1b, preserving both progress histories; SDK and libslic3r implementation blobs unchanged. Document separate Model/Device SDK consumption and immutable 6aa producer identity.
Open: independent review and different QA of this publication candidate; Android real-device/visual/manufacturing and full desktop build are not established by this source publication.
Next: bounded source/contract/integration checks, then root-controlled draft PR to codex/team/integration. No automatic merge, deployment, new SDK package or paid task.
Plan change: publication is now authorized; earlier no-push entries below are historical scope, not current publication instructions. No paused algorithm work resumes.

## Earlier records retained

# MOBILE-NATIVE-SAFE-IO-007 (2026-11-19)

- Isolated task-20261119-native-safe-io-diagnostics, NC-IO-DIAGNOSTIC-01 initial instrumentation gap. Existing user IO issue MC-NATIVE-RECOVERY-IO-01 remains unresolved.
- Add only closed failure JSON boundary+OS kind at actual existing IO_ERROR points; no public C ABI, success proof, atomic/link/rename/permission/resource/repair policy changes.
- Exact guarded host/NDK source and new package, independent review then different QA precede separate Mobile SDK import. Windows small tests do not establish Android syscall cause.
- Preserve all prior failures; AOSP policy hypothesis unverified, no bypass/fallback or device/paid/production/PRpush.

## Previous plan evidence retained

# MOBILE-GLB-STATIC-PROFILE-006：用户034a兼容子流（2026-11-19）

- task-20261119-model-gltf-specular-transform/session-specular-transform-native-dev-20261119，独立WT基33db；NG-GLB-STATIC-PROFILE-01 initial150ms旧runner拒绝，首修轮1。只材质factor-only profile与scene world bake，不恢复暂停桌面算法。
- 保specularFactor0/material/extensions声明/encodedPNG；世界POSITION、inverse-transpose NORMAL及负det corner/UV一致。Core严格/compat/768MiB/120s/100MiB/2M与旧TBB/19SO不改。
- 待源freeze→真实host/NDK与tinyfixtures/用户样本一次→不可变SDK→独立review/不同QA；通过后另Mobileconsumer新锁门禁。当前中间APK不是本修复。
- 禁止原件修改、任意pass-through/删除扩展求绿、未验严格制造/实机像素声明、设备/生产/paid/PRpush。

## 原主计划记录（保留）
# MOBILE-GLB-REPAIR-005：2M资源隔离子流（2026-11-19）

- r1独立review发现释放容器后sourceFaces错误为0、normalPolicy错误丢作者来源；NG-MODEL-APPEARANCE-SOURCE-FACES-01首修轮1仅捕获不可变源面数并消费has_normal，保算法/预算/输出几何。真实4面反绕序及5→4重复面、有/无NORMAL回执与源/输出/readbackID须对照，新r2 host/NDK/包身份重冻后原review→不同QA。原资源轮1、超限证据与r1错误receipt独立保留。
- task-20261119-model-2m-resource-envelope/session-model-2m-dev-20261119 独立WT基f0cca33，不触r5/父/移动锁/旧19库。原768MiB估算/120s合作/100MiB/2.5M顶点不提高。
- 紧凑计数/uint32索引/逐面映射与死数据释放；初2M885047296B超限作为NG-MODEL-2M-RESOURCE-ENVELOPE-01初反馈保留。root批准私有精确CGAL完整函数仅clear死set，双SHA/anchor/license/平凡积分ID守卫与完整检查均保。
- 首修轮1两真2M host499.87/518.78MiB约26.23/26.34s，source/output/readback ID及全部corner/PBR/validator实际核。geometry仍not_run/native_compatible；首次估算低估及坏layout资源夹具红保留，开发自测不冒独立通过。
- 根批准布局触发对齐64MiB，100MiB硬界不动，保所有活跃image bytes/材质UV normal/ref。旧72MB结果保留，新无纹理布局必要复验完成。最终consumer实际Dart打印/Android由组合QA核。
- 最终待审candidate2M能力须真实重编getter、NDK/strip LOAD/单旧TBB闭包后冻结，独立review→不同QA才可消费。无SDK远端push/设备/供应商/paid，原失败轮数不重置。

# MOBILE-GLB-REPAIR-005：r5运行加载身份守卫（2026-11-19）

- NG-ANDROID-STRIP-LOAD-IDENTITY-01/P2初反馈：r4真实guard可被section重指向掩盖LOAD内代码变造；未执行变造SO，实际r4正式包独立未发现运行码变化，两事实保留。
- 原dev在child首修轮1仅producer guard/tests/docs：验证ALLOC file↔VA映射与真实LOAD字节（含padding），只允许合法ELF64 e_shoff/shnum/shstrndx差异；其他header/PH不忽略。原review反例before接受/after拒绝；官方strip正例及10tests实际通过。
- 新r5保原raw/build42d/CAPI/Core/GLB/PBR/旧19SO与所有limits；只有包装commit变化，不需CXX/NDK重编或大件机械复测。原r4包/ZIP/反例与所有失败保留。
- 待新r5精确源/SDK冻结交原review复检，再不同QA；未通过不得移动消费。完整strict/2M/设备/渲染/制造安全边界均保持。

# MOBILE-GLB-REPAIR-005：Android批准TBB闭包子流（2026-11-19）

- task-20261119-model-approved-tbb-binding/session-model-approved-tbb-dev-20261119 独立writer，基于父r3 cb505。NG-ANDROID-TBB-RUNTIME-COLLISION-01是初次跨流打包阻断，未冒实际ABI崩溃；父bounds首修轮次另保。
- 精确既有Slicing TBB SHA cc093ffa…/726384B + 139pinnedheaders显式导入，真实Model/consumer -z defs重链，不改Core/GLB/PBR算法或父r3/旧Slicing/19runtime/移动锁。producer记录旧Mobile Git1b96991/Orca50247来源而非当前新编。
- 8项Python/CMake/producer边界和5项新Model strip-debug运行段/恶意篡改拒绝实际通过；完整host/NDK Model及runner/consumer实际链接0，host4CTest0。新Model可证分离调试段，原raw/tool/打包SHA及ALLOC/PT_LOAD/动态符号/版本/unwind/16K保持证据单列，完整debug不入消费包。
- 新SDK另名runtime-bound-r4；冻结后独立review/不同QA与M2组合门禁，未经允许不移动消费/设备/远端push。Android运行/资源、完整strict/IGL、制造安全与视觉限制保持。

# MOBILE-GLB-REPAIR-005：桌面成熟内核与保外观候选（2026-11-18）

- 用户已明确选择保外观、允许重建贴图或颜色；原件及PBR/法线/alpha不得静默丢弃。Native04安全子集已有限review/QA通过，本轮目标是完整修复能力，不是APK压缩或恢复暂停桌面性能优化。
- 已将Native04的14文件逐SHA/完整ZIP/binarypatch保护，并commit为1eee8b599bbad686d920044b48d4a6b2531befc1；普通接入最新323c，保留两边真实成果。原包/消费锁只读，新包未经不同review/QA不进入APK。
- 首批实现：GUI-free repair core接缝及host/NDK实际链接consumer→带来源外观GLB候选→实际复验/receipt；严格与native-compatible事实分列，未跑不伪0，120s/768MiB不提高。
- 两真实见证895=1M、78=975273实际可重读候选尚未取得，保持未完成。新实现不修改桌面已暂停算法，不做ULP/样本特化或620桌面全量性能续跑。
- M1实际结果（2026-11-19）：原repair_mesh增强Core及真实依赖在Windows/NDK arm64 API24链接成功；host 1CTest内闭合tetra与重复面tetra两几何断言通过。只标geometry_only_stage，未生成GLB/质量receipt。full strict实际IGL fallback受CORE/LEDA依赖阻塞，未删除/伪替代该路径；明确不支持。
- M1验收后继续M2 GLB/PBR与两真实见证，原strict五项定义不变；新glb-repair-v2政策只在真实导出重读/通道证明后接App/API，不以本阶段return true发布成功。原04包和消费锁不变。
- M1经独立review5.1/不同QA1.0限定passed，首门仅Core。M2真实host两见证已实际候选读回ID一致/encoded2或3通道语义保持；895残余自交failed、78自交passed、geometry偏差not_run，均只native-compatible而非strict安全。新SDK仍待最终host/NDK/边界与独立门禁。
- 资源首轮78观测827953152B超过768MiB，保首失败；将相同残余检查前移并释放carrier缓冲后两件降至约469/465MiB。此为实际Windows暖缓存测量，非硬RSS保护/手机性能；原估算准入和合作120s未提高。
- M2 r2 review1.0 changes_requested：NG-GLB-CARRIER-POSITION-BOUNDS-01/P2初反馈，合法原件validator0error→carrier缺POSITION min/max为1error。首修轮1从真实序列化Core float计算/读回bounds，新增负值非等轴及独立validator复验；原源包/反例保留，新r3经review再QA，不降低structure。
- 当前唯一writer session-native-repair-dev-20261118，task-20261117023152718-8561d6；后续实际编译/阶段阻塞按control任务及artifact证据记录，dev→不同review→不同QA。

## Native04历史计划原文（仅保留追溯，不作为待审执行队列）

Native04已在原独立review4.0/QA4.0有限通过；下文原文中的“待审/待验”仅为冻结源码当时状态。

# MOBILE-GLB-SAFETY-001：移动原GLB保真本地检查/受限修复（2026-11-17）

- 目标与范围：task-20261117023152718-8561d6独立worktree/同名分支、session-native-glb-dev-20261117唯一writer；父移动任务负责FGS/私有存储/身份和调度。本流为既有Model SDK C ABI增加原GLB结构/几何/拓扑/CGAL自交/编码外观保真检查，以及可证安全的孤立双面片索引修复与独立候选复验。不得将云轻量简模、无纹理OBJ、weldExact或未运行自交当成完整模型成功。
- 状态：native02经三问题首修后独立review/QA有限通过，Model-only增量包已封存，旧Slicing来源保持。父移动host整链暴露NG-WINDOWS-LONGPATH-01，native03仅Windows安全文件I/O支持长私有路径，独立runner cold重放作为必测；新源码/包仍须独立review/QA，不以Python宿主、旧02或短路径成功代替长scope验收。
- 判定：glb-safety-v1五项required checks必须performed+passed且无其他failed才verified；否则needs_attention/unsupported。原件hash保持，图像编码/UV/材质不变，安全阈值沿桌面0.002采样偏差和0.02面积变化，不能保证的拓扑修复不发布。895为真实本机样本，只记录hash/诊断，不提交用户模型；检查失败未跑自交不能猜其自交状态。
- 证据与下一步：D:/Codex/artifacts/task-20261117023152718-8561d6/evidence保存契约、定向原生结果和最终受测manifest；最终检视后验收和移动联合验证仍待完成。无生产/付费/设备/自动提交推送合并部署授权扩张；原PR73及既有未验任务保留。


---

# 最新桌面323c记录（完整保留；不据历史记录恢复暂停工作）
<a id="windows-installer-v1.0.4-20261119"></a>

# DELIVERY/WINDOWS-INSTALLER-20261119：同步远端与V1.0.4 Windows安装包（已构建并核验）

当前焦点：`windows-installer-v1.0.4-20261119`；本会话单writer；构建基线沿用`codex/team/integration`，本轮提交／PR分支为`codex/task/ai-creation-v1.0.4-20261119`，构建目录仍为本checkout的`.tmp/dev/build`。用户明确授权拉取远端、与本地安全merge、修改版本为V1.0.4并构建不含移动端SDK的Windows安装包；此前按内部包流程完成构建；2026-11-19用户追加明确授权提交当前8份文件，并将现有本地新增提交通过PR提交到远端集成分支。本轮沿新PR分支codex/task/ai-creation-v1.0.4-20261119交付；不签名、发布、新增生成或直接推送集成分支。

返回点：`creation-model-info-panel-20261119`方案仍待评审、未授权实施，原需求和24个核心子例保留；此前`90a91d1ae5`的62/64结算、YMV-40／AICR-24视觉未达标及AICR-17精确真实迟到GUI回调覆盖边界保持。本轮不顺带实施模型信息面板或恢复其它暂停目标。

实施／验证步骤与状态：

1. 已fetch `origin`；远端集成头`323c6c1c9c`，本地原头`90a91d1ae5`，分叉为本地7／远端12。两份未提交评审文档先逐字节备份并存入明确stash，普通merge后已完整应用，stash继续保留作恢复依据。最终合并提交`dc766517248981db51b7953b98beb4ef9cf21db3`有上述两个父提交，未推送；初始候选`aa5ef011ad`、中间候选`64ddba1c04`及其来源快照仍保存在本机证据中。
2. 已逐项解决10份冲突：保留本地创作只读、去旧宿主、导航展示排空及隐藏页结果接收；接入远端历史发布、原生兼容修复与窗口批量采集，保留双方测试和进度记录。完整AI集成零错误、架构README当前、diff检查通过；这是源码检查，不替代合并后的Windows构建和GUI。
3. 当前修改范围为`config/product.json`版本1.0.4、`src/orca_mobile_device_sdk/CMakeLists.txt`仅在SDK-only构建安装开发库／头文件、`release/README.md`对应维护说明、两份进度文档及包内容扫描器／审计表／回归三文件。桌面保留静态设备集成，SDK-only安装合同保留；不删除SDK源码或桌面设备功能。
4. 产品版本5/5、完整快照及实际PowerShell入口14/14、完整零错误包策略7/7回归通过，MobileDeviceSDK边界检查通过；合并交叉模块原生回归已完成，结果与覆盖边界见第5项。首轮完整集成零错误，但构建期间只读复核发现远端自动合并新增的三处`legacy_creation`残留。先核对并停止本轮自有构建进程树，待退出后才补修三处循环，并仅amend新建且未推送的merge；不改既有用户提交，不在构建期间编辑。首轮来源、失败及主动停止收据完整保留，不把此轮标成功。第二轮于2026-11-19 15:58构建失败：远端粒子显示仍引用已退役的ModelGenerationImageInput.hpp。待构建真实退出后，将该展示所需20MiB／16Mi像素限制及有界EXIF方向处理留在GenerationParticleImage中，直接复用ModelLibraryThumbnail；未恢复旧输入业务。JPEG原件／中文路径用例扩为8种方向及两种字节序，原有损坏／超限／冻结图摘要用例保留；维护平台说明与review-map，完整集成零错误、README当前。仅amend本次新建且未推送的merge，原始用户提交不改；已删除GUI头文件的引用扫描仅发现并修正这一处。第三轮Windows应用及运行环境校验成功，已生成EXE／ZIP，但实际EXE扫描因YOYOClaw两项既有公开常量的整文件摘要失配而拦截；无扫描缺口。两项字面量SHA均与原审计值相同，差异来自当前代码版本与LF／CRLF整文件字节。补充两个明确完整字节摘要，保留原字段摘要；不按路径放过整个模块、不归一化任意文件或跳过其它字段／token检查。扫描器25/25回归通过，含LF／CRLF两种换行格式、改值／追加凭据／错误路径拦截；源码及已生成包均保留为第三轮失败证据，不交付。随后冻结8份未提交文件的第四轮来源快照，使用新空输出目录增量打包成功；前三轮失败记录保留，不交付失败包。
5. 第四轮`release/build_internal.ps1`于2026-11-19 17:24退出0，Windows内部EXE／ZIP均已构建；完整AI集成零错误，随包Python集成守护58/58、运行环境／YOYOClaw依赖检查通过。原生展示75项／9,197断言、智能切片259项／3,622断言通过。补跑合并交叉路径CTEST共379项：378通过、0失败、1项因本机缺少Windows符号链接创建权限跳过；跳过用例为“Deletion preflight rejects symlinked dependencies and records”，不计为通过。窗口生命周期／恢复采集增量构建成功，38项／4,803断言通过。各组范围有交叉，不累加为唯一用例总数。

   实际NSIS负载19,713项、ZIP文件19,704项，移动端device／slicing SDK库与头文件0项；EXE／DLL产品及文件版本均为1.0.4.0，NSIS／ZIP／当前构建字节相同，无移动SDK DLL导入。关键供应商及全部62个随包Python模块与源码匹配，Sidecar提交／包revision／协议一致。EXE／ZIP内容扫描分别覆盖19,816／19,807份文件，findings=0、gaps=0，仅表示既有扫描范围内未检出；原扫描限制保留。归档完整性、最终SHA及源码身份检查通过。

   产物目录`.tmp/dev/package-v1.0.4-20261119-r4`；安装器`Honor_Forge_Studio_Internal_V1.0.4_20261119-dc76651724-snapshot-6a2ecdefd2_x64.exe`，SHA-256 `52feb1fd9d72826e9b4ad9902ccccf9e6a301f201793ac57e328e2e205d31035`；便携包同前缀`_x64_portable.zip`，SHA-256 `f19fc490c7e493dcf1aadca6754c1b1867f1bcd74245aeee3b34d28d0d0d80c4`。内部包未签名、未推送或发布。

   完整源码身份`6a2ecdefd2a2bc34ef175ab1246628dd1d11d482dc87a7173782ba4cfb646119`，冻结来源为`source-r4/manifest.json`。版本及打包修改仍为本地工作区快照，未另建普通提交；本轮merge已有独立提交。全部构建／测试退出后才更新当前交付进度；相较冻结来源，仅两份进度文档增加结算，其余6份未提交来源逐字节未变，HEAD及已打包EXE／DLL未变，不为进度文字重建产物。
6. 实际安装、安装后主窗口及跨环境验证与构建／内容核验分开记录，不把旧版实窗结果冒充新版通过。此前助手自动启动的明确平台拒绝仍保持，不换入口重试；这不阻止本次已授权的构建和离线包检查。

7. 2026-11-19追加本地提交与远端PR交付已完成：用户确认的8份文件形成普通提交`cb9ca6b9edb4414a979571ca003d116bded78297`，标题“build: 升级至 V1.0.4 并排除桌面包移动端 SDK”。8份提交blob与工作区规范化对象一致，6份非进度来源仍与原受测source-r4逐字节匹配；提交后完整集成零错误、README_CURRENT、MAP_CURRENT（140锚点／29能力）及PR文档同步声明通过，完整PR差异检查通过。

   已推送专用分支`codex/task/ai-creation-v1.0.4-20261119`，创建[Draft PR #79](https://github.com/arsenaltj/OrcaSlicer/pull/79)，目标`codex/team/integration`，集成基线`323c6c1c9ca7e5f94c7b7161af64584af0a69f3c`。PR包含原有8个本地提交、本轮版本／打包提交及交付状态归档，覆盖103份文件，保留原始提交历史；没有直接推送或合并集成分支。PR源码身份、最终提交列表、远端当前检查／合并状态以`.tmp/dev/evidence/pr-ai-creation-v1.0.4-20261119/git-pr.json`回执为准。

   非作者复核、维护人合入及对应HEAD的远端候选CI仍须按SOP完成；新版安装／主窗口未验，故保留Draft，不把本机自动测试当作GUI、CI或人工批准。原62/64、符号链接权限跳过及模型信息面板待评审状态保持。本轮没有产品新改动、重建、新GUI或生成调用，包仍标原source-r4身份，不重标为PR提交构建；原“未普通提交／不推送／不建PR”仅为打包阶段历史，由本次用户追加授权承接。两份进度文档在同PR归档，不纳入运行时输入变化。

证据目录：[本机合并及安装包证据](../../.tmp/dev/evidence/windows-installer-v1.0.4-20261119)。`pre-merge.json`及原文／补丁保存未提交评审稿和stash身份，`merge-conflicts/`保存三方及原冲突文件，`merge-resolutions.json`逐项记录取舍，`merge-integration-check.json`保存合并前完整检查，`package-result-r2.json`／日志保存第二轮真实失败，`merge-fix-integration-r3.json`与`merge-result-r3.json`保存补修及最终merge依据，`package-result-r3.json`／实际内容报告保存第三轮扫描拦截，`literal-audit-r3.json`仅记录两项常量的摘要匹配，`package-content-tests-r4.log`保存25项扫描器回归。第四轮交付以`final-validation.json`、`package-result-r4.json`／`package-build-r4.log`、`actual-package-audit.json`、`merge-native-junit.xml`及`ui-lifecycle-tests.log`为准；源码与产物哈希已最终复核。实际安装及新版主窗口GUI未执行，原62/64和模型信息面板待评审状态保持；本轮新增生成0，原3/20预算不变。

---

<a id="creation-model-info-panel-20261119"></a>

# UX/CREATION-MODEL-INFO-20261119：AI 创作模型信息面板（已取消并回退，以下方案仅作历史）

2026-11-23项目会议决定：用户明确仅保留高级“进入工作台”交接修复，其余本地未提交增量全部回退。面板此前曾实施并完成部分验证，现实现、构建引用和13项定向测试已移除，剩余验收不再推进；左对齐也随面板取消。原`MI-03c`作为独立Bug修复及4项回归保留，见[本次决定与验证](#advanced-workbench-handoff-only-20261123)。此前22/22和200%高级实窗只证明旧含面板版本，不代表当前源码仍包含面板。下文2026-11-19原稿保留作历史，不是当前待评审／执行状态。

当前焦点：`creation-model-info-panel-20261119`；本会话单代理，沿用 `codex/team/integration`／`90a91d1ae5d6baa417db42be4445e3a62b164477`。用户明确限定“先不写代码，分析需求方案”，后补充必须读取 Figma 原始参数，只讨论智能／高级模式生成成功后的“拓扑、面数、顶点数、尺寸”面板，其它界面不动。2026-11-19 最新要求为“输出软件开发方案和核心测试用例，我评审后再实施”。状态为**评审稿完成、待用户评审、未实施**；本轮仅扩展既有方案与用例、更新短状态并检查文档，没有修改产品代码或 Figma，没有执行构建、产品测试、GUI 或供应商调用。

返回点：此前 `ai-creation-source-review-20261118` 已形成本地提交 `90a91d1ae5`，原 62/64 项闭合结论、YMV-40／AICR-24 未达标及 AICR-17 精确真实迟到 GUI 回调覆盖边界保持。本次讨论不恢复旧目标、生成预算或远端交付。

## 已核实的需求与设计参数

设计文件 `RT3UGdgNumKCUfWKJ2hhLO`，用户提供的根节点 `252:12824`，实际四项面板为 `252:13531`。官方 Figma MCP 先读取根节点定位，再取得面板完整设计上下文／独立图像，最后用只读节点属性核对原始参数；不是从附件截图估算。2026-11-19 的[原始参数快照](../../.tmp/dev/evidence/creation-model-info-panel-20261119/figma-panel-specs.json)保留来源、节点、读取方法与源码基线。下方检查修复卡片、成功提示、模式按钮、侧栏等均不属于本次产品范围。

| 元素 | 原始设计参数 |
| --- | --- |
| 外框 | 178×124；相对 1440×960 画板位置 (440,16)；固定宽高；圆角 12、corner smoothing 0 |
| 底色与装饰 | 黑色 30% 不透明度；无描边；无生效阴影／模糊／玻璃效果（GLASS 属性存在但 visible=false） |
| 四行 | 每行 178×29，起点 y=6／35／64／93，间距 0；每行左右 padding=12、上下 padding=6 |
| 字体 | PingFang SC Regular，400，12px；行高 AUTO，当前文本框高 17；字距 0；垂直居中 |
| 标签 | 白色 60%；x=12、宽 97、左对齐；相对外框文字 y=12／41／70／99 |
| 前三行值 | 白色 86%，绑定“系统色/前景色/colorprimary”；x=89、宽 77、右对齐至 x=166 |
| 尺寸值 | 同一字体及颜色；文本框 x=-16、宽 182，仍右对齐至 x=166；示例 `62.6*66.0*100.0mm`，无额外空格 |
| 拓扑示例 | 明确为“三角面”，表示展示网格类型，不是闭合、流形或可打印性判定 |

原始约束有两处应按实际节点解释：外框高 124，与上下 padding 6 加四行 29 的算术总高 128 不一致，应保留实际 124 及四行位置，不直接照生成的布局代码推大高度；尺寸行文本框虽从 -16 开始，示例可见字形实际约在 x=53.34～165.25，没有与“尺寸”标签重叠，不能把文本框越界误判成现有视觉缺陷。面数示例 `1,9499,562` 含不规范分隔，不能当作真实统计或直接硬编码；候选采用真实整数每三位分组，属于数据格式口径，面板样式保持原参数。

Figma 逻辑像素按项目既有 `FromDIP` 与 `smart_creation_font` 的 96 DPI 口径映射；12px 对应 9pt，避免当作 12pt 再放大。当前本机 HKLM／HKCU 字体注册及仓库 `resources/fonts` 未发现 PingFang SC，已有 HarmonyOS Sans SC 与系统微软雅黑等，不能把自动回退称为字体完全一致。严格同字体落地仍需可用的对应字体资源，或用户另行明确接受字体替代；本轮不安装、获取或更换字体。

## 最小可行方案与状态归属

结论：**具备可复用数据与共用界面接缝，最小方案是展示层的只读统计浮层。业务影响低；严格视觉一致性主要取决于字体和 GL 叠加实现，不能仅凭源码认定已达标。**

- 智能由 `RedesignCreationModel.cpp:54` 接入、高级由 `AdvancedCreationWorkspace.cpp:1555` 创建并在 `1889` 传入来源绑定，两者共用 `InlineModelGenerationView`。保持原 Host／Session 对生成与输入的唯一所有权；浮层不另设任务、质量检查或持久化状态。
- `ModelPreview3D.hpp:1218` 已在既有后台解析中得到 `bounds`、`triangles`、`vertices`，在 `1396` 安装同一份模型，`2814` 已有三个只读访问接口。只从成功安装的当前预览读取这三个标量结果，新增格式化／绘制，不重新读盘、不重复解析、不遍历大网格计算新指标。
- 拓扑显示当前加载后三角网格的“三角面”；面数使用 `triangle_count()`，不是左栏请求面数／供应商上限，也不是渲染批次或绘制调用数。顶点数使用 `vertex_count()`，即加载后索引网格顶点数，保留 UV／材质接缝等重复位置记录，不取 GPU 展开角点数，也不额外焊接去重；与供应商原始文件统计可能有口径差异。
- 尺寸使用 `model_dimensions()`，按 Orca 当前模型坐标的 X×Y×Z 轴对齐包围盒输出毫米及一位小数。`ModelArtifact.cpp:247` 已做 GLB 米→毫米和坐标轴适配，Assimp 也应用节点变换；不得在面板再乘 1000、再归一化或随相机旋转重算。表示当前生成资产尺寸，不承诺还原参考图片的实物尺寸，也不反向同步工作台后续编辑状态。
- 显示条件复用 `InlineModelGenerationState::ready()` 和当前页可见性，即下载／解析／安装及匹配有效首帧完成后显示。等待、失败、停止、重生成、换上下文、进入工作台或隐藏时隐藏；返回同一有效生成预览时恢复。来源／组／任务／路径／摘要及呈现代次仍沿原过滤规则，防止迟到结果带回上一模型数值。
- 面板锚定现有中央 3D 预览可用区左上；画板 (440,16) 用于相对布局核对，不写成固定屏幕坐标。使用独立显示叠加，不加入主布局挤压画布，不移动模式切换、当前提示、侧栏、按钮或改变相机。精确锚点须在当前真实中央区域按设计与避让约束核对；不能为对齐卡片而顺带重排其它 UX。

为满足真实 30% 黑底、文字透明度和圆角，优先评估在现有 GL 显示帧中复用 `GLTexture` 的 RGBA／alpha 合成：面板内容或 DPI 变化时生成小纹理缓存，普通模型旋转只合成，默认关闭，只有两个创作来源开启。`GLTexture.hpp:109` 已支持 RGBA 原始数据，`GLTexture.cpp:719` 已有 alpha 纹理绘制。普通 wxPanel 的背景／文字 alpha 不能直接假定覆盖底下的原生 GL 内容；若仅与固定背景预混色，模型转到卡片后面时就不能保证 Figma 的真实透明效果。具体显示接缝可限制在 `InlineModelGenerationView.cpp`、`ModelPreview3D.hpp` 及必要的小型显示 helper；暂不改 Contracts、Sidecar、供应商、模型解析、工作台编辑或下游切片算法。该文件范围是方案估计，尚未实施。

## 风险、影响和最小验证

| 风险 | 影响与约束 |
| --- | --- |
| 字体同源不足（当前明确缺口） | PingFang 不可用时字宽、基线和观感不同；不静默替换并宣称与设计完全一致。此限制不影响统计逻辑可行性。 |
| GL 合成与首帧（中） | 须恢复 blend／depth／shader／texture 状态，并保留原有效帧判定；叠加失败不应破坏模型加载／进入工作台。共享预览默认关闭，避免扩到工作台等消费者。 |
| 截帧与缓存（中） | 面板不得写入纯模型缩略图、导出或语义输入；当前缩略图另走离屏模型绘制，仍须验证。缩窗缓存中的卡片若随整帧缩放，会出现位移／重影，需保持叠加与缓存顺序一致；DPI 切换应重建文字纹理。 |
| 长值与遮挡（中） | 178 宽下极大面数或较长毫米字符串可能碰到标签，窄窗口也可能碰到顶部既有内容。维持设计尺寸／字号并只在卡片范围内处理；候选兜底为值省略及悬浮全文，尚未定为需求，不自行加宽卡片或重排其它元素。 |
| 旧数据残留（中低） | 在重试、模式／历史组切换、隐藏恢复、关闭时按原绑定失效，隐藏优先于新内容发布，不让旧数值闪现。 |
| 数据解释（中低） | “三角面”不等于拓扑正常／可打印；显示加载后实际面／顶点与毫米尺寸，不展示请求配额或误用 GPU 顶点，避免与工作台编辑后数据混淆。 |
| 性能／交互（低，待实测） | 统计读取为现有值，无新增网格扫描；缓存内容／DPI 变化才更新，不加轮询、模型复制或新 GL 上下文。只读浮层不截获拖拽／滚轮和键盘焦点，不额外创建模态窗口。 |

## 开发方案（2026-11-19 评审稿，未实施）

### 1. 交付边界与字段规则

交付仅为智能／高级创作页当前生成资产的只读四行卡片。正常值严格沿用上表的尺寸、字体、颜色、圆角和文字坐标；不添加标题、按钮、展开区、拓扑检查、独立刷新入口或新的业务阶段。已有历史／草稿若恢复到同一个创作页内生成预览，也使用同一显示规则；从模型库直接进入工作台仍按原路径，不为了本需求新增创作页历史入口。

| 字段 | 数据与显示契约 | 边界 |
| --- | --- | --- |
| 拓扑 | 当前加载器输出为索引三角网格时显示“三角面” | 不是原文件多边形种类，也不是流形／闭合／修复通过；不启动检查算法 |
| 面数 | 当前成功安装模型的 `triangle_count()`，十进制整数、每三位逗号分组 | 不取请求面数、供应商配额或 GPU 绘制量；不截断为 32 位 |
| 顶点数 | 同模型的 `vertex_count()`，同样分组 | 统计加载后的索引顶点；不焊接去重，也不取三角形展开后的角点数 |
| 尺寸 | 同模型的 `model_dimensions()`，当前模型轴 X、Y、Z，毫米，各保留一位小数；如 `62.6*66.0*100.0mm` | 使用字面量 `*`、小数点 `.`、无空格；相机旋转／缩放不改数值，不二次换单位；非有限值显示 `—`，不编造零值 |

卡片展示的是当前创作页生成资产，工作台中的修复／缩放／配色副本不反向覆盖这些统计。正常值不换行、不缩小字号、不扩展卡片。极端长值的处理见下方待评审决策；数值格式是本方案的明确建议，不把 Figma 的异常面数样例原样写入产品。

### 2. 唯一状态归属、数据流与显隐

```text
原 Smart Host／Advanced Session 的任务与成果
  → InlineModelGenerationState（来源／上下文／任务／成果身份、呈现代次）
  → 既有后台 prepare_model + GUI load_prepared_model
  → 当前 ModelPreview3D 的现有三项统计
  → 匹配的有效首帧使原 state.ready() 成立
  → InlineModelGenerationView 投影四项显示值
  → 当前 GL 画布最后合成只读 RGBA 卡片
```

Host／Session 继续拥有任务与恢复资格；现有 State 继续拥有当前展示身份与就绪判断；Preview 继续拥有解析后的模型及统计。新 helper 只负责文案格式、几何布局、栅格缓存与绘制，不持有第二份 Job、网格或业务状态。标量／字符串缓存仅用于避免重复栅格化，不能成为成果有效性的依据。

| 原状态／动作 | 面板行为 |
| --- | --- |
| 无模型、2D 阶段、生成／下载／后台解析、AwaitingFirstFrame | 不显示；收到远端 ready 或完成 CPU 解析都不能提前显示 |
| 当前资产有效首帧匹配、原 ready 成立、创作页呈现 | 从当前 Preview 一次读取统计并显示；在现有首帧保护撤去前请求包含卡片的重绘，不新增等待条件 |
| 失败、停止、重新生成、重试本地加载、绑定／成果身份变化 | 先使旧卡片不可绘制，再沿原清理／重试路径处理；禁止旧纹理闪回 |
| 隐藏、进入工作台、最小化 | 随原页隐藏或暂停绘制；不轮询、不为了卡片继续动画 |
| 返回同一有效创作预览 | 重核原绑定和 ready 后恢复；不能只凭上次纹理存在即显示 |
| 纹理或字体栅格失败 | 本帧跳过卡片、记录一次必要诊断；模型及原完成／进入工作台资格不因此变为失败。该故障仍计为面板验收失败，不能称需求已完成 |

来源、组／上下文、epoch、任务、路径、SHA、外观及呈现代次仍按原逻辑过滤。面板不重新计算文件摘要，也不放宽原首帧判定。清空卡片／替换文字应在原 `apply_snapshot`、`retry_preview`、`invalidate_context`、`set_presented` 和 `shutdown` 生命周期内完成；重复快照不重做格式化／纹理上传。

### 3. 拟修改文件与依赖方向

| 文件／接缝 | 拟改动 | 限制 |
| --- | --- | --- |
| `src/slic3r/GUI/Redesign/InlineModelGenerationView.cpp` | 从现有 ready／可见性投影卡片；模型安装／清理、首帧、隐藏恢复、DPI 和销毁时同步显示数据 | 智能和高级在这里共用一次接入，不复制两套统计与状态 |
| `src/slic3r/GUI/AI/ModelGeneration/ModelPreview3D.hpp` | 增加默认关闭的可选显示层数据／清空入口及正常帧、缩窗缓存帧的最后合成点；沿当前上下文安装、释放小纹理 | 入口只接收已格式化的显示数据与位置，不接收 Host／Session／Job；不向通用 Preview 引入 Redesign 业务依赖 |
| 同目录必要的小型显示 helper（拟名 `ModelInfoOverlay.hpp`） | 承载四行布局常量、文本测量、RGBA 栅格与缓存；可复用 `GLTexture` | helper 归 GUI 显示层，具体文件名在实施时随已有组织收敛；不新建服务或公共 AI Contract |
| `tests/slic3rutils/test_inline_model_generation.cpp` 及必要的显示 helper 定向用例 | 保护原就绪／失效／迟到隔离及新数值格式边界 | 若新增测试文件，同步现有 `tests/slic3rutils/CMakeLists.txt`；不以源码字符串断言替代行为测试 |
| `Docs/architecture/PLATFORM_ARCHITECTURE.md` 对应共用展示段落 | 实施后补充卡片的数据口径、默认关闭和消费者范围 | 保持当前 owner／边界；仅确有锚点／模块映射变化才同步 review-map 和生成区 |

正常情况下无需修改 `RedesignShell.cpp`、`RedesignCreationModel.cpp` 或 `AdvancedCreationWorkspace.cpp`，也不改加载器、Contracts、Sidecar、供应商、历史格式、工程持久化、Plater 和切片算法。若为位置适配确需调用方提供局部锚点，只允许面板位置参数；若必须重排现有中央控件或扩大 GL 画布，则已超出当前最小方案，先作为评审变更明确记录。

### 4. 透明合成、缩窗缓存与生命周期

1. GUI 线程以现有统计值、文字、字体、DPI 为内容键生成一张小 RGBA 纹理。按真实 alpha 绘制黑 30% 背景、白 60% 标签与白 86% 值，圆角 12；明确栅格数据和混合函数采用相同的直通／预乘 alpha 约定，避免黑边或二次变暗。正常旋转帧只合成，不测字、不重新栅格化或扫描网格。
2. 正常预览顺序为“纯模型绘制 → 原纯模型整帧缓存捕获 → 卡片合成 → 原尺寸／可见性校验 → SwapBuffers → 原首帧通知”。原缩窗路径为“复用纯模型缓存 → 按当前画布与 DPI 重合成卡片 → SwapBuffers”。卡片不先烘进整帧再二次绘制，避免缩放旧文字和双重透明。只在启用卡片的创作预览使用该逻辑。
3. 复用当前 GL 上下文、`GLTexture` RGBA 加载和 alpha 纹理绘制；保存／恢复实际改动的 blend、depth、shader、texture、viewport 等状态。拓扑／面数显示不改变模型、光照、导航器、相机或有效首帧判据。
4. `cache_library_model_thumbnail` 的离屏模型输出和其它模型截图／导出入口保持纯模型；界面证据截图则正常含卡片。核对 `m_resize_frame_texture` 的导航消费者，保证创作卡片关闭时原帧消费完全沿旧行为。
5. DPI／字体变化使文字纹理失效并按新比例重建；只改变窗口位置不重建内容。模型失效先清显示数据再重绘；删除 GL 资源在所属 GUI 线程和有效上下文内沿现有释放时机执行，不新增线程、计时器或 GL 上下文。
6. 卡片作为画布绘制内容，不新增覆盖原生窗口；拖拽、滚轮、右键和键盘焦点沿原画布行为。若评审接受全文 tooltip，仅以局部悬停更新画布提示，不消费原鼠标事件。

该顺序是拟实施方案，尚未通过编译或 GPU 验证。实施若发现现有渲染路径不能保持纯模型缓存与末端叠加分离，应先在本范围内修正接缝，不能通过关闭透明、改变首帧门槛或污染缩略图绕过验收。

### 5. 三项需评审的细节与推荐处理

| 项 | 当前事实 | 本方案建议／验收边界 |
| --- | --- | --- |
| R1 字体资源 | Figma 要求 PingFang SC Regular 12px；当前本机／仓库未发现对应字体 | 继续以原字体为目标，实施前明确可用资源。若接受项目现有字体替代，必须记录为设计差异；没有明确接受就不静默替换，也不声称 UX 完全一致 |
| R2 长数值 | 固定 178 宽，设计仅给正常样例；尺寸文本框跨出左边界但样例字形不冲突 | 正常值按原文本坐标右对齐；仅当实际字形会碰到标签或超出卡片时，在卡片内省略值并悬停显示完整的格式化值。保持字号／面板尺寸，禁止碰到标签；此为待评审的新增边界规则 |
| R3 当前中央区定位 | 设计面板画板坐标 (440,16) 已核实；当前高级页 modes/status 处于 GL 预览上方，不能把画板坐标直接当屏幕坐标 | 推荐以现有 3D 可用画布左上为锚点，候选内边距 16 DIP，左右模式相同且不移动其它控件。该 16 DIP 及其与设计画板 (440,16) 的等价关系尚未核实，须作为定位决策评审；若要求严格画板 y=16 而现有原生区域无法覆盖，另行明确差异／最小面板承载方式，不擅自重排其它 UX |

R1 影响字体完全一致的承诺；R2、R3 需在本方案评审时收敛。其它卡片原始属性按已核实的设计执行。定位未定不影响统计数据可复用的结论，但不能因此把“统计可行”写成“全部 UX 已能原样落地”。

### 6. 实施顺序与验收产物（评审通过后）

1. 固定本节范围及 R1～R3 结论，在既有主计划登记实施基线；确认当前预览消费者及默认关闭条件，不顺带重构大文件。
2. 增加小型显示格式／栅格 helper，用已知简单几何和数值边界确认字段语义；复用已解析的标量，不新增网格处理。
3. 在共享 `InlineModelGenerationView` 接入显隐与失效，先保证两个来源在有效首帧后读取同一模型数据。
4. 接入 GL 正常帧及缩窗缓存末端叠加，完成 alpha、DPI、释放和输入透传。仅卡片变化，原按钮／侧栏／相机不动。
5. 源码稳定后单 writer 复用本 checkout 的 `dev.ps1` 做定向 C++ 测试和 Windows 增量运行文件准备；不在构建中修改源码。
6. 用完整匹配的 EXE／DLL／资源及独立数据目录，在真实 Orca 主窗口按下表验证；先复用已成功的智能／高级真实资产与副本，不自动新增付费生成。受控迟到／失败注入只能算对应自动证据，不能冒充真实供应商或实窗全链路。
7. 逐项记录通过／失败／未覆盖、源码及产物身份、截图／日志、DPI／GPU 条件及剩余限制，复核 diff 后更新既有维护说明与进度。回退只撤销本卡片的调用、绘制及 helper，不迁移或回滚用户模型／历史。

拟用的定向命令如下，**仅列计划，本轮没有执行**；新增标签须先注册且不能以零匹配称通过：

```powershell
./dev.ps1 Check
./dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel 'InlineModelGeneration|ModelInfoOverlay|ModelHistoryOpen|ModelPreviewLoad|PreviewFreeze'
./dev.ps1 Run -NoLaunch
```

`ModelInfoOverlay` 为拟新增 helper 行为标签；只纳入本次实际改动涉及的用例。构建与运行沿 `.tmp/dev/{build,run,data}`，保留用户现有运行实例、原始模型和工程。若确有契约／架构边界／runtime 变化，执行 `scripts/verify_ai_integration.py --json` 并同步相应映射；当前方案无这些变化，不把全量架构／测试／冷构建加入前置。实窗启动仍遵守已有平台拒绝记录，不重试或绕过未解除拒绝。GUI 证据不能由 `Run -NoLaunch` 或自动测试代替。

## 核心测试用例（MI-01～MI-08，24 个子例，全部待执行）

保留前轮 8 个编号，每组细化 3 个核心子例；这些是验收范围，不是当前通过记录。A=原生自动行为／格式测试，G=匹配 Windows 真实主窗口操作，I=独立 fixture／资产清单核对。共用前置：源码与运行文件完整匹配；隔离数据和样本副本；普通中文环境；原始资产记录摘要；字体与定位按 R1～R3 的最终结论判定。

| 编号 | 前置／输入与操作 | 预期结果／判定依据 | 验证 |
| --- | --- | --- | --- |
| MI-01a | 在智能创作页恢复一份既有真实成功资产，等待当前模型有效首帧 | 只出现四项；数值匹配独立资产清单和当前加载口径，卡片依附该预览；没有新建生成任务 | G+I |
| MI-01b | 在高级模式选已有成功组并展示 3D 阶段，完成首帧 | 与智能使用同一规则和样式；数据属于所选组的当前成果；2D 四图区不出现卡片 | G+I |
| MI-01c | 定向模拟卡片栅格／纹理准备失败，或单个尺寸数据非有限 | 不显示伪造值、不崩溃；非有限尺寸为 `—`，纹理失败跳过卡片；模型仍按原 ready／按钮资格运行；面板故障记失败 | A；可控条件下补 G，不冒充 GPU 故障实测 |
| MI-02a | 依次停留空态、生成、下载、CPU 准备完成、AwaitingFirstFrame；再提交匹配首帧 | 前述阶段均无卡片；仅匹配首帧使原 ready 成立后显示，不由远端 ready／100% 进度提前触发 | A+G；细粒度阶段以 A 为准 |
| MI-02b | 从已有显示切换到新的生成／失败／停止快照；检查取消后迟到结果 | 旧卡片立即失效，终态／非当前资产不残留数字；不更改原错误、停止和重新生成入口 | A+G；未能实窗触发的终态单列 |
| MI-02c | 用缺失／损坏模型副本触发本地加载失败，恢复副本后走既有“重新加载预览” | 失败时隐藏；重试不闪旧值，新有效首帧后重建；不额外调用供应商或重置原任务 | A+G |
| MI-03a | 智能→高级组 A→组 B→智能，并展开／关闭已有历史栏后返回同一预览 | 四项始终属于当前来源、上下文与资产；同一绑定恢复时才恢复其卡片；历史栏本身不新增入口或改导航 | A+G |
| MI-03b | 对来源／组／任务／路径／SHA／外观／epoch 分别制造替换；交错送达旧准备完成和旧首帧回调 | 旧事件不发布卡片，不使新模型提前 ready；重复相同快照不反复格式化／上传纹理 | A；G 补快速切换观察，分别记录证据 |
| MI-03c | 当前生成模型→显式进入工作台→在副本上缩放／修复→普通导航及原“返回AI创作”流程 | 工作台不出现本卡片；创作只读／恢复资格保持；返回显示绑定的生成源资产统计，不能误用编辑副本 | G+I |
| MI-04a | 无 UV／法线拆点的已知 OBJ：8 点、6 个四边面、20×30×40mm 盒体；加载并旋转 | 拓扑为三角面，面数 12、顶点数 8、尺寸 `20.0*30.0*40.0mm`；不把原始 6 个多边形写成面数 | A/I；G 核对显示 |
| MI-04b | GLB 已知节点缩放样本：局部尺寸 0.01×0.02×0.03m，节点缩放 (2,3,4)；另核对多网格及 UV 拆点立方体样本 | 按现有轴转换尺寸为 `20.0*120.0*60.0mm`；多网格完整汇总；24 索引顶点／12 面的拆点立方体保持 24 点，不能显示焊接 8 或 GPU 展开 36；不二次乘 1000 | A/I+G；fixture 应按加载器保留索引的规则独立确认 |
| MI-04c | 纯格式输入 999、1000、2147483648、64 位大数；尺寸 (62.64,66.01,100.0)、无效值及接近零值 | 分别 `999`、`1,000`、`2,147,483,648`；大数无溢出；正常尺寸 `62.6*66.0*100.0mm`；无 NaN／Inf／负零字样，不把未知值当 0 | A |
| MI-05a | 在 100%／150%／200% DPI 展示同一资产，并跨屏切换后返回 | 设计逻辑尺寸178×124、圆角12及12px字体不变；对应设备像素约178×124／267×186／356×248，边界仅容许取整；新DPI纹理清晰，无双重缩放 | G；逐 DPI 截图／量测 |
| MI-05b | 调整到当前产品支持的窄窗口、连续拖动窗口边缘；展开／收起历史区、最小化／恢复 | 卡片按已评审锚点定位，不推挤或移动已有控件；缓存帧与新帧中卡片不缩放／重影／闪旧字；隐藏无新增动画 | G |
| MI-05c | 用定向格式／显示输入给出超过77px的整数和超长三轴尺寸，悬停值区域 | 按 R2 最终结论处理；推荐省略且全文提示完整；正常样例仍原坐标，极端值不碰标签／越卡片／换行／改变字号，提示不抢输入 | A+G；不靠制造巨型模型测试排版 |
| MI-06a | 在同 DPI 和确认字体条件下对照 Figma `252:13531`；逐项量测卡片与文字位置 | 外框178×124、圆角12；行y6/35/64/93，文字y12/41/70/99，标签x12、值右端166；高不得变128；PingFang Regular12px，字体未满足即不得判“完全一致” | G+Figma原始参数；字形栅格差异单列 |
| MI-06b | 将模型放大／旋转经过面板后方，并分别观察空背景、彩色实体后的底色和四角 | 背景为真实30%黑色合成，标签／值分别60%／86%白；无不透明矩形、黑边、阴影／模糊或二次混合；模型显示无GL状态污染 | G；固定相机与相同底图对照 |
| MI-06c | 从卡片区域开始左键／右键拖动、滚轮缩放、Tab往返；持续旋转模型 | 画布原交互正常，卡片不抢焦点／拖拽；四项数值不随相机变化，纹理只复用 | G |
| MI-07a | 交替两模型／两模式30轮，穿插10次尺寸／DPI变化，观察资源安装释放 | 无旧数字、崩溃或逐轮增加的卡片纹理／对象；实例内卡片资源有界，销毁后按原上下文时机释放 | G+调试资源计数；总进程内存仅辅助 |
| MI-07b | 在后台解析、等待首帧、卡片已显示三种时机分别关闭隔离窗口或失效上下文 | 异步回调不能访问已销毁对象；纹理不跨上下文释放；正常退出，无新增GUI等待／残留后台任务 | A+G；按实际可达阶段单列覆盖 |
| MI-07c | 同机、同资产／相机分别测卡片开启前后正常旋转和连续缩窗，核对纹理重建次数 | 稳态帧不重新读盘／解析／测字／上传；无新增定时器／线程／GL上下文；记录CPU提交、纹理更新时间与帧间隔的P50/P95，排除SwapBuffers等待，不预先宣称性能通过 | 代码复核+G测量；不启动旧性能专项 |
| MI-08a | 卡片显示时走原缩略图生成与既有模型导出／下游读取，核对原始及输出 | 模型库缩略图／纯模型截图不含卡片，界面证据截图正常含卡片；几何、尺寸、材质及消费者结果不因卡片改变 | G+I；不要求非确定性导出文件字节完全一致 |
| MI-08b | 打开工作台及其它复用ModelPreview3D的入口；普通导入、旋转、撤销／恢复到原工程 | 这些入口默认无本卡片；原输入、工作台交接、工程状态及手动操作保持；不把编译通过当GUI无回归 | G；只覆盖本次实际共享消费者 |
| MI-08c | 对上述查看／切页操作前后比对隔离任务记录、源模型摘要和预设／工程；检查请求日志 | 没有本需求新增的生成／分析／下载调用、历史字段或持久化写入；允许原摘要／UI状态按既有行为更新，不误报全部文件零写入 | G+I；不读取或记录凭据 |

### 验收与待评审状态

- 功能验收：MI-01～04、MI-06c 的目标行为成立；两个模式共用同一实现、只显示当前生成资产；卡片异常不改变原业务资格。
- 视觉验收：R1～R3 结论有记录；MI-05、MI-06a/b 通过匹配 Windows 实窗验证。字体替代、位置偏离或特定 DPI 未验均单列，不能将源码属性相同称为整体 UX 完全一致。
- 影响验收：MI-07、MI-08 确认无过期数字、资源失控、输入阻挡、截图污染或共享消费者回归。只记录已测 GPU／DPI／模型；不外推跨平台、其它GPU或实物打印。
- 结果归档：每个子例记录证据类型与通过／失败／未覆盖，不用自动注入替代尚缺的真实窗口路径，也不借用旧任务通过数。全部24项当前均为**待执行**。

未结：待用户评审本开发方案、核心用例与 R1～R3；字体资源、长值及定位决定未收敛，产品实现和全部产品验收未开始。下一步依评审结果修订或在明确授权范围内实施。当前只校验文档内容、参数、用例编号／引用及 diff；没有产品行为或架构变化，不修改平台维护说明／review-map，也不运行构建、产品测试或架构集成回归。本项不承接旧 3/20 生成预算，不自动提交、推送、开 PR 或打包。

---

<a id="ai-creation-source-review-20261118"></a>

# MAINLINE-BUGFIX-001 补充：AI 创作与 Sidecar 源码审查（2026-11-18）

当前焦点：`ai-creation-source-review-20261118`；本会话单 writer，`codex/team/integration`，实施基线`d652b772abc137122aed45b30dcb1df4ea5f3236`。用户已批准按[统一开发方案](#ai-creation-unified-design-20261118)实施和验收，并于2026年11月19日追加普通本地Git提交授权；本轮归档56份相关代码、测试及文档，准确提交身份见[本地提交回执](../../.tmp/dev/evidence/ai-creation-source-review-20261118/git-commit.json)。原64项按既定方法62项闭合，2项视觉相关条件未通过；不推送或打包。证据：[本机实施与验收目录](../../.tmp/dev/evidence/ai-creation-source-review-20261118)。

11月19日本地提交交付（同编号／本会话／原分支）：用户明确要求“提交本地修改的代码，形成代码提交记录”，取代此前本轮“不提交”的阶段限制。范围为54份产品代码、测试及维护文档，加主计划与短状态共56份文件；保留此前暂未归档的同任务进度记录，未包含忽略目录中的运行树、模型、图片、配置及完整日志。提交前77份受测来源SHA逐项匹配最终实窗收据，其中覆盖全部54份非进度变更；本轮只更新两份进度文档并检查Git范围、blob、空白及敏感内容，不改变产品输入，不重复构建／产品测试／GUI或供应商调用。复用既有459项Python定向验证、最新59/59原生回归及匹配完整运行树，交叉原生计数不累加；文档同步包括平台维护说明、review-map及原子能力README。YMV-40的供应商原始视觉偏差、AICR-24联合条件未满足和AICR-17精确真实迟到完成GUI回调覆盖边界均保持，不能写成64/64通过；预算仍为3/20、无实物打印。最终提交SHA、父提交、文件／blob及验证映射由忽略的`git-commit.json`记录，避免为回填SHA重复提交；不自动推送、建PR、打包或新增生成。

11月19日13:18～13:22剩余视觉验收复核：沿原YMV-40／AICR-24复用成功任务`4fdda6d4`，逐一检查冻结front／left／back／right、供应商原GLB、产品GLB和232～235原实窗方向图。原始与产品GLB的37,723,540字节BIN完全相同，几何索引、UV、材质、4096²贴图及原节点不变，仅增加既有正值等比缩放／摆放根节点；归一化顶点最大差`1.6653e-16`。使用既有本地光栅器从两份未修改GLB分别生成四个768²基础色方向图，四组PNG逐字节相同、差异像素均0；原始模型自身已显示双侧蓝前臂及缺失的背包蓝三角，和原实窗一致。安装版真实客户端在断网保护下重放原四图编码，解码SHA逐一匹配原冻结输入、front主图及left／right／back具名字段正确；此为离线编码检查，不冒充新的供应商请求或实窗。两处视觉偏差定位在供应商返回的产物中，本地GLB保存／摆放没有新增这些变化；仍不能推断厂家内部是否及如何融合每张图。完整[资产比较收据及四向图](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/visual-attribution-20261119/artifact-comparison.json)、[输入编码收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/visual-attribution-20261119/frozen-view-encoding.json)及[三阶段对照图](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/visual-attribution-20261119/input-provider-product-contact.png)保留。200份受保护文件前后SHA相同，其中来源110/110通过；原任务、四图、GLB、工程／G-code及Sidecar日志未改。当前结算仍为**62/64项闭合**：40已执行但视觉不达标，24其余子项有证据、联合条件随40未满足；这两项不是等待再次开窗的未执行步骤。没有产品代码变化、构建、重复产品回归、新GUI动作或供应商调用，预算保持**3/20**。本次范围的剩余只读核验已完成，质量通过须有改善后的真实产物再按原标准复验，不能从接口／可切片成功推出视觉通过；原精确真实迟到完成GUI竞态覆盖边界保持。

11月19日12:25～12:36本地化补修实窗收口：用户独立打开NoLaunch`122055-854`的Orca19580／Sidecar46948，367～388复验原套图和中文超时。仅延迟真实image capability处理线程150.669秒，其他GPT目录请求正常；12:32:50显式释放，所有自有暂停已恢复。377截图及378文本／截图显示“模型服务响应超时。请先确认服务端没有遗留任务，再手动重试以避免重复计费。”，2D禁用、172字节描述／多色写实／四图保持，YMV-37新版W通过；376仍在可见提示出现前，不作中文提示证据，365误抓Codex窗口排除。恢复后的首次3D准备因延迟草稿保存造成`revision_conflict`，380中文安全拒绝、零任务；384新建再385重开原组取得最新revision，387 Tripo四图prepare确认／388 Escape取消通过。此段证明故障后恢复，不替代此前347～350图像失效态的独立3D证据，不外推暂停期间可prepare。12:36普通Alt+F4，两进程退出码均0、无残留及dump。预算仍**3/20**，本实例零新增2D／3D生成。最新59/59回归、原生身份`8297a69c…`、EXE／DLL与18/18模块匹配；来源110/110、原工程/G-code、新旧GLB／独立导出及冻结四图保持。隔离智能旧Job仅耗时／材质投影刷新，其余字段／attempt与保留源一致；第三stopped Job重载规范化材质建议、持久停止标记和0.0→0，内存逆向这三处后精确复现原SHA，不改文件或期望哈希。首轮审计脚本字段／大小写误报及实际状态差异均保留原失败，最终断言通过后另写[本地化实窗及最终保护收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/localized-live-final-verified-20261119.json)，不把隔离Job状态文件一概称为字节不变。

11月19日11:44～12:14补修版实窗：用户独立打开匹配NoLaunch`113922-316`的Orca46380／Sidecar44992，335～342完成GPT→YOYO→GPT与Tripo准备／取消，原`gpt-image-2`绑定、172字节描述／风格／四图恢复，YMV-09新版W通过。347～350取得2D能力超时、生成禁用时Tripo四图prepare／确认／取消；第三次故障注入仅暂停一个真实HTTP处理线程，12:00:36～12:03:36 watchdog恢复，真实prepare200在12:03:39，证明图像失效状态下3D独立准入，不声称prepare发生于暂停期间。前两次未命中线程，原失败收据保留；346截图仍在超时前，不作超时证据。为在同会话触发旧stop观察锁，351～356按原20次预算追加1次YOYO四图job`7c5b4a77-ef43-45d2-8ada-771d5294f0d8`／task`1514843403648532480`，默认面数0／原Hy-3D-3.1-PC-YOYO／1 attempt，12:08:00主窗口停止，本地stopped、无下载／发布。357～364完成停止后历史恢复、新建空白可编辑、原组描述／风格／四图恢复及Tripo再准备／取消，两项补修W闭合。预算累计**3/20**，其他2D／GPT／Tripo／智能零新增。来源110/110、此前4个Job、原工程/G-code、新旧GLB／导出及三任务冻结四图哈希保持，无dump；12:14普通Alt+F4，Orca和Sidecar退出码均0。完整[本轮实窗与保护收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/patched-window-live-acceptance-20261119.json)。347新见能力超时英文直接显示，沿YMV-37／A-05把该Host错误回调接入现有本地化，未增加状态或接口；新增两作用域的原生行为回归正在验证，本地化补修新版W仍未验。AICR-17精确真实迟到完成回调、YMV-40视觉偏差及AICR-24联合结论保留；不追加生成、不用替身冒充真实回调。

11月19日10:51～11:22续验：用户独立重开后接手Orca40204／真实Sidecar44008，未重试助手启动。322～325由主窗口确认新增YOYO四图job`a665ec53-791e-48c4-8836-b3edb7ebb83a`／task`1514829030645186560`，仅1 attempt，11:10:21点击停止后本地终态stopped，四图／描述／风格保留。只读上游11:11仍in_progress、11:17已completed，本地Job哈希未变且没有下载／发布；没有把上游结果注入UI，不冒充真实迟到回调完整W。原20次授权实际累计**2/20**，本轮没有2D／GPT／Tripo／智能新增调用、不自动补单。326～331以115秒watchdog仅暂停一个真实YOYO图像目录HTTP处理线程，UI显示图像不可用且其他目录／草稿／组真实HTTP200；全部线程已恢复，但Tripo准备因下面的停止标记缺陷未取得，不称AICR-02通过。来源110/110、原工程/G-code、新旧GLB及导出保持，无dump；11:22正常关闭程序和Sidecar后补修。证据：[本轮保护与真实请求](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/resumed-window-final-20261119.json)、[只读上游观察](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/stopped-real-task-provider-observations.jsonl)、[单请求超时收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/image-request-delay-receipt.json)。

本轮缺陷与补修（YMV-09／AICR-17范围内）：GPT→YOYO→GPT将隐藏design_model清空，四图与原提交输入误判失配；停止终态后重开历史重置Monitor却保留旧stop/request，页面持续禁用。已沿AdvancedCreationSession恢复当前组提交草稿绑定模型，保留独立输入修改守卫；Host换组／新建同步清理临时停止观察身份，持久收据及原任务不删。4项新增原生行为回归覆盖双供应商往返、输入变更、跨组／新草稿隔离和停止后重开／新建；CppTest`20261119-113543-134`相关**54/54通过**，完整集成、139锚点、README生成区及diff检查通过。首次`112947-451`构建退出0，但构建期间维护文档变化触发来源快照保护、没有执行测试，该失败记录保留；固定文件后重跑通过，不覆盖旧失败。平台说明及映射已同步，目前准备完整NoLaunch，新版实窗尚未通过；本轮不追加真实生成、不改新任务默认选模或恢复旧任务。

最新续验结算（11月19日09:53～10:33）：沿原编号补充15项离线边界断言及3项原生真实HTTP回调测试，分别15/15、`20261119-102135-154`相关11/11通过；原444项与新增15项按文件去重为459项，原生与旧117/61交叉不相加。本轮只增补测试，生产源码／运行身份仍匹配NoLaunch`20261119-012749-867`。281～311补验YOYO确认取消零新建、真实Sidecar无响应期间智能／高级本地成果打开、目录在途切智能且迟到响应不抢页；10:31正常关闭Orca13072及其Sidecar40708，退出码均0、无残留窗口及dump。来源110/110、旧四份工程／G-code、本次GLB及两份导出、四图哈希均保持，预算仍**1/20**。完整结果见[续验与保护证据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/remaining-acceptance-20261119.json)及[64项逐项对照](../../.tmp/dev/evidence/ai-creation-source-review-20261118/review.md#implementation-evidence-20261118)。

补修版运行准备（11月19日11:39～11:43）：NoLaunch`20261119-113922-316`五步PREPARED，19,655项安装文件及Python3.12.13／Pillow12.2.0／YOYO原生检查通过。源码快照`b90e0830d4497d43bd7df30384f72df87c4eb3e081cf1bc621c1ded5003199d9`、原生`f5ebe6c677073552b735dd225dc76fe3e2dd1c1ad4c3f9db428a3837c7c94300`，与54项受测原生及5份本轮代码／测试文件匹配；EXE`650068ff0244…`、DLL`55af47d6851d…`与构建一致，18/18生产Sidecar模块保持。来源110/110、原工程/G-code、新旧GLB／导出和新任务冻结四图哈希不变，无dump。首次保护脚本把Job内相对四图路径按cwd解析，产生缺失误报，原收据保留；改为原Job目录解析后同一期望哈希全通过，没有改素材或覆盖失败。最终[补修版及保护收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/stop-navigation-remediation-verified-20261119.json)；此后仅进度文档变化，不改受测原生输入。没有重新启动GUI或追加生成。

当前缺口及计数：原64项按既定A/N/W/P分层方法**62项已闭合，2项未闭合**，分别`YMV-40`已执行但视觉不达标、`AICR-24`联合条件随40未满足。13:18～13:22已复核输入编码、原始／产品GLB及独立四向视图，确认两处视觉偏差在供应商原始产物中已经存在，原始与产品四向渲染差异像素均0；不是等待再次开窗的未执行步骤。`YMV-37`中文超时新版W已通过，YMV-09及停止后历史／新建补修已有匹配新版W，`AICR-02`图像失效态／Tripo独立准备已覆盖。`AICR-17`按匹配原生代次／迟到回调N和代表性的真实停止、模式／历史／新建W分层结算核心行为；精确真实迟到完成回调未向GUI投递的事实继续保留，不能声称已完成该精确竞态W，也不从原N/W用例新增额外付费全排列门槛。这是对本轮新缺陷修复后按原方法结算，不删除旧失败或降低回调保护断言。本机`dpi=2`及普通／窄窗／键盘已覆盖18，不增加所有其他DPI门槛。当前实窗补修及剩余只读核验已收口，无需再次开窗或确认既定需求；质量两项须有改善后的真实产物再按原标准复验。不追加生成、改供应商融合算法或恢复已暂停目标，旧平台启动拒绝不重试／绕过。

12:18～12:22本地化补修：仅将AdvancedCreationFeatureHost能力查询错误回调接入既有ModelGenerationStatusText，保留各scope快照失效、序号／存活守卫与中文版本不匹配提示；没有变更能力、协议、参数或付费路径。新增1项参数化原生回归分别覆盖image／geometry、原始英文和端点不泄漏、会话及禁用保护，CppTest`20261119-121824-515`相关**59/59通过**（与此前54及其他原生套件交叉，不累加）。NoLaunch`20261119-122055-854`五步PREPARED，19,655安装项及18模块匹配；来源身份`2d9a71305e32174b2123b06e311c3db7f7db5f6ed4eec77273b0d372afc82677`、原生`8297a69cd952ec7881c9e45bc9c5504d4f04c771139eed611907df2bbcece1c1`与受测输入一致，原资产和三个真实Job哈希不变。完整集成、139锚点及README检查通过；[59项与运行身份收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/capability-localization-prepared-20261119.json)。已请求用户独立重开现成隔离版本以补YMV-37中文超时W；未再次尝试助手启动，没有增加生成，预算仍3/20。

此前真实生成结算（11月19日09:21～09:53）：用户独立打开匹配NoLaunch`20261119-012749-867`的隔离Orca13072／真实Sidecar40708。216～280完成高级YOYO默认面数四图真实生成及同产物消费者验收，`YMV-39`端到端通过；`YMV-40`已检查资产、四方向及本地操作，视觉细节存在偏差，不标完全通过。来源110/110、旧四份工程／G-code哈希不变，无dump；实际新增3D为**1/20**，2D／GPT／Tripo／智能均零新增。完整任务、输入、产物及导出校验见[真实生成最终证据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/default-faces-real-generation-validation.json)。当时保留的窗口已在本轮完成正常退出。

上一轮实窗结算（11月18日23:32～23:59，11月19日归档）：用户独立打开补修隔离窗口Orca32668／真实Sidecar45160，匹配Run`20261118-232939-117`及14/14改动模块。147～166通过原智能历史Return／Space／Numpad_Enter打开，Ctrl+Return不误打开、Tab可离开和返回；原生日志三次明确读取原job749597de的GLB，工作台复用已有本地partition，不把派生ID查询404误当原GLB失败。173～181通过1185×981横向滚右/滚左、两侧可达、检查详情及键盘/鼠标折叠展开；旧111截图保留，撤销“永久裁切缺陷”判断，不做整体布局重构。200～214完成启用分页四按钮键盘、首末边界及智能页重挂；215恢复1560×992。详见[键盘及窄窗证据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/keyboard-pagination-live-validation.json)。

保护及调用：来源110/110哈希不变，隔离110原件仍仅智能job的`image_metrics`/`smart_elapsed_seconds`只读投影及summary缓存变化，原GLB/OBJ/设计图/attempt不变。为两页验收，经真实窗口本地导入两份既有隔离GLB，副本哈希一致；新增import/原生分区是本地派生资产，没有新增远端任务。本实例11条HTTP均GET、零POST，生成预算0/20；四份原生工程/G-code证据摘要与此前一致，前后G-code SHA均`8382449c22b1512032da5fdbb92e0a5280b39d24ce10b68252652bdbf3168666`。应用及Sidecar响应、隔离目录和运行树未见dump；本实例仍运行，不称退出路径通过。

实施及自动验证：旧高级隐藏宿主与失败记录专用显示链已退役；高级2D/3D能力分域、原生目录类型/错误回调、作用域目录并发与账户隔离、锁外验模/旧响应下载、同任务终态复用已实施。此前Python定向365通过、原生187/187；历史卡片键盘补修CppTest`20261118-232253-417`相关62/62，与187不重复累计。Sidecar合同4个陈旧测试按现行终态诊断/准备建议/提交不重诊断规则迁移，强化原资产/任务号/报告及重复409，`20261118-232727-480`为82/82；旧5失败/4出错及缺PIL环境失败日志保留，不继续列为当前失败。当前产品以最新444项回归加新增15项边界为准；本轮未改产品源码，增量构建仅用于新增原生测试，没有重跑无变化产品套件。集成/架构原检查证据保持，维护文档随代码已同步。

最新正式变更（2026-11-19，用户已授权实施并继续真实生成验收）：`R-01/05` 的 YOYOClaw 单图与四图均改用供应商默认面数，不发送未知面数字段，不再以百万面协议认证阻断；四图按现有外部脚本的 `image_base64`＋`multi_view_images[{view_type,view_image_base64}]` 接入。实际目录的最新版数字选择、冻结及完整成员资格复核规则保持；不再要求用户确认模型映射或版本。不预判供应商图片／请求限额，直接提交并展示真实接口错误，保留本地输入完整性及付费防重复保护。用户明确不支持旧版回退，`D-05` 已精简旧 pending 兼容清空；明确不会现场使用随包调试 CLI，`D-06` 已移除安装项，保留工程源码及测试。高级 YOYOClaw 四图最多20次，当前已用1/20；无新增2D/GPT/Tripo或智能生成预算。

供应商历史证据：此前 Hy-3D 官方原生文档核对及网关未确认记录保留于[官方核对证据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/hy3d-official-protocol-research.json)，不把原生协议当网关认证。原网关文档访问被workflow拒绝，未换入口绕过；上述最新决定已取消取得网关面数／映射／限额说明的执行前置，不再沿旧门槛等待。

11月19日用例变更（原编号不变，覆盖下文旧审批稿相应表述）：`YMV-15`改验不预判供应商大小／包络限制，实际413等错误只一次POST并保留；`YMV-16/17/29/33/37`改验供应商默认面数在UI、plan、Job、恢复中一致（`face_limit=0`），请求不含面数字段、不进行目标偏差提示，Tripo档位及旧历史目标保留。`YMV-18`改验目录不可用或模型撤回时拒绝，目录可用时按脚本直接提交；`YMV-39/40`改为最新可用模型的默认面数四图真实生成及同产物质量／消费者验收，不要求百万面。`AICR-09～12`保留GPT前能力／冻结／幂等检查，撤销百万面认证前置；`AICR-21`按不支持旧版回退删除旧pending清空并检查零引用，`AICR-22`检查调试CLI未随包且工程测试保留。其他原用例与未验边界不变。

11月19日实施及回归：默认面数／脚本单图与具名四图、能力字段、UI确认、持久化、旧历史目标保留和D-05/06精简均已实施，维护文档已同步。相关Python按文件去重444项通过（YOYO39、四图模型22、智能25、参数16、OBJ146、合同82、提示词3、高级78、smoke4、Gateway29），不与此前365累加；证据为`.tmp/dev/logs/20261119-004150-839`、`004251-346`、`004439-201`及Windows证据目录`default-faces-offline-20261119`。CppTest`20261119-004612-680`为117/117；随后修正两个历史消费者将默认0误分性能档的问题，增量`20261119-012350-757`为61/61，选择交叉不相加。旧环境／陈旧断言／构建锁未执行记录保留，不冒充当前产品失败。完整集成、139锚点及架构生成区检查通过。原验收程序及Sidecar已正常退出，运行目录旧诊断CLI移入证据保留；待完整NoLaunch后核实退装及配套身份。

11月19日新版准备：NoLaunch`20261119-012749-867`五步PREPARED，19,655项运行文件及Python3.12.13／Pillow12.2.0／YOYO依赖原生检查通过。冻结源码身份`a89654fe433f7e338923ca28c5454e8a1f355b0470c91256d61831eebb8bfcd5`，EXE`650068ff0244…`／DLL`7175778f16d1…`与构建一致，18/18改动的生产Sidecar模块与源码一致。诊断CLI不在运行目录／安装清单，工程源码／测试保留；来源110/110哈希不变，原机器人四图版本及哈希已冻结，组revision56。证据：[默认面数新版身份](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/default-faces-prepared-20261119.json)。旧启动拒绝没有重试，用户随后独立打开现成隔离新版，接手及生成结果见下文。

11月19日真实生成完成（09:27:33提交，09:34:33 ready）：216～226通过原四图及高级原模型恢复、供应商切换显示“已连接／供应商默认面数”；224主窗确认实际模型`3d-model-library/Hy-3D-3.1-PC-YOYO`、四图及最多一次3D／零2D后，225显式提交。plan／job为`4fdda6d4-9302-4b82-a5c6-34b6d80f22d2`，真实task为`1514803344362586112`，仅1 attempt／1次本地model-jobs创建，`face_limit=0`、GLB／标准设置和四个冻结SHA一致，输入总6,693,476字节。228～230切智能再返回时同任务继续，未新增创建；包含下载和本地校验共419.719秒。产品GLB37,725,280字节、499,780三角面、321,440 accessor顶点、1材质／4096²贴图，SHA为`0410d2ef6946d2fd3d60727e53acc6f9a0cd998d83427bbd2e06090e052d7167`；原供应商GLB独立保留。预算**1/20**，不自动补单。

同产物消费者及独立质量：232～235取得有效首帧并旋转观察四方向；236显式进入唯一工作台，原生严格修复及分区约59.7秒，修复前自交、修复后无自交，499780面／249870焊接点、开放边0，检查通过。242～246经当前单槽耗材门禁，显式本地适配白色副本后进入美颜，不改原GLB；248～263显式交接原生切片并另存`qa-yoyo-default-4fdda6d4.3mf/.gcode`，500层、1h25m5s、31.00g。3MF CRC／XML及499780面、G-code实际运动／预设校验通过。265～266重开原历史明确读取同job的GLB并复用本地partition，267～269普通导航保持只读、显式恢复四图／描述及默认面数。270～278智能YOYO正向显示已连接；智能按既有设计隐藏YOYO面数选择器，默认0由共用规则与自动回归确认，没有新智能付费任务。280保留高级新模型可见窗口。

视觉偏差与保护：机器人主体、橙背包、红星和紫腕线可见，但蓝色前臂被复制到两侧、背包蓝三角丢失，YMV-40不判视觉完全通过；接受四图载荷不能证明供应商具体融合方式。工作台6色量化的浅色偏粉另记为本地配色观察；供应商资产、显示光照和实物分别评价。原质量报告保留薄壁／悬垂／小色区review，切片悬空警告显式保留，未实物打印。来源110/110和原四份工程／G-code哈希不变，隔离171项基线仅4份状态／组模型记录／摘要／下载元数据更新，原图／旧GLB／attempt未改；无dump。取证脚本和最终JSON位于既有Windows证据目录，本轮未改产品源码或重复跑无变化测试。

未结与下一步：YMV-39端到端已通过，YMV-40检查完成且明确记录视觉偏差；仅AICR-02故障分域及AICR-17停止后真实迟到结果的完整W证据仍缺，AICR-24联合结论随其保留，不称64/64。本实例正常退出已通过，独立3MF／G-code及截图可供查看。当前无需用户操作或重开；继续工作先核对可控的真实故障条件，不把离线替身当实窗、不新增付费故障任务，不恢复暂停算法，不重试／绕过旧启动平台拒绝，不提交／推送／打包。

首次实窗观察（2026-11-18，历史证据，后续隔离续验见上节）：用户已明确授权沿原 W 用例验收，并授权直接打开和关闭本次验收程序；仅用现有样本副本，不新增生成。用户独立打开当时运行版，接手 PID33044／真实Sidecar22844，产物及14/14改动模块匹配，来源110/110不变。但进程没有`--datadir`，仅完成正式目录只读观察001～017：智能/工作台无失败记录入口，折叠/重挂、搜索、筛选、翻页、刷新和上传取消可用，高级26组历史显示。1849份非摘要缓存文件长度/UTC时间戳不变，其中746份JSON哈希不变；摘要正常更新。工具短暂丢失窗口及缓存索引失效经重新绑定恢复，未当作产品崩溃。该实例随后由用户关闭，不以这段只读观察代替后续隔离数据、工程和交接验收。

启动阻塞复核（2026-11-18 21:35）：用户已关闭前述正式目录实例，并明确指示由助手直接启动；只读进程核查为零，EXE及既备隔离目录存在。已从本会话原始工具输出核实：北京时间17:52:31，`exec_command`／`call_v67uBkQtNZdruffnrcjTUkz2` 的隔离Orca与真实Sidecar启动命令收到 `CreateProcess: Rejected`，原文 `rejected: blocked by policy`，没有提供具体拒绝原因。用户授权已充分，但没有平台解除该拒绝的证据；本轮没有重试或换入口，没有启动程序、新增W或生成。证据：[启动阻塞复核](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/launch-blocker-verified.json)。当前返回点改为等待可用的匹配隔离窗口／平台正式放行，不能继续写作等待用户授权，也不能宣称实窗全验；其余用例、已验结果和0/20预算保持。

<a id="ai-creation-remediation-scope-20261118"></a>

隔离实窗续验（2026-11-18 22:00起）：用户独立打开 PID12044，明确 `--datadir .tmp/dev/data/ai-creation-unified-qa-20261118`；真实 Sidecar PID27428／18764，EXE/DLL及14/14改动模块匹配原运行收据。证据018起覆盖高级四图/描述/多选保持、YOYO连接但参数待核实禁生成、Tripo确认计划及取消零生成、高级原模型预览/显式交接、本地检查修复、只读锁跨模式、显式返回恢复、智能草稿以及共享侧栏窄窗和本地模型导入。原生兔子工程使用副本，AI往返及工作台交接前后导出的G-code SHA均为`8382449c22b1512032da5fdbb92e0a5280b39d24ce10b68252652bdbf3168666`；预设/位置保持，Ctrl+Z/Y在169.28与182.91间正确切换，最终另存`qa-native-final.3mf`。共享历史中完整智能YOYO job749597de被旧`m_advanced_only`过滤，HEAD同逻辑已有；沿AICR-16/18/23和YMV-32/38补修，仅解除历史扫描的来源过滤，保留生成/重启门禁。共享卡片直接走`open_workbench_history_entry→load_library_entry`，不经过旧`request_open_history`门禁。当前旧运行版已完成本地GLB读取及检查；新版本历史打开、完整键盘/其他DPI、离线/异常组合尚待，原基线合同失败和供应商缺口保持。完整截图/控件和身份在[既有Windows证据目录](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118)，不将旧脚本/旧模型算作新生成验收。

## 统一实施基线（2026-11-18 最新确认）

最新受测版本：默认面数／脚本四图版Python原444＋新增15为459项，CppTest`20261119-004612-680`117/117、`012350-757`补修61/61及新增回调`102135-154`相关11/11通过（原生交叉不相加）。生产Run`012749-867`五步PREPARED，源码身份`a89654fe433f…`，EXE`650068ff0244…`／DLL`7175778f16d1…`保持匹配；新增两份测试源码哈希单列。216～311完成一次真实四图生成及同产物消费者、取消、离线查看、目录迟到切页和正常退出，预算1/20；此前历史鼠标／三键、窄窗横向可达和两页分页键盘证据保留。来源110/110及旧四份工程/G-code不变，准确身份、资产与未验项以顶部及[当前续验证据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/remaining-acceptance-20261119.json)为准，旧收据／失败日志保留，不重跑无变化测试。

纳入 `R-01/02/04`、`D-01～06`、`A-01～05`，以及 `UX/ADVANCED-MULTIVIEW-20261107` 下的高级 YOYOClaw 四图接入、智能同步选模〔`R-05` 同规则范围〕和本主线 `failure-history-20261118`。`R-03` 保持不加恢复按钮，终态后显式新生成；各 `A-*` 只合并经确认的能力/错误/展示必要交叉点，不把 `R-06/07/08`、`U-01～04` 整项自动纳入。下文第 8 节旧评审状态及四图初稿中“尚未纳入智能/无预算”以本段为准。

共同规则（2026-11-19变更后）：两模式共用实际3D白名单及最新可用Hy-3D数字版本选择；同次操作冻结实际模型，执行前查完整白名单，不静默降级或换供应商。智能仍GPT 2D→单图3D，高级用四张具名设计图且零新增2D；两个新YOYOClaw 3D请求使用供应商默认面数，字段按已有外部脚本实现，不再增加面数认证、模型映射确认或猜测的供应商图片限额前置。旧任务沿原模型/ID查询，历史原件不改。

“失败记录”在智能与工作台共用侧栏，只在一处构建。限定退役按钮、专属事件、选择及详情弹窗、只被该入口调用的历史扫描/任务作用域和仅对应它的测试。保留当前任务失败提示、错误码、供应商任务ID、脱敏、持久化收据/attempt、同次核对和防重复，保留历史模型及侧栏其他动作。详情见[统一范围与依赖评估](../../.tmp/dev/evidence/ai-creation-source-review-20261118/review.md#confirmed-remediation-scope-20261118)。

实施状态：能力及错误边界`R-02/04+A-01/02/05`、最新默认面数`R-01/05`和四图均已实施。`A-04`仅优化同次结果判定及下载、不复活旧生成；`D-01/02/03+A-03`与按钮退役已同验历史、首帧、交接和返回，`D-04`测试已迁；`D-05`已删除旧版pending兼容清空，`D-06`已移除诊断CLI安装项，保留工程源文件、测试及底层诊断数据。未验及视觉偏差仍按原编号保留。

预算及状态：用户授权高级四图专项YOYOClaw新生成 **最多20次，当前2/20，成功1次、本地停止1次**；每次确已发出或可能已受理的创建都计入，成功／失败／未知均保留，不自动补单，查询／鉴权／下载另记。此处按专项登记，不扩为智能额外或2D／GPT／Tripo生成预算。用户已批准实施及全部规划验收；当前真实四图核心链路及停止已执行，两项实窗缺陷正在补修验证，其余缺口和视觉偏差见顶部及原64项对照，不再等待供应商参数确认。其他既有任务保持原状态。

初审记录（历史，当前状态见顶部）：已交付两种模式当前规格、Sidecar 路由及支持矩阵、8项问题与风险、4项UX决策、6组精简或退装候选及5项架构优化。核实 Tripo 单图／四图、YOYOClaw 单图生产路径；YOYOClaw 四图 3D 尚未接通，面数未透传，不能以 2D 多参考或外部脚本代替。源码／调用／安装引用核对及4项内存检查已完成；没有本轮实窗崩溃复现、构建、真实服务测试或供应商请求。只留本地评审和本段、短状态，不提交。

上轮评审（2026-11-18，仅继续分析）：见[评审决定与 D-03 复核](../../.tmp/dev/evidence/ai-creation-source-review-20261118/review.md#8-用户评审决定与-d-03-依赖复核2026-11-18)。当时 `R-01` 固定 1,000,000 面只落到智能单图；现已由本节的统一基线覆盖。`R-02` 分离 2D 和已有四图的 3D 资格，保留四图、忙碌、只读及确认保护。`R-03` 明确不新增恢复按钮，保留同次核对、后台收尾和兼容接口。`R-04` 修复目录类型校验及错误回调，保留合法空目录及旧版兼容；未复现实窗崩溃。

`D-03`：用户不要求保留旧专用单图历史入口，前提为当前智能及高级功能不回归。复核确认旧入口无调用方，隐藏宿主仍会创建并发布旧状态；真实智能、工作台历史和高级 Session/Monitor 均不依赖该宿主。源码结论为限定范围可退役，保留底层历史、有效旧资产、共享交接和主监听；实际精简后须通过匹配 Windows 构建、定向回归和实窗历史／生成展示／只读往返，不提前写成零回归。相关文件范围及不删项在评审补充中。

返回点：下节`UX/ADVANCED-MULTIVIEW-20261107`的40项及统一方案24项保留原编号，累计覆盖／未验以原64项对照为准；YMV-39端到端通过，40记录资产／消费者可用及视觉偏差，剩余项见顶部。既有高级只读10／10和其他已完成、待验／暂停项不改。

<a id="ai-creation-unified-design-20261118"></a>

## 统一软件架构、开发方案与核心测试（2026-11-18 审批稿）

**审批对象。** 承接[统一实施基线](#ai-creation-remediation-scope-20261118)，包括 `R-01/02/04`、`R-05` 共用选模、`D-01～06`、`A-01～05`、高级 YOYOClaw 四图及 `failure-history-20261118`。不新增 R-03 恢复按钮，不将 `R-06/07/08` 及 `U-01～04` 整项引入；不变更 Tripo 生成档、2D 模型默认、工作台算法、手动切片或工程文件格式。沿 `codex/team/integration`，基线 `d652b772abc137122aed45b30dcb1df4ea5f3236`，本会话单 writer。本节保留获批设计与用例，参数及D-05/06按顶部11月19日决定覆盖旧稿。用户已明确批准实施及验收，当前代码／验证／未结以本页顶部和原64项对照为准；专项生成上限20、已用1，按脚本字段完成一次默认面数四图真实生成。

### 1. 目标架构与状态归属

```text
智能 Shell → ModelGenerationFeatureHost / SmartCreation
             → AIModelGenerationClient → ModelJobApplication（准备 + 单图 Job）
高级 Workspace → AdvancedCreationFeatureHost / Session
                 → AdvancedMultiviewClient → AdvancedMultiviewApplication / Models（四图 plan + Job-v2）
两条应用路径 → 现有 ModelTaskRequest / Gateway → TripoClient 或 YoYoClawClient
任务查询与产物 → 原 workflow / ModelArtifactWorkflow → 各来源 Monitor / InlineModelGenerationView
用户显式打开且首帧有效 → 共用工作台 / Orca 工程；无任务更新触发导入或切片
```

| 层 | 唯一职责及保留边界 |
| --- | --- |
| 桌面 Shell / Workspace | 智能管理本次输入和单击确认，高级 Session 管草稿、视角选择和当前组；各自保存请求上下文用于丢弃迟到事件。UI 只投影供应商能力和任务阶段，不另写选模/付费规则；只读、有效四图、忙碌和当前编辑对象仍是原守卫。 |
| C++ 客户端与 Host | 会话认证、类型验证、取消与完成回调；分别维护作用域为 image 和 geometry 的只读快照。有效响应才进入 UI；请求序号、服务/账户代次和 group/flow 身份不匹配则丢弃。旧快照不得变成当前资格。 |
| Sidecar 组合与应用 | `orca_ai_sidecar.py` 装配现有 Gateway，HTTP 路由仅校验运输层；`ModelJobApplication` 原子受理智能 flow，`AdvancedMultiviewApplication/Models` 管组修订、计划、确认和 Job-v2。计划、Job、attempt、收据是本地事实；不加独立任务表或第二套恢复策略。 |
| Provider / 协议 | `YoYoClawModelProviderGateway` 归一化白名单、统一选模和操作资格，`YoYoClawClient` 拥有认证、供应商字段、图片编码和请求。Tripo 沿现有 Gateway；新任务仍需原 `PaidTaskAuthorization`，没有 provider 自动切换。只读缓存不是付费授权。 |
| 任务观测与工作台 | 生成工作流拥有受理和远端事实，`ModelArtifactWorkflow` 获取并校验产物；高级仅由实际 `AdvancedModelTaskMonitor` 发布模型快照。`InlineModelGenerationView` 需匹配来源/任务/代次、校验资产且有有效首帧才允许显式交接。`CreationWorkbenchContext`、唯一 WorkbenchAssets 面板及 Plater 的项目、撤销、导入和切片权属不变。 |

### 2. 契约、事务及失败行为

**目录与隔离（R-02/04，A-01/02/05）。** 保留 `/v1/orcaslicer/model-provider-catalog` 的既有 role/provider 和兼容字段；高级 `/advanced-multiview/capabilities` 无参数仍返回旧总览，建议用同路由可选作用域分别请求 `image`、`geometry`。geometry 查的是 3D 目录和 `model_plans` 能力，不借 2D 登录/目录结果，也不要先创建会下载旧 2D 成果的组 runtime。[高级路由当前先构造 runtime](../../tools/ai/advanced_multiview_transport.py#L146)，[旧响应恢复可发生下载](../../tools/ai/advanced_multiview_design_workflow.py#L364)；首次只读能力需在认证后从现有装配提供，不持 `_RUNTIMES` 或组锁做网络。若本组的旧操作仍未决，按原任务规则阻止该组提交；**不让它阻断其他已就绪组的 3D 能力或请求**。

目录分别表达本机服务是否就绪、供应商已配置/已连接、账号有无可用模型、所选模型支持的输入操作及固定参数。连接成功但无合格模型可显示“已连接／无可用模型”，仍不能付费；`not_configured`、远端鉴权失败、超时、畸形响应按各自原因投影。截获坏 JSON、根类型、必需字段、可选字段错误及模型条目错误；接受合法 `error:null`、空目录和旧 `connection_state` 回退，不能把错误类型当健康默认。先独立保全错误回调，再分派解析/传输结果；同一次请求只有一个终态，不在全局 HTTP 吞异常，不扩改无关客户端。高级能力数据也在入口验证后再进 GUI，避免渲染时才抛异常。

**缓存与锁。** 只读查询按 provider、role、有效端点与本机账户/配置代次合并并发请求，用有界短存活快照服务重复展示。实际联网成功才标“已连接”，失效/拒绝后不沿用旧绿灯；文本/图像/几何互不覆盖。需要付费的新准入或冻结模型的提交复核不信 UI 缓存；只允许同一配置和角色的并发实时探测合并。网络请求不持组事务、全局 Job 锁或恢复的发布锁；客户端按调用寿命关闭，不跨线程混用账户会话。`prepare/execute` 采用“锁内读取已有收据/快照 → 锁外网络核验 → 回锁先复查同次收据，再核对停止、revision、epoch、指纹、过期及资产版本 → 原子受理”。锁顺序沿原应用；已受理的同次重传优先返回原收据，不受目录变化影响；不同输入重用 ID、过期、取消及未受理墓碑均不排队、不创建。存量 2D 下载收尾如经过这条路径，保持原有只读下载，下载移出持久化锁，回锁匹配原收据与当前发布基线才发布，不增加新恢复能力。

**YOYOClaw 选模与输入（R-01/05，四图专项）。** Sidecar 在准备每个新操作时从有效 3D 白名单挑最新 Hy-3D 几何模型，按数字段比较、尾零等价；过滤禁用/退役/贴图或非几何模型，使用原方案同版变体规则，歧义不猜。推荐项和完整白名单分别用于选新任务和复核已冻结模型。**先选最新，再校验该模式的协议**；若该最新项支持 image 但未知/不支持 multiview，则智能可用，高级给出原因并禁用，不自动取较旧版。仅上新不改已确认任务；撤回要求重新发起，已受理轮询仍用保存的 model ID 和 task ID。2D 模型策略不变。

| 操作 | 进入付费边界前必须固定和复查的内容 |
| --- | --- |
| 智能新操作 | 单击一次沿 `flow_id/request_id` 受理；在 GPT 2D 前用 Sidecar 核验 YOYOClaw 单图资格并固定实际 `geometry_model`、1,000,000 及原生成选项，复用现有 Job 字段。下一阶段传此 Job 选项而非读取当前目录/控件；准备图有效后复核冻结模型，再用单张设计图发送 3D。目录失效不触发远端 3D，不自动重做已经取得的 2D。相同确认的 HTTP 重传只回本次身份，原智能体验不加第二次确认。 |
| 高级新操作 | 读当前组及四个已确认设计版本。沿原 plan 保存 provider/model、面数、group revision、四图版本和 SHA、指纹和过期时间；确认显示实际模型/目标/四图。用现有命令写 Job-v2 `inputs/` 快照，worker 验证四图/哈希及冻结模型再发一次创建，**零生图**。在客户端序列化具名四图，不借原上传图、不拼接、不挪用预览图。 |
| 参数与版本 | 新 YOYOClaw 单图、四图固定目标 1,000,000，标准以及 GLB 规则沿原方案。必须验证实际请求字段、整数值、网关透传和对应协议；`face_count` 及 `front` 主图加 `multi_view_images` 只是待核候选，不能以旧外部脚本或文件恰为某面数作为证明。校验格式、原始/编码合计和包络上限，Base64 只在供应商适配器生成，不改本地接口大小、不改图降质。历史 30 万及原模型和原资产不迁移。 |

**同次操作与结果（A-04，R-03）。** 保留现有持久化 Job 状态、phase 和尝试记录；以结构化错误区分未发、受理未知、已得 task ID、已有远端结果但下载/校验/本地失败，不新设运行状态的真源。付费创建前先保留原授权与请求身份，已接受的任务号及时落盘；无任务 ID 或响应丢失不得假定未计费。`wait_for_task` 的可信终态可交给同次 `ModelArtifactWorkflow`，核对 provider/model/task/格式后复用，避免无条件再查；若短时需刷新下载信息，只按当前同一 task 做有界只读查询。Tripo 原 OBJ 转换条件、转换 ID 及原下载策略不被绕开。取消、切页、重启、坏文件或磁盘满均保留可核对终态和原件；无有效首帧不显示完成。旧生成不自动恢复、不自动重新购买，也不删除已有本地收尾或旧 API 保护。

**兼容与撤回。** 公共 `ModelTaskRequest` 已表达单图及具名四图；新增目录/能力采用向后兼容的可选字段，旧组、Job-v1/Job-v2、attempt 和已安装产物保留读取。旧 Sidecar 不认识新字段时，不把缺字段假称新 YOYOClaw 能力已启用；只关闭不能证实的新路径，保持约定支持的 Tripo、本地历史、普通 Orca 及旧客户端总览。运行时版本按集成锁实际兼容要求处理，不仅为改字符串升级或关闭门禁。回退使用同一来源的匹配 EXE/DLL/资源/Sidecar 软件副本与隔离配置，不回写或删除历史、不让未完成任务复活；正式发布、回滚到现场旧包及团队合并不在本轮授权。

### 3. 开发工作包与变更范围

以下为**拟变更的归属**，不是要求每个文件都修改。每包单独复核 diff 和相应用例，同一分支、同一 writer；不在构建期间改源码。仅用这些工作包组织依赖，不另设重复审批。

| 工作包 | 实施顺序及拟变更模块 | 可交付边界 |
| --- | --- | --- |
| DEV-U0 基线与协议 | 获明确实施后冻结源码及匹配运行身份，选既有四图/旧模型/工程副本，准备隔离配置。核对 YOYOClaw 单图/四图参数、各所选版本协议和图片限制，并记录可取得的官方或供应商契约证据。同步查 D-05 的旧版回退约束和 D-06 的安装版现场消费者。 | 不拿真实付费 POST 猜参数；若单图或四图合同没核实，保留对应分支阻塞，独立能力、解析和精简可先做。历史 50 万样本仅是历史证据。 |
| DEV-U1 能力及原生错误 | 查改 `advanced_multiview_runtime/transport/application/models`、`advanced_multiview_image_gateway`、必要的旧结果下载接缝及 `orca_ai_sidecar.py` 的装配。C++ 在 `AIModelGenerationClient`、`AdvancedMultiviewClient`、`AdvancedCreationFeatureHost` 投影独立资格和安全回调；`ModelGenerationStatusText` 复用现有本地化。 | `R-02/04` 与 `A-01/02/05`；逻辑就绪条件一致，旧目录兼容。两种 2D/3D 故障互不扩大；不修改润色采用方式、Tripo 200 万档或页面导航。 |
| DEV-U2 选模与创建 | 现有 `yoyoclaw_provider_gateway.py`、`yoyoclaw_client.py` 归一化真实目录并分派 image/multiview；`model_request`、`model_job_application/lifecycle`、`advanced_multiview_models/model_workflow` 接现有 ID/冻结选项；桌面仅在 `RedesignShell`、`ModelGenerationSubmission/Panel`、`AdvancedCreationWorkspace/FeatureHost` 等触达的表面投影并同步本次选择。 | `R-01/05` 与四图专项。先在离线传输断言字段、哈希、上下限和付费次数。新操作不接受非法面数，旧记录仍可读；不因旧字段、目录变化或重传悄悄替换冻结模型。 |
| DEV-U3 结果链 | `model_generation_workflow.py`、`advanced_multiview_model_workflow.py`、`model_artifact_workflow.py` 与必要的 compose/ports 传递同任务已核验终态，归类错误并保留旧转换兼容。 | `A-04`；去掉无条件重复终态查询，同一授权的实际创建不增加。不要增加 UI 恢复按钮、定时补单、自动切换服务或降低下载/校验门禁。 |
| DEV-U4 限定清理 | `D-01/02/03+A-03`：`AdvancedCreationWorkspace`、`AdvancedCreationFeatureHost`、`ModelGenerationFeatureHost` 去掉旧挂载、分发、始终隐藏控件及专属包装；保留真实高级监听、Smart、WorkbenchAssets、共享来源/导入保护。`failure-history-20261118`：`ModelGenerationWorkbenchHistory/Presentation/Panel` 移除共享按钮、弹窗、专属扫描、scope 及仅对应测试，无替代按钮。 | 同时验证智能/高级历史、存在候选的工作台、一次交接与晚回调。保留当前失败/脱敏诊断、历史 JSON/图片/模型、`parse_job`/状态渲染、停机和后端兼容拒绝。 |
| DEV-U5 测试包装、壳层及安装 | `D-04`：先迁调用测试到 owning workflow 再删 `orca_ai_sidecar.py` 仅测试转发，杜绝删生产依赖。`D-05`：仅移 `RedesignShell` 不可达旧分支，已有旧程序读取 `smart_generation_pending_*`，回退未排除时保留最小安全清空。`D-06`：仅现场未依赖时从 CMake/相关 runtime 清单去掉 `image_preprocessing_debug.py`；保留工程 CLI、源码、测试。 | 对 D-05/06 若无法核实，不强删，给出保留理由和未验范围；不批量精简旧数据。临近打包之前清单/可执行资源检查，不生成安装包作为默认任务。 |
| DEV-U6 验收与维护 | 定向离线、原生增量构建、匹配 Windows 实窗、最后按需专项真实生成。实际行为改动后同步平台维护说明、原子能力 README、受影响 review-map/runtime 清单及文档同步声明；运行集成/架构检查，不放宽。 | 所有必需层各自结算，依赖未满足的标未验。保留任务 ID、输入 SHA、匹配产物和验收日志；不提交、推送、打包或调度其他任务。 |

### 4. 核心测试用例（审批稿，均未执行）

下节[四图原 40 项 YMV 用例](#advanced-yoyoclaw-core-cases-20261118)继续有效；面数相关用语以新操作固定为准，`YMV-29` 已包括智能同步选模及单图参数。下表补齐统一整改的 **24 个验证场景**；同一场景可供多条需求复用，同次实际验证不重复计数。**A**＝本机离线应用/HTTP/供应商适配断言；**N**＝匹配源码的 C++ 定向回归；**W**＝真实 Windows 主窗；**P**＝运行清单/兼容、安装身份检查；**R**＝真实 YOYOClaw 生成；**V**＝产物视觉检查。只有 `YMV-39` 使用新生成，`YMV-40` 可用同一产物，不另买。离线传输替身只用于逻辑测试，不对外冒充产品或供应商验收。

| ID / 目标 | 操作与前置 | 必须观察到的结果 | 方法 |
| --- | --- | --- | --- |
| AICR-01 独立冷探测 | 高级首次进入，阻塞 2D 目录及旧 2D 结果下载；查询 geometry scope，另测无凭据请求 | 合法 geometry 请求无需等待 2D/runtime；无认证不创建 runtime/不触发供应商；零新生成 | A/N |
| AICR-02 已有四图 | 有四张已校验图、草稿匹配、Tripo 可用；切原 YOYO 2D 下架/401/超时 | 2D 不可用，有效四图的 Tripo 3D 可准备；只读计划/取消均零新增创建 | A/N/W |
| AICR-03 保护不放宽 | 在 AICR-02 对照下分别删一视图、修改草稿、放入未决 2D、启用只读或使 3D 不可用 | 分别拒绝于原阶段，原图/工程、保护锁及原因正确 | A/N |
| AICR-04 目录兼容 | 无 scope 的旧总览、新分域、合法空列表、`error:null`、旧无 `connection_state` | 旧消费者仍读得正确；新结果仅更新匹配作用域，“已连接无模型”不可付费 | A/N/P |
| AICR-05 原生错误终态 | HTTP 成功响应中注入非法 JSON、错误字段/模型条目类型；另单独注入传输失败 | `on_error` 一次，`on_complete` 零；不终止进程、不留检测中，不把陈旧成功应用 | N |
| AICR-06 请求合并与账户切换 | 同账户同角色并发刷新，随后切换账户、端点、供应商或卸载页面；旧响应迟到 | 同键并发只一条实际查验；不同账户/角色独立，过期结果不能解锁；设备会话可释放 | A/N |
| AICR-07 网络与事务 | 固定屏障挂起能力核验；同组或别组执行允许的读取、草稿更新及停止 | 不持网络锁阻塞无关命令；回锁读取最新 revision/epoch/墓碑，不用过期计划发布或提交 | A |
| AICR-08 受理竞争 | 同计划重复执行，或在锁外查验期间由另一请求完成原受理/停止 | 同次返回原收据而非新的受理；最多一次创建，停止先到则零；不同内容使用同 ID 明确冲突 | A |
| AICR-09 智能付费前检查 | 智能选择不可用/不支持单图的 YOYO，输入和 GPT 其余条件有效 | 实际无 GPT 生图、无 3D 创建；资格与提示正确，Tripo 不受牵连 | A/N |
| AICR-10 智能版本冻结 | 新 flow 用 M1，经设计图阶段后白名单加入 M2 或撤回 M1；模拟随后再次点击 | 有效旧 M1 的本次只用 M1；撤回明确拒绝，不重做 2D；下一次才选 M2，同规则与高级对照 | A/N |
| AICR-11 单图百万面请求 | 捕获智能准备后的实际单图 3D 客户端出站载荷，恶意/旧请求尝试 30 万/200 万 | 新有效任务为正确的单张设计图、冻结模型与整数 1,000,000；不合法的新参数在付费前拒绝；历史回显原值 | A/N |
| AICR-12 智能幂等 | 重传同一次智能创建与 3D 受理，交错目录代次与迟到回调 | 沿同 flow/request/Job，最多一次 2D 和一次 3D 创建；当前流程不能被重复 UI 或新目录替换，原图与失败证据保留 | A/N |
| AICR-13 终态复用 | 单图、四图分别有已核验终态；测试过期的下载信息与其他任务结果 | 同任务不做无条件重复终态查询；必要时仅同 task 有界只读刷新，不接错资产；零补创建 | A |
| AICR-14 错误阶段分离 | 注入未发、已发无回执、已知 task 终态、下载失败/本地写失败 | 结构化阶段区分、当前错误可见且脱敏，原收据保留；不把未知当未扣费，也不将失败绘成已就绪 | A/N |
| AICR-15 旧转换及 R-03 | 用存量 Tripo OBJ 转换收据复用；终止的 2D/3D 再查看，用户显式发起新操作 | 原转换/作业 ID、旧 API 保护不变；不露恢复按钮，不跨次续生成；新确认用新 ID，不覆盖旧成果 | A/N/W |
| AICR-16 去旧 Host | 移除 D-01/02/03 指定接线后打开两种模式及历史，验证原生链接产物 | 无旧面板/监听或隐藏控制的生产引用；正常高级进入 3D、旧兼容路由和工作台保护仍工作 | N/W |
| AICR-17 高级唯一投影 | 高级快速换组 A→B、切智能、停止或关闭后，送达 A 的迟到进度/结果 | 只发布当前来源/Job/代次；已完成匹配结果仍能进唯一工作台，不受旧投影串写；无失效窗口回调 | N/W |
| AICR-18 去失败记录 UI | 智能与工作台展开/收起/往返，普通、窄窗和高 DPI；检查可见控件和键盘焦点 | 两处无按钮、空占位或替代入口；搜索、上传、筛选、分页、打开及折叠不退化 | W |
| AICR-19 保留诊断 | 带旧失败/未知受理的历史副本及当前故障；查设计前后哈希和脱敏输出 | 无专用扫描器调用，不误删 `job.json`/attempt、任务号或原资产；当前错误仍显示、防重复仍有效 | A/N/W |
| AICR-20 转发器清理 | 迁 D-04 的测试到实际实现再移 wrapper；运行真实下游路径的离线用例 | 生产调用和原测试断言仍覆盖，非测试消费者不失联，未降门禁、未删 owning 实现 | A/P |
| AICR-21 旧键回退 | 带 `smart_generation_pending_*` 的隔离配置，按实际支持的旧版回退合同验证 | 既有新业务不会恢复/重发旧任务；仅确认安全后删除写入，否则保留并记录 | A/N/P |
| AICR-22 诊断 CLI 退装 | 核实现场从安装目录调用情况；若可退装，比较清单、运行引导和工程 CLI | 产品 runtime 可独立启用正常能力，测试/工程 CLI 仍在；未确认现场用途则明确保留安装项 | A/P |
| AICR-23 跨版本/身份 | 匹配新版本及代表性的旧响应 fixture；使用已有旧单图、四图及已完成项目 | 明确新能力兼容或仅关闭不支持的分支；已有文件、撤销、G-code、历史可读，不静默改预设或启动切片 | A/N/P/W |
| AICR-24 联合终验 | 在匹配 Windows 版验证高级 provider 切换、共享侧栏、现有成果交接；将实际付费流关联 YMV-39/40 | 其他范围先过；仅使用批准的真实四图生成、记录任务及真实输出；关闭不影响原件，预算可核对 | W/P，引用 YMV-39/40 |

### 5. 分层验证与交付判定

1. **离线逻辑与正式协议适配。** 复用 `scripts/run_ai_offline_tests.py` 对实际改到的 `test_yoyoclaw.py`、`test_advanced_multiview{,_models}.py`、`test_smart_generation.py`、`test_model_provider_gateway.py`、`test_generation_options.py`、`test_sidecar_contract.py`/`test_packaged_sidecar.py` 做定向运行。捕获真实适配器准备的网络载荷，验证两种源输入、面数、期望的实际创建次数及只读查询次数。并发用确定性屏障，不靠休眠和公网延迟复现；记录请求合并量、终态查询数及事务是否在等待网络。没有事先通过量化对照，不宣称提速百分比。
2. **原生、安装与架构。** 复用 `.tmp/dev/{build,run,data}`，同一构建根单 writer。重建实际消费者，定向运行 `slic3rutils_tests` 相关 `ModelGenerationClient`、`AdvancedCreation`、`InlineModelGeneration`、`ModelHistoryOpen`、提交状态及受影响呈现测试，零匹配不算通过。边界/契约或 runtime 变更运行 `python scripts/verify_ai_integration.py --json`；有地图内容变化时运行 `architecture_review.py --check-map` 及 `--readme update`/`check`。验证新 build 和运行目录的 EXE/DLL/资源/sidecar 同源，不跳过安装或 Git 保护。纯退装不删除工程 CLI。
3. **真实 Windows 主窗、零新增生成优先。** 使用独立用户数据、有效旧任务与合格套图副本；对照 `R-02`、两模式选模/显示、侧栏、旧历史、首帧/交接、取消失败回滚及回到创作。证明数据保护、已存在工程/撤销/G-code 不变，以及禁用 AI 后仍可使用普通 Orca。故障注入只用于离线，不用假服务冒充厂家连接与生成；条件不足就列未验。
4. **实际供应商与视觉分开。** 按最新默认面数／脚本字段在主窗口使用已确认四图进行YMV-39。最少需要一次正确受理；授权上限 **20**，不是目标次数，当前 **3/20**（一次成功、两次主窗口停止，均保留真实任务）。对每次实际发出或可能已受理的创建登记时间、来源／组、试验理由、模型、输入SHA、实际参数依据、脱敏request/task ID、结果及剩余；失败／未知均计，同一已核对收据重传不新增创建，不自动补试。下载／鉴权／查询另记。不扩到智能、GPT/YOYO 2D或Tripo新生成；没有其真实新任务，不能冒称对应真实验收通过。YMV-40复用39产物，分别记录可读性、真实三角面数、四方向／纹理及原质量提示；默认面数不要求恰好百万。
5. **完成与暂缓。** 本机交付需相关A/N/W/P及四图真实R和独立V结论，不能以旧脚本替代。当前62/64项核心行为闭合：YMV-39、09、37中文超时、AICR-02和停止后导航补修已有匹配W；17按原生迟到回调N和代表性真实停止／导航W分层覆盖，精确真实迟到完成GUI竞态仍未观测，不冒充已验或新增付费门槛。40资产／消费者可用但视觉有偏差，24的退出／原件保护已验、联合随40保留，不称64/64；当前不再等待重开窗口或协议／预算确认。AICR-18本机普通／窄窗／高DPI及键盘已有对应证据，不要求所有其他DPI。D-05/06已按用户明确决定完成精简，工程源码／测试及底层诊断保留。更新原状态和维护文档、说明实际diff，保留失败、隔离状态刷新差异及输出身份；本节不是新的审批或新增生成前置。

---

# UX/ADVANCED-MULTIVIEW-20261107 补充：高级模式 YOYOClaw 四图接入分析（2026-11-18）

当前焦点：advanced-yoyoclaw-multiview-20261118；本会话／codex/team/integration／d652b772abc137122aed45b30dcb1df4ea5f3236，单代理。用户由[添加 HY-3D 多视角测试脚本](codex://threads/01a1c9e8-85db-7e93-a8fc-8102e3614da5)续接，并明确软件源码就是本仓库；最新范围仍是架构与需求分析。按2026-11-18新增三点纠正：先实际查询3D白名单再显示“已连接／未连接”；从可用白名单选择最新 Hy-3D，取消固定3.1的产品规则；默认目标为1,000,000面。截图只提供智能模式中“YOYOClaw＋连接状态”的呈现参照，接入范围仍为高级模式。本轮分析完成，仅增量更新本主计划与短状态，未实施产品代码、运行应用或调用供应商；原两文件已有本地修改保留。

最新请求／当前状态：用户将下方[开发方案与40项核心用例](#开发方案与核心测试用例评审稿2026-11-18)对应专项纳入[统一实施基线](#ai-creation-remediation-scope-20261118)，同步智能选模和固定百万面，真实 YOYOClaw 四图生成上限 20 次。当前继续分析、不写代码、不消耗预算；以下早期分析留作证据，范围或参数冲突以统一基线为准。

返回点：下节 MAINLINE-BUGFIX-001 的高级只读操作区10／10验收及本地提交已完成，其他未验／暂停目标保持原状态。本补充承接高级多视角中原 YOYOClaw 3D 延期项，现只恢复需求分析，不恢复旧实验、历史调用额度、PR操作或实现授权。

源码结论：已经存在 `YoYoClawModelProviderGateway` 和 `YoYoClawClient`，`orca_ai_sidecar.py:350` 按 provider 路由至现有实例；无需新建 YOYOClaw Provider Adapter。智能模型流程经 `model_generation_workflow.py:177` 使用公共 `ModelTaskRequest` 提交，YOYOClaw 当前只接受 `source=image`。高级流程经 `advanced_multiview_model_workflow.py:40` 传入 `source=multiview` 与命名四图，同样消费公共网关。现有 `ModelTaskRequest.image_paths` 已满足数据表达，无需复制高级业务、另建任务系统或改 Orca 内核。

纠正对应的源码差距：`yoyoclaw_provider_gateway.py:157–188` 先选固定 `PREFERRED_GEOMETRY_MODEL`（3.1），再选服务端默认，最后才按版本排序；即使3.1与3.2同时在白名单也会选3.1，`test_yoyoclaw.py:236–266` 还固定断言这一旧行为，均须在后续实施中修正。已有 `_compatible_version` 能解析数字版本段，可沿用并完善排序。`yoyoclaw_client.py:615–645` 已有3D白名单查询，`orca_ai_sidecar.py:1494–1510` 已把 ready／empty 映射为 connected；`AIModelGenerationClient.cpp:624–657` 已接收 connection_state，不需另造连接状态机。`YoYoClawClient.submit_3d` 当前未传面数，百万面须作为明确产品要求贯穿请求，不能仅靠UI默认值。

| 接缝 | 当前证据 | 拟议增量，未实施 |
| --- | --- | --- |
| 高级 UI／草稿 | `AdvancedCreationWorkspace.cpp:1507/1799/1846/2311` 的新选择、状态查询、选项回写和渲染均固定 Tripo；YOYOClaw 仅作历史设置显示 | 增加名称为 YOYOClaw 的有效选择，按实际3D白名单结果显示连接状态；provider/model 写入既有 Session.geometry，保留异步序号及过期响应保护 |
| 白名单／版本 | 已有 geometry 目录查询及数字版本解析，但固定3.1和服务端默认先于最高版本；geometry catalog 只暴露选中项 | 在现有 Gateway 内从可用 Hy-3D 生成模型选择最高数字版本；区分“推荐的最新模型”与“确认模型仍在完整白名单中”，避免升级误伤既有计划；2D默认策略不随之修改 |
| 四图资格 | `advanced_multiview_models.py:211` 仅允许 Tripo；runtime 已列 tripo/yoyoclaw 两个能力位置，Host 已按选中 provider 消费 | 在现有模型能力端口内，合并实时 geometry 白名单与所选版本的四图协议资格；不设永久3.1限制，也不把任意白名单项自动宣称支持四图 |
| 提交适配 | `yoyoclaw_provider_gateway.py:299` 只接受单图；`yoyoclaw_client.py:897` 仅提交 model/image_base64 | 兼容原单图入口，增加具名四图分支和明确的百万面参数映射；front→image_base64，left/right/back→multi_view_images 中相应 view_type/view_image_base64；不得降级为单图或拼接图 |
| 任务及产物 | 既有 Gateway 已提供 wait_for_task、结构化错误和 download_artifact；`model_artifact_workflow.py:563` 已区分 provider | 继续使用高级 model-plan、Job-v2、attempt、冻结输入及公共下载／校验／资产交接；无需新状态所有者、鉴权配置或下载器 |

修订需求规格：

规格来源与评审边界（本轮完整输出）：用户明确纠正的是实际3D白名单连接状态、最新可用Hy-3D及默认1,000,000面；完整四图、既有高级计划／Job、进度估算、历史资产和工作台交接按已记录流程延续。以下建议仍供需求准确性评估，不能视为用户已确认：高级初始仍默认Tripo；成功但无模型时显示“已连接＋无可用模型”；解析最新版本的时点及确认后冻结；不兼容版本阻止提交而不自动降级；实际版本在确认／历史只读展示且不新增手动选旧版入口。用户要求“默认百万面”本身不等于已决定其他面数档位、最终产物必须恰好百万三角面或偏差直接拒收；本轮拟沿用现有档位和交付提示，不新增精确面数门禁。智能模式是否同步采用动态最新版须作为共用选模的实际影响显式评估，不能用“仅改高级UI”掩盖共享行为变化。

1. 范围限定 AI创作→高级模式→生成3D模型；列表为 Tripo／YOYOClaw，默认保持 Tripo。YOYOClaw 显示名不固定厂商版本；选择后实际查询当前账户的3D模型白名单，从其中可用的 Hy-3D 几何生成模型选择最高数字版本，例3.1＋3.2选3.2，3.9＋3.10选3.10。显式禁用／下线、纯贴图及其他系列不参与；固定3.1和服务端默认均不能压过更高可用版本。同版本变体须依据协议能力及明确规则确定，命名未知／能力不明时说明原因，不能仅按后缀猜功能。新版本选择与四图协议兼容分别判定；最新版协议不兼容则阻止生成并提示，不静默改用旧版或Tripo。
2. 四张输入是当前已确认的四个设计版本，不是原始上传图或历史封面。切换3D供应商保留描述、原图、设计四图、套图和选择，不触发2D或3D生成提交；连接探测仍可发送白名单查询。改变 provider/model/面数应使旧确认计划失效。仍要求完整四图，不扩展任意2～4张，也不改变2D选择／编辑规则。
3. YOYOClaw 新生成默认目标明确为1,000,000面。参数投影复用智能 `ModelFaceLimitChoice.hpp` 的现行规则：30万面仅供旧记录真实回显，200万面不适用；几何／贴图标准、GLB优先。切换时规范化当前供应商不支持的选项并展示实际值，不能把 Tripo 的 detailed／200万面发送给 YOYOClaw。复用当前材质默认，不新增未验证的 GenerateType／PBR 开关或另一套配置流程。
4. 百万面目标必须写入确认计划／Job并传到供应商请求，不依赖服务端省略参数时的默认值；拟明确映射为 `face_count: 1000000`，字段支持、网关透传及结果语义仍须在适配阶段核实，不能把拟定映射写成接口已验证事实。目前 `YoYoClawClient.submit_3d` 未传该字段；既有未带参数样本的500,000三角面不改变本次百万面要求，也不能证明该参数已生效。配置目标与最终网格实际面数分别记录，不把目标值填作实测值。共用客户端的参数改动如影响智能单图，应列入同一需求的受影响消费者及回归范围，不另造一套默认规则或静默扩大产品流程。
5. 进度复用现有 `ModelGenerationProgress`、`model_progress_estimated` 和已等待秒数。`ModelGenerationPresentationCore.cpp:288` 对 YOYOClaw 生成阶段采用明确的时间估算，`InlineModelGenerationView.cpp:278` 已标记估算；Hy-3D 实测没有服务端百分比，不将估算写成真实进度。上轮“改公共状态机／改成不确定动画”的建议不作为本次必需项；如需改变该显示，另列界面决定。远端 completed 之后还需下载、解析及本地预览就绪，不能立即宣称产品100%完成。
6. 每次有效生成／重新生成创建新高级计划及 Job；同一次操作保持确认指纹、幂等和最多一次新模型提交，不额外生图。停止／重启不恢复旧供应商生成，停止后允许下一次显式新建；历史套图和已完成本地产物仍可打开。上轮“重启恢复未完成任务”建议由本仓库现行规则替代；当前活动任务的切页连续性、查询和迟到结果保护保持。
7. 配置、登录、白名单、错误、轮询和下载均复用现有接入。连接标识以实际 `GET /yoyoclaw/model/3d-model-library/whitelist` 的鉴权及有效响应为依据，经既有 `/v1/orcaslicer/model-provider-catalog?role=geometry&provider=yoyoclaw` 返回UI：等待中显示“检测中”，有效查询成功显示“已连接”，未配置／鉴权／网络／HTTP／响应格式失败显示“未连接”及原因，禁用生成。查询成功但没有可用 Hy-3D 时仍显示“已连接”，另示“无可用 Hy-3D 模型”并禁用生成，连接状态和生成资格分别表达；本地存在凭据不能直接标为已连接。沿现有 connection_state 映射文案，无需新增 not_connected 枚举。进入相关阶段、切换供应商、服务重连及准备提交时刷新，合并重复请求；不从每次渲染发起轮询，拒绝过期回调覆盖新选择。

版本冻结建议（待需求评估）：每次新操作在准备计划时按有效白名单解析最新版本，并冻结实际 model ID、四图哈希和1,000,000面目标，确认／历史可核对实际版本。显式改供应商／模型／面数使旧确认失效；仅白名单上新不改已确认计划或在途任务。执行前用完整可用白名单复核冻结模型及协议资格，不能只与 catalog 投影出来的“最新一个模型”比较；旧模型仍可用则按原计划执行，已撤回则提示重新准备／确认，不静默替换。已受理任务继续以保存的 model ID 查询，不能因最新版本改变而查询另一模型；停止／重启行为仍按第6条，不新增恢复旧生成。

证据与适配风险：本轮只读复核外部脚本 `D:/BaiduNetdiskDownload/share111/yoyoclaw_hy3d_multiview.py` 及原输出 `yoyoclaw_hy3d_multiview_outputs/20261118_100150_589208`；task1514449564928589824 已 completed，原 GLB 为 glTF2、25,356,168字节、500,000三角面、1材质／1纹理。四图请求形状为 front 主图＋具名 left/right/back，脚本只证明该载荷被接受并生成有效资产，不证明四张图均按预期参与融合或软件主窗口已接通。

四图总大小、Base64及JSON包络必须按当前官方／网关的适用限额在付费提交前校验；测试脚本使用原图合计6MiB／Base64合计8MiB，本项目现单图编码限额为6MiB，不能不加核对直接复用为四图协议限额。高级图像传输仍走既有文件／multipart边界，不把四图Base64塞进本地256KiB JSON入口；提交仅在供应商客户端编码。压缩若确需加入，保留原件并记录派生关系，不默默降画质。

当前 front 是相对主参考相机锚点，不保证对象语义正面；按视角名称映射，不按UI数组位置猜顺序或自动左右交换。接口接受与几何融合质量需分别验证，既有四图不一致／双面结构风险不会因换供应商自动消失。POST结果未知、429／权限、过期URL、下载及本地文件失败沿原结构化错误与单次任务保护处理，不自动付费重试。

修订风险评估：总体为现有接缝中的中等改动，主要风险在供应商协议和动态模型生命周期，不需要重构公共生成状态机。

| 风险 | 影响与约束 |
| --- | --- |
| 连接与可用性混淆／异步旧响应 | 高：有凭据不代表已连接，空白名单不代表网络失败；复用真实目录响应，分开连接与提交资格，保留请求代次及页面生命周期保护 |
| 最新版选择错误／新版本协议变化 | 高：数字版本排序，排除不可用及非生成项；服务端默认不覆盖最高版本，明确同版本变体及未知命名规则；四图能力单独核实，不永久钉死3.1或静默回退 |
| 白名单升级与确认／执行竞争 | 高：完整目录成员资格与最新推荐分开；新计划用最新，旧计划／已受理任务固定模型；下架在POST前明确拒绝，POST竞争失败按原错误处理而不换模型重提 |
| 百万面参数被遗漏／忽略 | 中高：计划、请求与记录一致，核实字段支持和网关透传，区分目标与实际三角面；不能沿用未传参样本作为百万面通过证据 |
| 自动升级的效果／时长／费用变化 | 中高：白名单中可用不代表与旧版效果、参数及费用相同；实际模型在确认和历史可追溯，协议或生成失败不靠自动换模型再提交掩盖 |
| 共用目录／客户端影响智能模式 | 中：智能单图也是消费者，覆盖其目录、提交、错误及查询；2D模型选择默认策略保持原需求，Tripo及历史记录同步回归 |
| 四图大小、方向和实际融合 | 中高：限额依据待核对，按名称映射四图，保留原件；真实主窗口接通、资产有效和方向融合质量分别验收 |
| 百万面产物的本地下游负担 | 中：对比旧样本可能增加下载、解析、预览、检查／修复、美颜、导入及切片负担，需在本需求内定向验证；不以此恢复已暂停的修复性能优化目标或擅自简化原模型 |
| 面数目标／停止语义被扩大 | 中高：现有高级工作流将面数偏差沿交付提示处理，本轮不新增精确相等门禁；本地停止不能冒充供应商已取消或免计费，停止与迟到结果沿原任务边界处理 |

拟验收（尚未执行）：实际白名单成功／空结果／401／403／断网／超时／畸形响应分别呈现正确状态并控制生成；3.1＋3.2、3.9＋3.10、最高版本禁用、纯贴图／其他系列、同版本变体及无Hy-3D；选中新版及冻结后白名单上新／冻结模型撤回，轮询始终使用受理时模型；高级切换保留套图及参数正确规范化；四个冻结哈希与提交字段逐项对应；确认／请求显式百万面且结果记录真实面数；缺图／超限／确认过期在POST前拒绝；只提交一次且不新增2D；失败／停止／重启及同次幂等不复活旧任务；GLB下载、有效解析、页内预览和显式唯一工作台交接；智能YOYOClaw单图、2D模型选择和原Tripo回归；真实可见主窗口与供应商结果质量分别记录。现有固定3.1测试须修改预期并增加上述有行为差异的边界；不把旧测试通过当新需求已覆盖。后续进入实施须沿本需求明确范围及生成预算，不沿用脚本已消费的1次或旧任务余额。

本轮验证：仅源码／原产物只读核对和文档内容、引用、diff检查；未构建、跑产品测试、操作GUI或新增供应商请求。产品行为及维护架构未改，本轮不将拟议能力更新为已实现，也不创建新报告／台账。下一步为继续收敛该需求或按后续明确实施指令完成上述接缝及相关验证。

## 开发方案与核心测试用例评审稿（2026-11-18）

评审范围：用户要求“根据已对齐需求输出完整开发方案及核心测试用例，评审确认后再实施”，并要求尽量减少对现有功能、业务及代码结构的影响。本稿是待确认的具体实施基线，承接 UX/ADVANCED-MULTIVIEW-20261107／advanced-yoyoclaw-multiview-20261118，不新增执行台账。源码基线为 codex/team/integration／d652b772abc137122aed45b30dcb1df4ea5f3236，单代理；当前仅本主计划及短状态有既有本地改动。本轮不改产品源码、不编译、不启动应用、不发供应商请求、不提交或推送。

### 1. 交付范围与评审基线

目标是在既有高级四图流程中增加 YOYOClaw 3D 通道：实际查询3D白名单显示连接状态，共用最新可用 Hy-3D 选择规则，新请求目标固定 1,000,000 面；复用现有高级确认、Job-v2、进度、下载、历史和唯一工作台。专项范围已确认，供应商事实仍待核实，且当前仅分析。以下行为不代表已实现或已验收。

| 项目 | 本稿推荐行为 |
| --- | --- |
| 入口／初始值 | AI创作→高级模式→生成3D模型；供应商为 Tripo／YOYOClaw；保留现有 Tripo 初始默认，不新增手动选择旧 Hy-3D 版本入口 |
| 连接 | 实际3D白名单查询中显示“检测中”；有效查询成功显示“已连接”；未配置、鉴权、网络、超时、无效响应显示“未连接”及原因 |
| 连接成功但无模型 | 显示“已连接＋无可用 Hy-3D 模型”，禁用新生成；连接状态和生成资格分别表达 |
| 最新版本 | 当前账户可用的 Hy-3D 几何生成模型中按数字版本选择最高项，排除禁用、下线及贴图模型；固定3.1及较旧服务端默认不能覆盖新版 |
| 变体与协议 | 同版本先按明确的生成用途和协议能力区分；仍并列时，仅允许明确的同版本服务端默认打破并列，否则提示无法确定；命名或能力未知不猜选。最新模型协议不兼容则禁用生成并提示，不自动降级 |
| 四图 | 使用当前已确认设计版本的 front／left／right／back；按视图名称绑定，不换成原上传图、封面、单图或拼接图 |
| 切换 | 保留文本、风格、上传、四图、当前组及选择；允许状态查询，零2D／3D生成提交；不同供应商参数按现有规则规范化并展示实际值 |
| 参数 | 新的高级和智能 YOYOClaw 3D 请求固定目标 1,000,000 面、沿用标准几何／贴图和 GLB 优先；不提供其他面数；旧 30 万记录按事实回显，显式新生成使用固定百万面，不改历史产物 |
| 选模时点 | 每次新高级计划由应用层解析最新模型；历史中保存的旧模型只用于查看与追溯，不强制新操作继续用旧版 |
| 确认后升级 | 确认计划冻结实际 model ID、参数及四图哈希；上新不修改本次计划，执行前复核原模型仍在完整可用目录且协议有效；撤回则要求重新准备／确认 |
| 单次操作 | 一次有效操作新plan／Job；同次重传及重复点击保持幂等，最多一次供应商生成POST；零额外2D生成 |
| 完成／进度 | 复用现有估算进度并明确标注；远端完成后仍需下载、校验及本地预览就绪；不把远端 completed 直接显示成产品完成 |
| 停止／重启 | 沿现有规则停止本地后续动作并保护迟到结果；不恢复旧3D生成，下一次显式操作创建新任务；不把本地停止宣称为远端取消或退款 |
| 历史／工作台 | 保留真实模型、目标、来源、任务ID及资产；离线可读已有本地成果。显式交接、只读锁、返回、检查／修复、美颜、导入、撤销和手动切片规则沿用 |

共用影响已确认：智能与高级的新 YOYOClaw 3D 操作共用 geometry 目录和版本规则，并都应用 `R-01` 固定目标及经核实的远端映射；保留智能 2D→单图 3D 的调用/输入路径，仅增加所需参数，保持停止／重启、历史和在途原模型规则。不修改原 2D 目录或 Tripo，不能临时复制两份选模策略。

默认百万面与产物精确面数不是同一验收项。本稿要求计划与四图请求明确表达百万面目标，并记录产物实测三角面；沿现有质量检查与交付提示，不新增“必须恰好百万面”的拒收门禁，不为了凑面数改网格或自动重生成。

### 2. 最小改动与状态归属

不以模块拆分、代码清理、公共状态机重写或大规模重构作为前置步骤。不新增 Provider Adapter、任务系统、账号配置、下载器、全局状态总线、协议端点或持久化版本。

| 修改位置 | 具体增量 | 兼容边界 |
| --- | --- | --- |
| [高级工作区](../../src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp) | 有效YOYOClaw选项；状态查询使用实际geometry供应商；仅YOYOClaw geometry分支采用新连接文案；按现有面数helper生成选项及值映射 | 不整体修改共用2D／Tripo状态文案；不按固定下标猜面数；复用现有异步sequence、lifetime及只读保护 |
| [高级Host](../../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationFeatureHost.cpp)及必要头文件 | 协调目录刷新、能力投影和按钮资格；现有确认内容显示实际plan模型／百万目标；新YOYOClaw计划发起最新解析意图 | Session继续拥有草稿，后端计划拥有实际确认参数；目录回调不改已确认计划，不自动重写历史草稿，不改智能Host |
| [YOYOClaw Gateway](../../tools/ai/yoyoclaw_provider_gateway.py) | geometry专用最高版本解析、完整目录成员校验；提供既有能力端口使用的四图资格；在现有提交函数中新增 source=multiview 分支 | image默认／图像目录不改；对外geometry catalog仍可只投影最新项，完整成员判断留在Gateway，避免把旧确认模型误判下架 |
| [YOYOClaw客户端](../../tools/ai/yoyoclaw_client.py) | 增加具名四图提交方法、输入限额校验及明确百万面映射 | 原submit_3d单图入口及鉴权／GET轮询／下载／错误封装沿用；不自动添加PBR或未知参数，不改原单图限额 |
| [高级模型应用](../../tools/ai/advanced_multiview_models.py) | prepare对YOYOClaw按最新解析；execute按冻结模型复核；在现有configured_model_capability接缝内提供YOYOClaw分支 | Tripo分支、确认指纹、Job-v2及快照格式不变；不增加第二份业务状态 |
| [高级组合](../../tools/ai/advanced_multiview_runtime.py) | 将既有同一YOYOClaw Gateway接到模型能力查询；区分只读概览与操作前查询 | 复用compose_handler已有供应商注入；不从runtime导入HTTP入口模块，不在每次capabilities读取时新增远端3D白名单请求；原2D目录读取不改 |
| 原有工作流／产物／Session | 继续通过ModelTaskRequest、四图冻结快照、现有workflow及artifact端口执行 | 默认不修改公共ModelTaskRequest、Job持久化schema、Session状态机、Tripo Gateway、工作台、修复、美颜、导入或切片实现 |
| 现有测试与维护文档 | 扩展YOYOClaw、advanced model及相关C++已有测试；实施时同步原子能力说明、平台高级模型接缝及必要review-map映射 | 不建另一套测试服务／任务台账，不将进度记录代替维护说明；主计划和短状态保留唯一进度 |

文件表是预计范围，不是要求逐个必须修改。若实施发现必须改共享数据契约、持久化schema、智能业务流程或下游算法，应先记录原因和超出范围，不以“顺手优化”实施。

### 3. 数据流与关键实现

现有高级页／Host → 既有model-plans准备与确认 → 既有model-jobs／Job-v2 → 现有YOYOClaw Gateway四图分支 → 现有客户端鉴权与生成接口 → 原查询／下载／校验 → 原预览和显式工作台交接。

A. 白名单与状态：复用 GET /v1/orcaslicer/model-provider-catalog?role=geometry&provider=yoyoclaw 和供应商3D whitelist。进入相关阶段、切换到YOYOClaw、现有服务重连及准备新操作时刷新；界面请求走现有异步client。只在既有Gateway运行态保留短期目录快照和进行中请求合并，建议展示快照有效期30秒；按现有凭据／服务代次失效，不持久化目录或凭据。渲染、任务每轮GET及runtime只读模型能力概览不触发新的3D白名单请求。只读模型概览用当前快照，准备／执行／生成POST前的资格使用有效实时复核；同一校验操作可复用其已取得的完整快照，不做重复查询。刷新失败清除可生成资格，不能拿旧绿色状态继续购买生成；目录变化不终止已受理任务或阻断离线本地资产。

既有边界说明：advanced_multiview_image_gateway.py的catalog_capabilities本就读取YOYOClaw image目录，本次不重写该2D链路，也不承诺消除其既有网络耗时；约束的是不把新增3D白名单查询串入Tripo／2D入口的只读概览，不由本需求扩展为全局目录或启动性能重构。

B. 最新解析：geometry专用路径复用现有条目规范化及不可用过滤；按确定的数字版本段比较，等价尾零规范化，禁止浮点数或字符串排序。先确定最高可用生成版本，再检查该版本的多视角协议；不因新版本不兼容而偷偷选择旧版。图像模型精确Qwen默认及其他图像模型列表原策略保持。默认模型投影与完整成员查验分离，原任务查询始终带Job保存的model ID；同版本变体不靠后缀字典序推断用途。

C. 四图载荷：front→image_base64；left／right／back分别进入multi_view_images的view_type／view_image_base64。新方法在供应商客户端编码，沿既有本地文件／multipart边界，不把四图Base64塞进本地256KiB JSON入口。验证四图齐全、可读、哈希匹配以及当前供应商接受的格式、尺寸、原始合计／Base64合计／JSON包络限额；不改原件，不自动缩图降质。高级plan使用的face_limit=1000000拟映射为face_count=1000000，调用仍用现有POST /yoyoclaw/model/chat/completions和creation=True保护。无明确字段支持时不能以“未传但默认大概一样”交付。

D. 冻结与提交：新YOYOClaw prepare由应用层解析最新，忽略用于历史显示的旧默认意图，不原地改写历史；现有options保存解析出的geometry_model／face_limit，现有快照保存四图哈希，既有指纹保护确认。execute、最终Gateway提交检查原模型在完整可用目录及协议资格；原模型可用即按原确认执行，撤回或输入变化则在生成POST前拒绝。若核验后服务端发生撤回竞争，保留结构化错误，不换模型购买重试。确认取消零生成；已有PaidTaskAuthorization最多消费一次；结果未知、缺失任务ID或服务端失败沿既有ambiguous／terminal分类处理。

E. 资格投影：白名单连通、Hy-3D可用、四图协议可用、四图输入有效及现有busy／只读／确认条件共同决定3D提交。GUI只投影既有业务结果，不新建第二套任务状态。仅YOYOClaw 3D故障不得新增对2D编辑、Tripo或已有本地模型查看的全局锁。当前共用Host的既有2D依赖规则不在本次顺带重写。

F. 原有流程保护：当前用户操作内短断线GET恢复、切页连续性及同次收据核对沿用；不新增跨次恢复、自动切供应商、自动付费重试或后台生成。保留真实任务ID、原始资产及脱敏错误；不记录Token、Base64、照片或完整私有响应。百万面仅作为生成目标；现有拓扑／资产检查、质量提示及用户显式交接继续负责交付。

### 4. 实施前需核实的供应商事实

这些是协议事实核对，不是新增产品需求，也不授权付费试错：

- 目前账户可用Hy-3D的版本／变体命名与多视角协议范围；不能把已验证3.1的证据扩写为未来任意模型都支持。
- 百万面字段是否确为face_count、值域及网关是否透传；无法确认时保留为阻塞该提交分支的明确问题，继续完成其他已确定的本地工作。
- 四图格式、尺寸、原始与编码合计及请求包络限制；旧脚本6MiB／8MiB、现单图编码6MiB均不能直接冒充新分支的最终限制。
- 当前四图脚本task1514449564928589824只证明旧3.1载荷成功并下载有效资产；未带face_count，实际500,000三角面，不作为本稿百万面或最新模型验收通过证据。

### 5. 实施顺序及各步产出

| 步骤 | 产出 | 对应验证 |
| --- | --- | --- |
| DEV-01 协议核对 | 确定百万面映射、协议适用范围及限额；剩余未知明确列出 | 原始接口资料／已有脱敏证据核对；本步骤零新增生成 |
| DEV-02 目录与兼容 | geometry最新解析、完整成员验证及小范围只读快照；保留image分支 | YMV-01～07、22～23、29～30；先验证不会误改2D默认或拖慢Tripo入口 |
| DEV-03 四图适配 | 现有Gateway新增分支及客户端四图方法 | YMV-13～18、21、24～27；离线真实传输载荷断言，零供应商生成 |
| DEV-04 高级能力／确认 | 原模型能力组合、prepare最新解析、确认后冻结及执行前复核 | YMV-10、12、19～28；Job-v2／指纹／同次幂等回归 |
| DEV-05 高级UI | 供应商、连接状态、参数规范化、确认信息及异步保护 | YMV-08～12及原相关C++消费者；复用面数helper，不拆页面或改公共状态机 |
| DEV-06 定向验证与交付核对 | Python／C++相关回归、Windows增量构建、匹配运行文件及实窗验证 | 全部40项按方法记录；逻辑、GUI、真实供应商、视觉质量分别结算 |
| DEV-07 diff与文档 | 源码／产物身份、实际改动清单、维护文档与未验项 | 只复核本次范围，保持原用户工作与历史；不自动提交／推送／打包 |

复用本checkout dev.ps1及.tmp/dev/build、run、data。定向Python沿现有 test_yoyoclaw.py、test_advanced_multiview_models.py及实际变动的runtime／工作流测试；C++沿slic3rutils_tests中的AdvancedCreation、ModelGenerationClient及相关已注册展示测试。先重建对应受影响测试再执行，零匹配不算通过；不默认冷构建或全量回归。构建期间不改源码；运行验证使用独立配置、模型副本及匹配EXE／DLL／资源／sidecar，不终止用户实例。

能力范围变更时按工程规则更新最小review-map映射并运行 scripts/verify_ai_integration.py --json；若映射内容变化，用 scripts/architecture_review.py --readme update 同步生成区并检查。普通适配不新画架构图、不新增ADR或大型架构报告；维护说明随代码同步。

<a id="advanced-yoyoclaw-core-cases-20261118"></a>

### 6. 核心功能测试用例（40项，均待实施）

方法说明：A为定向离线逻辑／生产传输适配测试；N为匹配源码的原生消费者测试；W为真实Windows主窗口；R为明确预算内真实供应商生成；V为独立视觉评估。A可模拟供应商返回，不替代W／R；不另建mock服务冒充软件验收。组合方法分别记录证据，不能互相替代或把参数化子项重复累加。

| 编号 | 操作／输入 | 预期结果 | 方法 |
| --- | --- | --- | --- |
| YMV-01 | 已配置YOYOClaw，白名单返回有效可用Hy-3D | 实际查询后显示已连接；仅连接查询零生成POST | A／W |
| YMV-02 | 未配置、401／403、断网、超时、非法JSON／结构分别注入 | 未连接及对应原因；禁用新3D；不删凭据，不沿旧绿色状态提交 | A／N |
| YMV-03 | 白名单空或只有非Hy／贴图模型 | 已连接但无可用Hy-3D，禁用新3D；不切Tripo | A／N |
| YMV-04 | 白名单含3.1＋3.2、3.9＋3.10、3.10＋3.10.0 | 选择最高数字版本，尾零等价按明确变体规则处理 | A |
| YMV-05 | 服务端默认旧版；同时查询image目录 | geometry仍选新版；image列表及Qwen精确默认原规则保持 | A |
| YMV-06 | 最新项禁用／下线、带版本纯贴图、未知命名、同版本变体并列 | 不可用和非生成项不参与；未知／歧义明确阻断，不猜选 | A |
| YMV-07 | 快速切换、关闭页面、服务／凭据代次变化、重复render／capabilities | 旧响应无效；请求有界合并；模型概览不反复新增3D外调，Tripo入口不因新增YOYO3D查询阻塞；原2D目录调用独立记录 | A／N |
| YMV-08 | 高级打开供应商选择并切换Tripo／YOYOClaw | 两者均有效可选，默认Tripo；仅选中YOYO geometry采用新状态语义 | N／W |
| YMV-09 | 有描述、风格、上传、四图及多选时切换3D供应商 | 文本／选择／四图路径与哈希保持，零2D／3D生成 | N／W |
| YMV-10 | 从旧3.1／30万历史查看后发起新YOYO操作 | 历史不改；新计划用当前最新模型及100万默认，不把历史模型强制当新默认 | A／N |
| YMV-11 | 后台保存、只读工作台流程、busy期间刷新目录／切页 | 保留原编辑、命令及只读资格；目录回调不覆盖输入、不解锁或发生成 | N／W |
| YMV-12 | 连接、模型能力、四图、只读及busy条件分别不满足 | 3D按钮和后端拒绝一致；仅YOYO 3D失败不新增对2D编辑／Tripo／本地查看的全局锁 | A／N |
| YMV-13 | 打乱四图输入映射次序后提交有效计划 | front主图、left／right／back具名字段与冻结哈希逐一对应；一次POST | A |
| YMV-14 | 缺图、坏图、不可读、已变更哈希／版本 | 生成POST前拒绝，不补生2D、不降级单图、不改原件 | A |
| YMV-15 | 当前协议格式／尺寸／原始合计／Base64合计／包络限制边界及超限 | 合法边界通过，超限明确拒绝；不改原单图限制，不把Base64送入本地小JSON入口 | A |
| YMV-16 | 新高级YOYO默认生成 | UI、plan、Job及最终请求明确1000000目标；字段与已确认协议一致，非仅界面显示 | A／N／R |
| YMV-17 | Tripo200万／高质量切YOYO；直接伪造不支持选项 | UI规范化为100万／标准；后端拒绝非法请求；Tripo原200万仍可用 | A／N |
| YMV-18 | 最新可用Hy-3D的多视角协议未知或不兼容 | 提示具体原因、零生成，不换旧版／Tripo，不假称四图已支持 | A |
| YMV-19 | 打开确认，检查模型／面数／四图后取消 | 确认展示实际解析值；取消零供应商生成，保留草稿 | N／W |
| YMV-20 | 确认后四图、参数、组revision变化或计划过期 | 旧确认拒绝；不能将新输入塞进旧指纹提交 | A |
| YMV-21 | 双击、同次HTTP受理响应丢失后重传确认 | 同一Job／attempt，最多一次供应商生成POST，零额外2D | A |
| YMV-22 | 确认旧模型后白名单新增更高版本，旧模型仍可用 | 本次仍按冻结模型执行；下次新计划选新版，不能只对比最新catalog项拒绝旧计划 | A |
| YMV-23 | 冻结模型执行前被撤回或失去权限 | POST前拒绝并提示重新确认；核验后竞争失败保留原因，不换模型重发 | A |
| YMV-24 | 生成POST响应丢失／缺任务ID／429／失败 | 原错误与ambiguous／terminal分类、attempt保留；无自动付费重试或换供应商 | A |
| YMV-25 | 任务运行中白名单上新、短时GET失败 | 始终查询受理时model ID与task ID；原有有界GET恢复，无新生成POST | A |
| YMV-26 | 提交前／轮询中停止，及应用重启 | 本地停止／旧任务终止收尾规则保持；迟到结果不安装，不自动恢复／重购 | A／N |
| YMV-27 | 下载超时、坏GLB、缺材质或本地写入失败 | 不进入完成态；原任务／输入保留，具体错误可见，不购买新生成补救 | A |
| YMV-28 | 失败／停止／完成后再次显式生成 | 新plan／Job且基于当前确认四图；不复活旧生成，旧资产保持可读 | A／N |
| YMV-29 | 智能YOYO单图在新版目录下新生成，并查询已有旧任务 | 与高级共用最新版选模并冻结实际模型；原单图路径和图字段保持，新增经核实的固定百万面参数；旧任务仍按原模型和ID查询 | A／N |
| YMV-30 | GPT／YOYO 2D默认、其他白名单图像模型、0～3参考及编辑 | 原图像模型策略、请求和高级编辑规则保持，geometry变化不串到image | A／N |
| YMV-31 | Tripo高级四图和智能单图、100万／200万配置 | 原输入、默认、参数、确认、查询及错误路径不退化 | A／N |
| YMV-32 | 旧智能Job-v1、高级Tripo Job-v2及旧YOYO历史 | 原schema读取与资产关系保持，无批量迁移／模型ID重写 | A／N |
| YMV-33 | 有效产物实际面数与百万目标不同、或超过现有提示范围 | 记录实际面数并沿现有提示／质量策略；不新增精确相等门禁，不改网格凑数或付费重试 | A |
| YMV-34 | AI离线读取已有资产、用户数据目录输出、写入失败、脱敏日志 | 已有本地成果可读；沿用户模型目录；错误明确；不写安装目录或泄漏凭据／图片 | A／N |
| YMV-35 | 已有原生工程／G-code下显式进入工作台并往返只读AI | 原唯一交接、返回及锁规则保持，保留工程／撤销／G-code，无静默导入／切片或改预设 | N／W |
| YMV-36 | 已有大网格的预览、检查／修复、美颜、导入和切片 | 既有操作可用，记录本需求实际负担；不改算法、预算或恢复暂停优化目标 | 定向既有回归／W |
| YMV-37 | 匹配版本真实主窗口选择YOYO、查询及切换参数／供应商 | 可见状态、100万默认、四图保留、取消及窄窗可用；不以离线fixture代替该界面验证 | W |
| YMV-38 | 真实主窗口用既有本地模型完成历史查看、离线查看、交接及返回 | 智能／高级历史可用；只读及恢复入口正常；原资产和原生工程保持；零新生成 | W |
| YMV-39 | 经主窗口确认一次YOYO最新可用模型的默认面数四图生成，等待终态 | 正确模型／四图／默认参数、一次提交、真实task ID；下载、有效解析、预览、历史及显式工作台交接完成 | W／R |
| YMV-40 | 检查39的实际默认面数产物：四方向、纹理／颜色及本地操作 | 资产有效、实测面数与时耗单列；四图融合和主观质量独立评价，未达预期明确记录，不因接口成功自动判视觉通过 | W／V |

40项是验收编号，不等于40个新测试函数，也不与已有通过项累加。已有可覆盖测试优先复用，只有新增行为差异／缺口才补测试；GUI与真实生成以本次匹配版本取证，历史截图不能直接移作通过。

### 7. 真实验证预算、风险及完成条件

最新用户决定及结算：高级四图专项YOYOClaw生成上限20次，已用1次且成功，取代早期“建议1次且未授权”。YMV-39最小端到端已通过；40复用同产物检查，视觉偏差明确记录，不把上限当目标。按最新默认面数／外部脚本字段使用已有四图副本，真实task1514803344362586112；每次确已发出或可能受理的创建都计，失败留证，不自动加次。白名单／鉴权／同任务GET／下载另记；无独立智能、2D或Tripo预算，不以旧产物替代真实验收。

| 主要风险 | 约束与验收证据 |
| --- | --- |
| 新增3D目录使高级页／Tripo进一步变慢 | 模型概览不新增远程3D查询，单供应商快照及在途合并，提交前实时校验；原2D目录耗时不冒充已优化；YMV-07、12、31 |
| 自动升级影响智能或2D默认 | 只修geometry规则，显式评审智能新任务选模同步点；image默认及单图签名不动；YMV-05、29、30 |
| 目录升级／撤回改变确认内容 | 最新推荐与完整成员判断分离，Job保存真实模型，既有指纹冻结；YMV-20～25 |
| 协议／百万面字段或限额不确定 | DEV-01先核实，未知阻止相应生成分支；YMV-13～18，不以历史3.1样本冒充百万面通过 |
| 重复计费或错误恢复 | 单次授权、幂等、ambiguous分类及原停止规则复用；YMV-21、24～28 |
| 百万面下游与质量负担 | 复用通用产物链路，分别记录CPU／GUI与视觉，不改算法或原件；YMV-33～40 |

完成条件：用户评审确认后实施本稿限定范围；相关逻辑／消费者回归及Windows构建通过；40项逐项有方法、受测源码／产物身份、结果及证据，不将未验写成通过。实际字段透传、供应商成功和主观四图融合分别结算。若有未获授权或无法完成项，明确部分完成和原因；原未验／暂停目标保持，不顺带恢复。

若新增分支发生不可接受回归，优先撤回本次相关增量并回到原Tripo高级入口，保留历史Job及资产；不通过改写历史／原模型回退，也不在用户选择YOYOClaw的失败过程中自动改用Tripo。任何交付均核对完整匹配运行文件，不拼接不同版本DLL／资源。

本轮方案验证仅检查范围、40项唯一编号、源码引用、文档链接、历史段落保留及diff；不执行上述产品测试。当前状态：开发方案和用例已成稿，待用户评审确认；无实施或供应商调用完成结论。

# MAINLINE-BUGFIX-001：高级只读操作区本地提交完成，10／10项通过（2026-11-18）

当前焦点：workbench-navigation-and-initial-view-20261117／advanced-readonly-actions-20261117；codex/team/integration／d652b772abc137122aed45b30dcb1df4ea5f3236（实施及受测基线ad75c3bffb3a4d6250f790121b530bccfaf3d1a0），当前会话单writer。用户已批准实施并验收全部10项，并追加1次完整智能生成及本地Git提交授权；当前ADV-UX-01～10全部通过，本地提交完成。原9项见[方案10.7](2026-11-17-creation-workbench-navigation-and-readonly.md#107-实施与当前验收结果2026-11-18)，本轮智能对照及最终结算见[10.8](2026-11-17-creation-workbench-navigation-and-readonly.md#108-智能对照续验2026-11-18)，提交范围见[10.9](2026-11-17-creation-workbench-navigation-and-readonly.md#109-本地git交付2026-11-18)。

实施／验证：产品源码仅AdvancedCreationWorkspace.cpp，复用智能共用横向双按钮和底部提示，原Shell／Host／Session状态及动作不变；同步平台维护说明。223／223相关C++测试通过，Windows Run五步PREPARED、19656文件匹配。独立真实主窗口验证高级2D／3D只读、忙碌资格、显式恢复及未保存取消／确认、普通态、5轮往返、当前dpi=2及1251×781／1560×992截图尺寸。原生工程真实切片后的预览往返，G-code的SHA／大小／mtime及1次切片计数不变，无额外导入；验收工程另存qa-native-session.3mf。证据.tmp/dev/evidence/advanced-readonly-actions-20261117/validation.json。

首轮限制／承接：旧智能成功模型无法经现有UI恢复到普通完成态，故首轮在零新增生成范围内仅完成9项，未修改恢复业务或伪造会话。原有智能副本读取重算计时并补齐material_fragmentation_ok默认元数据的记录保留；旧44项、下载交付、模型朝向及其他未验／暂停状态保持。

追加授权／最终续验（2026-11-18）：用户明确“授权1次完整智能生成，完成第10项”，实际使用1／1次2D设计＋YOYO 3D、零Tripo，job749597de-a8e7-42d4-958f-ba72038ccb2c／flowbb17786d-464c-46a4-8cb4-3aa98ee7d60c／task1514441350593945600，1 attempt，ready／ready，GLB26349800字节。原独立配置和同版真实主窗口完成普通完成态、交接只读、真实网格修复期间左禁用右可用／重复点击无效、候选保护、结束后保锁、显式恢复原64字节描述／风格／供应商以及工作台成果保留；同dpi=2／344像素侧栏外观对照通过。原4份Job／attempt记录、1786份来源及新生成模型／图片／Job／attempt摘要不变；原G-code摘要不变，QA32460／sidecar44632均exit0。证据原目录smart-validation-20261118，原9项日志保留；源码／EXE／DLL未再改动，无需重复构建或重跑已通过223项。

本地Git交付（2026-11-18）：用户追加“提交代码，形成代码提交记录”，已提交d652b772abc137122aed45b30dcb1df4ea5f3236，标题“fix(ai): 对齐高级模式只读操作区样式与恢复入口”。三文件包括AdvancedCreationWorkspace.cpp、PLATFORM_ARCHITECTURE.md及本验收方案；暂存范围、已复核补丁、逐文件blob及受测源码SHA256一致，提交后索引为空。沿既有约定，两份含历史改动的主计划／短状态继续保留本地，不混入提交；本轮未重建、运行应用或新增供应商调用，未推送／打包／部署。validation.json保留原受测基线及产物身份，新提交映射另存.tmp/dev/evidence/advanced-readonly-actions-20261117/git-commit.json，不把Git身份变化算作新验收。

交付边界：本次10项验收全部通过；定向自动测试仍为223／223，不与GUI项数累加。代码diff与文档候选检查沿实际结果记录，追加授权仅增加上述普通本地Git提交。本节及短状态负责进度，专项JSON仅作证据；本轮配色适配只为独立测试准备保存本地副本，不覆盖原件，不扩展产品修改范围。

## 此前：Tripo 下载容错24项分层验收及本地提交完成（2026-11-17）

当前焦点：tripo-download-reliability-20261117；codex/team/integration／ad75c3bffb3a4d6250f790121b530bccfaf3d1a0（实施基线55e89a77662493c65e863aa7fac64532f12f258e），当前会话单writer。用户明确批准聊天中已收敛的开发方案并要求所有24项验收通过，后追加本地Git提交授权；本轮允许Tripo真实接口调用不超过10次，按实际发出的HTTP请求（含重试、下载与重定向）单独累计，优先复用已成功任务。此前Tripo生成6/6记录保持，不以新授权重置历史。

范围／状态所有者：修改tools/ai/tripo_client.py、model_provider_gateway.py、model_artifact_workflow.py和GUI共用ModelGenerationStatusText.cpp及对应定向测试／既有原子能力维护说明；现有Job／生命周期仍拥有状态，network_policy负责既有路由，下载器仅作本次最多3次尝试（退避1秒／3秒、停止可唤醒）。移除独立DNS预检，保留HTTPS／精确域名／重定向和TLS校验；结构化保留下载错误并沿既有failed结束。不得新增补下载、跨次恢复、URL刷新、系统DNS配置或自动付费生成，不修改YOYO／生成提交／输入质量／历史格式／工作台／切片。按追加授权完成普通本地Git提交，不推送、打包或部署；本轮产物和测试证据沿.tmp/dev/evidence/tripo-download-reliability-20261117。

本地Git交付（2026-11-17）：用户追加“提交代码修改，形成代码提交记录”，已提交ad75c3bffb3a4d6250f790121b530bccfaf3d1a0，标题“fix(ai): 增强 Tripo 模型下载容错与错误提示”。10文件包含4份生产代码、5份定向测试和原子能力维护说明，与已验快照逐字节一致；暂存范围／blob核对及diff检查通过，提交后索引为空。沿此前约定，两份进度文档保留本地，不混入历史进度修改；没有推送、重建、启动应用或新增接口调用，原241项Python／9项C++／24项分层验收和2/10真实请求记录沿用。validation.json保留受测基线和产物身份，本次提交映射另存.tmp/dev/evidence/tripo-download-reliability-20261117/git-commit.json，不把Git身份变化算作新验收。

实施结果：取消独立getaddrinfo预检，由既有HTTPS／代理路由解析目标；下载最多3次，退避1秒／3秒。临时网络及原七类HTTP重试，403等永久HTTP、TLS、地址安全及本地写入错误立即失败；既有Job停止事件贯穿两条Tripo下载路径，退避可被唤醒，读取／发布检查取消。下载错误分别映射artifact_dns_failed、artifact_download_timeout、artifact_transfer_failed，沿既有failed结束且上层retryable=false。原始异常链／errno／HTTP状态和脱敏路由保留，签名仅在请求使用。HTTPS／精确域名／重定向／TLS、Range和原子文件替换保持；无第二份业务状态。

验证分层：Python六组最终共241项、Windows原生状态文案9项全部通过（参数化和用例重叠不另累加），24个验收编号映射如下。真实接口仅2/10次：GET既有成功任务6fd8342f-22c4-408b-9958-5d5fc34c825d、GET其官方CDN结果，均HTTP200；修改后的生产下载器直连第1次成功，31,932,348字节／GLB v2完整长度及JSON结构有效，SHA256 23f77ac94e9d038e5520a27f49e0589aaf9b86b4f5cb18ebbcd6ee9a0628fbfe，用时约13.1秒，零新生成。代理及异常路径是离线受控传输测试，不外推为德国现场复现或真实代理实测。

| 编号 | 最终结果与验收证据 |
| --- | --- |
| DL-01 | 通过：正常GET一次成功，无退避；既有任务真实下载第1次HTTP200。 |
| DL-02 | 通过：实际urllib代理／CONNECT处理链，只解析registry代理并保留目标SNI；目标本机DNS设为11002仍下载成功。传输／TLS受控，无外网。 |
| DL-03 | 通过：第一次DNS失败，等待1秒，第二次成功。 |
| DL-04 | 通过：前两次DNS失败，依次等待1秒／3秒，第三次成功。 |
| DL-05 | 通过：持续DNS恰好3次，最终failed事件一次，原11002及异常链保留，无最终新文件。 |
| DL-06 | 通过：超时、连接重置、远端断开及IncompleteRead后可完成，URL／任务不变。 |
| DL-07 | 通过：408／425／429／500／502／503／504各最多3次，退避一致。 |
| DL-08 | 通过：400／401／403／404／407／410／422各仅1次，无URL刷新或新提交。 |
| DL-09 | 通过：直接及URLError包装的证书错误立即失败，不关闭TLS校验。 |
| DL-10 | 通过：HTTP、内嵌凭据、相似域名、非法端口在下载请求前拒绝。 |
| DL-11 | 通过：官方HTTPS重定向保留Range及完整查询；非HTTPS／非白名单重定向拒绝。 |
| DL-12 | 通过：原始签名URL进入请求，诊断不含签名查询；真实结果仅脱敏路径入证据。 |
| DL-13 | 通过：短传输后206从已有字节继续，最终abcdefgh及字节进度正确，不创建任务。 |
| DL-14 | 通过：Range后200重新写本次临时文件；持续短响应最多3次；声明／未声明长度超限立即清理。 |
| DL-15 | 通过：EACCES／ENOSPC及原子发布权限错误各仅1次，原完整目标文件保留。 |
| DL-16 | 通过：开始前已停止不连接。 |
| DL-17 | 通过：两次退避均由真实threading.Event及时唤醒，线程结束且不再请求；退出沿同一停止事件。 |
| DL-18 | 通过：连接返回／最终读取时收到停止，不发布迟到文件且清除.part。 |
| DL-19 | 通过：智能／高级下载耗尽只结束当前Job；单次fail／单个attempt，无上层重试或新付费任务。 |
| DL-20 | 通过：失败／停止／完成后下次显式智能操作新flow／request／job，高级新plan／job；当前操作内幂等保留。 |
| DL-21 | 通过：旧下载调用签名可用，停止事件只透传Tripo；错误码／errno／状态／attempt／路由保留，智能／网关回归及未改YOYO调用形态复核通过。 |
| DL-22 | 通过：三个新错误码×智能／高级共用中文映射，原始任务身份保留，不冒称完成或承诺补下载。 |
| WIN-01 | 通过（展示）：匹配Windows主窗口智能页，副本963ee33c失败记录实见DNS原因／错误码／任务ID／重新生成提示。 |
| WIN-02 | 通过（展示）：切高级页后进入共用工作台，副本4cafa542失败详情实见超时原因／错误码／任务ID，无补下载控件。 |

Windows证据边界：两项仅验既有原生只读失败详情和共用中文呈现，不冒充新生成失败全旅程。智能取Job-v1副本，高级Job-v2仅投影为既有失败查看器接收的v1诊断信封（保留advanced来源），不恢复或执行该副本；实时v2失败消费者及新操作行为由原生／Python测试覆盖。GUI没有Tripo请求或新增Job，两份副本始终failed／各一个attempt；1675份实际读取／复制的原配置及元数据SHA均未变，原模型未改。独立实例45208正常退出exit0，侧车38988随父进程结束。

构建／身份：CppTest20261117-220402-925九项通过；Run20261117-220638-316以NoLaunch五步完成，19656份安装文件核对匹配。EXE650068ff02444de85260d68e08ed3b77390348ef1dac2c2dbe3e2957087d81a3，DLL e8d6b10e7908b2c4dbed1a3856671ecdd85fbbf9e051cb6e4eda11772f57cd27；本轮生产源码与运行树一致。Python最终证据为220324-869的146项、220055-698中网关29／网络13／智能24／诊断8项及221010-736高级21项。首轮配置Python缺Pillow（215852-951）改用既有匹配3.12.13／Pillow12.2.0运行环境；新增测试误用_fail符号（220212-121）修正为既有_fail_job后复验通过，原失败日志不覆盖。

维护／交付：同步tools/ai/README_atomic_capabilities.md的下载契约；状态所有者、能力阶段、模块锚点及架构依赖未改，不扩写review-map或架构报告。完整Git集成锁检查通过，文档候选已人工核对及diff复核通过；当前没有PR，不把候选脚本的REVIEW_NEEDED写成已完成PR声明。完整验收、测试／源码／产物身份、调用登记和截图见.tmp/dev/evidence/tripo-download-reliability-20261117/validation.json。交付.tmp/dev/run/Honor Forge Studio.exe，本轮本地开发及Git提交完成，不推送、打包或部署。

返回点：此前工作台往返／只读44项及55e89a776624本地提交已完成；下方完整证据保留。模型首次朝向、粒子主观视觉／性能、历史缺口和旧暂停目标不启动、不取消。本轮限定下载容错实施及24项分层验收已完成，后续按新反馈处理。

---

# MAINLINE-BUGFIX-001：此前工作台往返／只读44项验收通过，模型朝向保留分析（2026-11-17）

高级只读操作区UX实施授权（2026-11-17）：用户已明确要求“实施并验收全部用例通过”，前述待审批状态由本次授权取代；按原方案第10节单代理实施。当前已将高级操作区切换为共用按钮和底部提示，现有Shell资格／动作、Host／Session真值不变；产品源码仅AdvancedCreationWorkspace.cpp，平台说明同步。dev.ps1 Check READY；后续增量构建、相关定向回归及ADV-UX-01～10真实／逻辑分层验证正在执行，未提前标记通过。初始源码副本及HEAD／范围保存.tmp/dev/evidence/advanced-readonly-actions-20261117/baseline.json，不新生成或调用Tripo、不提交／推送，保留旧任务状态和未提交进度内容。

高级只读操作区UX对齐审批稿（2026-11-17）：用户要求“输出软件修改方案和核心测试用例，我审批后再执行”。完整稿追加在[原工作台方案第10节](2026-11-17-creation-workbench-navigation-and-readonly.md#10-高级只读操作区ux对齐补充方案2026-11-17)，仍挂原编号，当前HEAD／分支ad75c3bffb／codex/team/integration，当前会话单writer。拟仅在AdvancedCreationWorkspace.cpp复用现有GenerationCompletionActions的只读投影及既有返回动作，将只读提示移到按钮下方，取消旧纵排只读入口并保持普通完成／查看模型语义；同步平台说明相关段落，不新增状态所有者、业务契约或共用样式。核心ADV-UX-01～10覆盖两阶段外观、忙碌资格、工作台返回、显式恢复及未保存确认、普通态回归、重复往返、窄窗和智能对照，均待审批后执行；已有44项不移作此次UX通过证据。验证计划复用相关原生定向测试及真实Windows主窗口／已有模型副本，零新增生成／Tripo调用。本轮仅更新审批稿和原进度记录，未改产品代码或运行构建／测试／GUI，不继承前任务Git提交或外部调用授权；此前下载交付和其他未验／暂停状态保持。

只读按钮UX补充检查（2026-11-17）：用户追加检查“生成完成→进入工作台→侧栏AI创作”场景，明确智能模式截图的UX与功能正确；本轮仅检查，不授权实施。检查版本codex/team/integration／ad75c3bffb，相关GUI文件最后变更仍为55e89a7766。智能通过GenerationCompletionActions::set_read_only显示横向等宽44DIP双按钮，左“返回AI创作”为带图标次按钮，右“返回工作台”为带图标渐变／光晕主按钮，提示在按钮下方；高级update_model_presentation在readonly时隐藏该共用组件，改为纵向全宽的view_model（32DIP，上方“返回工作台”）和return_button（40DIP，下方“返回AI创作”），没有对应完成风格／图标／渐变／光晕，提示在中央顶部status。现有实窗证据.tmp/dev/evidence/creation-workbench-navigation-20261117/gui/076-handoff-background-user-ai.png及080-resized-readonly.png与当前源码一致。两模式共用Shell的can_return_to_image_design／return_to_image_design及只读返回工作台导航，功能规则一致，UX未对齐；原44项功能验收不等于两模式视觉一致性验收。此次只读源码／既有截图核对，无新增GUI、构建、测试、生成或接口调用；仅更新现有进度记录，产品代码未改。UX对齐尚未实施，后续须按明确需求限定范围；此前下载容错及本地提交完成状态、模型朝向与旧未验／暂停目标保留。

当前焦点：workbench-navigation-and-initial-view-20261117，沿codex/team/integration／55e89a77662493c65e863aa7fac64532f12f258e（实施基线7221efa76054dcc1fbc313da07462c9c6842ce64），当前会话单writer。用户已明确授权按[工作台往返／只读方案](2026-11-17-creation-workbench-navigation-and-readonly.md)实施并验证全部44项；本轮在该范围完成实现与分层验收，逐项结果在该稿第9节。模型首次朝向独立保留分析；原粒子视觉、生成流程整改及旧暂停／未验目标保持各自状态；按追加授权完成普通本地提交，不推送。

本地Git交付（2026-11-17）：用户追加“提交代码修改，形成git提交记录”，已提交55e89a77662493c65e863aa7fac64532f12f258e，标题“fix(ai): 修复工作台往返与创作只读恢复流程”。共30文件：27份代码／测试与既有44项验收快照逐字节一致，加平台说明、review-map和本轮方案／验收稿；暂存diff检查通过，提交后索引为空。按此前约定，主计划及current-development.md继续排除提交，工作树仅保留这两份进度修改；没有推送、重建、启动应用或新增生成。旧validation.json保留实施时HEAD／产物身份，新提交与受测内容映射另存.tmp/dev/evidence/creation-workbench-navigation-20261117/git-commit.json，不把Git身份变化冒充新一次产品验收。

实施交付／返回点（2026-11-17）：侧栏纯导航与显式资产交接分开，ModelGenerationFeatureHost内唯一CreationWorkbenchContext在成功交接后锁定智能／高级来源，显式“返回AI创作”才解锁；完成／加载／错误态均保留恢复出口。内容遮罩不吞侧栏，导航释放展示等待但保留真实请求／原生事务，迟到完成／回滚不抢页。历史worker按请求先结算loading／busy再drained恢复，旧回调不清新占用；后台检查不因隐藏而取消。实际Plater子视图保留自动预览，未保存工程／撤销／有效G-code保持。首轮实窗发现并修正按钮截字、自动预览返回丢失、大模型解析误耗首帧预算及ONNX静态析构退出崩溃；第三版相应旅程复验及正常退出通过。

验收结果／证据（2026-11-17）：NAV10／FLOW10／ASYNC10／NATIVE6共36项生产状态机／加载器／消费者测试及WIN8项真实主窗口均通过，异常fixture与实窗分开列证。386项相关C++（20261117-184305-001）、48项生命周期（20261117-173626-085）和74项补充定向（20261117-202025-754）通过，交叉不累加；最后补测真实缺失／坏OBJ／独占句柄不可读。首轮164836构建主动中断、201403测试误用installable断言及首版退出c0000005保留失败证据，后续修正验证，未弱化产品门禁。Build20261117-185113-215与NoLaunch20261117-185327-043通过；19656安装文件匹配，受测native identity cc4ed934c57baa17317da21be7f8a708bcef830181ad094747c1bcea0e8cf322，EXE650068ff0244／DLL0335f6df7577，后续仅补测试／文档。第三版PID32412完整20轮、1251×781缩小窗口恢复出口／显式解锁、最小化恢复及初始化前景推理后的正常关闭exit0；主屏3120×2080、dpi=2，不外推其他DPI。切片后只读AI往返保同一5431700字节G-code及SHA462BF33C…2A2E8650、未保存位置和Undo／Redo。2227份原资产摘要一致；完整证据.tmp/dev/evidence/creation-workbench-navigation-20261117/validation.json，原始截图／树／日志与逐项映射同目录及方案第9节。

真实生成／剩余边界（2026-11-17）：沿原YOYO授权，本轮主窗口新增2次3D均ready（task1514204663624253440、1514227138890186752），分别1 attempt；最终实例等待往返不重提任务、旧兔／新企鹅资产分离、显式交接才锁。高级复用既有Tripo组4cafa542-c827-4003-9120-32d5475fd222，无新增Tripo，累计6/6保持。第二版高级旅程／断真实sidecar的离线查看与恢复按独立版本取证；第三版全部相关修正复验。QA与其sidecar已正常结束，最终工程另存qa-native-final.3mf。模型朝向仍未实施，粒子主观视觉、性能持续目标及其他历史缺口保持；用户可试用.tmp/dev/run/Honor Forge Studio.exe；本地代码提交见上方追加记录，未推送、不打包发布，两份进度文档继续排除提交。

原始需求核对（2026-11-17，用户最新明确）：①AI生成3D后，点击“进入工作台”交接成果并进入工作台流程，创作保持锁定只读；②任意时间都可通过最左侧“工作台”导航进入其页面，不能由生成资格、加载busy或只读锁拒绝；③工作台流程内点击侧栏“AI创作”只进入只读查看，切页不解除锁定，只有明确点击“返回AI创作”才恢复编辑。页面可见性与流程归属必须分开，智能／高级遵循同一需求。之前建议“普通AI创作导航优先允许编辑独立草稿”偏离需求，现明确撤回，不能作为后续实施依据。原回滚清理、保留已有工程／G-code及补齐可见出口方向继续有效，但单独修busy不足以满足全天候工作台导航。上述需求已确认，本轮仅细化方案文档，未新增实施授权。

修改边界／验收稿来源（2026-11-17，后续已获授权并完成上方实施）：已形成[AI创作与工作台往返方案](2026-11-17-creation-workbench-navigation-and-readonly.md)，以侧栏纯导航、首次资产交接、显式恢复编辑三个动作区分资格；已成功交接的创作归属由现有FeatureHost返回上下文统一维护，Shell／高级页只投影。覆盖完成页恢复按钮被隐藏、高级编辑与导航消费者、全Shell输入过滤／长过渡占用、迟到回调抢页及历史取消排空前后busy结算。原生Plater工程／G-code／撤销保持，首次交接文件／身份与写入保护不放宽；生成供应商、历史格式、粒子、首显相机和旧暂停目标不纳入本稿。模型朝向问题继续未结，未因方案缩小而取消。

验收设计（审批阶段原记录）：NAV-01～10、FLOW-01～10、ASYNC-01～10、NATIVE-01～06、WIN-01～08，共44项；36项定向逻辑／消费者和8项对应新版本Windows真实主窗口分层取证。明确切片后完整往返、空／生成／处理中导航、流程锁保持与显式恢复、运行中历史取消及旧回调、工程／G-code／撤销保留。优先既有本地资产，WIN-06必要真实生成沿原YOYO授权；Tripo6/6已满不新增，不能把受理或fixture当真实生成成功。审批阶段仅检查文档内容／引用／编号／diff；后续授权与44项实际结果已在上方及方案第9节更新，不移植旧52项通过状态，两份进度文档继续排除提交。

交互分析结论：Shell的侧栏“工作台”固定调用show_model_view(Workbench)，未按已有原生工程的Slicing／Preview子视图返回；从Image且已有model_path进入时又调用begin_workbench_presentation，重新经过编辑器准备／首帧事务。失败回滚仍回到原只读创作页。m_saved_creation_input存在时，导航到Image会设置m_image_page_view_only；apply_model_generation_state为此准备ReturnToDesign按钮和提示，但refresh_inline_generation在complete时无条件隐藏同一secondary按钮。完成双按钮的“进入工作台”资格读取智能生成面板快照can_open_workbench，而侧栏返回依赖另一个WorkbenchAssets面板的实际状态，两类动作及两个状态所有者没有区分；不能把底部禁用直接归因于同一个busy字段。

现场日志补证（2026-11-17，用户提供11月16日晚导出包）：C:/Users/mooreb/Downloads/HonorForge_Logs_20261116_201555/logs/debug_Mon_Nov_16_20_04_25_3436.log.0:33440在20:13:04.146记录slice completed success=true；:33704在20:13:08.607记录running=0、invalidated=0；:34386在20:13:16.134记录切片、支撑及G-code均已完成，:34387复用同一G-code结果。:34400在20:13:21.543出现呈现回滚；:34450、34456、34462、34468、34490在20:13:46.739至20:15:34.398共5次记录page_initialized=true、busy=true及全部所列布局组件true，随后约0.1秒回滚并记录stage=presentation、reason为空。这已坐实现场反复重试被忙碌门禁立即拒绝，不能再笼统归为首次布局／首帧15秒等待。另一进程debug_Mon_Nov_16_19_00_44_33624.log.0:70401在20:03:40.317先回滚，:70476在20:03:44.773同样busy=true拒绝。20:13:15的GL上下文日志明确重试成功，随后预览gl_error=0，不是这5次入场拒绝的触发分支。

加载回滚清理缺陷：ModelGenerationArtifactFlow.cpp:82设m_preview_loading／m_busy=true，:124先调用history_open->worker_finished()并在其返回true时提前return，清零位于:132／137～138而被跳过。ModelHistoryOpen.hpp:49～60在取消后等待worker排空、同步执行drained恢复并返回true；ModelGenerationHistoryOpen.cpp:424～429对未安装目标只恢复原呈现并refresh_controls，不清加载标志，后者又在ModelGenerationPanel.cpp:3148用仍为true的m_preview_loading保持m_busy=true。因此运行中历史加载取消／超时回滚存在确定的残留忙碌路径，与两段现场“回滚→持续busy拒绝”时序吻合；1607014e82也含同一早退，非本轮新增粒子或11月17日生成整改引入。已有request级取消测试只检查worker_pending及恢复次数，没有覆盖面板busy与后续导航。日志没有每次字段赋值、历史请求开始／排空分支及原始点击事件，故直接阻断分支已确认，具体每次回滚由手动取消还是超时及实际加载阶段不冒充逐事件复现。导出manifest为1.0.3（engine02.08.01.55），日志名义build459c527本地无对应Git对象，未核实导出EXE／DLL与当前源码逐字节一致。证据在.tmp/dev/evidence/workbench-navigation-and-initial-view-20261117/navigation-log-analysis.json；原导出日志摘要保持。

朝向分析结论：ModelPreview3D::initial_view_angles和front_view固定按“Z-up且正面+X”设置相机，新安装及缩略图共用该策略；ModelArtifact加载GLB只执行(x,y,z)→(x,-z,y)的上下轴／毫米换算，不判断主体正面。现场2026-11-17 14:52日志对应YOYO job cbfecb89-2b24-4d24-b73d-8c19b6586458／task1514159123712589824，312032顶点、500004三角面安装和渲染正常、gl_error=0。复用同job已有analysis-model.obj离线四向渲染，当前+X相机与截图2侧脸吻合，-Y相机显示正面，相差90°；OBJ／GLB摘要前后相同，新增生成0。证据：.tmp/dev/evidence/workbench-navigation-and-initial-view-20261117/{orientation-analysis.json,cardinal-view-comparison.png,current-vs-front.png}；现场日志C:/Users/mooreb/AppData/Roaming/Honor Forge Studio/log/debug_Tue_Nov_17_14_44_37_34976.log.0:4036、4039、4051。严格语义渲染器拒绝该GLB的量化扩展后未放宽检查，改用既有原生坐标分析OBJ；这些离线图只用于方向分析，不冒充真实GUI验收或光照对比。

建议边界（按上述原始需求修正）：侧栏导航恢复已有工作场景及切片结果，尚无工程／模型时展示正常空工作台；AI正在生成、工作台加载／处理时可显示对应进度，具体修改／写入动作继续按原资格控制，页面入口不共用新资产交接或busy门禁。仅切页不提交新生成、不重新导入模型、不清工程或G-code，也不改变创作流程锁。AI成果首次“进入工作台”仍执行实际资产交接校验，成功建立对应流程锁，失败恢复原态；工作台流程内AI页面保持原图片／文字／风格／模型配置只读，允许查看、预览及往返导航，并持续提供可见的“返回AI创作”动作。底部“进入／返回工作台”在已有工作台流程时使用导航资格，不能只读取生成快照can_open_workbench；完成双按钮布局不得覆盖恢复编辑出口。明确恢复编辑沿原草稿和工程保护逻辑，不在切页时自动解锁。加载取消仍等待真实worker排空；只结算属于当前请求的加载／忙碌状态，并在drained回调可能启动恢复前完成，不能无条件清零或在恢复之后覆盖新请求busy。错误提示用于真实资产交接／加载／首帧故障，不得以通用准备未完成弹窗阻止普通工作台导航。朝向通过来源／格式的朝向契约映射到预览相机，先兼容旧+X和已确认的YOYO -Y；不能将所有供应商／历史模型一律旋转90°，不修改网格、切片、材质、摘要或已有用户视角。来源约定的正面与精确重建原2D相机是两级目标，后者需要另有相机元数据或图像配准，不能承诺任意模型100%还原。

验收缺口与恢复点：上轮WIN-06验证完成模型／历史可打开和进入工作台，未覆盖“切片完成→只读AI创作→侧栏回原切片预览→继续编辑”的完整旅程；相机单测只验证将+X转向屏幕，并未证明不同供应商真实模型的语义正面。原52项按原定义通过保留；本次新增问题未修复、未实窗复现，不沿用其通过结论。后续如授权实施，覆盖智能／高级、空工作台、AI生成中／工作台处理中／切片前后均可导航、来回切页锁保持、显式返回才解锁、首次交接失败无残留锁、呈现失败／取消、保留G-code和未保存工程，以及各来源模型首显／正面／缩略图和用户视角保持。当前停在分析交付，不自动启动开发或新生成。

本轮方案文档校验通过：44项编号连续唯一，25处本地引用、7个既有测试源文件及4个命令入口存在，表格／围栏／空白和git diff检查通过；新增稿与两份既有进度文档互链有效。仅证明方案可评审，44项产品验收未执行；产品源码与HEAD保持7221efa760，无构建／应用／生成／提交。

## 上轮交付：生成流程整改已提交，52项分层验收通过（原粒子视觉复评保留）

最终返回点（2026-11-17）：用户要求的两步已完成：粒子动效单独提交d36337eccfba62da83363da882b6985544f2764a（25文件）；其后生成整改实现并按[52项方案第8节](2026-11-17-model-generation-quality-gate-remediation.md#8-审批稿检查与实施结果)逐项记录分层验收，44项定向自动／消费链复核、8项Windows实窗通过。沿codex/team/integration、当前会话单writer；用户最新明确要求提交后，整改代码、测试、维护文档及方案已本地提交7221efa76054dcc1fbc313da07462c9c6842ce64（43文件）。两项提交均未推送；本主计划与短状态按用户既有排除要求保留本地修改。

提交收口（2026-11-17）：提交前核对当前产品代码与最终受测运行版本一致，仅进度文档发生变化；复用既有C++347／Python337及52项分层验收，不重复构建、实窗或付费生成。暂存43文件的范围与空白检查通过，提交包含平台说明、review-map、能力说明和52项方案／结果，不包含两份进度文档、凭据、用户资产或本地大产物。最新授权仅新增本地Git交付，不新增推送／PR、发布或旧暂停任务恢复。

交付行为：智能每次新flow／request／job并重新2D→3D；高级每次用当前确认四图新plan／job，无额外2D；停止收尾后可编辑并再次新建、无旧3D恢复，重启不复活未完成生成；同操作幂等／当前查询和过期回调保护保持。内容质量／18%／配色／粒子不再决定提交资格，真实文件／四图／能力契约保留；YOYO错误详情贯穿Client→Gateway→attempt→public job→GUI，未知原因不判断余额。既有历史侧栏新增只读“失败记录”，旧记录缺详情明确说明，不网络查询／恢复／重买或替换当前草稿／模型。

验证证据：C++347／347通过（20261117-135053-532），Python九文件337项逐文件通过（133423前八文件327项，133533正确计时文件10项；前一批未匹配文件的总体FAILED原样保留）。最终Windows Run20261117-142005-215五步PREPARED，19,656运行文件MATCHED，构建来源f9a6f37c9dec、EXE650068ff0244／DLL438735277c75。实窗已覆盖智能新建、同输入再生成、停止改风格／文字、高级同四图停止后新建并ready、重启无恢复、完成模型／工作台、旧失败详情、中文路径／坏文件／真实断服务。失败列表分隔符／弹窗位置在实测后修正并以最终版本复验；查看前后草稿相同、19份job未新增／改写，已有机器人模型保持。450项原始文件及234项副本原资产摘要不变，高级四图版本／顺序／摘要相同，额外2D为0；验收实例正常退出，原件及其他实例保留。源码／产物／逐项结果、真实任务及截图见.tmp/dev/evidence/generation-wait-particles-20261116/process-remediation-20261117/validation.json。

真实预算与剩余：本轮YOYOClaw新增3、Tripo新增2，累计9／6（Tripo6/6已满，不再调用）。智能第一任务及高级第二任务实际ready；其他3项在受理后主动停止，不将受理记为供应商成功。旧YOYO任务只读查询取得InnerError，旧本地记录未保存详情故界面如实兜底；零新增生成补错误、不篡改原记录。原GENWAIT34项的粒子视觉／性能未验、用户流动感／景深复评、原现场task是否复用的历史证据缺口、账单／供应商内部细因及旧性能暂停均保留，不随本轮52项改为完成。下一步用户可直接使用.tmp/dev/run/Honor Forge Studio.exe复核本轮功能；本轮已授权实现验证无需再例行等待“继续”，后续仅按反馈推进，不恢复旧暂停目标。

收尾检查：集成守卫保留Git检查并通过，架构140锚点／29能力、README通过；文档同步候选检查无错误，尚无PR声明的REVIEW_NEEDED不冒充PR通过。最终GUI之后仅更新本方案／主计划／短状态的验收文档，产品源码与受测运行版本保持一致，源码差异及各层证据记录于process-remediation-20261117/validation.json；原始失败日志保留。

阶段返回点补充（2026-11-17，以下为补入口前记录，已由上方最终结果承接）：智能新建、相同输入再生成、停止后最新风格／文字新建，高级同四图停止后新plan／job及完成模型已实测；重启不恢复、中文路径／坏文件／真实断服务停止不误报成功已留证。发现WIN-07缺少旧失败详情入口，随后补只读“失败记录”；该入口与52项归档已于上方完成，不再作为待办。

实施验证返回点（2026-11-17 12:58）：两模式每次新建／停止不恢复、当前请求幂等和停止收尾、旧数据不复活、质量非阻断与YOYO详情链已实现。最终定向Python9文件335项通过（.tmp/dev/logs/20261117-125217-701），C++357项通过（20261117-125327-801），首次286项亦通过但不重复累计。原19.6541%现场误拦图经副本应用层真实文件校验正常派发一次3D，原false报告／摘要不变，无付费调用；补查复现质量分析TypeError仍阻断后，改为可选建议失败降级并显式保留JobStopped，扩展类型／字段／超时和取消回归通过。Windows Run20261117-125603-465五步通过；下一步完整运行身份复核及独立副本8项实窗／预算内真实生成。52项仍需逐项归档，未将自动回归冒充全部验收。集成守卫、映射139锚点／29能力与README检查通过，文档同步候选检查无错误；原首次构建因开发期间维护文档变动导致来源检查失败、并行Test锁冲突和Python缺Pillow／新测试fixture错误均保留原日志，最终冻结源码重跑通过，不削弱检查。证据统一在generation-wait-particles-20261116/process-remediation-20261117；Tripo4/6、YOYO6暂未新增。沿原分支单writer，不提交后续整改、不推送。

最新执行返回点（2026-11-17）：用户明确要求①先提交本地粒子动效改动②实施开发并验收方案全部52项。已完成本地提交d36337eccfba62da83363da882b6985544f2764a（25文件，粒子／图源／CPU前景运行资源／测试及对应平台文档），未包含两份进度文档和本次整改方案、未推送。此次开发基线改为该提交，沿codex/team/integration、当前会话单writer；修改范围为方案中的智能／高级生成、停止、旧记录、质量及错误链和相关测试／维护文档，不恢复其他暂停目标。当前开始核对状态机并实施，52项仍待执行；优先YOYO，Tripo累计4/6不重置。保留用户实例、原件与全部既有证据；新整改暂不自动提交或远端交付。

上一轮：统一软件开发方案／测试用例成文待审批（2026-11-17，现已获上方实施授权）。按用户“输出软件开发方案和测试用例到文件中，我先审批”授权，完整重写[审批稿](2026-11-17-model-generation-quality-gate-remediation.md)，以“每次新建、停止不恢复”替代旧恢复／差异复用方案，保留取消内容质量硬门禁和YOYO真实错误详情两项目标。归属仍MAINLINE-BUGFIX-001／generation-wait-particles-20261116／stopped-input-new-intent-20261117；codex/team/integration／1607014e82，当前会话单writer，本轮范围仅审批稿、主计划与短状态。

审批稿边界：智能每次有效操作重新2D→3D，新flow／request／job；高级基于当前确认四图创建新model-plan／job，不隐式重画四图，修改图片／文字／风格后先准备匹配套图。停止收尾完成后提示成功、保留草稿／资产、撤除旧3D恢复，启动／旧记录不复活生成。保留同次幂等、当前任务内查询／切页连续性、停止早于受理及旧回调隔离；高级已终止旧未决记录不能卡住新建。旧质量报告false不阻断，真实文件／输入版本／模型能力校验保持；YOYO公共终态code保持，具体错误可选透传，不将InnerError等误判为积分不足。整体中等风险，提交身份和停止交接为重点。

验收设计：NEW-01～14、STOP-01～12、QG-01～10、ER-01～08、WIN-01～08，共52项，全部待执行；旧37项及其恢复验收由本稿完整替代。覆盖最新输入、新身份、停止各阶段／失败／迟到回调、旧记录／重启、资产保留、质量非阻断、真实错误与Windows主窗口。自动测试、编译、主窗口、供应商受理／终态及粒子视觉分别取证；原GENWAIT视觉未验、现场task是否复用未证实、账单细因及旧性能暂停均保留。

本轮文档检查通过：52项编号连续唯一、8处链接及显式源路径有效、9个C++标签与7个Python测试文件存在、预算／Markdown表格／围栏／空白和进度文档diff检查通过；仅证明审批稿可评审，产品用例均未执行。未改产品、构建、运行测试、启动GUI、新生成或Git交付。调用累计仍YOYOClaw6／Tripo4/6（代理Tripo1），本轮0、不重置。后续真实验证优先YOYO；高级能力未核实不降级单图，Tripo最多用实际剩余额度执行停止后新建组合。下一步待用户审批本稿，明确授权实施后按稿开发和验证，不按下方历史恢复方案执行。

上一轮正式需求决定与重评来源：每次新建、停止不恢复（2026-11-17，已由上方审批稿承接）：用户明确简化规则：AI创作智能／高级的“生成3D模型”“重新生成”等有效生成操作一律发起全新流程，不因输入相同、旧任务失败／停止或已成功改走原任务恢复；用户停止后不保留可恢复旧任务、不提供恢复入口，完成停止业务后提示停止成功。当轮授权是据此重新评估，不是实施。原MAINLINE／stopped-input-new-intent-20261117、codex/team/integration／1607014e82及单writer不变。此前“按输入差异选择新建或恢复”“保留显式恢复原task”方案及3D配置复用优化不再作为执行方向，由本需求承接；历史静态根因事实保留，旧验收中要求停止后恢复同task的项现由审批稿替换。质量门禁不阻断3D、YOYO错误详情、粒子视觉未验及旧性能暂停仍保留，不随本变更取消。

建议产品边界：智能每次有效生成都冻结当前输入／配置，分配新flow／request／job，重新进行本轮图像准备及3D；无输入变更也如此。高级每次3D生成都基于当前确认四图创建新model-plan／job，不复用旧3D任务；四图是当前输入资产，不等同于旧任务恢复，改变图片／文字／风格后仍须先生成匹配套图。若“全新流程”还要求点击高级3D按钮自动重画四图，属于额外两步改一步和图像调用预算变化，本评估建议保持既有四图确认步骤，不隐式扩大。停止成功后页面回可编辑／可新建态，保留用户当前输入，撤掉恢复按钮及恢复提示；停止任务不进入待恢复列表，重新进入页面／重启不找回旧未完成生成。已完成模型、用户原图、当前设计图和高级套图属于资产，继续保存／查看／进入工作台，不因停止清理任务而删除。停止期间临时持有任务ID及取消状态以找准旧操作，实际终止后清理活动关联、pending恢复状态和恢复索引；技术诊断日志不构成可恢复会话。本轮不物理删除旧文件或操作原任务。

范围／风险重评：长期产品分支明显减少，不再需要完整输入差异驱动的恢复决策、停止检查点、跨次任务复用和恢复UI；业务真值仍在既有Panel／SmartGenerationFlow、AdvancedCreationSession及Python任务应用。首次改造为中等规模、整体中等风险，且比上一轮“智能为主、高级只回归”的文件范围更广：①智能Panel／Submission／Shell的新建提交、旧快照覆盖修正、stop终态和startup／pending恢复投影；②高级FeatureHost／Session／TaskFlow／Monitor及Workspace的stop、model-job绑定、恢复按钮、重开套图任务观察和未决收据处理；③共用UIState／InlineView／Route的恢复资格、停止展示、预览／粒子／首帧身份交接；④Python model_job_application／lifecycle／repository及advanced_multiview_models／投影的停止后恢复筛选、终态清理、旧model-links展示和旧未决任务拦新建。尤其advanced_multiview_models.py:42的_require_resolved会遍历旧任务，旧attempt为creating／ambiguous时即拦住新model-plan；即使移除恢复按钮，新建仍会被旧任务卡住，必须使已终止／放弃记录退出该恢复门禁，而不误取消正在进行的新请求保护。上述是必查接缝，具体是否改文件及共用API删除与否需在实施方案按实际消费者确定；不把全面物理删文件当成前置。Orca切片、预设、3MF、几何／配色算法、账号及供应商建模算法预计无直接修改。

剩余必要约束：每次“有效点击”是新的用户操作，但进行中按钮禁用、同一次操作的双击／网络重传仍只提交一次；取消跨任务恢复不取消单次提交的幂等。停止请求受理可能只返回stopping，必须完成本地等待／下载／自动3D派发的停止与旧回调失效后再提示成功；停止失败不能显示成功。stop发生在创建受理回执前时，迟到的旧job也必须只进入终止收尾，不再绑定页面或生成3D；不能先删除全部身份让旧工作失去取消对象。当前仍运行任务的短时断线重连／GET查询和切页返回仍属于本轮任务，不新建付费任务；用户停止、任务结束或重新启动后不把旧任务作为可继续会话。已提交云端生成可能继续运行／计费，不把“本地停止成功”承诺为供应商取消／退款。取消内容质量门禁后，用户停止仍须阻止自动进入3D；旧粒子／预览／模型回调不得重新显示旧任务，失败后的重新生成也必须新ID。保留真实文件校验、模型能力及高级四图版本／摘要确认。

上轮验收／文档影响（当时待重写，现由上方52项审批稿承接）：应把两模式、输入变／不变、上次成功／失败／停止下的所有3D生成入口参数化，验证下一次有效操作均有新ID和最新输入；停止准备／已提交3D／本地加载、停止早于受理／晚于完成、旧回调后到、页面返回／重启均无旧任务恢复；完成模型／原图／高级套图不丢，现行任务双击／网络重传不重复提交；高级停止后同组可再次新建，不被旧model-link／ambiguous门禁卡住。既有37项审批稿中恢复相关QG-10／11／13／15、ER-07／08、WIN-02～05等需逐条改写或替换，其余质量／错误用例按最新边界复核，不再宣称原37项可直接执行。已将旧稿状态标为“需按新需求重写，恢复部分被替代”，没有完整重写或开始实施。该段保留为当轮评估来源，当前决定与下一步以上方最新返回点为准；同一忽略证据analysis.json追加决策与评估。无产品修改、测试运行、构建、GUI、生成或Git交付；调用累计YOYOClaw6／Tripo4/6（代理Tripo1）不变，后续必要验证不重置预算。下一步据本需求重写具体方案／验收与受影响维护文档，再按明确实施授权执行。

停止后编辑整改影响／风险评估（2026-11-17，已由上方最新需求替代原恢复／复用取舍，以下保留评估来源）：用户要求先评估方案影响范围和修改风险，本轮仍仅分析，沿原stopped-input-new-intent-20261117／codex/team/integration／1607014e82、当前会话单writer。评估结论：核心修复集中在智能输入与任务编排，整体中等规模／中等风险；提交身份、防重复、停止交接与异步过期保护属于高风险点，不能按按钮文案小改处理。业务真值仍在既有Panel／SmartGenerationFlow及ModelJobApplication；Shell只适配草稿／动作，不能新建第二套任务状态。

必须覆盖的接缝：ModelGenerationPanel.cpp的输入／选项同步、恢复资格、比较和状态发布；ModelGenerationSubmission.cpp／SmartGenerationFlow.hpp的新建／停止／恢复／自动进入3D；RedesignShell.cpp及RedesignCreationModel.cpp的提交前输入冻结、快照回填和恢复动作。RedesignModelRoute.hpp、ImageDesignDraft.hpp及共享ModelGenerationUIState／same_content是重要消费者，优先保留原防过期规则及旧任务呈现身份，按需要调整投影而非全局放宽路由；字段变化必须覆盖所有快照消费者。ModelGenerationLibraryView.cpp的3D选项异步保存会对原job发PUT并在回执中重设控件；其前提只允许awaiting_confirmation且无attempt，停止或已提交旧任务不能因新草稿被写回／改名为新任务。handle_status及图片／模型下载、启动恢复、历史打开／返回AI创作、粒子／模型首帧均须核对新旧身份；旧任务留历史、实际成果进入原工作台及下游的链路做定向回归。高级独立Session、model-plan／resume及四图摘要确认主要作为回归范围，目前未证明需改其核心；Orca切片、预设、3MF、几何／配色／修复、账号和供应商生成算法预计无直接修改。

主要风险与控制：①新用户意图、相同输入的新操作、同一请求重传和恢复必须先按命令语义区分，再用完整有效输入校验；仅用输入相同或dirty标志决定复用会造成重复付费／误恢复。②一次冻结最新输入及全部配置后再同步、验证和提交，防同步回调／选项保存回执把新草稿回填旧值；校验失败保留草稿。③保留sequence／session／flow／job的旧回调隔离，停止尚未完成时仍禁止冲突提交；不能通过清空旧task或取消路由保护修复。④如改变pending fingerprint编码或字段，兼容已有未决回执，不能升级后直接遗忘旧请求；打开历史／启动查询不自动授权下一付费阶段。⑤图片身份覆盖内容或可验证版本，不只路径／mtime，摘要／解码准备留后台，不在每次键入或GUI刷新重读大图。⑥与待批质量门禁整改共享自动提交／恢复函数：解除内容门禁后仍须尊重用户停止、草稿变更、幂等和文件故障；YOYO错误细节不改变终态／重试语义。停止旧远端任务通常只停止本地等待，新任务可能与旧任务同时在供应商运行，不能承诺停云端或退款。

范围取舍建议：先修复“停止后编辑→按最新输入新建”和“明确恢复→原冻结任务”闭环，沿现有智能新建流程，无需为核心缺陷新增HTTP接口／历史格式或改供应商SDK。上轮提到的“仅改3D配置可复用设计图”是可选节省图像调用的优化，尚未批准；进一步检查model_job_lifecycle.py:122、model_job_application.py:426及AIModelGenerationClient.cpp:495发现reuse-design虽然支持停止／失败／就绪源并创建新child，但请求体为空、没有调用方幂等身份，child也没有赋新smart flow／request，使用Job默认advanced；不能直接接进智能新建当作完整实现。纳入该优化会增加C++客户端、Python应用／生命周期、创建幂等、智能持久化／重启恢复及缺图回滚的中高风险修改；省去一轮2D调用的收益要与此范围单列评审。不纳入时，最新输入新建仍能成立，但仅改3D配置也会沿原智能流程重做2D，可能增加图像费用且设计细节可能变化，须在正式方案明确。质量门禁场景中未改输入、已有设计的“继续3D不重做2D”要求继续有效，不与新意图混淆。

实施验收重点（尚未执行）：准备／已提交3D／本地加载各停止点，图片／文字／风格／自定义风格／供应商／具体模型／面数和质量等单改及组合改；生成参数与点击时的有效快照一致，新job／flow区别旧任务；未改输入明确恢复保留原task且不增加付费提交；双击、断网丢回执／重启、停止与结果竞态、旧下载／旧粒子回调不能覆盖；历史旧记录、已完成模型改参数、返回创作和高级四图定向回归。若最终涉及共享契约／runtime或能力锚点变化，按工程规则维护平台说明／映射并执行相应集成检查。本轮只查源码／已有测试与文档，未运行测试、构建、GUI或供应商调用；既有37项审批稿仍未修改／批准，累计调用与原视觉未验／性能暂停保留。完整评估补入同一忽略证据analysis.json，不另建报告或进度台账。下一步将核心修复、可选复用成本取舍和专项用例纳入同份审批方案，按明确批准的范围实施。

停止后编辑／重新生成缺陷分析（2026-11-17）：用户补充停止生成后修改风格，再点“生成3D模型”仍沿旧风格的问题；本轮仅分析，未授权产品整改。在原MAINLINE／generation-wait-particles-20261116内补充stopped-input-new-intent-20261117，沿codex/team/integration／1607014e82、当前会话单writer。用户明确语义：停止后任何影响生成的图片、风格、文字、供应商或模型配置变化，随后点击生成必须创建使用最新有效输入的新任务，不能被解释为恢复原任务；编辑本身不发起生成。截图是智能模式且标注“模型输入准备已停止”，不能凭截图认定已有远端3D任务或已复用其task。

静态根因：底部按钮RedesignShell.cpp:3449走request_generate_design／request_generate_smart，中央恢复在RedesignCreationModel.cpp:84走request_retry_model，二者并非同一点击路由。ModelGenerationPanel.cpp:245在输入改变时清空SmartGenerationFlow；仅is_failed_smart_preparation例外保留身份，而SmartGenerationFlow.hpp:21限定failed，stopped不在例外内。清空后，Panel仍发布原job及相同model_generation_session，但智能route从flow变成job，准备阶段还可能失去model_generation_context；RedesignModelRoute.hpp:163因此把合法草稿更新当旧／异任务快照忽略，Shell仍保留旧输入。点击生成时RedesignShell.cpp:3403先apply旧快照，2506行把风格等控件回填旧值，随后才同步和提交，故可新建出仍用旧风格的任务。不能将这一条路径误写成底部直接调用resume。恢复另有缺口：智能can_retry_model在停止／失败态未完整比较草稿与任务；准备重试只比较job_inputs_match，未覆盖模型选项，通用3D重试分支不再比较全部输入并主动保留旧provider／job／task。旧provider冻结对明确恢复合理，不能代替新生成意图。现有输入比较、模型选项比较、pending fingerprint分散；job_base_inputs_match按图片路径，pending采用路径／mtime且未包含设计provider／model，不能直接当完整输入内容身份。后端smart创建按canonical字段及图片字节校验，异输入复用ID返回request_conflict，未发现后端按旧风格静默合并新flow的证据。以上分支均是HEAD已有逻辑，本轮粒子diff仅补展示图源，不是其新增规则。

分析结论及待批建议：当前草稿、旧任务冻结输入、页面防过期身份和显式新建／恢复意图耦合，属业务状态与交接缺陷。新生成应在回填控件前一次冻结最新输入及配置，由既有Panel／SmartGenerationFlow及Application接缝比较完整生成身份；变化后新flow／request／job，原任务和远端收据留历史，双击／网络重试仍对同一新意图幂等。恢复只能显式继续旧冻结输入／provider，草稿已变更时不让恢复入口忽略变更；保留同任务原task复用，不删除收据，不取消防过期和防重复保护。风格／图片／文字变化需准备匹配的新设计图；仅3D选项变化可在证明原设计图仍匹配时复用图，但必须新建3D任务。高级独立Session和model-plan／resume入口分开，draft_changed仍要求先生成匹配四图，不能为了统一新建语义绕过四图版本确认。重点待补停止准备／已提交3D／本地加载、每类输入单改及组合改、同路径换图、未改显式恢复、迟到回调、双击、重启和高级四图回归；不把本静态推演计作已执行用例。

验证边界：仅查源码／既有测试覆盖、截图及当前44716数据目录日志白名单字段；该目录最近job仍39acafff（水墨浮雕、awaiting_confirmation、0个3D attempt），09:39:36有style=1同步但未见随后本案例新建／恢复请求收据，因此不能确定截图对应哪次任务，或现场究竟是旧task恢复还是新job用了旧输入。没有产品修改、编译、GUI操作、测试运行、新生成或Git交付。忽略证据generation-wait-particles-20261116/stopped-input-new-intent-20261117/analysis.json；修改范围仅本主计划、短状态与忽略证据。原37项审批稿未扩写或视作通过，质量门禁／YOYO提示整改仍待审批；粒子视觉复评／34项未验、供应商账单／细因、累计YOYOClaw6／Tripo4/6（代理Tripo1）及旧性能暂停保留。下一步把本补充缺陷和专项用例纳入同份审批方案，获对应实施授权再修改产品和实窗验证。

质量门禁／错误提示整改方案待审批（2026-11-17）：用户要求把软件修改方案和测试用例输出到文件、先审批；本轮仅文档，不能据此实施或新生成。已形成[3D生成误拦截与供应商错误提示整改方案、测试用例](2026-11-17-model-generation-quality-gate-remediation.md)，在本MAINLINE项内细化A取消内容质量硬拦、B关联YOYO真实错误详情透传两项待批范围。方案明确质量／粒子不阻断、已有设计继续不重做2D、未提交历史不自动付费、已提交task不重买、保留文件／输入／四图收据条件及终态识别；列出所有者、修改接缝、兼容字段、风险、验证命令和24项QG＋8项ER＋5项WIN共37项用例。用例当前均未执行，原离线／历史调查仅作已知证据。必要生成预算沿原登记YOYOClaw6／Tripo4/6，Tripo实施前再核对剩余额度，审批不重置预算；高级未核实YOYO多图能力时不单图降级。未修改产品代码、运行树、原任务、构建或调用供应商，未Git交付；原粒子视觉复评／未验、YOYO实际账单／供应商细因与旧性能暂停保持。后续等待用户对该具体方案审批；进度仍只维护本主计划和短状态。

8月28日原提交目的补查（2026-11-17，分析补充）：用户询问引入18%的提交当时实现何种功能；已读取3c0cfe33be31cea39a4343f1c3c91ea12484ec39的完整说明、定向diff及随附三风格／500社区样本报告和人像一体底座设计。该提交是“加强图像质量与人像可打印性”：优化单色雕塑、多色写实、多色卡通的身份／姿态／组件／配色保真；当时增加人像一体底座以改善接触面；新增Pillow参考图质量预检、中文提示与付费前质量门禁，18%服务于其中“主体疑似裁切”判定。补充精确时间线：原提交已在orca_ai_sidecar.py生成入口用eligible=false返回HTTP409/model_input_quality_failed，并在Panel以preview_quality_ok控制生成按钮；原test_generate_route_blocks_poor_model_reference_before_paid_submission断言submit未调用。此前追到11月4日的是后来的智能协调逻辑，不代表8月28日没有硬拦。附带报告的63次及500批次均为Image2／0次Tripo，只证明图片生成和本地规则表现，没有验证18%与真实3D失败的对应关系；500报告已明确记录双猫／玩具组与单连通门禁的语义冲突。现有记录不足以声称阈值是供应商要求或追溯具体提出人。以上仅解释历史目的，不恢复当时的底座／多色／付费实验规则；当前“质量不阻断3D”决定继续优先。证据增量写入tripo-input-blocked-20261117/policy-and-history.json；未改产品、测试、构建、GUI、新生成或Git交付，既有未验与暂停保留。

输入门禁溯源／需求明确（2026-11-17，分析补充）：用户追问18%是否由动效改造引入，并明确图片构图／内容／主体提取规则不得阻止3D生成，本轮继续分析，不实施。Git blame／log确认18%及subject_cropped出自3c0cfe33be3（作者日期2026-08-28）；智能m_model_input_eligible／m_palette_quality_ok硬拦和stop逻辑在1a28ea2783e（2026-11-04）已存在，均早于本轮粒子改造。后端assess_reference_advice的建议语义在af91eb9aa5e（2026-10-11）已存在；当前tools/ai无工作区diff，ModelGenerationSubmission仅新增2行清除图源，ModelGenerationPanel仅新增7行发布／绑定图源，没有引入18%或更改既有门禁。问题不只阈值误差：颜色差估算的边界接触不能证明裁切，真实裁切也不能推出供应商不能建模；质量报告的eligible被智能UI当提交资格，造成建议、状态和业务流程混用。按钮3258行、智能stop／自动提交、retry535／553行及后端进度投影model_job_repository90行均有消费者；旧记录的false也应仅作为历史质量意见，不能强制重做2D。界面3332行已有“图片存在质量提醒，确认后仍可生成3D”，与智能按钮硬拦冲突。

最新产品约束：正常可读、满足接口文件规格的图片沿既有授权流程提交；主体贴边／过小、复杂背景、多连通块、无法可靠分割等内容启发式及粒子展示失败，不得禁用生成、停止自动流程、强制重生成设计图或拦住历史恢复，不新增质量审批步骤。粒子失败只继续Logo。仍保留实际文件／传输故障、当前输入绑定、用户停止、幂等防重复及真实供应商错误处理；“允许提交”不承诺供应商100%产出，前轮YOYO明确推理失败即反例。后续修复应统一解除这些质量意见对提交／状态／恢复的控制，不能只改18%或仅修粒子采样；本轮没有实施授权扩展、产品修改、构建、GUI操作或新增生成。完整溯源及检查范围见generation-wait-particles-20261116/tripo-input-blocked-20261117/policy-and-history.json；既有粒子视觉／未验、YOYO透传问题、累计调用与旧性能暂停保留。

用户实测Tripo“失败”分析（2026-11-17，09:27～09:28，分析已完成）：承接用户补充截图，本轮只读既有任务／日志／图像及生产算法，不修代码或重试生成。截图对应job39acafff-bb45-4726-9beb-a5ba086cac7e／flow627ca472-3d61-4f21-b048-ff330037825f，风格ink_relief。09:27:55开始2D风格准备，图像服务HTTP200，09:28:41.752完成（46.438秒）；后端state/phase=awaiting_confirmation、progress15、attempts为空，日志只有2D worker及预览GET，无_generate_job或Tripo 3D提交。故本次停在本地智能输入门禁，不能归因于Tripo生成服务或账户积分；没有本次Tripo 3D受理／扣费证据，实际余额与2D费用没有查账。

根因证据：以运行树model_input_image_quality.py对原style-preview-raw.png离线复现，与持久化quality逐字段完全相同；源码／运行树该模块同SHA c00bbe8edb7c。原风格图与geometry-reference同摘要，检查使用192×128的四角颜色距离mask（阈值42），不是已接入GUI粒子的U2NetP。边界125/636=19.6541%超过18%即subject_cropped，扣35分得65／eligible=false。目视原设计与mask可见：人物下缘确实接近底边，但顶部44个边界前景像素来自红背景亮边／零散噪声；原算法没有从边界统计排除这些小连通块。仅保留最大连通块的诊断计数为81/636=12.7358%，不足硬拦阈值；内存裁去各边1像素即变15.0943%／可通过，而更大裁切又失败，证明薄边与缩放敏感，不能把裁图或抬阈值当通用修复。此前成功job963ee33c／Tripo task8ea28a70-b839-463f-b53c-892ec9770185为sculpture，边界17.4084%／88分，只警告贴边；新旧任务／图源独立，现有证据不支持旧任务串用或供应商从可用变不可用。

规则及提示不一致：model_quality_workflow.py::assess_reference_advice及model_job_application.py提交路径已将启发式结果保留为建议，后端提交仍严格校验实际解码／尺寸／格式；但ModelGenerationSubmission.cpp:211、215、246仍把m_model_input_eligible当智能自动提交硬门禁。其250行把primary_blocker原码直接写入页内摘要，绕过已有中文model_input_quality_label，造成“生成未完成／subject_cropped”的误导展示。当前“恢复当前任务”在本条件会走retry_preparation(regenerate=true)，重新生成2D设计图；本轮没有点击，不把它称为重查或重试Tripo。建议后续统一建议与硬资格的契约／所有消费者，明确半身构图、浮雕底板与可证明文件故障的区别，显示中文原因和实际阶段，并区分重新准备设计图与恢复已提交3D；不建议为本样本单独调阈值或默认不断重生成。此为分析建议，未获本轮产品修改授权。原YOYO详细错误透传、粒子视觉复评／34项未验及旧性能暂停保留。忽略证据generation-wait-particles-20261116/tripo-input-blocked-20261117/analysis.json、production-color-mask.png、border-contact-overlay.png及离线脚本；没有构建、GUI操作、产品测试、供应商调用或Git交付，生成累计仍YOYOClaw6／Tripo4/6（代理Tripo1）。

用户实测YOYOClaw失败分析（2026-11-17，09:20～09:22，分析已完成）：用户要求查刚才3D失败及是否积分不足，本轮只分析，不实施新修正。当前仍为44716／31988／18769，新job 78c4dc9d-ad61-4f51-a169-f8a57cac58f3的2D设计09:20:59就绪，3D于09:21:00开始，55.391秒后失败；YOYO任务1514076900326129664仅1个attempt。只读认证／GET原任务均HTTP200，外层OK，任务failed，明确error.code=FailedOperation.InnerError，error.message=“输入图片生成几何失败，请更换图片或重试”。此返回没有积分／余额不足错误；余额、失败任务扣费／退款未查询，不能判断账户实际余额或进一步区分输入适配与供应商内部故障。本地输入资格88分／eligible，只有subject_close_to_frame警告，不能据此归因为裁切。runtime与源码yoyoclaw_client.py相同，第986行只按终态抛通用错误，丢弃返回error.code/message，解释了界面提示不足。09:22:27第二次操作469ms即失败，仍复用原任务、没有第二个3D attempt；不把恢复查询算新增生成或据此推断实际账单。原粒子视觉待复评／未验矩阵及性能暂停保持；没有改产品、构建、操作GUI或新生成。忽略证据generation-wait-particles-20261116/yoyoclaw-failure-20261117/analysis.json及remote-task-status.json。用户另有Tripo任务963ee33c已ready／task8ea28a70-b839-463f-b53c-892ec9770185，39acafff仍仅2D准备无3D attempt；已登记用户观察，最新保守累计YOYOClaw6／Tripo4/6（代理Tripo仍1），本轮代理新增生成0。

- 授权／范围：用户要求先不写代码，讨论AI创作智能／高级模式3D生成等待阶段，以“公司Logo白色流动粒子→参考图主体粒子形态”替换现有星星汇聚扩散的可行性，随后提供本地录屏要求逐帧分析。会话 generation-wait-particles-analysis-20261116；当前分支codex/team/integration／1607014e820e。已只读源码／截图并补充离线视频分析，仅更新既有主计划／短状态及忽略证据，不实施、构建、运行产品GUI或新增生成。此前文件夹入口三文件提交保持；两份进度文档继续本地未提交，前轮Git授权不自动扩展到本需求。
- 已核实展示入口：智能RedesignCreationModel.cpp::apply_smart_inline_generation与高级AdvancedCreationWorkspace.cpp::apply_model_snapshot均消费InlineModelGenerationView。其GenerationFeedback当前使用wxGraphicsContext；ModelGenerationStarfield固定100点、9秒汇聚／扩散循环，计时器42ms，约24Hz目标。等待动画也覆盖智能参考图准备、下载／解析及真实预览首帧交接，替换时须明确阶段范围，不把所有加载态无差别改成“生成中”。
- 已核实数据边界：智能ModelGenerationPanel.cpp快照含original_image_path／design_image_path；高级宿主observe_model_job已持有正视图本地路径，但AdvancedModelTaskFlow在完成本地模型准备后才将图片路径写入共享UI快照。主体动效需要补本次任务绑定的图片／版本或遮罩展示输入，不能只改粒子绘制器。高级多视角作为已确认四图输入，首版可用本次任务绑定的正视图，不把四张图片直接当成可恢复的真实三维点云。
- 上游能力／截图边界：现有任务观察按进度及最终产物获取模型，未接入“识别完成”通知或生成期间逐步可下载的三维网格／点云。截图只能证明主体点阵视觉，无法证明竞品用真实中间三维模型或哪种识别算法。基于本地参考图形成白色主体点阵和轻微视差／景深可行；生成完成前展示真实可旋转三维点云需额外数据能力，不能由等待动画凭空获得。
- 展示流程（目标／图源／回退已按下条确认，其余为实现建议）：在共用等待展示中实现Logo粒子形成／流动，已有可靠主体形状后经短过渡切换为主体点阵，任务完成则按现有有效首帧规则交接真实预览。下述连续帧没有展示逐粒连续变形，故首版可采用短淡出淡入，不以逐粒匹配morph为前提，也不必刻意复刻录屏的空档；此项更新取代此前必须平滑变形的建议。形状应包含主体区域点阵和特征细节，而非只有一圈边线；小幅流动、景深和少量逸散，避免持续大幅聚散遮没主体。文字／进度放在主体下方，不能沿用现有中央留白导致轮廓空洞。动画时间不驱动任务进度或虚构“已识别”；结果先到即交接，不等动画播完。
- 用户需求确认／Logo（2026-11-16，方案阶段）：用户提供 `C:/Users/mooreb/Downloads/测试原图-ZP/logo.png` 并逐项确认三项推荐：①首版白色Logo粒子→短过渡→主体粒子，采用形态稳定、轻微流动与景深的2.5D效果；②主体取实际建模图，智能使用风格处理后的设计图，高级使用已确认套图正视图，接受智能等待页提前呈现设计后的主体轮廓；纯文字在图准备好前显示Logo；③无可用图片或主体提取不可靠时继续Logo粒子，模型任务正常推进。此三项由建议转为已确认产品需求；不构成编码／构建或真实生成授权。Logo为768×768 RGBA，黑色图形包围盒[96,96,672,672]，SHA256 `0f2142f62395b115810fedff5509e6de2ed92452284eed6a53240db1d43f3939`。虽然局部有透明像素，多数白底仍不透明，后续应提取可见黑色图形并保留镂空，不能仅用alpha生成整块方形点阵；现有素材足够，无需用户另供透明底／SVG。原件保留，未接入产品资源；身份和确认项见上述忽略证据目录logo-source.json。
- 渲染方案判断：wxWidgets可承载原生OpenGL，项目已有wxGLCanvas及上下文基础设施。较小点数的二维效果可沿wxGraphicsContext；接近截图的高密度细粒子更推荐轻量OpenGL批量点绘制和原生文字／进度组合，保留低负载静态Logo或简化粒子的回退。30fps及约万级粒子仅为后续样机目标，当前没有运行或性能测量，不承诺固定点数下的帧率；暂不引入WebView及其JS桥／运行时作为默认方案。
- 主体提取风险：部分智能图片链已有subject mask或透明参考图，但没有核实其对所有模式／历史任务均可用，不能据字段存在认定通用复用。高级图片网关当前显式background=opaque，不能普遍靠alpha直接得到主体；边缘检测包含背景／阴影，白底白物体及复杂背景易失败。建议优先复用当前任务已有可靠遮罩；可评估低分辨率本地前景提取并校验结果，不可靠则继续Logo，不为等待效果阻塞生成或新增付费识别。若要求复杂背景都稳定成形，再单独评估本地分割模型、依赖体积与适用性。
- 影响／风险：预计涉及共用等待绘制／局部动效数据、智能与高级的任务参考图适配，以及现有首帧保护层对相同粒子状态的呈现；不改变生成提交、轮询、Session业务真值或模型文件。点阵预处理走有界后台任务并缓存，按source／context／job／图片版本过滤过期结果；普通进度不重启动画，切任务不串图。隐藏／最小化暂停绘制，失败／停止及时收束，异常回退，DPI／窗口缩放及GPU与现有预览交接需实窗验证。总体中等工作量／风险，主体提取质量和GL窗口交接为主要不确定项。
- 竞品取证边界：用户此前授权在已登录Tripo页点击一次生成；两轮浏览器读取均因平台无法确认URL访问许可而被拦截，已停止，未点击、录屏或消耗额度。现按用户新提供的本地视频离线分析，不重试该浏览器入口。
- 离线证据：输入为用户视频 `C:/Users/mooreb/Videos/屏幕录制/屏幕录制 2026-11-16 161121.mp4`，145,964,751字节／SHA256 `6a00214ca6cf45b51c80c79eeeb6c59d1bdae45fc087c1e57eb164a8c3f30b63`；约48.79秒、3094×1818、录屏30fps。完整解码1463帧（PTS 0～48.733333秒）并逐帧测量中央粒子投影，目视核对逐秒时间线、16.000～17.033秒32张连续帧及30.000～30.367秒12张连续帧。原件保留，证据在 `.tmp/dev/evidence/tripo-wait-particles-video-20261116/`，含source.json、逐帧CSV／解码日志、transition-every-frame.jpg、late-motion-every-frame.jpg、原色keyframe-comparison.jpg及analysis.json；这些是分析证据，不是产品测试或帧率验收。
- 逐帧观察：Logo可见至f484／16.133秒；f485～495／16.167～16.500秒共11帧主体粒子几乎消失，进度文字仍在；f496／16.533秒完整兔子主体点阵出现，呈现为约0.37秒空档后切换，未见Logo粒子逐步变成兔子。16.533秒至片尾主体双耳、大头、手臂等正面投影基本稳定，点的明暗／疏密持续变化；参考图背景台阶未成为粒子主体。未观察到可确认的侧面／背面显露、深度遮挡翻转或逐步网格重建。光标移动不等于已证实拖拽旋转；空档是设计过渡还是资源加载间隙无法确定。录屏开始已在生成中，16.53秒不代表任务识别耗时。
- 结论边界／方案影响：画面更适合以“参考图主体形状驱动的二维／2.5D粒子视觉”作为复现方案，没有支持生成中真实三维网格点云的直接证据；固定视角的真三维点云／深度点云仍可能产生相同投影，不能从录像确认竞品算法或后台来源，也不能将投影模板相似度当成非3D的检测概率。视频结束仍在生成，最终模型及首帧交接未覆盖。图片路线需可靠前景／遮罩，直接给整张图片撒点会保留背景；无需为接近本片观感引入中间网格或首版逐粒匹配。实际主体提取、GPU表现和两模式交接仍需获授权后验证。
- 方案交付／返回点（2026-11-16）：用户要求整理具体软件修改方案和测试用例；已按下节形成展示阶段、代码接缝、图源身份、主体提取、原生GL／首帧交接及GENWAIT-01～34验收用例，供实施前评审。已核对34个用例编号连续唯一、12个既有源码／检查入口存在及文档diff；检查通过不代表产品测试通过。Logo素材及三项需求保持已确认，无其他必须决定的产品问题；本轮授权只到方案／用例，不实施或执行产品测试。文件夹入口及原性能暂停／旧未验状态沿原记录保留，不自动续跑旧任务。

- 实施授权（2026-11-16，最新决定）：用户明确“确认开始实施并验证”，承接下述已评审方案，取代本节此前仅方案／不编码的阶段限制。真实3D优先YOYOClaw，本需求必要验证调用次数不受限；Tripo作为其次选择，本轮累计不超过6次，包含可能已受理的尝试，不按成功数重置。生成尝试、真实job／provider_task_id及证据保存在`.tmp/dev/evidence/generation-wait-particles-20261116/`，调用登记为generation-calls.json。会话generation-wait-particles-20261116，沿codex/team/integration／1607014e82单writer实施GUI展示、两模式图源及相关测试／维护文档；现有两份文档前像已保留。必要的智能准备按原流程验证，不将不限次数解释为无限新增设计实验；不提交／推送／打包或恢复旧暂停工作。

## 生成等待粒子：具体修改方案与测试用例（2026-11-16，已授权实施）

统一提取实施授权（2026-11-16，最新）：用户回复“执行”，授权承接上一轮多类别统一路线实施及验证，取代本轮此前仅讨论限制。范围为现有可信同版Alpha／mask优先、普通设计图本地通用前景分割、共用粒子采样及必要运行资源／回归；不按人物／动物／建筑分设专用阈值。当前分支1607014e82沿用，单writer，已保留22项既有改动身份于unified-foreground-20261116/baseline.json；用户38104实例与旧资源／任务保留。先用既有真实设计图及公开多类别素材离线评价轻量CPU模型，选型后接既有后台准备／任务资格；不改变供应商图片或3D生成参数，不为等待效果新增付费识别。原YOYOClaw4／Tripo保守3/6预算保持，必要实窗生成仍沿原授权优先YOYO，不提交／推送／发布。主体提取通用覆盖按样本和图像条件验证，不承诺任意图100%；原失败及未验保持。

统一提取实施进展（2026-11-17／同授权）：已以固定U2NetP模型（SHA309c8469258d）和原生ORT C API接入普通设计图的后台通用遮罩流程；有效同图alpha优先。原Job subject mask不含与实际建模图绑定的摘要，故本轮不新增业务协议或按路径猜测复用，统一由当前图本地重新提取；不撤销未来可信同版mask优先原则。采样保留可信遮罩分离部件／孔洞，颜色快路径修复裁切边多色段误拒绝。Python原型八图（失败雕塑人物、雕像、手办、两狐狸、建筑场景、浮雕、低多边形）遮罩目视可辨，ORT1.24.4两CPU线程约215～251ms；不冒用为产品1.20.1或GUI性能。安装资源采用hash锁定SDK／模型／license，原生单会话／一个并发／两线程，取消及5秒Run截止，日志method／reason。代码、资源下载、回归及匹配主窗口仍在验证中；本轮无新增供应商调用。首次集成守卫发现根CMake预算超2行，改在既有RedesignSources模块接入，未改预算或守卫。证据unified-foreground-20261116。

统一提取本轮交付（2026-11-17，取代上条进行中状态）：统一采用“同图有效alpha→本地U2NetP通用前景分割→共用粒子采样”；仅无可用模型结果时尝试保守颜色路径，遮罩不合格最终保留Logo。类别不分支，保留有效分离部件／孔洞，不承诺任意RGB图100%正确。原生定向45/45通过（粒子30，含原生分割3；InlineModelGeneration15），覆盖资源损坏、运行中取消后复用、同图alpha优先、无效遮罩和裁切多色段／条纹反例。原失败雕塑人物、普通人物、手办、动物、萌宠、建筑场景、浮雕等11张实际图全部得到8000点，原生独立冷会话含初始化384.3～412.6ms，中位398.0ms；遮罩和采样已目视核对，此处为离线质量证据。首轮编译错误及条纹反例失败已修，失败日志保留，不算最终通过。

本轮Windows／实窗：CppTest20261117-003933-128及Run20261117-004234-496通过，后者五步完成且19656文件运行树完整；新增6项本地资源共16502330字节，包含许可证。智能模式公开雕塑图经真实输入／风格选择／YOYOClaw生成，job a3f6140a-e3b8-432c-a24a-f0ee9e51f6f5、flow 8e355e68-7946-4bf5-bae6-c843474ed50c、provider task 1513948108689522688已ready／100%，仅1个attempt。实见Logo→持续运动的设计主体→可旋转真实模型，生成中切到工作台再返回保留同一主体，显式进入工作台及返回通过。高级重开原988044a4机器人模型可旋转，日志确认冻结正视图本地分割322.181ms／8000点；本轮没有新增高级生成，不能以快速历史恢复冒充完整高级等待流程。智能后台433.494ms／8000点，两张主体实窗采样区域平均RGB差14.978仅证明运动；32帧后段采样未证明完整首帧瞬间零闪屏。

本轮身份／性能／保留项：构建源码身份50ef2750ecea31b79f08ece0b2d019c18f5d4c0ccb87c68b3da3c41e1e454bcb，原生1d51de695eb0d9969b2d3a3e4c1e4ad2f3f4c6a159d5811089b92b430e0ec6a4，EXE650068ff02444de85260d68e08ed3b77390348ef1dac2c2dbe3e2957087d81a3／DLLc4b0c02a17577301ff876ad14e23375b00d8c07220c60aa9474792502c661b4c；收口仅更新进度文档，源码与运行树按项一致。45批完成帧均normal，各120帧间隔P95为32.9271～47.6034ms、CPU提交P95为0.0608～0.0946ms，最大间隔366.776ms保留，非精确合并30秒P95。原correction数据2075文件SHA全部不变；原38104实例在启动前已不存在，本轮未关闭它或覆盖旧运行树。新版44716／侧车31988／18769使用独立配置generation-particles-unified-20261117，留在智能模式供试用。本轮新增YOYOClaw1，累计YOYOClaw5／Tripo保守3/6；没有提交、推送或发布。原34项中的其他未验边界、供应商选择恢复限制、标准用户安装和用户视觉复评保持；原性能目标继续暂停。最终证据.tmp/dev/evidence/generation-wait-particles-20261116/unified-foreground-20261116/validation.json。

通用覆盖澄清（2026-11-16，此前讨论，原理判断保留）：用户追问是否仅针对人物，以及人物／手办／萌宠／动物／建筑能否采用统一算法，并认为只要有2D设计图就应100%得到轮廓。本需求原目标是统一的主体粒子能力；上次单侧裁切修补对所有类别生效，但现有颜色／边界／连通启发式只适合部分简单背景，不能以该修补代表通用前景分割。普通RGB图中的所有视觉边缘不等于目标主体边界，背景、阴影、低对比及多个对象均可能使主体归属不明确；不存在对任意RGB图保证100%正确主体提取的自动方案。已有可信、同版Alpha或主体mask时，轮廓和粒子采样可直接、确定地转换，但可靠性前提落在遮罩来源，不能将上游分割正确率算成已保证。

统一路线建议（此前讨论，由上述统一提取授权与实施承接）：优先评估设计链能否提供与实际建模图同版的Alpha／主体mask；普通不透明设计图评估通用前景分割模型，所有类别复用“设计图→主体遮罩→轮廓／内部点阵→2.5D绘制”，现有颜色规则可作快速路径或质量校验，保留真正不可靠时Logo回退。C++／wxWidgets不妨碍后台推理或沿既有后台接缝适配，不需要浏览器JS；具体模型、依赖、耗时和多类别成功率尚未实测，不作数值承诺。当前灰底人物已有三条干净背景边却被裁切边硬否决，仍是明确实现缺陷，不能用任意图达不到100%解释掉。后续验证应同时覆盖多类别和裁切／渐变／阴影／低对比等图像条件；本轮只澄清方案，不据讨论引入模型、修改产品、构建或新增生成。此前失败与未验记录完整保留。

人物再反馈／根因分析（2026-11-16，此前分析，已由统一提取实施承接）：用户新截图仍为Logo，要求分析，本轮范围限分析，不据此前实施授权自动继续改代码。已核实唯一运行38104来自补修运行树，DLL9729740a0893与上次交付一致；此次不是使用旧版本。真实任务e4b178b3-806e-4cf6-bb95-6e55e5dc8e46、flow1d9ab56b-6f09-438d-a614-548bd3393f4c、Tripo taskcdd12930-daef-4a3f-8d19-9b8a934effee已ready且仅1个attempt；用户提交的是雕塑风格，粒子实际输入为1254×1254 RGB灰底雕塑人物，preview／geometry-reference／raw同SHA7b9e204a1fa4，无subject／background mask。23:15:23日志明确prepare25.3086ms／0点及logo-fallback，后续仍normal，无再次CPU／静态降档，图源处理确已执行。

本次根因：生产GenerationParticleModel.hpp:145对任何一条边设置runs>2立即拒绝。该图缩至384×384时顶／左／右三边背景一致率均100%，全边界一致率84.1146%，已满足三侧90%及总75%规则；但底边同一裁切人物形成3段不一致颜色区，先被硬否决。当前生产C++离线探针确认0点，非取消／超时。仅在诊断中跳过该否决、其余分割／面积／连通／触边判定保持时，主体最大块占49.764%，第二块仅0.9635%，只触底边，其他数值资格全部通过；该诊断遮罩不是已实施修复或语义质量验收。上次仅验证旧人物及公开雕像，未覆盖单侧多灰度段的新人物，23项自动测试缺少此情形，原视觉状态重新标失败。

建议与返回点：将可靠背景边的纹理判定与允许被主体裁切的一条边分开，不能仅将2改成3；裁切边结合背景连通、主体面积／连通块／边界溢出验证，补实际风格设计图中头发／衣服／阴影／渐变与真正复杂背景反例。若目标扩展到复杂背景普遍可靠，再单独评估可信遮罩或轻量前景分割，不由本次分析直接引入。产品代码／测试／运行树未改，未构建／操作GUI／上传／生成；本轮仅读取已有图和日志、运行旧本地探针及生成忽略诊断。详细证据.tmp/dev/evidence/generation-wait-particles-20261116/portrait-followup-analysis-20261116/diagnosis.json。用户本次手动Tripo调用纳入观察，累计YOYOClaw4、Tripo保守3/6（代理1、用户2）；两个已停止准备任务无3D attempt，不计新3D。旧未验／暂停／无Git交付边界保持。

人物补修交付（2026-11-16，上一版本验证结果）：补修已完成本地验证，用户视觉待复评，不能将旧版验收失败改写为通过。边界改用颜色中位数／共识：至少三侧90%及全边界75%一致、拒绝零散边缘纹理，允许主体触及一条边，仍拒绝多侧满幅及多个歧义主体。新增局部环流、移动明暗波及深度点径变化；业务排队只可降低点数，只有实际粒子绘制成本持续超限才静态，GL失败才用CPU，新任务复位质量且保留真实GL失败标记。实际失败人物设计图离线使用当前生产C++ prepare/sample已从0点变为8000点，预处理2.5274ms不含解码；portrait-particles.gif仅为离线栅格预览，私人肖像未再次上传。

本次验证：粒子23/23（CppTest20261116-221112-530）、InlineModelGeneration消费者15/15及Windows Build20261116-221520-061通过；AI集成、138锚点MAP_CURRENT／README_CURRENT通过。公开雕像图经真实主窗口智能输入／雕塑风格／YOYOClaw，job58e33a8d-57a7-44bb-92d1-e7eb5e05e804、flowb832df38-b4e2-492d-a5bc-dd51e88758e0、provider task1513914079885934592已ready且仅1个attempt；实际设计图与geometry-reference同SHA5ff84c309867、不同于输入a76576f50a70。已实见Logo→设计主体持续运动→可旋转模型，进入工作台及返回AI创作页通过；高级恢复原机器人任务也见主体→模型，没有新增高级生成。主窗口主体采样动图smart-subject-ui.gif为12张／2.844秒，粒子区域相邻帧平均RGB差约9.155，证明实际运动，不作为渲染fps或全帧首帧验收。

本次性能与身份：智能任务102批／12240完成帧始终normal，无CPU／静态降档；各120帧批次间隔P95为32.3473～46.1389ms、CPU提交P95为0.0549～0.0978ms。最后一批最大间隔503.396ms保留，不能宣称全程无长帧或精确合并30秒P95达标；99%检查窗口未独立截图。独立run-generation-particles-correction-20261116完整19650文件及原生／Python核验通过，原生身份06d33bca411103820669a18ad6137ea3c6fd0e9ff60ca406ea8fe6b3a7d1239a，DLL9729740a089302ded7894f39a553f6e879de7cb82016c40bd36f42fa1ff73149；新实例38104／sidecar38220／18768保留在AI创作页，原用户38100／18767及原运行树未覆盖／关闭。原145文件SHA不变；本次只新增1次YOYOClaw，累计YOYOClaw4、Tripo保守2/6（含用户手动1次，代理仍1次）。完整证据.tmp/dev/evidence/generation-wait-particles-20261116/portrait-correction/validation.json；复杂背景、原34项中的未验边界和用户视觉复评保持未结，无Git提交／推送／发布。

用户实测反馈／重新打开（2026-11-16，补修前诊断）：人物任务30e49256-38cd-4739-9422-d2ac03728f60始终Logo且近似静止，视觉验收未通过；此前兔子／机器人核心流程结果保留，不能覆盖本例。实际preview与geometry-reference为同版1086×1448不透明灰底肖像，无subject／background mask；缩至288×384后边界颜色方差约711.71，超过旧324门槛，日志21:52:32提取0点并回退Logo。边界中86.2%颜色一致，离群主要来自下边界被裁切人物，旧全边界均色拒绝过于保守。21:55:54因GUI完成帧间隔慢逐级切CPU并进入静态，但此前GL CPU提交P95仅约0.08ms；降档把全局排队误作粒子成本，且新任务未复位。正常运动振幅仅数像素，也不足以清楚感知流动。沿原实施授权补修可信背景共识／单侧裁切、形状内可见流动与层次、按实际绘制成本降档及新任务复位；不引入分割模型或外部识别服务。复用现有图片离线定位，不为诊断重做3D。用户手动新增Tripo任务单列观察，保守累计Tripo2／6，代理调用仍1；YOYO3保持。证据沿用generation-wait-particles-20261116，本次新验证不得覆盖前轮最终证明。

本节承接MAINLINE-BUGFIX-001／generation-wait-particles-20261116，代码核对基线为codex/team/integration／1607014e820eed2964218207784117272d3474ac。单代理，范围限AI创作页智能／高级共用的生成等待展示、任务图源投影及相关验证；下述方案已按最新指令授权实施，实际进度／验收在本节增量记录，不能将设计参数或用例列表当作已实现／通过。用户录屏为观感参考，不作为竞品内部算法或我方性能的证明。

实施进展（18:50）：图源绑定、保守主体提取、8千点原生GL／CPU回退和首帧留帧已接入。118项生成相关回归（新增粒子17项）及48项生命周期回归通过；Build20261116-183640-967通过，独立运行树19650项与源码7a24b8852ff4匹配，Python及原生启动通过。真实智能图片／低多边形流程已显示Logo→主体，YOYOClaw尝试1、Tripo0，任务仍生成中，首帧尚未验证。200%DPI普通档实际帧间隔P95约50～64ms，未达≤50ms目标；正在将计时器33ms调整为16ms、提高粒子可见度并完整记录可见长帧，随后复测。原测试运行树／任务保留；用户固定运行树不覆盖。证据见generation-wait-particles-20261116/implementation-checks.json及gui-observations.jsonl，GENWAIT逐项结果待收口。

用户暂停／恢复点（2026-11-16，历史暂停记录）：用户明确“先暂停下任务，后续回复继续任务再重新启动”，本任务转暂停／未完成，停止新增验证与调用，无自动续跑。首版YOYOClaw智能图片／低多边形任务63a63c8c-9bd4-4fb3-b301-a8963020c660（flow167c60b9-304a-4cf9-b6a9-ec13ecd5dfd2，provider task1513857094507339776）已ready，真实主窗口已见Logo→主体及可操作3D；切页隐藏／返回保留当前任务，测试实例已正常退出。原图SHA278727950c38与建模设计图SHAcf677a9979e9不同，后者与geometry-reference相同。修正版17项粒子测试20261116-185056-715、主程序Build20261116-185554-226均通过，受测源码d5e304dba21ff02799a0c554ec75f43838379151e179a20016d3045ec9ce2cf5；集成／138锚点及README同步通过。16ms节奏和可见度调整尚未实窗／性能验证。独立运行树run-generation-particles-20261116的增量安装被Ctrl+C停止（exec50035退出1），核验及后续启动未执行；旧runtime-verified标记移至暂停证据，防止混用。恢复时先完整重装该独立目录，运行verify-trial.py与Python核验，再由launch-qa.ps1启动18767。剩余：高级冻结正视图及纯文字真实生成、首帧动态连续取证、停止恢复、CPU回退、窗口／DPI及性能、GENWAIT-01～34逐项结果和用户视觉评审。调用累计YOYOClaw1／Tripo0，Tripo上限6及原授权保留；不重复新建已ready任务。完整返回点见.tmp/dev/evidence/generation-wait-particles-20261116/checkpoint-paused.json；未动用户固定运行树，无提交／推送。

**1. 用户可见行为与阶段范围**

恢复授权（2026-11-16，最新）：用户回复“继续任务”，解除上述暂停，仅恢复本需求剩余实现验证；沿原分支单writer，优先完整重装／核验独立运行树后验证修正版帧间隔、高级与纯文字、停止恢复、CPU回退及逐项结果。原生成预算YOYOClaw不限必要次数／已用1，Tripo≤6／已用0保留；不新增Git或远端授权。

恢复进展（20:49，替代旧即时计数）：独立运行树完整核验后，智能纯文字兔子182b0c38／YOYO任务1513879441092001792与高级四图机器人988044a4／Tripo任务b24190ca-fd44-4d26-a504-f0ca40140c38均已ready并实见真实模型。建模中停止／恢复保持同job及provider task、各只有一个attempt；高级勾选左视图时粒子仍取冻结正视图，SHA2abf5d06b278。生成中“在文件夹中打开”及生成后旋转、显式工作台／返回实点通过。YOYOClaw累计2次，Tripo1／6，三个原件保护集合共145文件不变。200%DPI修正版智能稳定段连续超过30秒的各120帧批次P95约33～37ms、CPU约0.06～0.08ms；高级初期仍有约51ms批次，所有长帧保留，不称合并30秒P95达标。首帧交接截图未完整跨过瞬间，仍待连续证据。当时补齐持续慢时普通→低点数→CPU→静态的逐级降档（已被本次绘制成本门禁取代），两批超限才退档，新增两项行为回归；19项粒子测试20261116-204136-220通过，AI集成／138锚点／diff通过。旧测试实例正常退出，待增量构建匹配新运行树后补CPU实窗及生命周期。证据见runtime-observations.json及generation-calls.json，旧失败／暂停证据保持，不提交／推送。

本轮收口（21:25，上一版本历史结果）：产品实现及核心Windows验证完成，完整34项验收仍有部分覆盖，用户视觉评审待反馈。最后补修CPU静态档缓存：形状／权重／尺寸不变时复用位图，避免父窗口刷新反复栅格化。主程序Build20261116-205713-120通过，最终粒子定向CppTest20261116-211944-245为19/19通过；此前118项生成相关与48项生命周期按各自受测版本保留，选择有重合，不累加成“185项”。同一产品原生源码未再改变，最新测试仅将稳定采样的浮点断言改为项目约定的WithinAbs。

最终实测：第4次真实尝试为CPU智能图片兔子d8ef9098／YOYO任务1513889277687119872，已ready并在最后缓存版实见可旋转模型、显式进入工作台及返回。正常关闭／重启后恢复仍为原job、flow和provider task，全部四个真实任务各只有1个attempt。重启后供应商选择默认Tripo时，点击恢复未发出恢复请求；手动选回YOYOClaw后成功恢复，不重复生成。这是已观察的供应商选择限制，尚未证明其与旧版的差异，本轮不修改恢复业务或把重启恢复无条件标通过。累计YOYOClaw3次／Tripo1次（上限6），四项均ready；最新GPU实例仅GET重开原高级任务988044a4，没有新增调用。

最终运行／证据：独立run-generation-particles-20261116完整19650文件及原生／Python核验通过；原生身份7a070bb5540163a66bdc836fa78109ed511235b67b5be7619aa38427dc3be3e1，EXE650068ff02444de85260d68e08ed3b77390348ef1dac2c2dbe3e2957087d81a3，DLLaef04d92163858c4d75c6af68e0601b4208226a51e22bceacf8ed6d8bfa3812f，Logo1d642bcbb0b188ab2e4f835eca52a05aa254f3eb6ddd999f6befb9bf005b3781。构建时完整源码身份510ede405c317381e5bb0e1d18219f3c6f0153a19e16dbd272471ea3df40fff6；收口仅维护文档及测试断言变化，与原生产品逐项一致的关系见final-validation.json。测试配置为.tmp/dev/data/粒子动效验证20261116，原145文件SHA保持；用户固定run和原件不覆盖。CPU实例43400及侧车17568正常退出；最终GPU独立试用实例38100／侧车21068／18767显示已有高级模型，可供本地试用。启动入口为忽略证据内launch-qa.ps1（运行中不要重复启动），不自动生成。

性能／限制：普通GL稳定段各120帧批次P95约33～37ms、CPU约0.06～0.08ms；高级仍有约51ms批次，未取得精确合并30秒P95，GENWAIT-31不标通过。CPU3000点实际CPU P95约11～13ms，连续两批后降至512点静态；最终版21:08:22退档至21:09:31模型首帧期间没有再累积完整绘制批次，缓存修正有效。第一CPU批次含停止间隔，不作为活动帧率。旧实例41次／600.98秒资源采样保留，仅证明该次观察无持续单向增长，不冒充最终版20轮压力验收。现有2～4fps连续截图未完整跨过正常生成的首帧瞬间，不宣称30fps逐帧无闪屏。100%／150%DPI、跨屏、实际shader故障、完整停止／断线组合、20轮及标准用户Program Files尚未验；详见下表。工作树不提交／推送，旧暂停性能任务及历史未验保持。

主流程：白色Logo粒子 → 约300ms短过渡 → 白色主体粒子／轻微景深 → 当前真实模型有效首帧。300ms为样机初值；过渡期间两种形状交叠淡出淡入，避免整屏清空，不要求粒子逐点配对。主体轮廓保持稳定，主要在形状内部做细小流动、明暗和疏密变化，保留少量边缘逸散；不做持续大幅聚散或可交互的三维旋转。沿用页面背景，标题、状态说明和原进度条排在粒子区域下方，不在主体中央挖文字空洞。停止、恢复等操作保持现有入口。

| 业务／展示阶段 | 中央视觉 | 切换规则 |
| --- | --- | --- |
| 智能正在准备建模图，包括纯文字输入 | Logo粒子 | 只接受本次流程已确认的设计图；不借用上传原图或上一任务预览 |
| 已有当前任务可靠图形、正在生成3D | 经短过渡进入主体粒子 | 由图源就绪与预处理成功触发，不绑定固定秒数、百分比或虚构的“识别完成”事件 |
| 无图、复杂背景提取不可靠、图片不可读 | 持续Logo粒子 | 属于正常显示回退；原生成任务继续，不弹阻断错误，不新增生成请求 |
| 下载、校验、解析、GPU首帧准备 | 保留当前有效主体／Logo画面 | 不因LoadingModel或预览准备代次变化重播Logo；文案保持真实业务阶段 |
| 当前模型有效首帧已呈现 | 按原首帧屏障移除等待画面 | 结果先到即交接，不等Logo或主体动画播满，不修改原完成资格 |
| 正在停止、已停止或失败 | 冻结最后有效形状，保留原状态与恢复入口 | 取消可取消的形状准备；进入稳定错误／停止展示后停止粒子定时绘制 |
| 直接打开已完成历史／返回已有预览 | 沿原模型加载展示 | 不强制完整播放Logo→主体，也不产生新的“生成成功”通知 |

**2. 状态所有者、图源与过期结果**

- 任务提交、阶段、进度、资格、停止／恢复仍由现有ModelGenerationPanel／SmartGenerationFlow、AdvancedCreationSession／AdvancedModelTaskFlow及后台应用持有。粒子组件仅拥有形状、动画时钟、缓存和绘制资源；不得改变busy、can_stop、完成资格或持久化状态。
- 在GUI内部的ModelGenerationUIState增加可选的等待图源描述，建议字段包含本次flow／job、来源组／epoch、图像版本／内容摘要、本地路径及就绪状态；对应same_content必须覆盖这些字段，否则同任务图片后到时不会通知视图。该描述仅用于展示，不新增HTTP、供应商参数或AI Contracts协议。
- 智能：由ModelGenerationPanel的既有智能投影接缝，在本次流程建模图准备和校验完成后发布该设计图身份。不能只凭design_image_path非空选图，因为旧预览路径可能仍存在。准备任务变为3D任务时以同一smart_flow_id承接，更新受理job关联但保留相同图形与时钟；纯文字在图就绪前继续Logo。
- 高级：AdvancedCreationFeatureHost在受理／观察明确job时绑定已确认正视图的group、epoch、version_id、sha256及本地路径，不能采用当前勾选视角或另一个套图。AdvancedModelTaskMonitor／Flow应在生成等待期投影图源；同job缓存完成后的“未就绪→就绪”补齐不重置会话、进度、轮询或远端任务。
- 同job补齐只接受原绑定版本及摘要，不能趁后台刷新替换为组内新版本。历史恢复优先使用已有任务关联的已验证图片；无法证明图片属于该任务时保留Logo，不新增历史格式来猜测关联。
- 粒子任务身份按source、context／epoch和逻辑flow／job构造，图片内容版本单独控制准备资格；同任务恢复时变化的model_generation_session不重置形状。GUI展示更新用独立可取消的TaskScope。普通快照revision不作为重新提取的理由，InlineModelGenerationState用于模型／外观加载的generation也不能直接当作粒子清空条件。
- 旧任务的解码、遮罩、点阵与GPU上传完成回调均核对当前身份、图像摘要、作用域和视图存活。切换任务立即隔离旧点阵；返回同一任务可复用已验证CPU点阵，隐藏／最小化只暂停展示，不停止业务任务。

**3. Logo与主体形状准备**

1. Logo：以用户已确认原件为来源，离线提取可见黑色图形为规范遮罩，保留双段圆环断口、内圈镂空和比例；作为随包只读资源使用，运行时不依赖Downloads绝对路径。原图大部分白底不透明，不能直接把其alpha当主体遮罩。资源缺失时保留简化静态Logo／既有状态文字，不影响生成。
2. 解码：在现有Presentation::background_tasks有界执行器中运行；沿已有图片字节／像素限制和方向处理，长边缩到384像素用于形状分析。高级缓存使用`.image`扩展名，应按已验证内容签名识别PNG／JPEG，不能直接套用仅按`.png/.jpg`文件名接受用户上传的入口。原图、建模图和缓存均只读，缩图及遮罩仅驻内存。
3. 前景优先级：复用可证明与当前建模图同尺寸、同版本的既有遮罩；其次使用确实描述主体的透明区域；否则仅对边界背景颜色足够一致、主体与背景可分离的图片做低分辨率边界连通背景提取。高级当前多为不透明图，此第三条是首版的主要补充能力。
4. 保守校验：检查遮罩非空／非整屏、有效面积和包围盒、连通块歧义及背景一致性；不透明图的背景采用边界颜色中位数／共识，至少三侧90%且总边界75%一致，拒绝零散纹理；允许主体裁切至一条边，多侧接触仍拒绝。部分圆角透明像素不能被误判为完整前景alpha。白物白底、复杂照片背景、多主体歧义或弱对比不满足资格时返回“不可靠”并保留Logo。这些是显示资格启发式，不声称识别出了语义模型；首版不新增本地分割大模型、OpenCV或付费识别调用。
5. 点阵：在主体区域内部采样并适度提高边缘／图像特征位置密度，按包围盒等比居中，保留孔洞及细长部位；白色材质的内部也要有点，不能只按深色像素／边缘画线。给点附加小幅层次深度与相位；深度仅服务视觉，不写入真实模型或作为几何证据。
6. 缓存与负载：按图片内容版本＋算法版本缓存当前点阵，进度回调和窗口缩放只变换坐标，不重做解码／提取。每视图最多保留当前主体与一次待切换结果，Logo数据共用只读资源；新身份取消旧准备。后台拒绝、I/O失败或耗时超预算均退回Logo，同一失败版本不随进度反复重试。首版给形状分析约500ms的协作式预算；文件读取／解码本身不承诺硬抢占，但不能在GUI线程等待，且解码前先限字节／像素，取消后不得进入后续采样或提交。

**4. 原生绘制、交接和性能目标**

- 主等待区域采用wxWidgets内的轻量wxGLCanvas批量点绘制，复用现有OpenGL初始化及着色器兼容约定；不构造第二个ModelPreview3D来画粒子，不引入WebView／JS运行时。独立保存／恢复GL状态，避免影响真实预览、工作台和切片Canvas。
- 初始普通档约8,000点、上限12,000点，绘制目标30fps；低负载档约3,000点、15～20fps。点数、过渡约300ms和分析长边384均为工程初值，实施时以本机实测与视觉反馈调整，记录最终值。完成帧持续变慢只降低点数；实际粒子绘制成本持续超8ms才进一步静态。GPU创建／着色器失败才使用同形状简化CPU绘制，CPU成本仍持续超限才静态；低档连续四批正常可恢复，新逻辑任务复位质量。错误不改变业务阶段。
- 复用当前唯一展示计时与RefreshScheduler，不为每个点／图源新增定时器。动画时间独立于任务进度；普通进度只更新文字／进度，不重复布局、创建Canvas或上传点阵。粒子运动开关与原进度条活动状态分离，避免冻结形状时误停掉“正在停止”的必要进度反馈。GL上下文创建、资源上传／释放留在GUI所属线程，CPU准备留后台。
- InlineModelGenerationView::sync_first_frame_cover当前会创建第二个GenerationFeedback。改为复用同一已完成等待画面的短时留帧及同一文字／进度投影，保证主体形态和位置连续；不重启粒子系统或跳回旧星空，也不另建常驻GL粒子Canvas。在安装模型GL画面、原feedback缩为底部加载条之前取得等待画面完成帧；普通进度、移动和缩放不进行同步截图循环。等待画面未完整绘制前不得提前撤掉原画面。粒子GL失败只触发该动效回退，真实模型自身GL不可用时仍走原预览错误／重载语义。
- 继续由现有模型／布局／视口／DPI有效首帧屏障决定揭示真实预览，保留超时、失败和重新加载路径。留帧在尺寸／DPI变化时按现有有效视口规则失效／等比处理，不使用过期模型帧，也不把粒子已绘制当模型已就绪。
- 隐藏、最小化、切页时停止粒子绘制和展示时钟；恢复核对当前任务及最终布局再绘制，避免闪到上一套图。关闭先取消形状准备与回调，再在有效上下文中释放GL资源；不能join等待解码阻塞主线程。
- 普通档初始验收目标：在记录机器／GPU／DPI、固定视口下持续观察30秒，实际完成绘制的间隔P95≤50ms，普通绘制目标约30fps；新增粒子绘制CPU提交P95≤8ms，动画不得新增连续超过50ms的主线程同步工作。低负载档单独记录，不能计作普通档达标。后台形状准备、GL提交、可见帧率、模型首帧和视觉分别测量；首次创建／资源加载单列，不能用计时器间隔冒充呈现帧率。

**5. 预计修改模块与风险控制**

下表是实施接缝，新增文件名为建议；实际拆分按项目现有粒度，不按文件数量衡量解耦是否完成。

| 模块／文件 | 具体修改 | 影响与主要防护 |
| --- | --- | --- |
| `src/slic3r/GUI/AI/ModelGeneration/ModelGenerationHost.hpp`及对应same_content实现 | 可选图源展示描述及内容比较 | 覆盖所有快照消费者；缺省无图时行为兼容，不把像素或GL对象塞入共享快照 |
| `src/slic3r/GUI/ModelGenerationPanel.cpp`、`AI/ModelGeneration/ModelGenerationSubmission.cpp` | 智能当前flow的已确认设计图身份投影 | 不用旧预览／上传原图，不改智能自动提交、总进度、预算或阶段重试 |
| `AI/ModelGeneration/AdvancedCreationFeatureHost.cpp`、`AdvancedModelTaskMonitor.*`、`AdvancedModelTaskFlow.hpp` | 提前发布任务绑定正视图，同job补齐就绪 | 主要数据风险；不重启远端任务、进度或轮询，不更新历史持久格式 |
| `src/slic3r/GUI/Redesign/InlineModelGenerationView.*` | 接收图源、启动有界准备、粒子布局、冻结／恢复及首帧留帧 | 主要交接风险；共用智能／高级，不新增业务状态、页面导航或工作台 |
| 同目录新增轻量粒子形状／绘制模块，例如`GenerationParticleModel.*`、`GenerationParticleCanvas.*` | 可独立测的遮罩／采样逻辑与原生绘制，二者分离 | 几何只读、工作量有界；绘制器不访问供应商或Session命令 |
| `ModelGenerationStarfield*`及动画时钟相关使用 | 移除两模式等待页的旧星空调用，保留／迁移通用暂停时钟 | 先核对引用再清理；不顺带改其他加载态的业务语义 |
| `resources/images/`、所需兼容shader及`src/slic3r/CMakeLists.txt` | 规范Logo、必要着色器／源码注册与随包资源 | 只读安装资源；程序不依赖用户下载目录，不升级全局GL最低要求 |
| `tests/slic3rutils/`相关测试及其CMake登记 | 新增形状／绑定行为测试，补现有InlineModelGeneration／UnifiedWorkbench等回归 | 自动测试只证明逻辑，不能替代主窗口、GPU及视觉验收 |
| `Docs/architecture/PLATFORM_ARCHITECTURE.md`、`Docs/architecture/review-map.json`及维护导航 | 实施时同步等待展示职责、模块锚点和实际消费者 | 按真实边界运行映射／集成检查；本轮不将计划中的模块伪写为已实现架构 |

总体风险中等，优先关注“新GL画面到真实预览的交接”和“异步图源确属当前任务”；主体提取质量风险通过Logo回退承接。供应商调用、真实模型内容、历史格式、切片与3MF不属于主动修改范围，但仍按下表验证相关消费者，不能据此直接宣称无回归。

**6. 测试用例与实际结果（GENWAIT-01～34，2026-11-16收口）**

“自动”指纯逻辑／已有Ports的定向自动测试；“实窗”指身份明确的Windows新版本真实主窗口；“真实流程”必须经过原输入、确认／提交、原服务任务及恢复链。局部快照／离线样例只证明形状和展示逻辑，不冒充真实生成。每个用例应分别记录通过、失败、部分覆盖或未测及对应证据。

| 编号 | 层级／场景与操作 | 预期结果 | 实际结果／证据边界 |
| --- | --- | --- | --- |
| GENWAIT-01 | 自动＋视觉：从本次Logo生成遮罩／点阵，叠加原轮廓检查 | 双段圆环、断口和内圈镂空正确；无白底方块、拉伸或镜像 | 部分：随包Logo采样及孔洞自动回归通过；真实Logo可见，无白底方块。未另做原轮廓逐像素叠加评审；用户视觉待反馈。 |
| GENWAIT-02 | 自动：有效主体透明图、只有圆角少量透明的图片分别输入 | 前者使用有效前景，后者不能将整张不透明矩形误当主体 | 通过（自动）：有效alpha主体与只有圆角少量透明均覆盖；不以少量透明将不透明矩形认作主体。见19项粒子回归。 |
| GENWAIT-03 | 自动：当前图片和已有遮罩的版本、摘要、尺寸分别匹配／不匹配 | 仅同版本同尺寸可靠遮罩可用；不匹配不借用旧遮罩 | 部分：图源owner／版本／SHA、原冻结收据及尺寸校验通过。首版没有外部遮罩输入；同版本外部mask的尺寸组合未接入／未测，不能冒充语义分割。 |
| GENWAIT-04 | 自动＋视觉：干净背景上的深色、浅色及白色主体 | 可可靠分离时得到内部填充点阵；白色主体不能因亮度而空心或消失 | 最新失败：本次新雕塑人物设计图触发底边3段硬否决，实窗仅Logo；根因与本地生产探针复现见本节最新分析。此前样本／运动验证按原范围保留，不能代表人物全覆盖；本轮未实施补修。 部分：本次单侧裁切／满幅拒绝自动通过；原失败人物实际设计图经当前生产prepare提取8000点（离线），公开浅色雕像真实主窗口主体通过。全套白色实图视觉矩阵未做。 |
| GENWAIT-05 | 自动＋视觉：复杂台阶背景、白物白底、全白／全黑、多个歧义主体 | 不可靠样例按资格回退Logo，无背景矩形点阵或错误主体；启发式阈值需用这些样例校准 | 部分：全白／全黑、边缘不一致背景、双主体自动拒绝通过；真实台阶背景及白物白底GUI回退未测。 |
| GENWAIT-06 | 自动＋视觉：细耳朵、镂空、细长物体、横／竖构图 | 等比包含、孔洞保留、细节可辨，不裁耳朵、不拉伸，点数始终有上限 | 部分：等比、孔洞、点数上限与实际兔耳可见；细长横图／全部构图视觉矩阵未测。 |
| GENWAIT-07 | 自动：中文／空格路径、正确签名的高级`.image`、JPEG方向及已有静态WebP输入流程产生的规范建模图 | 正确读取当前已验证图片与方向；不因`.image`后缀误拒绝，不扩大产品上传格式 | 部分：中文空格JPEG路径、EXIF方向、按PNG内容解码.image通过；本次真实设计PNG正常，静态WebP全链另未重测。 |
| GENWAIT-08 | 自动：空文件、损坏、超字节／超像素、读取失败、内容摘要变化 | 有界拒绝并回退Logo；无原件改写、主线程解码或反复读取风暴 | 部分：缺失／损坏／超20MiB、变更摘要及取消自动拒绝通过，原件不改。超像素与读权限的全部组合未独立注入，GUI读取次数压力未测。 |
| GENWAIT-09 | 自动：智能新flow仍保留旧design_image_path；随后本次设计就绪 | 旧图不显示；本次已确认设计就绪后才切主体，风格轮廓与本次图一致 | 部分：当前flow授权及旧owner拒绝自动通过；真实风格设计图与geometry-reference同SHA，原图SHA不同。保留旧路径的新flow整Panel竞态未直接注入。 |
| GENWAIT-10 | 自动：智能准备job变为3D job，smart_flow_id保持；重复／倒序进度快照 | 图形与动画连续，不重新播Logo、不重采样、不接受旧revision，不修改原总进度 | 通过（逻辑／核心实窗）：准备→3D job及LoadingModel／本地session变化保持粒子任务key；既有InlineModelGeneration旧revision／进度连续回归通过，停止恢复保留同任务形状。完整逐帧时钟连续性不由截图证明。 |
| GENWAIT-11 | 自动：高级同job先图片缓存未就绪，后同版本就绪 | 同一任务补齐正视图；会话、进度、查询及提交次数不重置 | 通过（自动）：同job由未就绪补齐同版本，query仍1次、session及取消计数不变；见AdvancedModelTaskFlow粒子回归。 |
| GENWAIT-12 | 自动：高级已绑定job后组内正视图版本改变／当前选择改为左视图 | 只使用原绑定已确认正视图；不能拿新版本或勾选视角冒充本任务图源 | 通过：同job拒绝新正视版本自动通过；高级真实生成时先选左视图，主体仍取冻结front／SHA2abf5d06b278，原inputs与收据一致。 |
| GENWAIT-13 | 自动：任务A解码／遮罩结果在切到任务B、组epoch改变或关页后返回 | 旧结果全部拒绝，不串图、不触碰已销毁窗口或进行过期GPU上传 | 部分：既有TaskScope／UiLifecycle48项及旧代次首帧回归通过，源码核对alive／scope／key过滤；粒子解码完成与关页的精确竞态未专门注入。 |
| GENWAIT-14 | 自动：GeneratingModel→LoadingModel→产物到达→预览准备generation改变 | 保留当前主体／Logo；只影响真实模型加载，不重置粒子逻辑任务 | 通过（逻辑／核心实窗）：LoadingModel及model_generation_session变化不改逻辑任务key；真实三条正常链均到有效模型，不以产物到达提前开放工作台。逐帧首帧连续性见24。 |
| GENWAIT-15 | 自动：快速进度连续刷新、相同图源重复发布、窗口反复缩放 | 单版本只准备一次，坐标变换不重新解码；状态比较会响应真正的图源就绪变化 | 部分：same_content响应ready、同图身份／稳定采样回归通过，实窗进度及窗口缩放未见重复主体重置；未对每类缩放／刷新组合逐次计数。 |
| GENWAIT-16 | 自动：后台排队拒绝、预算超时、取消及同版本失败后连续进度更新 | 继续Logo，取消后不发布；同失败版本不无限重试，不阻塞业务任务 | 部分：协作取消与同图资格自动覆盖，队列拒绝／失败版本记忆源码复核；满队列及500ms预算的实窗故障注入未做。 |
| GENWAIT-17 | 自动：模型有效首帧、旧代次首帧、首帧超时／失败分别到达 | 仅当前有效首帧揭示模型；失败保留加载错误和重试，不虚构完成或重复通知 | 部分：既有InlineModelGeneration覆盖当前／旧首帧、超时失效及通知资格，真实模型有效后可旋转；实际预览首帧超时／GL失败未注入。 |
| GENWAIT-18 | 自动：打开历史／恢复同job／预览重新加载／真实新任务受理 | 保持既有通知资格和原任务身份；历史／重载不产生新生成或重复付费请求 | 通过（核心）：四个真实任务各1个attempt，停止／重启恢复保留原job与provider task；本地历史重开只GET原任务，历史／重载通知资格自动回归通过。重启供应商选择限制见28。 |
| GENWAIT-19 | 实窗＋真实流程：智能图片输入选择与原图明显不同的风格并生成 | 准备期Logo，随后主体来自风格处理后的建模图；未显示彩色中间设计图，任务正常进入真实预览 | 通过（真实流程）：智能图片／低多边形经原输入生成，Logo→风格主体→真实3D；设计图SHAcf677a9979e9等于geometry-reference且不同于输入278727950c38。 |
| GENWAIT-20 | 实窗＋真实流程：智能纯文字输入生成；图准备慢／失败分别观察 | 无图期Logo；有可靠设计图后切主体；失败保持原错误／恢复，不借旧图 | 部分：智能纯文字兔子真实正常流程通过，无图Logo→设计主体→真实模型；图准备失败及故意延迟未专门注入。 |
| GENWAIT-21 | 实窗＋真实流程：高级确认套图，先勾选非正视图后按原规则生成 | 等待主体来自本任务确认正视图；原生成确认、四图资格、模型参数及进度保持 | 通过（真实流程）：已确认四图机器人、先选左视图、原确认／提交／模型完成；粒子读同任务冻结front，Tripo1次，真实可旋转并进入工作台。 |
| GENWAIT-22 | 实窗：可靠图、不可靠背景、图片缺失分别进入等待 | 正常图切主体；其余继续Logo，标题／进度／停止入口可读、可操作，无额外识别弹窗 | 本轮补验：原失败人物图及多类别11图原生均8000点；公开雕像实窗可靠切主体，缺失／不可靠图实窗故障注入仍未做。 此前记录：此前失败：本次新雕塑人物设计图触发底边3段硬否决，实窗仅Logo；根因与本地生产探针复现见本节最新分析。此前样本／运动验证按原范围保留，不能代表人物全覆盖；该分析轮未实施补修，现由统一提取交付承接。 部分：可靠图实窗通过，文字／进度／停止与恢复可用；不可靠／缺失图只做自动拒绝，未做等待期间实窗故障注入。 |
| GENWAIT-23 | 实窗＋录屏：观察Logo→主体过渡及主体持续流动 | 无约0.37秒清空、整屏闪烁或大幅聚散；主体可辨，文字位于下方，不遮掉轮廓 | 本轮补验：公开雕像实窗Logo→运动主体，主体区域两帧差14.978；用户观感及完整300ms过渡逐帧仍待复评。 此前记录：此前失败：本次新雕塑人物设计图触发底边3段硬否决，实窗仅Logo；根因与本地生产探针复现见本节最新分析。此前样本／运动验证按原范围保留，不能代表人物全覆盖；该分析轮未实施补修，现由统一提取交付承接。 部分：本次公开雕像实窗已见Logo→主体持续运动，12张／2.844秒采样GIF及只含粒子区域差异证明运动；该4fps采样不证明渲染帧率或300ms过渡零闪帧。人物为离线动图，用户视觉待复评。 |
| GENWAIT-24 | 实窗＋录屏：结果很快到达、正常下载解析、预览首帧缓慢／失败 | 快结果不等待动画；普通流程不重播Logo／旧星空；遮罩形状连续，模型首帧前无空白，失败恢复入口有效 | 本轮补验：新YOYO任务a3f6140a实际完成、模型可旋转及工作台往返通过；后段32帧采样未完整证明交接瞬间零闪屏。 此前记录：部分：本次公开雕像实际模型、旋转及工作台往返通过；原四次真实结果保留。连续截图仍未完整跨过正常生成首帧瞬间，快速结果及慢／失败首帧组合未测，不宣称零空白闪帧。 |
| GENWAIT-25 | 实窗：切页返回／智能高级切换／最小化恢复各20次 | 隐藏时粒子暂停，返回恢复当前任务／同一形状，无串图、焦点抢占、重复任务或重复成功提示 | 本轮补验：真实生成中切工作台后返回仍为同主体／任务；完成后工作台往返和智能／高级切换通过，未补齐各20轮。 此前记录：部分：生成中切页返回、CPU模式往返2轮、最小化恢复1轮、最大化恢复1轮与同任务恢复已测；busy时模式切换被原门禁阻止。未完成各20次矩阵。 |
| GENWAIT-26 | 实窗＋录屏：缩小／最大化、拖动窗口、100%／150%／200%DPI及可用跨屏条件 | 点径和文字按DIP适配，Logo／主体等比，进度及操作不被裁掉；交接遮罩对齐，无残影／闪屏 | 部分：200%DPI普通／CPU模式、最大化与恢复、布局文字可用；100%／150%、跨屏和拖窗全帧对齐未测，未改系统DPI。 |
| GENWAIT-27 | 自动＋实窗：模拟粒子GL创建／shader失败，普通档持续慢及资源缺失 | 完成帧慢只降点数；GL故障才CPU，粒子绘制成本持续超限才静态；新任务复位，业务／预览／工作台保持，无效资源不无限重建 | 部分：本次23项粒子回归覆盖GUI排队不切CPU／静态、持续粒子成本超限才静态、低档恢复及新任务复位。GL故障才用CPU；本次真实智能始终normal。旧CPU实窗证据保留，实际shader失败／缺包未注入。 |
| GENWAIT-28 | 实窗＋真实流程：准备、建模、下载／解析阶段停止；服务断线／重连、提交结果不明确后恢复 | 原停止／恢复语义保持，冻结当前形状；保留原job／provider_task_id，未知受理不重新生成，旧图源结果不能重新激活动画 | 部分：建模中停止冻结、恢复同job／task且无新增attempt通过；CPU重启后需从默认Tripo手动选回YOYOClaw才发恢复请求（已观察限制，未做旧版对照）。准备／下载全部停止点、服务断线／未知受理未完整实测。 |
| GENWAIT-29 | 实窗：主体准备或GL安装期间关闭测试窗口，之后正常再次启动 | 无崩溃、主线程阻塞等待或滞留粒子绘制定时器；原任务／文件及用户其他实例保留 | 部分：自建验证实例正常退出／再次启动无崩溃，原任务恢复；精确卡在主体准备或GL安装中关窗的组合未测。用户实例及原件保留。 |
| GENWAIT-30 | 实窗＋相关回归：生成历史重开、显式打开工作台、普通导入／手动操作及高级历史套图右键菜单 | 模型／外观／历史来源正确；文件夹入口仍正常；无静默切片、预设改变或原工程／撤销破坏 | 部分：本次公开雕像实际进入工作台及返回AI创作页保留模型；原高级往返、历史机器人、普通OBJ副本导入和生成中文件夹入口结果保留。原Ctrl+Z未见撤回，全部预设／3MF未测。 |
| GENWAIT-31 | 性能：固定机器／GPU／视口／DPI，普通档稳定阶段连续30秒 | 实际完成帧间隔P95≤50ms、目标约30fps；粒子CPU提交P95≤8ms，不新增>50ms主线程同步工作；首帧单列 | 本轮补验：45批120帧全normal，间隔P95为32.9271～47.6034ms，CPU P95为0.0608～0.0946ms；最大366.776ms，仍非精确合并30秒验收。 此前记录：部分／目标未完整验收：本次200%DPI智能102批／12240完成帧始终normal，各120帧间隔P95为32.3473～46.1389ms、CPU P95为0.0549～0.0978ms；最大间隔503.396ms保留，不是精确合并30秒P95。旧版失败不覆盖。 |
| GENWAIT-32 | 性能：同输入预处理计时、取消延迟，降低绘制档位前后对比 | 不在GUI做解码／提取；预算超出可靠回退，退档次数和最终帧率明确记录，低档不冒充普通档通过 | 本轮补验：11图原生冷会话含初始化384.3～412.6ms；智能后台433.494ms、高级冻结图322.181ms；运行中取消及取消后复用自动通过，初始化／解码不承诺硬抢占。 此前记录：部分：本次后台本地图准备约25.48～43.75ms；实际人物生产prepare约2.5274ms不含解码。旧CPU超限实窗仅证明旧版，本次降档／复位自动通过；完整解码最坏取消延迟及新CPU实窗未验。 |
| GENWAIT-33 | 性能：任务切换／进入退出20轮，停留10分钟，并观察隐藏／最小化期间 | 缓存保持约定上限，CPU／GPU资源无持续增长；隐藏后没有持续粒子绘制，恢复不重复创建资源 | 部分：旧CPU实例41次采样覆盖600.98秒，末150秒私有内存731.6～746.9MB／句柄1285～1303，无单向持续上涨；包括生成／停止／少量窗口操作。不是最终版完整20轮及10分钟稳定粒子压力验收。 |
| GENWAIT-34 | 集成／安装资源：独立运行树核对EXE／DLL／Logo／shader；脱离Downloads目录并以标准用户只读安装资源运行 | 匹配源码的完整运行树可用；资源从安装位置读取，任务输出仍写原用户目录；不依赖用户Downloads绝对路径，不新增安装目录写入 | 本轮补验：匹配新版19656文件运行树及6项前景资源核验通过，原correction数据2075文件SHA不变；标准用户Program Files只读安装仍未测。 此前记录：部分：本次独立修正版完整19650文件、EXE／DLL／Logo及原生／Python核验通过，原145文件SHA不变，旧用户窗口／运行树保留。资源不依赖Downloads；标准用户Program Files只读安装未测。 |


**7. 实施顺序与验收证据**

1. 先实现GUI图源描述及两模式绑定，补GENWAIT-09～18等逻辑回归，确认同任务源后到及产物到达不重置。
2. 实现Logo规范资源、轻量主体提取和有界采样，完成GENWAIT-01～08／16；对可信样例应稳定出主体，对困难样例允许回退。不要为了让样例通过而改变真实建模图或供应商参数。
3. 接入共用原生粒子绘制、文案下移、阶段冻结／暂停和首帧留帧，使用当前checkout的dev.ps1增量构建及匹配独立配置／完整运行树，先检验GENWAIT-23～27／29。
4. 按新改动范围运行定向C++用例：拟新增GenerationParticles标签；现有InlineModelGeneration、UnifiedWorkbench、SmartGenerationFlow、AdvancedCreation和UiLifecycle按实际受影响标签选择。需修改GUI投影／模块锚点时同步维护平台说明和review-map，并运行`python scripts/verify_ai_integration.py --json`、`python scripts/architecture_review.py --check-map`及`python scripts/architecture_review.py --readme update`／`--readme check`；不弱化既有规则，不因纯方案阶段提前构建。
5. 在真实主窗口记录两模式进入等待、主体切换、停止／恢复和真实模型首帧，记录源码HEAD＋工作树摘要、EXE／DLL／资源身份、配置、DPI、样本摘要和真实任务ID。优先复用可恢复的既有任务；必要新建按本节最新授权执行：3D优先YOYOClaw、不限本需求必要验证次数，Tripo累计≤6；智能图准备沿原流程，不扩展设计实验。浏览器此前一次点击授权不作为本预算来源，也不能用离线fixture／mock服务替代真实链路。
6. 分开汇报编译、逻辑自动测试、真实GUI、用户视觉及性能结果。GENWAIT-19～21／28等真实链路未覆盖或预算未落实时明确列未验，不能标整套验收通过；实际等待观感由用户评审，不以静态截图代替动态验收。交付方案及后续本地开发均不自动提交、推送、打包、发布或恢复原暂停工作。

# MAINLINE-BUGFIX-001：高级历史套图文件夹入口（2026-11-16，已实施，核心验证通过）

- 需求沿革：此前先分析“导出套图／删除套图”，随后按用户仅查看磁盘设计图的目标简化为单项“在文件夹中打开”，交付修改方案与FOLDER-01～10用例供评审；这些分析阶段的“不实施／未执行”状态已由下条明确授权及本轮结果取代。原备选分析继续保留，不扩展为执行队列。
- 实施授权／恢复点：用户随后明确“确认实施并验证”，本轮按已评审单项菜单实施，替代上文等待评审状态。会话 advanced-history-folder-20261116，沿当前 codex/team/integration／d3764bdc72c0 只做本地修改，不提交或推送。前像、原文档差异及后续源码／产物／用例证据保存于忽略目录 `.tmp/dev/evidence/advanced-history-folder-20261116`；起始无Orca／构建进程，复用本checkout固定增量目录，原运行配置及资产保留。
- 已确认目标：用户进一步澄清目标只是找到、查看磁盘中的设计图，并询问能否简化为“在文件夹中打开”。按该目标改为推荐单项菜单，打开被右键套图的原图 designs 目录，沿已有本地路径／系统文件管理器接缝实现；不切换当前组，不进行打包、删除或生成。原图确实位于 models/advanced-multiview/<group>/designs/<view>/<version>/image.png，而 advanced-cache 使用 <asset>.image，故应定位原图目录。现有目录包含分视角、分版本的文件，四张当前图不在同一层；本轮保留并说明此易用性限制，不为打开目录自动增加图片副本或改存储结构。原导出／删除分析保留为备选，尚未确认纳入后续实施。
- 版本／返回点：本地 checkout 为 codex/team/integration，HEAD d3764bdc72c07d7a237fc77cd399539b898a19f5，起始工作树干净；11月14日状态中的 task/mainline-bugfix／PR #73 只保留为此前记录，本轮未查询远端或重新判定其状态。原性能目标继续暂停，其他未验矩阵保留，不据旧记录续做远端操作。
- 已核实接缝：AdvancedCreationWorkspace.cpp 的 HistorySetCard 已有整组打开、标题双击重命名及延迟单击；工作台模型卡已有原生右键菜单，可复用交互形式，业务仍走高级 FeatureHost／Session→AdvancedMultiviewClient→advanced_multiview_application／repository。持久组位于 models/advanced-multiview，advanced-cache 只是图片缓存；组有修订、不可变图片版本、操作回执和 model_links。高级现有接口尚无套图导出／删除；客户端只允许 GET／POST／PUT，若采用 DELETE 需一并接通客户端和 HTTP 分派。
- 此前备选导出语义（未授权实施）：保存单个 ZIP，包含该组当前已确认版本的原尺寸设计图及最小视角清单；按 front／left／back／right 固定命名，避免同名覆盖。支持已存在的部分视角并明确数量／缺失项，0/4 禁用；已声明图片损坏不能静默略过。按 group／revision／version／SHA 冻结、校验，缺缓存沿原资产下载入口补齐；现有资产接口仅接受当前版本，期间版本改变须明确失败或使用服务端固定版本快照，不混装新旧结果。后台写临时包，全部成功才发布目标文件，取消／权限／磁盘错误保留原件与原目标。
- 此前备选删除语义（未授权实施）：首版采用明确确认的持久化逻辑删除，从历史移除，保留底层原件／回执，不级联独立3D模型、工作台编辑或Orca工程；该方案不释放磁盘空间，物理删除需另行确定引用检查及清理边界。删除资格必须在 Application 的仓库事务中复核目标组、修订、2D／3D活动和未决受理／恢复状态，不只检查当前组或单一 busy 标志。旧数据默认未删除，重复请求及响应丢失需可核对；启动恢复和写入口须尊重删除状态，不能仅在列表过滤。建模执行已把四图复制到独立 Job inputs，支持组与模型分开管理，但仍需覆盖 model_links／恢复和返回上下文消费者。
- 原两项方案的主要风险／修改面：UI 低风险；导出中风险，删除涉及持久化与恢复为中高风险。菜单用稳定 group ID 捕获目标，取消标题单击计时并避开重命名文本框；列表重建会销毁卡片，菜单及回调不得继续引用旧控件。删除成功后再更新列表、搜索计数、分页及当前组；使旧轮询／缓存／自动保存／列表回包失效，防止删后复活。当前组清理不能直接照搬 Host.new_creation 的停止／回执副作用；非当前组操作不改现有草稿，后台导出不复用会禁用输入的全局独占状态。预计涉及高级 Workspace、Host／Session／Types、Client、Application／Repository／Transport，以及启动恢复边界；无需改变供应商生成、网格算法或切片规则。
- 实施结果：产品修改仅在 `AdvancedCreationWorkspace.cpp`；HistorySetCard按稳定组ID发出菜单动作，取消延迟单击；主窗口承载原生菜单，弱生命周期保护页面关闭，编辑文本保留原生菜单。执行时复用实际模型输出根目录，检查本地designs目录并交给系统文件管理器，不创建目录、不改业务状态。平台维护说明及review-map同步。

## 已确认并实施的修改方案

1. **菜单与目标**：高级模式右侧历史套图卡片，在缩略图、名称显示区和卡片背景上右键，显示单项“在文件夹中打开”；空白列表区域不显示套图菜单。用被右键卡片的稳定 group ID 定位，当前选中组不作为定位依据；菜单取消或执行不触发整组打开，不改变中央展示、描述词、选择及历史分页。名称文本框处于编辑状态时保留原生文本菜单。
2. **打开位置**：沿用 `ModelGenerationPresentation::generated_models_root()` 的实际输出根目录，拼接 `advanced-multiview/<group-id>/designs`，复用现有组ID校验。既有输出目录覆盖配置继续生效，不硬编码本机路径、不用标题拼路径。进入的是这一级文件夹；内部仍按 front／left／back／right、版本目录保存 image.png，新旧版本均保持原样，本功能不集中四张当前图。
3. **执行与反馈**：菜单执行时检查目录存在且可访问，采用项目已有 `wxLaunchDefaultApplication` 打开目录的用法，Windows 验收须确认资源管理器进入目标文件夹，而不是只在上级选中目录。成功只打开文件管理器；目录不存在提示“未找到该套图的本地设计图文件夹。”，检查或启动失败提示“无法打开设计图文件夹，请检查目录是否可访问。”。提示沿现有主窗口对话框样式并归属于主窗口，不自动创建目录或回退到其他位置。0/4、部分完成和生成中的组均按目录实际存在情况处理：目录存在即允许打开，包括空目录；不根据缩略图数量阻止查看，也不补图或下载。
4. **事件与生命周期**：弹出菜单前停止标题延迟打开计时器；沿现有导航／模态门禁处理，不新增业务 busy 状态。菜单动作和值捕获 group ID，使用页面级稳定宿主承载菜单／动作，避免列表刷新销毁卡片后访问旧对象；页面关闭后不再投递打开动作。恢复到应用后描述词仍可继续输入，原单击加载、双击改名、Enter提交及Esc取消行为保留。
5. **修改范围与风险**：产品改动仅在 `AdvancedCreationWorkspace.cpp` 的 HistorySetCard、菜单适配和本地目录检查，头文件未变。不改 Session、FeatureHost 的生成／保存业务，不新增 HTTP、Python、存储字段、供应商请求或图片副本；原图、缓存、模型、工程保持。总体低风险，重点是菜单与单击计时、列表重建及目录打开语义。维护平台说明中的历史入口用法；映射仅在实际能力锚点变化时同步。当前不扩展为导出或删除功能。

## 测试用例与实际结果

以下同时保留原验收预期和本轮实际结果。使用匹配Windows EXE／DLL／资源、独立配置与已有素材副本；故障只在副本中制造。既有高级定向回归49/49通过，不为低影响菜单新增重复实现的单元测试。实窗部分覆盖的用例逐项列明，未覆盖条件不视为通过；未新增真实生成。

| 编号 | 操作／条件 | 预期结果 | 本轮实际结果 |
|---|---|---|---|
| FOLDER-01 | 右键4/4套图的图片区、名称显示区及背景，另右键列表空白 | 卡片菜单仅含“在文件夹中打开”；列表空白不出现套图菜单；Esc／点击外部关闭后无打开或切组 | 通过：图片、名称、背景均单项菜单；空白无菜单，Esc／外部点击取消无切组或误开。 |
| FOLDER-02 | 当前为A，搜索／翻页找到B后右键B并执行 | 资源管理器进入B的 designs；A的中央图片、草稿、选择及分页不被动作修改 | 已测通过：A四图／草稿存在，搜索B后打开B目录，A与搜索／页码保留；样本仅1页，跨页未测。 |
| FOLDER-03 | 打开含多个视角及历史版本的组 | 进入 designs 后可按视角／版本找到 image.png；没有进入 advanced-cache 或其他组，没有新增整理副本 | 通过：进入准确designs，非父目录或cache；B有四视角及8份image.png历史版本，A有6份，目录结构保留。 |
| FOLDER-04 | 分别处理0/4、1–3/4及空 designs 目录 | 目录存在均可打开；不存在给出目录缺失提示；不下载、不生成、不创建空目录 | 已测通过：受控副本2/4及0/4空designs均可打开；缺失见05。原副本元数据及原图目录已恢复；真实生成中的时序未测。 |
| FOLDER-05 | 在独立副本中移走 designs；或把目标位置替换为普通文件／造成可控访问失败 | 显示相应错误，应用可继续操作，不打开上级／其他路径，不修改套图或重新创建目录 | 已测通过：缺失提示及普通文件占用路径的通用错误提示，恢复后应用可用；首轮缺失提示误判已修正并用最终构建实测。ACL拒绝及OS默认关联启动失败未制造。 |
| FOLDER-06 | 模型输出根目录包含中文、空格、#，并使用既有显式输出覆盖 | 资源管理器打开完整准确路径，不截断或误定位，默认和覆盖根目录均遵守原配置 | 通过：默认中文／空格／#目录和不同的显式ORCASLICER_AI_OUTPUT_DIR根目录均打开准确路径。 |
| FOLDER-07 | 单击卡片；双击标题改名并分别Enter／Esc；标题单击后立刻右键；编辑名称时右键 | 原加载／改名正常；弹出菜单取消待触发单击；名称编辑时仍为原生文本菜单；无意外切组或改名提交 | 已测通过：单击恢复、双击改名、Enter保存／Esc放弃、编辑框原生菜单；标题左击后在双击阈值内立即右键的精确定时竞争仅源码复核。 |
| FOLDER-08 | 菜单展示时收到已有历史刷新；反复打开／取消；关闭或离开页面 | 无旧控件访问、崩溃或延迟误开；仍存活页面上的有效动作只作用于捕获的组；关闭后的动作取消 | 已测通过：反复菜单／取消、取消后刷新、智能／高级往返无崩溃或误开；菜单存活时恰好销毁卡片／关闭页面的精确竞争仅源码复核。 |
| FOLDER-09 | 描述词有未保存输入或自动保存正在进行，执行文件夹打开后返回应用；已有卡片在服务离线时执行 | 无新增保存／恢复／生成命令；原自动保存按既有规则继续，输入不被重置或锁定；本地目录打开不依赖服务在线 | 已测通过：草稿保留；停止自己QA sidecar后既有卡片仍能打开本地B目录，返回保留A／搜索／草稿且无新sidecar。自动保存请求进行中的精确瞬间未测。 |
| FOLDER-10 | 查看动作前后原件摘要；再检查高级单击恢复、智能历史及已有3D模型／工作台 | 图片、组记录和成果无动作引入的内容变更；其他入口及工作台状态正常。已有自动保存变化单独归因，不误记为目录动作修改 | 通过已测范围：原173项文件最终SHA全不变；显式根目录单独菜单区间44→44文件零改动／新增。含导航／模型回归区间190→191仅两份摘要缓存变化；智能历史模型恢复至工作台、检查通过及去切片可用，未实际切片；既有本地修复派生成果只在QA副本中。 |

- 编译／自动：`dev.ps1 Check` READY；CppTest20261116-142602-656完成49/49高级相关回归。目录错误分类修正后，Run20261116-145759-576以NoLaunch完成catalogs／build／install／runtime-check／python-check五步，19649文件核验通过。49项回归绑定其独立源码身份，后续仅改GUI目录错误分支；最终实窗使用修正版匹配运行树，不把旧测试身份冒充最终整包重测。
- 失败修正：Windows Boost的file_not_found同时携带ENOENT，首轮目录缺失被归为通用访问错误；兼容该组合后重编，最终版缺失与普通文件两分支实窗通过。首次独立配置缺打印机选择触发向导／退出，补QA预设后重启；一次Run因自己QA实例尚未退出被门禁停止，待正常退出后成功；均保留原证据，不当作编译／菜单通过。未做付费生成。
- 源码／产物：基线d3764bdc72c0；最终构建source_identity=1fa8e6b5494d…，native_identity=59761d85007e…；EXE=650068ff0244…，DLL=ef6359bc62a1…，产品cpp=31094fbbcd37…。完整SHA、受测身份、日志及截图位于 `.tmp/dev/evidence/advanced-history-folder-20261116/validation.json`。最终构建后仅更新进度文档，不改变产品源码。
- 原件／恢复：原173项文件最终摘要全不变；受控2/4、0/4元数据与原图目录恢复，显式根目录故障已恢复，普通文件／空测试目录保留为证据，不删除。只停止自己QA子进程，最终QA主窗口正常退出，用户窗口／配置保留。190→191区间的两个library-summary-cache-v1.json与工作台既有修复派生单独归因，不宣称整个QA区间零文件变化或零模型派生。
- 剩余／返回点：本轮实施和核心Windows验证已完成；跨页、真实生成中、ACL／系统默认启动失败、精确菜单销毁及保存瞬间的子项保持未测。原导出／删除仍为未授权备选，其他旧未验和暂停性能目标保留；固定 `.tmp/dev/run/Honor Forge Studio.exe` 可供试用。实施验证阶段未提交；本轮随后按下条新增本地Git记录。未推送或创建PR，按本需求反馈继续处理，不恢复旧远端操作。
- 本地Git记录（2026-11-16）：用户明确要求排除本主计划及 `docs/coordination/current-development.md`，将其余修改提交。沿当前分支生成提交 `1607014e820eed2964218207784117272d3474ac`（feat(ai): 支持在文件夹中打开历史套图），仅含AdvancedCreationWorkspace.cpp、PLATFORM_ARCHITECTURE.md及review-map.json三文件，58行新增／4行删除；暂存diff检查通过，三文件与既有受测版本SHA一致，未重复构建或测试。两份进度文档保留本地未提交；本条明确授权取代此前不提交限制，不包含推送／PR。

---

# MAINLINE-BUGFIX-001｜桌面账号接入（2026-11-20）

`mainline-desktop-account-20261120` 在 `task/mainline-bugfix` 接续，基线为 `685449a3d2`，平台契约固定到 `4088a8e8`。

- 软件内嵌荣耀授权页使用原 WebView 配置，固定回调绑定当前登录代次。桌面平台和 PKCE challenge 由原生客户端提交，会话保存、恢复、刷新、撤销沿用本机安全存储。
- `GET /v1/me` 的头像同步到账户页、侧栏和自有资产卡片。更换头像通过 `PATCH /v1/me` 保存到账号，再回读确认。平台鉴权请求附客户端、系统、版本及构建信息，活跃统计由后端处理。
- 积分查询及云空间的容量、列表、上传、预览、下载和引用管理提供原生服务。界面留待 UX 设计稿，平台 AI、作品管理与升级留在后续批次，模型生成读取现有配置。
- 固定 Windows 运行目录和既有验证入口已更新，继续使用原数据目录。实窗通过内嵌登录打开与取消、本地 OBJ 打开、普通 3MF 导入切片及已下载公共卡片详情。真实测试账号与审计权限就绪后补验已登录场景、后端授权与活跃统计及在线云文件操作。[源码及实窗验证](D:/TEST/artifacts/mainline-bugfix/evidence/desktop-account-20261120/validation.md)

---

# MAINLINE-BUGFIX-001｜模型卡片菜单（2026-11-19）

本轮沿用 `task/mainline-bugfix` 和基线 `685449a3d2`，由 `mainline-bugfix` 任务续接。工作范围是模型库网页卡片菜单和桌面端资产导入桥接。

- 「我的模型」提供「打开模型」。桌面端在资产扫描时确认可通过原生路径导入的 STL、STEP/STP 和带网格的普通 3MF，网页依据该标记显示「导入切片」。GLB 和 OBJ 通过「打开模型」进入工作台，纯设计图提供「打开设计图」。
- 「模型库」公共卡片统一提供「模型详情」，已下载的公共卡片也进入选中版本的详情。配色、贴图、导出、删除和全局命令已移出卡片菜单。
- 网页 20 项、原生 29 项和 Windows x64 Release 构建通过。原桌面入口沿用原配置。实窗确认 OBJ 进入工作台，普通 3MF 经原生选项载入切片准备，以及普通和已下载公共卡片进入各自的详情。纯设计图的菜单与点击消息由网页回归覆盖。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/model-card-menu-20261119/validation.md)

---

# MAINLINE-BUGFIX-001｜打印准备、侧栏与实时视频（2026-11-19）

主线沿用 `task/mainline-bugfix` 和基线 `685449a3d2255f4cddb3b054c54ce6c6602c5f5b`。PR #78 继续审查。本轮由 `mainline-live-video-20261119` 接续当天的桌面上传和「去打印」修复。

打印准备显示当前盘的 G-code 显示名和预计耗时。发送确认根据设备能力及实际提交路径显示自动调平。摄像头设置核对设备录像与存储能力。AI 失败预警显示设备回报，等待回执期间保留原状态。沿用既有轮询，状态、进度、温度和操作按钮按显示值增量更新。自定义视频流地址使用深色弹窗，按设备保存。

Moonraker 优先使用设备公布的流地址。Windows x64 的 `dep_FFMPEG` 从固定 FFmpeg 7.0.3 源码完成构建并安装。播放器后台解码，以首帧进入播放状态，保留最新帧，断流后退避重连，离开监控页时关闭连接。RTSP 优先 TCP，在设备拒绝时尝试 UDP。仅有快照地址时标注「快照模式」。拓竹与 WebRTC 使用各自已有的适配通道。标准视频地址可在摄像头设置中填写。

- Windows 实窗使用原版 0.2.2 回环虚拟打印机完成连续 MJPEG 播放、截图、「去打印」、仅上传和上传并打印。仅上传进入设备存储，本次打印任务只由「上传并打印」启动。差异提示后直接提交并使用 `T0 / NOZZLE1`，设备报 100% 完成。切换到已发现的 TM-T1 时读取 `/server/info` 失败，随后重新选择回环设备并恢复连接。TM-T1 的固件和视频仍待核验。
- 24 fps HLS 和 RTSP/TCP 测试源在 Windows 播放器显示动态画面。RTSP 发送端停约 8 秒再恢复，播放器在发送恢复后约 0.8 秒显示新首帧。手动停止后保持停止。切页后 `18789` 的旧连接关闭。连续录像覆盖回环空闲 22 秒、打印变化 50 秒和 RTSP 断流恢复 30 秒。侧栏 2,700 个采样帧中未观察到整栏白闪或布局跳动。
- 定向测试中打印工作台和耗材对比 18 项通过，导航及相机 8 项通过，Moonraker 相机与传输 6 项通过。收尾回归覆盖快照解析、显式盘、取消、设备身份等 10 项并全部通过。各组有重叠。最终 Windows x64 Release 和 AI 集成检查通过。随包 DLL 探测确认 HTTP(S)、MJPEG、HLS、H.264 和 HEVC 组件，并验证 RTSP 在 UDP-only 测试源上的传输回退。
- 最终 Release 已安装到固定 `.tmp/dev/run`，从桌面「Honor Forge 正式修复验证」使用原 `.tmp/dev/data` 启动。入口、进程参数和运行文件 SHA-256 已核对，安装记录见 `.tmp/dev/logs/20261119-155901-582/result.json`。最终实窗复验「去打印」、G-code 名称与预计耗时、深色自定义流地址弹窗。清除回环设备的临时 RTSP 地址后复验原版 5 fps MJPEG 及手动截图。
- 快照专用解析已通过测试，实窗仍待覆盖。设备级断线恢复、两台均可连接的设备间切换、慢传连续录屏、传输中取消及耗材读取失败后提交仍待实窗验收。本机自动审批拒绝启动回环故障转发夹具，返回 `blocked by policy`。实体机型与固件兼容还需逐台只读验证，已发现的 TM-T1 在 `/server/info` 阶段失败。Windows ARM64 和远端依赖构建待验证。证据见 [实时视频联调目录](D:/TEST/artifacts/mainline-bugfix/evidence/live-camera-20261119)。

计划采用设备能力门控和连续视频解码。Moonraker 走设备上报的摄像头地址，其他标准摄像头可填写直连地址，拓竹和 WebRTC 走原有适配器。回环验收使用原版虚拟打印机 0.2.2、原有 G-code 和配置。实体设备只做只读连接。

---
# MAINLINE-BUGFIX-001｜桌面上传与「去打印」（2026-11-19）

主线沿用 `task/mainline-bugfix` 和基线 `685449a3d2255f4cddb3b054c54ce6c6602c5f5b`。PR #78 继续审查。本轮 `go-to-print-20261119` 接续 11 月 18 日的桌面弹窗改造和同版验证。

本轮发现旧版按钮可在预览首帧前点亮，同一时段导航仍会等待，旧日志有一次约 3.07 秒等待。用户当次点击的具体原因未能定位。新版让按钮与导航共用就绪判断，等待时显示「正在准备切片预览…」，实窗就绪后可进入打印确认。六色模型的智能切片预估改用与正式切片一致的原始预设输入，同一模型实际完成预估和切片。

两个深色弹窗在同一窗口内更新准备、上传和结果，进度局部缓冲重绘，底栏固定。仅「上传并打印」显示当前盘的「切片用料 → 设备实际用料」。设备料槽根据已核实的设备身份和明确绑定读取。缺少对应关系时显示「未核实」。耗材读取和换料提示独立于原有切片与设备检查，使用原上传／打印链路提交。30 项定向回归全部通过。其后仅调整失败文案翻译时机，Windows Release 和运行时校验通过。快捷方式「Honor Forge 正式修复验证」指向本工作树的 `.tmp/dev/run`，用原 `.tmp/dev/data` 启动，构建与运行 DLL 的 SHA-256 前缀同为 `3BEE29ECD66B`。构建记录见 `.tmp/dev/logs/20261119-111346-675/result.json`。

Windows 联调使用本机 `127.0.0.1:7125` 虚拟打印机和测试立方体。0.2.2 上同色 PLA 无提醒且已启动。最终构建中灰色 PLA 对橙色 PLA 显示换料提示，直接提交后打印完成，工具绑定一致，仅原料槽 1 扣除约 4.01 g。「仅上传」入库 `transfer-qa-match-only-v022.gcode`，没有该文件对应的打印任务。两窗分别实测同窗中文失败提示，复验后内置 `upload_failed` 恢复关闭。提交前关闭两窗，文件和任务列表一致。准备与结果截图的窗口位置、尺寸一致。较早的 0.1.1 异色用槽结果和初版验证分别保存在 [11 月 19 日实窗证据](D:/TEST/artifacts/mainline-bugfix/evidence/go-to-print-20261119) 和 [11 月 18 日验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/desktop-transfer-advisory-20261118/validation.json)。

未结项包括耗材请求实际失败后提交，以及两个弹窗慢传至成功、失败、传输中取消的连续录屏。自动审批以 `blocked by policy` 拒绝限速／故障转发和后续录屏命令，未给出更具体原因。仅上传的已有录像止于提交前。传输中白闪仍待验。另观察到旧主窗口成功通知把 G-code 文件名显示为 `.gcode.3mf`，传输弹窗和设备入库文件名正确。

下一步在可用的耗材读失败、慢速传输和连续录屏条件下复验上述场景，沿用原配置、相同目标和已登记的构建身份。

计划改为只读展示与换料建议。范围限桌面端，沿用原 G-code 和虚拟打印机。实窗验证复用原验证配置，模拟打印按原用槽自然扣料。

---
# MAINLINE-BUGFIX-001：全部现有成果提交与主线PR（2026-11-18）

主线：沿用task/mainline-bugfix，目标codex/team/integration；本次拉取19400ff9ad14eddf0110ec019eccc819cfb62af0，已合PR77。其源码树与PR77头df36ee3a02完全一致，本轮不重新计入已合的退役清理、窗口批量采集和官方Nightly同步。

本轮：用户明确授权全部当前修改本地提交、同步远端主线并提交中文合并PR。129项成果、暂存状态、删除清单及SHA已冻结并提交为0decbba5cc；此前本地d22da3c0ec和0aaf63472f一并推送。6cc93a9259普通merge最新integration，无文本冲突，合并前后源码树一致。已创建开放的[PR #78](https://github.com/arsenaltj/OrcaSlicer/pull/78)，中文说明覆盖历史删除及共享依赖、历史提交与扫描同步、XYZ定位、局部预览遮罩、拉手呈现、参数差异提交、原生修复接收、颜色后备、大模型容量与分块、发布复用和完整首帧门禁、关联回归和维护文档，并附全部相对主线文件清单。7b85570fb1的Windows Build130031及本地完整集成、README／映射和文档声明检查通过。远端44241111327暴露颜色清单守卫仍检查旧页面而遗漏ModelGenerationLibraryCommit实际写入；本地58项复现1失败后，仅将摘要断言改指真实后台生产者并保留绑定要求，58项全部通过。新增这一测试文件后PR相对主线共130项，最终提交及CI另绑定，122项既有原生／测试文件与v19仍一致，不重复运行620次性能采样。

未结：PR对应最新base/head的远端检查、非作者复核及受保护合入；Team integration candidate工作流当前由仓库手动禁用，本次不改变该设置或把缺失结果视为通过。此前完整速度、跨平台、DPI和用户实窗矩阵继续分别披露。用户已接受的固定低颜色样本1–2ms差异不作为阻塞，不推广为全局容差。用户进程25596的新增约97.5万面纹理模型已成功完成，报告129.8秒，其中颜色聚类67.9秒、严格修复28.7秒、平滑14.3秒；这是一例实际运行记录，不替代旧/新配对、P95或视觉验收。

下一步：核对PR #78最终base/head的提交态构建、集成／文档／架构检查，结果持续记录于PR正文及submit-all-20261118/validation.json；满足候选CI及非作者复核后，由维护者通过受保护PR合入并另记实际合并SHA。源码与v19快照的逐文件对应保留，本轮Git交付不更新正在使用的运行树，不把旧产物冒称最终提交构建。

计划变更：本轮明确允许commit、普通同步merge、push和PR，取代此前对应操作的阶段性限制；不直接推主线、不强推，不打包、部署、在线生成、打印或操作用户窗口。证据沿用submit-all-20261118，算法优化未恢复。

---
# MAINLINE-BUGFIX-001：原生修复能力与速度不退化（2026-11-17）

主线：沿用 task/mainline-bugfix／0aaf63472f，官方固定93941dc34e；82项原成果、源码／依赖／运行树及样本已冻结，单writer mainline-native-compat-20261117。

本轮：原生接收、外观与颜色后备、v12／v13、大模型容量／分块、实际float终检及匹配GPU／导航首帧门禁已实施。CPU／GL失败恢复旧画面及历史绑定，发布前后失败分别复用已完成分区或正式成果。最终v19内核100项通过（113016），工作台797项选择中796通过／1符号链接权限环境跳过（113340），交叉不累计；应用114739构建完成，40项程序冻结，nativef1ae04440630，EXE83c0b4966c3c／DLLee89a9c4c329。Run120920以NoLaunch完成五步，包含DLL启动与Python运行时核验，同一验证入口已更新，未启动主窗口。v18共620次CPU测量保留，本次低颜色1–2ms差异按用户明确决定接受，不再阻塞交付。版本、依赖与应用身份见candidate-v19-bin.json和candidate-v19-application.json；v19仅补诊断异常保护，不冒称重测了v18性能。

- 官方能力：official-candidate-v9复测共20输入，19个官方阳性均完成候选CPU修复和分区，未发现已知能力缺口；pinched-fans无有效体积，双方均拒绝。参考按完整ModelVolume调用，与固定93941dc34e原生实现一致；两处资源异常直接传播的差异及同一安装依赖已登记，不称为独立官方应用。该对照不含发布、GUI／GPU或完整速度。
- 实际几何：actual-output-audit-v4独立读取四份真实成果、不复用凭证；旧平滑输出均有自交，候选恢复已验证的修复几何与未平滑完整标签，分别保留10／6／31／10色，面数不变，终检无自交或其他严格拓扑错误。配对仅允许经摘要绑定的该项安全差异；其他几何／分区差异继续失败。
- 大模型：large-model-regression-v9复测3项／120断言通过，999500／1000500／1999000／2001000面均完成实际解码、修复、分区、分块缓存、载体写出读回及CPU上传准备，载体摘要与v5一致，尚不代表GPU。首轮4次发布失败保留：朝内环形夹具绕过了解码，读回原生翻面后身份不同；改经真实解码、保留朝内输入及身份断言后通过。隐藏用例需显式运行；v5首次CTest标签无匹配不计通过。
- 历史：final-consumers-v9复测六组有效历史、两组真实下载镜像异步交接，以及普通／共享顶点发布重试；612项受保护文件无变更、零新增模型或成果。原始raw-job期望路径指向同内容另一份成果，已由冻结旧版确定实际选择并核对分区、拓扑凭证和排除纯计时后的完整修复事实。20261113两份旧复制记录仍引用后来已删除的原发布位置，旧版和候选均安全拒绝；失败证据保留，未恢复用户已删除成果或放宽凭证。

- 性能补修：v6／v7失败及慢样本完整保留。v8移动面查询复用不可变投影树并保留CGAL精确谓词，60轮确定性扰动与完整自交检查一致；未修改网格省去重复面积和双向距离扫描，实际修改的距离查询最多4线程、原采样与顺序不变。首轮小模型新终检由约30ms降至约2ms，局部阶段数据不代表整体达标。构建结果分别见020031、020249及020449日志。
- v8筛选／v9补修：固定20输入各5轮，共200次旧／新原始测量已完成，官方阳性及旧成功样本候选均成功；旧拒绝的锐边盒、分离壳及变换模型候选5／5成功，pinched-fans仍为阴性。7个旧成功样本至少一项算法P50／P95未通过，paired-screening-v8不放行。v9仅减少新增开销：调用内4096槽精确RGB对复用保持原CIEDE2000值和面序累计，面积哈希统一正负零并保留坐标等值比较，距离查询缓冲由512增至2048、最多4线程。20000对含淘汰重访的色差逐值／总和字节一致，环形管、triangle soup、面序及正负零面积回归通过；不按模型身份分流。

- v9筛选／v10补修：paired-screening-v9共200次原始测量完成，候选成功集合保持，但complex-1、open-sphere、duplicate-sphere、uv-repeat、multi-material、extra-original-1／2至少一项算法分位未通过，不放行。v10只补新增开销：密集移动面且最终包围盒不超过16MiB时复用相同包围盒，否则保留逐次计算；色差精确缓存扩大到65536槽／1MiB。200000对颜色及反向重访继续逐值和总和字节一致，树遍历、精确谓词及几何／标签顺序不变。v9三文件前像保存在v9-overhead-source；v10内核87项通过（033836），工作台330选择中329通过／1环境跳过（034108），与旧选择交叉不累计。应用034430构建及candidate-v10冻结已完成；overhead-screening-v10中三个小模型各20轮共120次测量，闭合球P50／P95为21／23→18.5／21ms，开口球28／31→29／30ms、重复面球27／39→29／33ms，后二者P50未通过，全部原始慢样本保留。包围盒缓存未消除约2ms终检，不依据静态等价宣称提速。

- v11至v13补修：v11只读移动面终检复用最多4线程arena、512面批次，串并行／完整CGAL差分及调用线程取消回归通过。v12对实际坐标集合逐项相等的表面复用零偏差，保留面积原序累计及独立拓扑。v12五类各20轮200次仍有分位未通过，完整原始数据保留。v13由CGAL在实际float完整自交终检成功后写入临时FloatOutputValidation，后续严格接收重新核对几何摘要才复用该事实；失败和取消清空，修改后不匹配，其余拓扑和后续平滑移动面终检不省略。内核90项通过（043109），工作台332项选择中331通过／1环境跳过（043746），交叉不累计；candidate-v13冻结source7adff439e679／native76664edc0c41，集成零错误。
- v13定向配对：focused-screening-v13五类各20轮共200次完成，几何／面序／分区和颜色身份一致，算法P50／P95均未退化。闭合球21／25→17／19ms、开口球27／29→25／27ms、重复面球27／33→23／24ms、重复纹理3551／4454→3468／4205ms、多材质2725／3315→2674／2824ms。开口球和重复面球进程总耗时P95仍未通过，不能只看算法门禁宣布完整速度通过。后续固定20输入五轮的结果见下条；性能期间没有构建，旧版和候选交替、输入为独立副本，所有慢样本保留。
- 发布重试补缺（v14）：发现修复和分区已完成、正式发布前失败时原路径仍会丢弃完成分区。现改为共享已有不可变解码源、分区及原始完成报告，不复制网格或新增文件；重试实读源和OBJ外部依赖，后台分块比较全部几何／UV／材质／色彩／纹理，资产／代次／编辑修订／页面代次变化及取消失效。连续发布失败保留原区域枚举成功事实，当前尝试的跳过状态不能替代证明。新增回归揭示修复回调继承std::function后可变左值复制递归包装、赋值丢失保留几何策略的问题，已补显式复制／移动契约，保留原失败断言。前两次334项选择中的崩溃及失败程序、GDB栈在candidate-v14-retry-failure-bin和retry-stack-v14.log保留。修正后内核91项通过（055251），工作台335项选择中334通过／1符号链接权限环境跳过（055617），交叉不累计；连续发布失败、完整解码字段及外部MTL／PNG变化回归均通过。前像在v13-before-publication-retry和v14-before-callback-copy；应用构建、候选冻结及最终消费者／性能验证随后进行，旧v13数据不冒充v14结果。
- v13完整筛选：paired-screening-v13固定20输入各5轮、200次完成，官方阳性和旧成功集合均保持成功。四份真实输入算法P50／P95（ms）：complex-1为36353／39402→34555／35073，complex-2为28453／28789→26904／28191，extra-original-1为87477／88958→85542／86139，extra-original-2为24048／24526→22149／22284。closed-torus的P95、uv-repeat的P95、multi-material的P50／P95未通过；与此前定向20轮存在波动，全部数据保留，不能抵消或删除。正式固定代表样本20轮及完整速度仍未通过。当前没有编译与性能测量并行。
- v14真实消费者／大模型：final-consumers-v14的16次调用全部通过，覆盖六组有效历史的旧／新程序选择、两组下载镜像交接、普通及共享顶点发布后重试；612项保护文件无变化、零新增模型及成果。large-model-regression-v14复测3项120断言通过，四个面数边界的载体摘要与v9一致，覆盖真实解码、修复、分区、分块、保存读回及CPU上传准备，不冒充GPU。official-candidate-v14最终20输入中19个官方阳性全部成功，pinched-fans双方拒绝，无缺失参考报告或已知缺口。P0运行树19771项仍不变；当前数据中9份任务／缓存记录的变化发生在本次续接前（最晚20261117 21:23），来源不作推定，另存只读摘要并保留现状，不以P0回填覆盖；见protection-before-final-v14.json和live-data-observed-v14.json。
- v14正式CPU配对：representative-v14固定7个代表样本各20轮、280次全部成功且通过输出校验，未并行构建。两份现场模型算法P50／P95（ms）为36021.5／36431→34433.5／34932、28114／28962→26399／27067。其余闭合球、环体、多材质和PNG算法分位均通过；重复纹理3655／4356→3669／4053，P50慢14ms未过，不能用其他样本改善抵消。闭合球进程总耗时P50／P95也未过，进程启动不等于完整操作。阶段对照中重复纹理聚类均值3480.8→3482.95ms、平滑中位107→115ms、严格修复64→43ms；原聚类的成对波动明显，尚不能用微小总体差异定位实际退化。按既定噪声规则，预先固定仅对closed-sphere和uv-repeat各双侧补20轮，保留并合并原20轮，共40轮判断；不改变源码、样本分类、检测强度或门槛，不反复丢弃失败轮次。

- v14对称补采及归因：representative-v14-combined合并全部360次测量，两类补采40轮后仍失败。重复纹理算法P50／P95为3559／3946→3570／4053ms；闭合球算法21／28→17／28ms通过，但进程P95为152.210→236.827ms未过。原始20轮和补采20轮全部保留，不无依据继续采样刷绿。既有日志显示重复纹理新增float终检中位8ms，严格修复中位64→43ms；原聚类约3.4秒，并存在大量完全未变化中心的重复距离。下一补修只考虑调用内有界精确距离复用，保留公式、FP保护、原更新及面序，不按输入身份分流。完整速度尚未测量，阶段归因不推定全面通过。

- v15通用精确距离复用：保持原色差及中心更新顺序，仅在同一K试验、中心double位身份相同且默认FP条件匹配时复用已有距离；工作区≤16MiB，超限、RGB、小数据及非默认环境保留原路径。原版新增回归6项断言失败已保留（073151），修改后内核94项全通过（073424），工作台335选择中334通过／1环境跳过（073630）。单／4线程、原标量有序输出、迭代次数、取消、超预算及非默认FP通过。candidate-v15测试程序40项冻结，native416909ef309c。三类各5轮30次筛选全部成功且输出一致，算法分位未退化；重复纹理中位约3081ms、多材质2273ms。闭合球进程P95仍有慢样本，未判速度通过。后续按原7个固定代表各20轮正式配对，其他既有输入5轮工程筛选；不并行构建，不删除旧失败或扩大容差。

未结：v14正式20轮及预定对称补采合并360次完成，重复纹理算法P50／P95及闭合球进程P95仍未过；完整受理至可操作首帧速度、真实GUI／GPU及用户外观／编辑保存／去切片验收未通过。v13固定20输入五轮已完成，三个样本仍有速度分位失败，未放行。冻结旧版部分颜色／严格拒绝抛出异常而无JSON，脚本只将可核对的原失败日志记为失败，不将缺报告当成功。所有CPU范围数据独立列示，不以其替代完整速度；完整计时沿用WorkbenchCheckUsable，不把构建报告total_ms解释为完整可操作耗时。当前成功样本逐项P50／P95不退化，不能用其他模型提速抵消。任何门禁未完成均不宣称全面保证。此前界面用户验收及其性能／DPI等未结保持。

- v15完整筛选：三类定向30次及其余17输入170次均已完成，合计20输入各5轮、200次；候选成功集合保持，pinched-fans仍拒绝。算法P50／P95（ms）中，complex-1为36323／40304→34609／35196，complex-2为28665／29089→26783／28029，uv-repeat为3399／3484→3081／3264。但open-sphere为28／33→31／38、duplicate-sphere为28／36→30／32、uv-mirrored为3694／4131→3246／4175，三项至少一个分位失败，不能放行。进程总耗时另有小模型分位失败，不能等同于完整GUI速度。全部原始慢样本保留于stable-distances-screening-v15和paired-screening-v15；正式7代表样本20轮尚未开始。小模型未启用颜色距离缓存，正在定位CGAL阶段之间约7–9ms间隔；镜像纹理慢值主要在聚类，尚未形成可归因结论，不无依据反复补采。

- v16诊断／v17补修：两类小模型预定20轮诊断配对共80次全部保留；40次候选中12次CGAL总耗时超过10ms，累计日志写入最高9352µs，空网格对象构造最高108µs，排除了仅凭日志时间戳推断的构造阻塞。证据见cgal-timing-v16/attribution.json。v17采用调用内128事件定长缓冲合并阶段日志，保留微秒偏移及失败／取消排空；最终日志输出仍计入调用方完整算法耗时，不以挪动计时位置刷快。新增两项回归在旧实现均失败（083257），另保留首次测试编译错误（083131）；补修后96项内核全部通过（083502），日志故障不再拒绝有效修复，原严格与颜色断言不变。随后固定应用及测试程序，正式速度仍未放行。

- v17停止／v18补修：v17工作台619项选择中618通过／1符号链接权限环境跳过（083800），应用084047完成，40项程序冻结nativef197d6d74d22，EXE83c0b4966c3c／DLL699d34b7287f。原500次配对在完成222次后主动停止，不计通过，原始数据与未完成私有目录保留于paired-final-v17，状态STOPPED_FOR_CODE_FIX_NOT_PASSED。已完成5轮的low-color-sphere算法P50／P95为15／22→17／18ms，P50失败；严格修复已降到3–4ms，但聚类数值子阶段不足1ms、同步诊断约1／9ms两档。v18仅合并调用内聚类诊断，立即回调及计算顺序保持，最终写入仍计入颜色总耗时；不删除慢样本或转移计时。旧实现新增两项日志回归均失败（092308），补修后98项内核全部通过（092504）。其他已完成5轮真实输入的算法分位改善不抵消低颜色失败，预定20轮尚未完成，完整GPU速度仍未测。

- v18最终验证：98项内核通过（092504），工作台795选择中794通过／1符号链接权限环境跳过（092928），交叉不累计；应用093317完成，40项程序冻结nativec3a0e2624dd7、DLLf712e54bfb50。官方20输入19阳性全部成功，阴性pinched-fans双方拒绝；真实历史／下载交接16次通过，612项文件未变、零新增修复或成果；大模型3项120断言通过，载体摘要与v14一致，仍仅CPU。原定530次配对全部完成，260次阳性候选成功；与前50次及新增旋转纹理一次双侧20轮共620次合并，305次阳性候选全成功，5次预定阴性拒绝。旋转纹理首次5轮P95失败完整保留，追加验证在执行前冻结，合并25轮通过，不改变原7类代表分组。所有原始慢样本保留于combined-final-v18所引用的数据集。
- v18性能／用户决定：两份现场算法P50／P95（秒）为37.2805／38.745→35.500／37.376、29.5245／42.689→27.5755／39.154，CPU首次处理对应分位也通过。16个旧成功输入中15个算法和CPU首次处理分位通过，唯一低颜色样本为14／16→11／17ms，CPU首次处理为16／17→12／19ms。用户在本轮明确接受该固定样本的1–2ms差异，不再作为交付阻塞；原比较仍保留false，局部决定绑定数据集和输入摘要于combined-final-v18/user-acceptance.json，不添加全局容差。闭合环体进程总耗时另有未通过项，进程启动不是窗口操作；完整排队／发布／GUI／GPU可用首帧仍未测，不宣称完整速度通过。
- v19收口：接受上述局部波动后停止为其扩展性能优化。新增三项实际日志失败回归在v18均失败（112343），补丁仅隔离严格修复汇总、外层色板／标签及平滑阶段的日志接收端异常；不改变计算、检查、正常输出和回调顺序，不新增线程、持久字段或API。100项内核及797项工作台选择、最终应用均完成源码匹配验证；final-consumers-v19的真实历史／下载交接／发布复用16次通过，612项文件未变、零新增修复或成果。完整集成零错误，README_CURRENT／MAP_CURRENT，文档advisory无错误，diff检查通过。Run120920完成同一入口NoLaunch更新；更新前19771项旧运行文件与P0备份逐SHA一致，692项当前用户模型／配置等文件独立登记，不回填此前用户已变更的9项任务或缓存记录。620次计时仍明确属于v18，不冒称新程序完整性能已测。

未结：完整受理／排队至发布、CPU预览、GUI／GPU可操作首帧耗时，以及用户外观、编辑保存、历史与去切片实窗验收。闭合环体进程总耗时的原始未通过记录保留，进程启动不替代窗口操作。此前界面／DPI等未结保持，不宣称任意输入全面保证或完整速度已通过。

下一步：用户手动打开同一“Honor Forge 正式修复验证”入口，用已有原件／副本核对检查到完整首帧、外观与分区、美颜／配色、撤销、保存重开及去切片。有效成果重开应零新增修复和成果文件；普通STL／3MF仍走原生工程入口。完整耗时沿用ORCASLICER_UI_LATENCY_TRACE的WorkbenchCheckUsable诊断，包含排队，不以日志中的纯算法计时代替。低颜色1–2ms按用户本次明确决定接收，不再追加性能优化或重做620次采样。

计划变更：本轮恢复原生能力补齐，允许通用标签后备及大模型，不恢复全面算法提速；不提交、推送、合并、打包、在线生成、打印或操作用户窗口。长期契约见ADR-009，证据沿用native-repair-compatibility-20261117。

---
# MAINLINE-BUGFIX-001：历史拉手与切片参数绘制补修（2026-11-17）

- 授权／基线：按用户明确实施计划，mainline-handle-slicing-refresh-20261117沿task/mainline-bugfix单writer续接0aaf63472f及全部未提交成果。完整差异、暂存、未跟踪文件、24091项源码、653项模型SHA和运行EXE／DLL已保护于history-handle-slicing-refresh-20261117；不回退此前历史同步、XYZ定位、局部遮罩或算法成果。
- 失败证据：匹配DLL e84d240383c1实窗收起后仍有可访问按钮，但画面消失；无点击等待215931ms仍缺失，点击GL空白恢复。上轮XYZ重定位之前的保留版本同样复现，等待89917ms仍缺失，因此不能归因于上轮XYZ新增。旧顺序在GL／XYZ前绘制拉手，后续绘制可能覆盖；参数1秒巡检持续发布未变快照、Shell申请整页刷新已由调用链确认。旧版截图、身份及失败证据完整保留。
- 已实施：保留原父宿主及折叠状态，最终布局／背景／GL和XYZ后局部补绘拉手，增加独立一次呈现通知及页面／布局／视口／DPI／父宿主身份保护；离开或取消使旧通知失效，不覆盖现有首帧、检查、美颜回调。XYZ相同边界不重复移动，仅失效受影响区域。参数结果与状态投影差异提交，当前方案参数和估算完整后成组更新；分析中保留同工程／来源／方案完整结果，取消、失败和不可用终态立即反馈。保留1秒巡检、业务资格、滚动和焦点，不引入持续绘制或截图兜底。
- 自动验证／交付：固定目录CppTest183051选择303项，302通过／1项Windows符号链接权限跳过；UiLifecycle184221共54通过，交叉选择不累加。完整集成零错误，136锚点／2982文件／29能力映射及README检查通过。Run184306五步通过并NoLaunch更新同一桌面入口；source617057ee51e5／native70b077d042c3，EXE83c0b4966c3c／DLLf034cc145850逐SHA匹配。原653项模型及用户正常退出后新增1项摘要缓存全部保留，8项暂停算法未变，本轮修改限15项。
- 实窗／返回点：隔离PID34024使用已有QA模型，参数首次整组等待后一次呈现；120次巡检提交时参数更新／布局仍各2次，速度方案和正式切片统计整组替换，打印准备／已有G-code返回及美颜进出已观察。拉手智能20轮、高级11轮有效样本均无输入等待至少60秒后可见并直接点击展开；5次输入或前台切换干扰样本独立保留、不计通过。智能已覆盖最大化、双击还原、最小化恢复和窄窗；高级已观察窄窗、美颜进出和最大化，未扩大为窄窗全部UX通过。用户随后明确“不要再测试，剩下由我进行”，助手立即停止实窗操作，隔离窗口保持打开；高级第12至20轮、其余恢复／GL／页面返回组合及动态闪烁录像交由用户承接。gui-handoff.json、handle-gui-cycles.json及截图保存实际范围，不以时点截图代替录像或用户验收。
- 用户验收／修复能力核查：用户随后明确“已验证没问题”，两项界面问题登记用户功能／视觉验收通过；不回填助手未执行的轮数、录像或量化性能。进一步只读核查确认，工作台已允许原生兼容结果的必要几何变化，补洞及凭证相关局部回归通过，但官方入口按ModelVolume／分片执行，自动检查仍是整网格CGAL与增强修复链，且还有完整拓扑、颜色分区、发布及安装条件。完整原生能力对照和同机速度不退化仍未验，不能宣称所有官方可修模型均能端到端成功。本次不恢复算法实现或测试。
- 性能／未结：全部慢样本保留，首次参数提交125.803ms、正式统计替换246.717ms，工作台恢复提交最高500.694ms（原生控件204.929ms，其余含GL／字体初始化）；普通相同快照约2–3ms不代表全部提交达标。交接前混合工作台提交127次，P95为143.571ms，不能作为固定场景验收或剔除慢样本后宣称通过。P95≤8ms提交和≤100ms反馈仍未完整通过，超过50ms段的更细归因、量化性能、DPI及完整失败矩阵保留，用户本轮视觉验收不替代这些测量。完整日志、源码／产物身份及保护核对见同目录validation.json；任务保持review，不标全部完成。旧P4、IME、几何、原生兼容质量／速度及非作者复核保留；算法优化继续暂停，不自动提交、推送、合并、打包、生成或打印。

---
# MAINLINE-BUGFIX-001：历史新增同步、三视图定位与切片预览局部遮罩（2026-11-17）

- 授权／基线：用户明确实施三项计划；mainline-history-navigation-preview-20261117沿task/mainline-bugfix单writer续接0aaf63472f及55项未提交成果。before.json保留24,088项源码摘要及648项当前模型摘要，before.patch／staged.patch及未跟踪文件可恢复；不覆盖用户新增／删除决定。算法与提速继续暂停，不自动提交推送打包生成打印。
- 实施：FeatureHost统一分发真实记录提交事件，既有ModelLibraryApplication保存提交代次并合并扫描期间的新记录；重复完成去重、旧请求及删除投影保留。智能生成的图片归档、原子登记及条目读取移入现有有界事务任务，GUI只接收数据；新高级、检查成果和美颜保存共同通知工作台、创作历史及本地资产页。前台新成果清除搜索／分类、定位高亮，不切换编辑Session；隐藏／恢复成果保持浏览位置。缩略图异步补齐，不再代表列表未就绪。
- 布局／呈现：XYZ按真实GL右边界及工具区基线定位，避让实际工具控件，空间不足上移／隐藏；回补旧覆盖区域，保留独立ImGui及首帧身份。切片预览仅遮画布与主窗口客户区交集，零尺寸不退回整页；最小化暂停等待，离开取消展示事务，G-code保留。
- 回归／补修：CppTest20261117-170622-043在source6d4759342276下选择276项，274通过／2项Windows符号链接权限环境跳过，零失败；171028另59项生命周期通过（交叉不累计），网页协议18项通过。保留早期旧扫描排序失败，修正无新增提交时不重排扫描／删除回退顺序；补齐分类按钮状态、前台来源一次消费、恢复任务不高亮、重上色使用实际新job身份及高级发布消费来源。收尾发现登记队列拒绝只写旧状态控件，追加当前历史错误通知；CppTest173342相关35项全部通过，不扩大成再次完整矩阵。完整集成含Git核对零错误，架构136锚点／2982文件／29能力及README通过。
- 运行／保护：Run20261117-173104-461以NoLaunch完成五步，同一桌面入口已更新；source9feb67c044f2／native622751d6938a、配置70080e688e40，EXE83c0b4966c3c／DLLe84d240383c1与构建逐SHA一致。旧运行树19771项／648737492字节备份核验零缺失／不匹配；用户旧PID37032正常关闭，未保存工程另存user-session-before-update.3mf并核验ZIP。退出后649项用户模型最终逐SHA全部不变，不用初始648项覆盖用户决定；8项暂停算法与本轮前像全部一致。收尾仅改维护文档，原生源码身份不变。
- 隔离实窗：PID13108使用无账号复制的独立gui-data和QA四面体原件，初始0项；上传本地副本后无需手动刷新即出现原导入和独立检查成果两项，耗材适配保存独立美颜版本后变三项。宽视口进入美颜时XYZ左移，退出恢复；移动后拖动导航改变相机，历史两态、最大化／还原、最小化／恢复及智能／高级／工作台返回保持可用。真实原生切片、打印准备返回已有G-code预览成功，未选择打印机或发送打印。另存qa-final-project.3mf并校验ZIP15项后正常退出。GUI观察绑定native8dbe749d18f7／DLLc4fcf6999d76，随后仅新增队列拒绝通知，原GUI身份单独保留，不冒称最新失败分支已触发。
- 性能证据：隔离日志history-removal六次提交0.2–32.4ms，其中三次超过8ms；workbench同步提交最高497.6ms，责任入口commit_workbench_surface的快照／布局、原生控件与viewport Update，shell和高级页另有超过50ms提交。两次切片展示staged到匹配首帧415.6／468.8ms；native-view-loaded累计145／99ms，后续布局3／4ms，GUI提交增量106／223ms，定位show_model_view的select_view_3D及present_active_page。队列隐藏暂停、确认框停留和工具往返不作为输入延迟；35.9秒UiTask回调包含人工停留配色确认框，原始记录保留。8ms目标未通过，100ms反馈P95及连续录像未取得，不降低门槛或拼接快慢样本。
- 未结／退出条件：智能／高级真实新生成、用户真实历史库和视觉；瞬态局部遮罩／白闪逐帧、窄窗／DPI、多盘结果切换、准备中离开／失败重试／最小化完整实窗矩阵。尝试边框拖动未取得更窄尺寸，不记窄窗通过。扫描／删除交错、失败、重复／过期请求、尺寸和首帧等有自动覆盖，不能替代上述实窗；旧P4、IME、几何、原生兼容质量／速度及非作者复核保留，算法提速仍暂停。证据统一放history-publication-navigation-preview-20261117，最终validation.json／gui-validation.json，不另建进度台账。

---
# MAINLINE-BUGFIX-001：历史删除即时刷新与工作台一致性补修（2026-11-17）

- 授权／基线：用户明确实施补修计划，mainline-history-consistency-20261117沿task/mainline-bugfix单writer续接0aaf63472f及37项原成果。当前602项模型、19771项运行文件和完整源码差异已保存摘要；不恢复旧618项快照覆盖用户删除决定。修复耗时优化继续暂停，不提交推送打包生成或打印。
- 已定位／实施：新回归先红复现已删原件仍可打开、隐藏修复副本仍可安装。删除受理立即投影卡片／分页，原子提交单独通知，后台清理独立完成；共享删除代次覆盖工作台、创作历史、模型库网页及原生回退。原始选择和最终解析资产共同识别当前模型，提交时清除Session、检查／撤销、原生上下文和GL；排空后按筛选顺序先下一项再上一项，无可用项空态，旧加载／回滚不得重新安装。
- 实窗追加补修：用户确认QA三卡组实删后，第一张原件删除已提交且共享文件保留，但自动检查先前发布的native成果仍在工作台。实际显示ID和历史登记ID不同，检查成功后的资产切换也未延续原选择绑定。保留gui-first-delete-failure.json／截图／23项现场文件；NativeCheckedHistory回归1项真实先红（2个失败断言）。追加检查发布延续原选择、精确同路径展示别名识别和显式保存版本独立归属；只改NativeWorkbenchPartition的GUI资产交接参数，不修改暂停中的修复算法或门限。最终CppTest20261117-141043-218共216项选择中215通过／1项符号链接权限环境跳过，CppTest142434另52项生命周期通过（交叉不累计）。
- 自动验证：新增DeletedHistory回归先红保留。固定目录CppTest20261117-121449-706最终214项选择中213通过／1项原Windows符号链接权限跳过；包含加载期间删除及最终解析资产拒绝。CppTest125723另52项生命周期通过，交叉选择不累计。完整集成含Git核对零错误，架构映射136锚点／2979文件／29能力及README通过；文档worktree检查无错误，仅advisory，不冒充PR声明或非作者评审。
- 运行／保护：Run20261117-125747-248五步通过，以NoLaunch更新同一桌面入口。完整受测源码4ad0806f9e25／native9352feb836b0，构建配置70080e688e40；EXE83c0b4966c3c、DLL5d1d4b9582cc逐SHA与构建一致。旧运行树19771项备份逐SHA核验；用户旧PID35852自行正常退出。本次没有操作用户模型；基线后应用运行期间609项当前模型中仅摘要缓存变更及7项新增，无删除，原602项快照不用于恢复用户删除决定。原37项未提交成果保留，暂停中的8项修复源码SHA全部不变。
- 交付／保护：仍使用同一正式验证入口，更新前正常关闭占用实例；实际删除测试仅在自建模型副本及独立配置中执行。自动回归、实窗、用户视觉和端到端P95分开记录；旧窗口P4／DPI、IME、几何、原生兼容质量／速度及其他未验继续保留。
- 最终运行／实窗：Run20261117-142553-690五步通过，NoLaunch更新同一入口；受测source daed94cd70a4／native785e9966154b，配置70080e688e40，EXE83c0b4966c3c／DLL8357b38135d7逐SHA与构建匹配。用户允许接管后，旧PID33496正常退出，原未保存工程另存user-session-before-native-identity-fix.3mf并核验ZIP；旧profile完整保存。新隔离PID14364使用同一获准gui-data及自建三卡，打开当前原件并真实发布检查成果后，获准依次删除原件／邻项／末项，QA筛选3→2→1→0；分别回退邻项／末项、末项卸载GL和检查／美颜／切片资格，刷新与智能→高级→智能→工作台后不重现。另行登记的两份检查成果未删除，清除筛选后仍有两张独立卡片，但工作台保持空态；不能冒称整个历史库为空。PID14364经正常关闭退出，无强杀。
- 性能／未结：三次删除history-removal首提交27.8／44.9／50.3ms，调用入口为ModelGenerationLibraryRemoval的合并投影刷新；邻项workbench有效呈现仍有147–321ms提交，模式返回200.6ms。原始日志及观察时间保留，不把工具2.9秒往返视作应用耗时，也不把含隐藏暂停的queue_ms当输入延迟。8ms提交目标及端到端100ms P95未通过／未完成，需后续分段优化和录像测量；本轮不恢复修复算法提速。普通四面体不能替代真实修复副本GUI、用户实际历史库视觉、旧P4／DPI、IME、几何、原生兼容质量／速度和非作者复核。
- 证据／下一步：artifacts/mainline-bugfix/evidence/history-delete-consistency-20261117保留完整基线、旧运行树、首版实窗失败、先红／最终回归、最终隔离实删和匹配产物身份，最终汇总validation.json。用户沿同一“Honor Forge 正式修复验证”入口复核；原37项成果完整保留，暂停8项修复源码中7项摘要不变、1项仅GUI历史交接参数变化，算法与门限未改。未提交、推送、打包、生成或打印。

# MAINLINE-BUGFIX-001：删除响应、全部历史项删除与原生修复兼容（2026-11-17）

- 范围／基线：沿 task/mainline-bugfix 续接，HEAD 0aaf63472f 干净基线；mainline-history-delete-repair-20261117 单writer。完整源码24081项、618项模型文件、EXE／DLL摘要及差异保存于 history-delete-native-repair-20261117/before.json。用户最新要求本轮不做修复时间优化，优先前两项删除问题；无提交、推送、合入、打包、生成或打印授权。
- 质量／速度返回点：此前选择按原生能力接收必要几何变化、保留原件、拓扑终检、完整安装及已有速度仍有效。显式原生兼容已写改动保留，严格默认门限不变，不伪装保形通过；完整质量及同机速度不退化验收本轮不展开，不能按样本身份分流或将局部自动结果当作全部完成。
- 删除实施：确认前只核对内存资格与已扫描投影，不逐文件stat；现有TaskRunner执行库根、依赖及清理事务。独立删除记录先提交，共享或不确定来源保留精确字节和凭证，隐藏来源仍参与修复索引，外观载体不再成为卡片。隐藏旧面板使用定向刷新，队列拒绝恢复加载及busy；邻项回退只在提交成功后执行，独立模型删除同时移除所属旧job记录以免设计卡片重现。补测真实TaskRunner交接、取消、文件变化、Unicode、硬链接、设计和重复删除。
- 构建／保护：首轮CppTest20261117-095920-866主动停止、未执行测试，不作为通过；中间设计图片fixture及删除后重新下载回归的失败日志保留，已以真实PNG和登记事务补修。最终CppTest20261117-110755-571共256项选择、255通过／1项原符号链接权限环境跳过，CppTest111337另51项生命周期通过，交叉选择不累计。Run20261117-111420-660五步通过并以NoLaunch更新同一入口，源码85f4fd7774b7／native7d38267f015e；EXE／DLL及最终源码身份见history-delete-native-repair-20261117/validation.json。旧PID7720正常退出、旧运行树19771项备份逐SHA核验；618项原模型保持只读保护。
- 隔离实窗：PID26156仅使用自建gui-data及模型副本，不复制账号凭据。3张预期卡片正常显示，外观辅助文件不误显示；取消后6项文件摘要不变。用户逐次授权后实际删除“QA共享原件”，列表变2张，6项文件摘要仍不变，保留来源元数据与共享源模型；刷新、智能→高级→智能后不重现。普通／无元数据／设计／末项空态、Unicode、硬链接、变化／取消／重复、后台交接及重新下载由自动回归覆盖；本次实窗未实际删除另两张卡片，不扩大为全部GUI场景通过。
- 未结：用户实际历史库的确认框／删除响应及视觉复核，未采集端到端P95或动态录像；原生兼容完整质量／速度、旧窗口P4／DPI、IME、几何和非作者复核等保留。修复耗时优化本轮不执行。自动测试、隔离实窗、用户验收分别记录；证据见validation.json及gui-shared-original-deleted.json，同一“Honor Forge 正式修复验证”入口已可复核。

# MAINLINE-BUGFIX-001：历史模型删除修复与两次本地提交（2026-11-16）

- 授权／基线：用户批准实施删除修复计划，现有成果与修复分为两次本地提交；不推送，打包由独立会话完成，本任务不重复打包。确认mainline-package-20261116交付并释放writer后，由mainline-history-delete-fix-20261116沿原分支续接，df36ee3a02及四项未提交差异、暂存状态、refs、623项模型文件约7.35GB完整摘要已保存于history-delete-fix-20261116/before.json与before.patch。第一批已提交d22da3c0ec，包含现有文案、测试、删除排查及打包收尾记录；工作树清空后才开始删除修复。
- 实施：ModelLibraryMetadata依赖读取追加可选root上下文，统一库内原生绝对路径及旧相对路径，保留Unicode、Windows大小写／分隔符和实际硬链接身份；无root仍拒绝绝对路径，库外、越界、符号链接、坏元数据及无法识别的草稿拒绝。生产共享只读预检每份记录解析一次，保护源文件、外观载体和puzzle基础文件；共享依赖所在目录不能递归清理，逐文件清理也跳过仍被引用的资源。确认后复核操作资格、路径及文件状态并重跑预检；文件状态观察不用于检查凭证复用，不新增GUI整模型摘要读取。
- 反馈／消费者：历史菜单按当前资格启用；执行入口仍重新核对。拒绝、忙碌、旧菜单和删除不完整复用可见主窗口的中文弹层，原状态同步保留；右侧历史、原生模型库及网页本地资产继续使用同一删除命令。当前模型的邻项回退、末项空态及确认取消保留，不改变历史格式、凭证或远端任务。
- 自动验证：先追加原生绝对路径生产格式回归，保留red-regression.log的真实失败。辅助构建只用于定位；Windows分隔符差异导致两项旧相对路径回归失败，保留helper-regression.log并修正。最终CppTest20261116-204749-024在固定源码40669405d5db下完整构建及229项选择通过（228通过／1项Windows符号链接权限跳过），未放宽预算。最终程序只读核对41个实际资产：20允许删除、21因依赖受保护，85断言通过；623项原模型文件SHA全部不变。完整集成零错误、MAP_CURRENT136／2972／29及README_CURRENT通过；文档worktree检查无错误，仅advisory，不冒充PR声明或非作者评审。
- 运行／实窗：Run20261116-210607-532以NoLaunch完成五步并更新同一桌面入口。旧窗口提示有未保存修改，先另存user-session-before-update.3mf并核验ZIP可读，再正常关闭；旧运行树19771项完整备份并逐SHA验证。新版本在独立gui-data、无账号配置和自建四面体副本中实窗完成可见依赖拒绝、确认取消、独立版本及当前成果删除、邻项加载；取消后所选文件与元数据不变，实际删除后目标文件／元数据移除、其他原件保留。没有删除用户原件或修改安装包。测试首开产生原生检查成果，不能计为凭证复用或零新增修复验收。
- 保留／下一步：删除修复及必要文档形成第二次独立本地提交，并以固定目录增量Run对齐最终提交身份；源码／运行身份、验证范围见history-delete-fix-20261116/validation.json。末项空态仅有自动回归，真实主窗口及用户视觉仍待补验；实窗另观察到原生source-appearance载体也作为历史卡片出现，当前成果删除后邻项可落到载体并再次检查，本轮未改变该既有登记策略，不宣称所有历史回退免重检。PR77旧P4／DPI、IME、几何及非作者复核保留，算法优化继续暂停；本轮不推送、合入、打包、新增生成或打印。

# MAINLINE-BUGFIX-001：当前已构建版本安装包（2026-11-16）

- 授权/归属：用户要求先将task/mainline-bugfix当前已构建版本打包成安装包；mainline-package-20261116单writer，固定源码/缓存归属核对通过。保留原四项未提交成果及运行PID33624/sidecar，未实施历史删除修复、恢复算法目标或操作用户窗口。
- 来源/构建：基线df36ee3a02f44f9d3e0282f0d0601847f586eb88，完整未提交快照fea181bacf713047e121bceb8f2ca53e651c83744a8488a9180654c5abcbacf5，source_clean=false；release/build_internal.ps1绑定修订20261116-df36ee3a02-snapshot-fea181bacf，完整集成含Git核对零错误。包装版本元数据更新触发部分增量重编译，实际包中EXE/DLL及build_info逐SHA与最终构建匹配；不能把重编译后字节冒充原运行二进制，原EXE/DLL及缓存来源备份在package-20261116/before-build，原运行二进制保持不变。
- 交付/核验：安装包D:\TEST\packages\current\mainline-bugfix\Honor_Forge_Studio_Internal_V1.0.3_20261116-df36ee3a02-snapshot-fea181bacf_x64.exe（249.1 MiB）、便携包D:\TEST\packages\current\mainline-bugfix\Honor_Forge_Studio_Internal_V1.0.3_20261116-df36ee3a02-snapshot-fea181bacf_x64_portable.zip；SHA-256、schema4 manifest、完整源差异、内容检查范围及准确日志随包/证据保存。安装包7-Zip完整性、EXE/ZIP内容检查、两种包中的EXE/DLL/元数据、ZIP资源/sidecar源码及内置Python/原生MediaPipe依赖核验通过。入口测试摘要：Ran 58 tests in 6.236s; OK; All tests passed (9061 assertions in 72 test cases); All tests passed (3622 assertions in 259 test cases); Everything is Ok。完整结果见D:/TEST/artifacts/mainline-bugfix/evidence/package-20261116/delivery.json及payload-verification.json；新CPack中间树核对无进程引用后清理，独立虚拟打印机的既有交付逐文件SHA不变。
- 验收边界/下一步：未签名内部开发包；本轮不执行安装器、不宣称干净Windows或标准用户Program Files安装/用户模型目录写入通过，也不宣称新主窗口、用户视觉或打印色彩验收。右侧历史删除仍为已知未修复；此前P4/DPI、IME、几何等未验及PR77审查保留，算法持续优化保持暂停。下一步可由用户安装/解压试用；后续历史删除修复沿原任务承接。本轮无新增业务代码、提交推送、合入、生成或打印，收尾两份文档在包冻结后更新并另记来源。
# MAINLINE-BUGFIX-001：右侧历史模型删除不可用排查（2026-11-16）

- 范围／基线：用户确认“删除模型能点击，之后没有反应”。mainline-history-delete-20261116沿原分支只读排查，逐SHA确认上轮四项未提交成果不变；仅认领writer更新本计划及短状态，不修改业务代码、模型或运行树，不操作用户窗口。
- 已查明：NativeWorkbenchPartition发布source_model／model_path使用绝对路径，而ModelLibraryMetadata::model_dependencies只接受相对路径。删除入口扫描downloads目录的其他json／draft，一旦读到原生记录就异常退出，尚未进入删除确认。桌面入口实际指向本checkout固定datadir；只读核对38份记录，其中12份原生发布记录的24个绝对路径都位于当前模型库内，属于生产格式与删除读取契约不兼容，不能当作损坏记录删掉。
- 反馈缺口：失败只写ModelGenerationPanel的旧m_status；当前工作台仅在预览加载／加载错误时显示其镜像，普通就绪状态及右侧历史计数不会显示这次拒绝，因此呈现为无响应。另有独立边界：忙碌时当前卡片仍启用、菜单未按删除资格禁用，而入口可直接返回；该边界由代码确认，不冒充本次现场忙碌复现。
- 验证／证据：复用已匹配源码的测试程序运行ModelLibraryMetadata标签，12／12通过；原用例覆盖相对路径和拒绝非法绝对路径，没有覆盖原生绝对路径记录参与整目录删除核对。未编译新程序，未实际点击或删除用户模型；证据为history-delete-analysis-20261116/findings.json及metadata-regression.log，自动检查与实窗结果分别记录。
- 最小修复范围：删除依赖读取在实际库root上下文内兼容既有原生绝对路径，保留规范路径、源文件依赖及不确定时拒绝的保护；不改写历史文档或重签凭证。拒绝／忙碌原因进入当前可见反馈，菜单资格与执行入口一致；补无关原生记录、真正被引用原件、异常元数据、取消及当前模型删除回退的生产链回归。本轮仅完成排查，修复待实施；PR77待审、此前文案视觉和窗口P4／DPI等未验保留，算法优化继续暂停。

# MAINLINE-BUGFIX-001：工作台色卡提示文案（2026-11-16）

- 授权／基线：按用户截图去掉色卡说明中的“未检测到人物／人像”，其余描述保留；沿task/mainline-bugfix／df36ee3a02，mainline-palette-copy-20261116单writer，修改前工作区干净，四份原文件及源码身份保存在palette-status-copy-20261116/before.json。PR #77已按用户要求转为Open／待审，准确状态收据见submit-cleanup-window-20261116/pr-ready-receipt.json；先前Draft记录保留为历史事实。
- 实施：仅在workbench_palette_status_line呈现时去除该句话及其紧邻分隔符，兼容当前和历史回退说明；保留近色回退、其他原因和实际用色数量。保存的识别结果、回退原因、历史格式和配色算法均保持原语义。
- 验证／交付：既有色卡说明回归覆盖当前“近色回退”、旧历史的全局匹配说明及其他识别失败原因保留。CppTest20261116-182509-255的119项工作台回归全部通过，完整集成零错误、映射136锚点／2972库存／29能力通过。首轮181603仅编译后主动中断，保留记录并以4线程复用增量对象继续，不计为测试通过。Run20261116-185556-128五步通过，以NoLaunch更新同一桌面入口；测试与Run源码身份均为5d27d73c8e10，新EXE83c0b4966c3c／DLLf02818c8e3e9逐SHA与构建一致，旧主程序二进制已备份。未启动窗口，真实显示和用户视觉待确认；准确交付见palette-status-copy-20261116/delivery.json及validation.json，收尾只更新进度文档，不冒充额外编译。
- 保留／下一步：PR77的P4性能／视觉、资源／DPI、非作者复核和其他既有未验不改变；模型修复算法优化继续暂停。本轮不自动提交、推送、合并、打包、生成或打印。

# MAINLINE-BUGFIX-001：清理与窗口优化成果提交、主线同步（2026-11-16）

- 授权／基线：用户明确要求将当前改动本地提交、与远端解决冲突后提交合并PR；沿task/mainline-bugfix／ea72e63a07，mainline-submit-20261116单writer。186项改动与上一轮final-source逐项一致，暂存区为空，完整差异、文件／删除清单、SHA-256及refs已保存在submit-cleanup-window-20261116；PR #73已于2026-11-14合入，后续新建PR。
- 提交／同步：a17eae9897按冻结181项清理快照独立提交，bd2bf95a75提交窗口批量采集及诊断；459c527835普通合入d3764bdc72c07d7a237fc77cd399539b898a19f5，普通推送并创建[中文Draft PR #77](https://github.com/arsenaltj/OrcaSlicer/pull/77)。15个交叉文件均已复核：平台说明合并批量采集与页内生成契约，Shell移除双方已无实现的旧声明，工作流保留有效返回设计回调并移除退役结果setter，共3处文本冲突解决，无未解决项。169项原文件摘要不变、15项为已复核主线交叉、2项为进度文档，退役文件无重新引入。最终fetch确认团队主线未再变化，主线页内3D、防闪烁、引导和失败重试全部保留。
- 构建／回归：固定.tmp/dev/build归属、依赖、x64 Release配置及单写者检查通过，Build20261116-163535-335完成，内嵌Python／Pillow及现有AI运行资源校验通过。9项RestoreCapture先行通过；随后CppTest20261116-171358-434选择632项，631通过、1项原Windows符号链接环境跳过，包含先行选择不重复累计。离线任务协议82项、智能生成恢复15项通过，未产生外部生成请求。首次并行调用dev Test被同目录锁阻止，未执行测试；改用不写构建目录的既有离线入口完成，保留原失败记录，不绕过构建单写者。
- 准入／来源：完整集成零错误、最终提交映射136锚点／2972库存／29能力、README、文档同步声明及准确版本完整架构五图各9／9通过；文档声明首轮误列计划文档被现有规则拒绝后修正，原报告保留。459c527835的远端AI／架构／文档及架构评论检查通过，收尾提交只更新主计划和短状态，按最终base／head重新绑定声明、报告和CI；完整收据见submit-cleanup-window-20261116/validation.json。缺失必要实窗验收继续Draft，不把MERGEABLE或旧绿灯当作非作者复核，不启用仍disabled_manually的Team integration candidate或更改保护。
- 构建／运行隔离：新EXE83c0b4966c3c、DLL93aaff6aed50，编译身份4ca821c9d7ef／配置b02f2be02235，明确绑定受测459c527835。收尾文档变更不冒充重新编译；源代码差分及产物摘要另存。未执行安装或启动，原运行19,767项逐SHA一致，桌面入口仍绑定window-response-20261116受测版及DLL13f5c364b336，不能用于声称合并后GUI已验收。
- 保留／下一步：PR #77保持Draft，窗口P4五场景完整样本、端到端P95、逐帧防白闪、资源／DPI、清理实窗及旧IME、目录同时间戳、几何和设备等未验全部保留，之后补实窗并由非作者复核。算法持续优化仍暂停；本轮未强推、直接合入、打包、生成、打印、操作用户窗口或改用户数据。当前PR源码、候选CI、构建与旧运行版本分别说明。

# MAINLINE-BUGFIX-001：窗口动作响应与批量恢复采集（2026-11-16）

- 授权／基线：按用户批准的最小化、最大化、还原及标题栏双击计划实施；task/mainline-bugfix／ea72e63a07加181项未提交成果，mainline-window-response-20261116单writer。window-response-20261116/before-source、before.json及运行差异备份保护原成果，19,767项运行文件与上一轮交付一致；旧PID33700已获单独授权结束无窗口残留；不自动合并主线。
- 边界／顺序：P0保护基线→P1仅补诊断并构建采集原路径→P2单批原生截图／内存分配→P3定向回归、固定增量构建及完整门禁→P4用户实窗与录像。屏幕采集至多一次BitBlt和一次采集GdiFlush，纯平移零新增采集；保留GL、工作台GPU完整帧、现有去重／恢复屏障，不新增线程、计时器、业务状态或外部API。最小化跳过新采集但不清合法旧帧；失败不回退逐控件屏幕复制。
- 计时／验收：实际点击到首次窗口变化P95≤100ms；稳定本地样本完整恢复P95≤500ms，含输入排队和系统动画。采集、像素分配、GL、排队、布局、最终GdiFlush／DwmFlush及揭示分开测量，不能将旧文档约1.2秒作为当前基线或把离屏测试计作GUI验收。固定五场景、各方向20有效样本；新生成预算零，无进行中任务则该项未验。
- 实施／自动验证：P0–P3完成。一次屏幕DC／内存DC／32位DIB与BitBlt／采集GdiFlush，内存裁剪采用bottom-up BGRA；批量DIB与本批输出保留容量合计至多256MiB。安装及回放核对弱引用、subclass、HWND、父宿主、root、尺寸、DPI；隐藏清旧帧，最小化不误清合法帧。GL与工作台GPU完整帧路径保留，失败不重试逐控件采集。57／57生命周期（含9项RestoreCapture）、页面／预览278通过／1项原Windows符号链接环境跳过，选择重合不累加。应用Release构建及Run五步成功；完整集成errors=[]、架构MAP_CURRENT／README_CURRENT，文档worktree无错误但仅advisory，不替代PR准入。像素独立oracle、预算／溢出、GDI失败／异常释放、真实wx宿主生命周期及去重测试已执行。
- 实窗／分段对照：用户授权正常关闭／启动和助手采样。原逐控件诊断版9次动作保留；优化版25次动作及2次高级纯平移保留完整日志。首9次同顺序对照：智能空页82–83次复制、1.36–1.39秒降至一次复制、63–88ms；高级四图55次、约0.92秒降至一次、77–79ms；高级已有3D20次加一次GL、346–351ms降至一次原生加一次GL、82–90ms。25次均一次采集flush、无失效控件、未超预算，最高46,636,928字节；最小化后的3次恢复没有新采集，各一次最终GdiFlush／DwmFlush。两次纯平移snapshot_requests=0，消息最大约0.25／0.45ms；没有额外截图，不用这两次证明全部布局／重采样次数。模型库加载出目录、账号页恢复，高级历史栏两态及智能／高级返回画面已观察。两次平移后纵向位置可能相差约30逻辑像素，后续结果不作为严格固定位置性能对照。
- 残余热点／P4未完成：恢复host_present内部提交约9–260ms，其中Presenter约9–235ms；超过50ms的UiCommit保留于batch-window-analysis.json。调用链已定位到RedesignShell::present_restore_frame→commit_active_page的Barrier布局／同步RedrawWindow及smart-history恢复提交，高级通知的apply_snapshot另有66–83ms记录；各内部调用占比尚未拆分，不声称已全部优化。当前Computer Use仅提供时点截图，无录像／输入至首个可见帧时间，不以工具调用或分段相加替代端到端。五场景旧新版各动作／方向20样本、智能已有图／3D、工作台／切片／打印准备及模型库／账号3轮完整矩阵、快速连续／切页、窄窗／缩放、实际跨屏DPI和生成中恢复均按未覆盖部分保留。两点短时GDI观测1124→1124，仅跨4次动作，不作长期内存／GPU无泄漏验收。P95≤100ms／500ms及逐帧防白闪仍未验，不放宽口径。
- 交付／复验：固定构建及同一桌面“Honor Forge 正式修复验证”已更新，PID31100按授权启动并停留高级四图；未生成或修改模型。该实例使用进程局部ORCASLICER_UI_LATENCY_TRACE=1，日志在.tmp/dev/data/log/debug_Mon_Nov_16_15_37_42_31100.log.0；重新启动若要继续计时，应向该子进程传入同一开关，不修改系统持久环境。复验按固定场景分别操作按钮、标题栏双击、最小化／恢复，保留全部样本及录像，以实际输入起点和完整可操作画面计时；有异常注明动作与页面，不静默删慢样本。window-response-20261116/validation.json绑定最终源码、受测原生文件、构建及运行产物；原181项中175项摘要不变，其余6项仅追加本专项文档／源码及测试清单。当前源码与构建后的差异仅为收尾文档。未提交、推送、合并、打包或打印；原清理实窗、历史索引同时间戳、IME、GPU/DPI、几何差异及模型修复20秒等未验保留，模型算法优化继续暂停。

# MAINLINE-BUGFIX-001：自研遗留代码与退役能力清理（2026-11-16）

- 授权／基线：按用户批准计划实施，沿 task/mainline-bugfix，起始 ea72e63a07e65782ca0515b91d29e1b21a816b4b；固定官方 93941dc34e，仅复核已拉取团队主线 d3764bdc72 的消费者，未自动合并。mainline-cleanup-20261116 单 writer；before.json、完整 tracked 清单／差异及旧运行树19,816项摘要与备份已保存。性能目标继续暂停，不提交、推送、合并、打包、生成、打印或操作用户窗口。
- 实施：清除旧导航、未构建输入页及欢迎控件、49项静态画廊资源，删除11个无生产消费者头和九组无调用包装。有效回归改测 WorkbenchOpenRequest、BeautyWorkbenchSession 及当前输入验证器。额外按依赖闭包删除无生产入口、无历史读取消费者的瞬态残差请求／提案类型、预览／应用方法、隐藏控件及专属测试。历史持久化、外观／细节锁、预览及撤销实现保留；PortraitOptimizationTask 仍供历史草稿恢复使用，未删除。始终关闭的强制／延后修复及自动重优化分支退役，旧请求字段和 workflow_removed 拒绝保护保留；唯一工作台、共用3D页、两种独立创作会话、WebView原生回退及当前颜色匹配不变。
- 研究链：移除 FaRL/Torch 客户端、启动／推理／权重／raster构建和安装，旧开启缓存明确报错，兼容能力字段固定关闭。原生MediaPipe八项载荷和当前63个Python模块保留；PowerShell与Python装配入口清单一致，并补测真实指纹段，修正退役变量与能力清单展开遗漏。glb_artifact、离线几何／渲染／边界模块、父级样例JSON经真实消费者复核保留，不安装研究样例，不触碰用户已有运行时、权重、模型及证据。
- 门禁：KnownIntegrationReport 放行与把已知失败当成功期望的机制退役，旧参数明确报错；内外部交付统一完整检查零错误。实际PowerShell打包入口使用独立Git fixture证明失败立即阻断构建／打包，14项源码身份、7项策略及58项守卫通过。预算、官方锁、历史来源与收据未改；50个删除候选符号没有已拉取主线的新消费者，25个被删Python模块无残留导入。
- 验证：Release应用增量构建、772项定向及48项生命周期通过；定向另1项原符号链接环境跳过。10组真实CPU历史／异步预览交接／已发布成果复用通过，612项原文件不变、无新成果／修复执行；不替代GUI/GPU首帧。34项运行时、18项现有网页、78项离线语义、4项眼部几何、7项颜色质量、17项高级离线选择及21项架构工具测试通过，各自范围独立、不重复累计。保留初轮编译失败、退役接口测试漏同步及历史时间戳前置失败；后者单项同种子复跑通过，最终测试显式推进临时目录时间，不改生产索引。生产同时间戳新增记录的索引失效边界另记未结，不用复跑掩盖。
- 收益／交付：生产C++净减5515行，运行时及离线Python净减2451行，49项安装资源Git字节1,254,546（约1.20MiB）；测试专属代码减少另列 static-audit.json，不作为质量或性能改善。固定 .tmp/dev/build、同一桌面入口及完整旧运行树回退保留；NoLaunch更新及EXE/DLL/资源身份以 cleanup-20261116/validation.json 为准，任何窗口均未由助手启动。自动测试、CPU消费者、实窗和用户视觉分别记录，性能20秒/P95、IME、GPU/DPI、几何差异和既有未验矩阵保留；清理后界面验收由用户完成。完整证据继续使用 artifacts/mainline-bugfix/evidence/cleanup-20261116，不新增平行计划。

# MAINLINE-BUGFIX-001：PR #73 虚拟打印机三项补修（2026-11-14）

- 授权／边界：承接用户“进行三项修复回归”及前轮提交远端授权，沿 task/mainline-bugfix／PR #73；开始HEAD为3f74760939d85ad9d0e66463fadb526bd750689e，已fetch的团队主线仍为f57d0b8b57517195211169843c5c583963e15f08。mainline-pr73-fix-20261114唯一writer，前像、完整差异及SHA已保护。仅修改虚拟设备Python、测试和对应维护文档；用户已安装实例PID6140及配置保持，不恢复性能目标，不实际合入、打包、部署、生成或操作用户窗口。
- 三项修复：颜色改为六位ASCII十六进制完整匹配，拒绝可被int解析但不能被摄像头消费的格式，校验／保存失败不改内存及文件。HTTP与两种WebSocket共用可信Host、监听端口、网络模式、peer和可选Origin门禁，中控仅本机，LAN保留数字IP与本设备mDNS，陌生Host不能用同值Origin自我授权。后台就绪探测使用请求局部无代理opener且拒绝重定向，保持声明及UUID校验，不改全局代理。
- 回归／证据：先红复现颜色、Host及代理缺口，日志完整保留；首轮修复测试还暴露Starlette相对WebSocket地址默认使用testserver:80，改为显式真实loopback地址，不将测试域名加进生产白名单。最终53项通过（42项配置／仿真／适配、5项探测、6项真实独立进程网络）；真实进程在受控代理环境及7125占用下启动，保留协议、摄像头、通知和模拟任务行为。覆盖非法配置零覆盖、重开摄像头、错误／重复Host及Origin、私有管理／LAN边界、错误UUID、无服务与重定向。未做真实浏览器DNS重绑定攻击链，不以伪造请求测试替代该结论；未重编或更新旧安装程序。
- 交付／准入：维护模块README、平台边界与review-map，同一PR追加普通提交和推送；准确最终base／head的集成、映射、文档、架构及远端CI由本轮validation收据记录。Team integration candidate仍disabled_manually，不修改设置；非作者复核、旧安装包新版本验证、干净Win10/11及跨机LAN等原未验保留。性能20秒／P95、IME、GUI/GPU/DPI与既有几何差异不扩大为通过。
- 负责／来源：mainline-pr73-fix-20261114；artifacts/mainline-bugfix/evidence/pr73-virtual-fixes-20261114保存前像、先红／最终源码回归、版本与远端检查，pr73-findings-20261114保留此前只读复现。验证完成后释放writer，由非作者复核，不自动合并。

# MAINLINE-BUGFIX-001：当前成果提交与中文 PR 交付（2026-11-14）

- 授权／范围：用户明确要求“将当前改动提交远端可合并中文说明pr”。沿用 task/mainline-bugfix，交付通用检查修复提速、虚拟打印机及高级描述词输入修复三组当前成果；替代此前各轮“不提交／推送”的阶段限制，仅授权普通提交、推送和开放 PR，不实际合入、改保护、重新打包或恢复性能持续目标。
- 同步／组织：已 fetch origin，最新 codex/team/integration 仍为 f57d0b8b57517195211169843c5c583963e15f08，与实施前本地 HEAD 相同，无冲突、无需新增同步合并。65项 tracked／untracked 文件、完整差异和暂存前像已保护。按内容形成 1857fac2d2（通用检查修复）、451fe132ea（虚拟打印机）和 c6f782610c（高级输入）三个独立提交，维护文档同 PR 交付；源码与准确 base／head 由最终远端 PR 及本轮证据记录。
- 验证／来源：88项前轮交付文件 SHA 全部一致，虚拟打印机29项代码／资源匹配原受测清单；其4项维护／进度文档差异为后续已记录更新。最终恢复源码后重新增量构建 libslic3r_tests，CppTest20261114-141502-076 的89项几何、严格修复及颜色回归全部通过；此前255项高级／生命周期回归、设备34项Python／4项网络／41项客户端及2项生产代理联调按各自原版本和范围保留，不将重合选择累加。暂存检查发现新增CGAL补丁5行空白上下文被判尾空格，改为等价的空行删除／添加表示；独立源码上首次及重复应用均通过，应用后头文件与受测安装版本逐字节一致，不改安装头、不放宽检查、不重跑算法研究。
- 架构准入补修：完整报告首次因新增virtual_printer模块缺少Archify模块图布局而失败，MAP_CURRENT不能代替完整报告；失败日志和部分报告保留。为既有模块图补齐其独立位置，新增从真实维护映射读取全部模块并检查可呈现、正尺寸及不重叠的回归，先红复现同一错误后修复。相对最初65项成果仅再追加2项架构脚本／测试，产品源码不变；最终报告按补修提交后的准确base／head重生成，不能复用失败前的报告或旧收据。
- 准入／未验：团队候选工作流当前为 disabled_manually，保留现状，缺失候选检查不能记为通过；开放 PR 的最新 CI、无冲突状态及非作者复核分别核验。完整可用20秒、真实常规模型P95、GUI／GPU、中文IME／光标与选区的用户实窗、干净系统及第二台电脑虚拟设备环境验收和既有未验矩阵继续保留。两复杂原件CPU算法中位35.891／28.265秒不等于完整可用时间，安全拒绝不算成功，已淘汰两候选不启用。
- 交付／恢复：固定桌面“Honor Forge 正式修复验证”入口及既有 EXE／DLL／资源保持本轮Git操作前状态，不重新构建或启动用户窗口；受测工作区内容与提交后源码逐项关联，包含HEAD的内部身份变化不冒充新编译。失败时保留源文件前像及既有运行备份；远端交付后的回退使用普通修复／revert PR，不强推或改写集成历史。
- 负责／证据：mainline-current-pr-20261114 单 writer；artifacts/mainline-bugfix/evidence/current-pr-20261114 保存前像、源文件对应、补丁表示验证、准确版本检查及最终PR／CI记录。下一步由非作者复核，按最新base／head检查准入；本轮不合入主线、不部署、不新增生成或实体打印。

# MAINLINE-BUGFIX-001：高级描述词输入与保存交接（2026-11-14）

- 范围／所有权：承接用户“左侧文字输入时界面刷新导致无法输入”，沿task/mainline-bugfix／f57d0b8b57，由mainline-advanced-input-20261114单writer实施。原性能持续目标维持暂停，全部未提交成果及设备文件受保护；修改限高级FeatureHost命令分类、Session保存回执合并、Workspace编辑资格及相关测试／维护文档。
- 根因／修复：650ms自动保存原本设置独占命令busy，组投影／缓存核验发布引发快照应用，输入框被Enable(false)并失焦。以同一CommandState区分后台保存与独占命令；后台保存保留串行请求和生成／换组门禁，只解除不必要的编辑禁用。保存响应携带原提交输入，输入epoch变化时保留更新的描述／自定义风格／上传，未修改上传采用服务端规范路径；后续缓存快照不恢复旧草稿。脏状态同时核对上传，成功后继续保存更新输入；失败、取消／新建及迟到请求保留原身份检查。相同文本事件不重复通知。
- 验证／状态：新增本机延迟HTTP客户端自动保存／独占命令及失败释放测试，另覆盖中文多行新编辑、旧回执、上传规范化、显式恢复和换组。源码与原差异保护见artifacts/mainline-bugfix/evidence/advanced-prompt-input-20261114/before。首轮20261114-125529-615为254／255通过，本机延迟HTTP测试接收连接超时，证据完整保留；改为内部构造参数显式注入独立loopback端口，不改变生产默认地址。20261114-130128-027的5项输入回归及130639-102的255项相关回归全部通过，选择有重合不重复累计。原优化候选撤回时保留了旧文件时间，故定向备份并失效5个残留对象，实际重编MeshBoolean／MeshRepair／ColorUtils，未冷清构建或恢复被弃候选。旧运行19673项摘要验证并以5项差异备份可恢复，55项原非本轮文件哈希一致。Run20261114-130851-124以NoLaunch完成catalogs、应用构建、install、runtime-check及python-check五步，运行19673项安装摘要登记，EXE83c0b4966c3c／DLL4a6abaea496a与固定构建逐SHA一致，原生34f75a69548a；同一桌面入口已更新，未启动或操作窗口。集成守卫及架构映射／README通过，文档worktree无错误但仅advisory，不冒充PR声明。完整源码差异、来源、产物及验证身份见advanced-prompt-input-20261114/validation.json。真实输入法组合态、光标／选区、连续输入及主窗口由用户验收，不以离线测试替代。
- 交付／剩余：复用.tmp/dev固定构建和同一桌面入口；运行目录无占用时NoLaunch更新，不自动启动或操作窗口。保留唯一工作台、唯一3D页及两种创作会话；不改外部API、持久化、生成策略或布局，不新增生成、提交、推送、打包或打印。此前性能20秒、GUI／GPU／DPI与历史未验项继续保留。

# MAINLINE-BUGFIX-001：模型检查修复提速（2026-11-13）

- 精确assignment矩阵候选已淘汰（2026-11-14）：默认FP与完整pass资格、16MiB含标签预算、逐位中心身份及取消边界均通过定向验证；55项颜色、506选择消费者（505通过／1原环境跳过）、16类通用判定、15轮格式、四份真实原件pilot及10项真实CPU消费者保持原结果。五轮同批交替20次全部严格成功、有序输出一致，但complex-1算法中位35.785→36.251秒（退化1.302%），assignment5.490→5.540秒；complex-2算法28.365→28.089秒，assignment仅22→13毫秒，不能将严格阶段波动归因于缓存。按变慢不启用规则，仅恢复该候选三文件，完整源码回到29d20807fb68／原生a2c37eb47af6，其他既有成果及运行树不变。证据assignment-cache-v1-performance-summary.json、retirement.json；原候选和不利轮全部保留。命中证据使用累计列数对K非零余数的保守充分条件，旧累计不等式解释已更正，不改生产计数。
- 独立公开原件扩展：固定Khronos来源8f492390ddc7及六份原GLB／同SHA许可，预分组在修复前冻结，原扩展不删改。已完成前三份原版／候选相同严格拒绝，另有VertexColorTest原参考拒绝；不计作修复成功。候选淘汰后取消剩余可选高成本回放，只结束已核对父子身份的自建QA进程，用户程序未结束。correctness-v1/cancellation.json明确未完成，不作六份全量验收或常规模型P95；原字节、日志及失败证据保留。
- 直接ITS候选／已测未启用：保留原私有向量转换、精确查询、旧符号及终检，仅省去临时TriangleMesh复制与无用统计。独立oracle覆盖16类几何×1／2／4线程及4类非法输入，CppTest20261114-052822-345的36项通过；053138-639消费者506选择505通过／1原Windows环境跳过。16类通用语料保持12成功／4原安全拒绝，15轮格式和四份原件pilot有序输出一致。原pilot进程消失时保留中断日志，仅续未完成步骤，完整收据在strict-its-pilot-resumption。五轮交替20次全部严格成功且六项输出身份与原参考一致，但complex-1算法中位35.891→35.833秒（0.162%），逐对差中位反而+34毫秒；complex-2为28.265→28.288秒（退化0.081%）。终检中位2.859→2.797／2.735→2.655秒，不能据此宣称总链路可靠提速。两种统计口径收益微小且不一致，候选四文件已保护后撤下，原生恢复a2c37eb47af6；详见strict-its-performance-summary.json与retirement.json，不合入无可靠净收益的候选。
- 本轮收口／按用户要求暂停：两候选完整源码、二进制、差分与不利轮均保留，不新增专用样本分流。固定运行入口仍为soup-orientation已交付版，未覆盖运行树、启动或操作窗口；应用构建缓存保留已淘汰候选产物，后续恢复开发时须按当前源码正常增量重编，不能把该缓存当作当前源码交付。当前同批已交付程序两复杂原件算法中位35.891／28.265秒，仅CPU、不含解析、排队、发布及GUI／GPU，不作完整20秒或常规P95验收。用户要求“完成本轮后暂停目标”，本轮收尾后停止新增优化，保留未达目标及所有旧未验项；本轮不提交、推送、打包、生成或打印。
- 暂停前最终核验完成：原生身份a2c37eb47af6与已交付版本一致，19,673项运行摘要全部匹配，资源、Python成员及构建应用EXE／DLL一致；显式跳过启动探针，不运行用户窗口。612项模型／历史文件不变、零新增成果，29项设备源码／资源保留。集成守卫、映射131／3014／29、README与diff检查通过，文档worktree无错误但仅advisory。主计划和短状态收尾只改文档，完整核验及最终源码身份见repair-performance-20261113/paused-round-final-validation.json；本轮目标暂停而非完成。
- 规范化定向通用候选／冻结验证完成（2026-11-14）：仅固定CGAL6.2.1，完整normalize之后前移原拓扑predicate；非空兼容输入省去已证明no-op的定向，false或新增前判异常仍走原定向及最终predicate。原安装／导出、实际float自交和独立严格终检不变；不按模型名、路径、任务ID、摘要、精确面数或专属阈值分流。原实现oracle先通过，新增3000随机规范化soup、固定边界及实际helper点字节／面序／bad_alloc回退对照。最终源匹配CppTest20261114-040128-255内核82通过，040317-594消费者506选择505通过／1原Windows环境跳过，选择交集不相加；16类通用语料保持12成功／4原安全拒绝，15轮格式及四份真实原件pilot完整有序身份一致。冻结程序源28af81a817ea、原生a2c37eb47af6，源码／文档在构建和测量期间均未改动。
- 本轮五轮同批交替／CPU范围：20/20首修严格成功，六项完整有序身份均等于最初原参考，无同期构建、每次新进程及独立副本，文件缓存不宣称冷态。complex-1算法中位36.872→36.172秒（1.898%），定向加拓扑判定2.395→1.350秒；complex-2算法28.607→28.279秒（1.147%），但该例未触发定向路径，波动不能归因于定向优化。原始值和首轮／阶段不利波动全部保留，不与旧批次拼接百分比。不含排队、解析、发布、GUI／GPU及编辑解锁，不作完整可用20秒或常规P95验收。10项真实CPU历史／凭证／发布成果消费者通过，612文件无变化，零新增模型／成果／缓存；29项设备源码／资源保留。证据soup-orientation-performance-summary.json及soup-orientation-consumers.json。
- 后续通用研究边界：新计数仅统计被下一完整assignment消费的逐位未变中心列，四份原件机会差异明显，尚未启用距离列缓存；不能将其称为命中或速度收益。Lab lightness候选剪枝因现有double平方下溢等边界缺少严格证明而拒绝准入，不用实数公式或nextafter替代浮点证明。完整20秒、真实常规P95、GUI／GPU及旧未验矩阵仍未完成，不自动启动窗口。
- 本轮同一入口交付：完整集成守卫通过，映射131锚点／3014文件／29能力及README检查通过；文档worktree仅advisory、无错误，不冒充PR声明。Build20261114-042654-279通过，重新核对运行目录零占用后，Run20261114-042818-914以NoLaunch完成五步；EXE83c0b4966c3c／DLL863b162d8afc与构建逐SHA一致，原生a2c37eb47af6。同一桌面入口、配置和数据保留，未启动或操作窗口；旧运行树19673项摘要、5项差异和29项设备源码／资源保护不变。源码冻结测量与最终维护文档身份分别记录，完整证据见soup-orientation-validation.json，不将CPU测试替代GUI／GPU及用户视觉验收。
- 加固版源匹配收口：CppTest20261114-031140-045内核29项通过；另直接运行5项颜色距离测试69,140断言通过、无跳过，确认本机precise配置仍启用准备路径。031406-825消费者326选择325通过／1原Windows符号链接环境跳过。最终冻结源码46ea5298159a、原生76bd36355514；16类语料保持12成功／4原安全拒绝，15轮格式与原参考一致。两份现场原件各5轮共10次独立首修严格成功且完整有序输出一致，算法中位36.998／28.348秒，仅作当前CPU实测，不与历史批次算新百分比；额外两份原件各1次加固版处理也严格成功且输出一致。10项真实历史／凭证／已发布成果CPU消费者通过，612文件不变、零新增模型／成果／缓存；29项虚拟打印机源码／资源与本轮前像一致。源码、依赖、产物及加固前后测量分开记录；加固版CPU报告不含排队、解析、发布、GUI、GPU或编辑解锁，完整20秒目标未达到／验收。固定入口已在零占用、旧运行树19673项摘要及差异备份后完成NoLaunch更新；Run20261114-033702-330五步通过，EXE83c0b4966c3c／DLL24e8d7b498da与构建一致，原生76bd36355514。同一桌面入口、数据及配置保留，未启动或操作窗口；准确源码、依赖、产物和限制见clustering-chroma-validation.json。
- 颜色聚类通用测量／候选淘汰：补齐独立原标量FPS、Kmeans及自适应选择oracle，保留原CIEDE2000公式、RGB量化、中心累加、平局及取消位置；诊断按准备、FPS、分配、中心更新、半径及标签分段。额外原件1五次K试验均达到50轮，分配约占54秒，不能把正常收敛距离复用当作该热点的方案。range-OR候选20次交替首修均严格成功、有序输出一致，但两份原件分配中位51.214→51.402秒／4.724→4.731秒，没有收益，已撤下其生产改动；保留被动诊断、NaN权重兼容修正和全部证据。测量仅CPU，不是完整可用或常规P95。
- 精确Lab通用候选／已测、加固验证完成：单次试验内复用原精确色度，原标量、两两相关公式、中心写入及空簇顺序保持原样。CppTest20261114-022820-767内核29项通过，023144-565消费者326选择325通过／1原环境跳过；16类语料保持12成功／4原安全拒绝，15轮格式及两份现场原件pilot与最初参考完整输出一致。额外原件旧／新交替各5轮共20次首修全部严格成功、有序输出一致，同批CPU中位93.591→91.692秒／25.064→24.758秒（改善2.029%／1.221%）；聚类54.454→52.203秒／5.571→5.311秒（改善4.134%／4.667%）。不含发布、GUI、GPU及编辑解锁；首轮不利波动和全部值保留，不与先前批次拼接。峰值工作集／提交量中位约836.79／883.41→836.78／883.59MiB、779.05／822.25→784.59／824.31MiB，按创建子进程的OS峰值计，不等同磁盘换页流量。测量源码身份cf5d7e73fec3及对象／编译命令已冻结，实际为/fp:precise；随后补充fast/finite-only编译模式拒绝保护，新增保护已通过上述最终源匹配回归，不能把前一版本结果当作该加固版新实测。详见clustering-chroma-measured-source.json、clustering-chroma-performance-summary.json。
- 通用性／剩余边界：不按两份模型名称、身份、面数或专属阈值分流；内存不足、非有限值、非默认FP及未知平台仍走原标量，不改全局FP设置。最大取消到达时间、混合worker FP、空簇动态见证和未构建平台保留未验。匿名网站元数据12记录去重8文件，无可直接取得的合格常规彩色原件，常规P95缺口未补；新样本目录待用户可选提供。完整可用20秒未达到／验收，新增生成零、无提交推送或窗口操作。
- 同修订查询复用／已验证：生产改动前CppTest20261114-003026-578的全网格返回值oracle通过，覆盖1／2／4线程、不同面序和干净／交叉组件／折叠／接触／开口输入；子范围与闭合性反例单列，不宣称覆盖CGAL全部内部修复分支。仅固定CGAL6.2.1的全网格正常成功、无修改间隔时复用末次精确判定，其他版本仍重新查询，空／闭合／实际float及独立严格终检全部保留。候选CppTest20261114-003255-265内核61项通过、20261114-003446-935消费者392选择中391通过／1原Windows环境跳过，选择有重合不相加。16类语料保持12成功／4原安全拒绝，15轮格式完整有序输出一致；query-reuse与cgal-query交替各5轮共20次首修全部成功、输出与最初reference-fixed一致，同批CPU算法中位38.775→37.475秒（减少3.353%）／29.559→28.648秒（减少3.082%），严格修复26.718→25.483／16.529→15.449秒。不能拿上批次45.381／34.334秒计算新百分比；不含排队、发布、GUI／GPU及编辑解锁。10项真实CPU消费者通过，612文件不变、零新增模型／成果／缓存；旧运行树19673项摘要和1文件差异备份核验完成。Run20261114-010245-730以NoLaunch完成五步，EXE83c0b4966c3c／DLL65832199929a与构建一致，原生身份cd5cafa36ce1d649ef29a017af75e2d46686086681dca7c2d747cff01fc69c31；同一入口、数据和配置保留，未启动或操作窗口。准确源码／依赖／产物和范围见query-reuse-validation.json，完整可用20秒和常规模型P95未达成／验收。
- 额外原件与下一热点：按现有comparison-inputs清单去重取得两份额外真实原始GLB，冻结原版和query-reuse各一次，共4次均严格成功且六项完整身份一致；只作通用正确性与复杂模型观察，不作公平提速或常规P95。额外原件1当前CPU单轮98.824秒，其中颜色聚类58.065秒，揭示新的通用优先热点；不能只依两份原始性能样本决定算法。先拆分聚类、标签分配、半径与重试成本，再研究同一不可变颜色工作集内完成结果复用，保持RGB量化、CIE参数顺序、质心累加、平局及迭代上限。float新分段计时确认规范化／定向／拓扑资格有约3秒研究空间；快速资格必须额外排除顶点重合、无向重复面、重复有向边并绑定完整导出同构，保留原converter、实际float查询及独立终检。上述后续候选尚未实施。现有六组历史／10消费者没有符合预定250000面上限的独立常规原件，不能用重复成果或后测耗时改组补足P95。
- 后续通用候选／已测：FPS独立距离并行保留质心、中心选择及相等首项的原顺序，不改变聚类公式、迭代或取消；旧串行oracle先在原实现通过，候选两套重链后的CppTest20261113-232645-441共621选择、620通过／1原环境跳过。fps-profile的16类语料保持12成功／4原安全拒绝，15轮格式与两份原件pilot有序输出一致。公开visitor测得自交发现／选择及返回前查询占主要时间，局部组件约1–2秒；这些是单轮CPU钩子边界数据，不作完整可用或P95结论。
- 查询并行候选／已验证：CGAL6.2.1固定官方archive加显式配方patch，仅对已有concurrency_tag选择的两处只读查询启用并行，默认仍串行；局部修补与std::set面序保持不变。所有尝试及串行后备均在局部最多4线程arena，失败恢复不可变候选，取消不重试。交集pair对照覆盖独立／穿越／共面重复／接触／退化／随机、面序及1／2／4线程。私有依赖3999项内容不变，仅一份头变化，原头／archive／patch／安装身份和helper内外／幂等／错误拒绝证据见cgal-query-dependency-v3；路径比较失败和取消自有下载转用相同摘要本机归档的记录保留。两套测试均重链，CppTest20261113-235226-862为622选择、621通过／1原环境跳过；16类通用判定及15轮格式与原参考一致。冻结cgal-query与已交付strict-hint交替5轮、20次独立副本／新进程首修全部成功、有序输出一致，CPU算法中位47.117→45.381秒（减少3.684%）／35.834→34.334秒（减少4.186%），严格修复33.200→31.155／20.674→19.178秒。无同期构建，非冷文件缓存；不含队列、发布和GUI／GPU。真实CPU消费者10／10，612文件不变、零新增模型／成果／缓存。映射、README及集成守卫通过，文档检查无错误但仅advisory。完整20秒与代表性常规模型P95仍未完成，GPU／用户实窗待验；旧运行树19673项摘要及差异备份核验完成；Run20261114-001818-180以NoLaunch完成五步，EXE83c0b4966c3c／DLL11c6a14a9353与构建一致，原生身份30dfb1421e9f073cee0b999d043d3dab33286cb8814d99daba438c1099b760e5，同一入口、数据及配置保留，未启动或操作窗口。准确源码、依赖、产物和未验限制见cgal-query-validation.json。
- 通用性复核／后续边界：独立只读审查未发现模型名称、路径、任务ID或样本专属面数分流；并行只读查询最终仍按原std::set面顺序处理，FPS保留原质心累加、首项平局规则和异常串行重算。本轮不承诺所有破损模型均可修复。下一步仅研究同一不可变网格修订内无修改间隔的重复查询、已证明为空操作的规范化及精确投影缓存；先测命中率、耗时和内存边界，再通过独立语料差分决定是否启用。实际浮点输出、独立严格终检及原安全拒绝均保留，上述后续方向尚未实施。
- 持续目标／当前阶段：用户将“无限接近20秒，同时保证质量、严防修复失败”设为持续目标。沿同一writer完成本轮通用补强，round2-reference及continued-before完整源码、各阶段冻结程序和失败日志均保留。短边界按读写依赖批处理、跳过不提交的中间投影及逐顶点终投影并行，同一顶点的投影次数和顺序不变；原串行后备、独立严格终检及4线程上限保留。最终strict-hint五轮、消费者／门禁及同一入口NoLaunch交付已完成；完整20秒目标仍未达成或验收，不标记任务完成。
- 通用性硬约束（用户补充）：算法不得针对两份现场模型特化。不得用模型名称、路径、任务ID、精确面数或样本专属阈值选择实现；仅按一般拓扑、实际读写冲突和不可变几何身份优化。两份模型只作现场回归，补充独立生成的不同拓扑与边界、纹理／顶点色、有效／破损输入和既有六组历史的跨样本对照；通用样本质量或成功率退化时拒绝候选。
- 最终验证收口：palette-query三类格式各5轮共15轮与原版有序输出一致；真实历史／凭证／已发布成果CPU消费者10／10通过，612项受保护文件零变化／零新增成果，29项设备源码／资源仍按原摘要保护。CppTest20261113-222838-079构建和619项选择自身exit0（1项Windows符号链接环境跳过），但运行期间维护文档变化触发源码身份保护，整轮记FAILED并保留原证据，不能作为最终通过；固定全部文件后重跑。映射130／3012／29、完整集成守卫通过；文档worktree检查无错误但仅advisory，未提供PR声明。
- 通用查询补强：源码复核增加等距表面和原始浮点表示的独立覆盖。最初关于CGAL等距包围盒会被剪掉的判断，经核对实际球／包围盒谓词后证伪（边界及不确定情况仍遍历），没有复现旧查询差异。为保守保持兼容，投影提示仅在精确距离谓词确认严格改善时采用；等距／更远一律恢复原查询，近零保护继续保留。新增双平面AABB对照覆盖中轴等距、严格改善、近零及表面点；以strict-hint另行冻结／重测，不把palette-query旧身份当作最终交付。
- 查询测试首轮纠正：CppTest20261113-223957-888的双平面220项字节／网格构造对照通过，但额外要求未保护查询必定产生差异的断言失败；该实际几何未复现旧查询差异，不宣称通用反例已经复现。保留原日志，去除未经证实的差异存在性前提，保留全部新旧结果字节对照及保守距离保护后重跑；其余选择通过，1项原Windows符号链接环境跳过。
- 最终通用候选／交付：strict-hint每份原件5个独立副本／新进程首修，10／10成功且有序几何／颜色／分区摘要与最初reference-fixed一致。复杂样本算法中位48.612秒（47.682–49.797）／36.223秒（35.817–36.976），含解析CPU中位48.901／36.534秒；严格修复中位34.147／20.992秒、平滑3.814／13.016秒。无同期构建，文件缓存非冷态；未重新执行交替旧版五轮，不拼接历史批次宣称新的公平提速百分比。16类通用语料逐项一致（12成功／4原安全拒绝），三类格式各5轮共15轮与原版输出一致。CppTest20261113-224708-177在最终源码身份稳定时通过：620项选择、619通过／1项Windows符号链接环境跳过；此前失败和更正日志保留。真实历史／凭证／已发布成果消费者10／10通过，612项文件不变、零新增模型／成果／缓存变更；29项设备源码／资源保护不变。Run20261113-230046-244以NoLaunch完成五步，EXE83c0b4966c3c／DLL7e9df08e154b与构建一致，原生身份51361f758baf6057f20ec4458618cc0717da08ffc3fbff0a42f57f034a406987；同一快捷方式、数据和配置保留，未启动或操作窗口。完整快照和准确身份见continued-delivery-source.json／continued-validation.json，旧运行树及上轮差异备份保留。映射、README及集成守卫通过，文档检查无错误但仅advisory。完整可用20秒、代表性常规模型P95、GUI／GPU及用户视觉仍待验；下一候选只可依据一般几何及精确查询命中率研究，不引入样本专属逻辑或投影幂等假设。
- 本轮通用实现：短边界依赖批次、逐顶点终投影、排序半边／连续面扇验证及严格结果内不变几何判定复用已通过独立语料。原哈希判定与新实现对照2256组输入；精确自交查询在局部1／2／4线程保持判定和输入不变，异常回到原串行验证。`ColorDistancePalette`复用单次色板的原Lab转换，2560组与原标量选色对照一致，不改变色差公式和首次匹配规则。16类语料含球面、环面、特征边、开边、重复面、断开面扇、UV变换及纹理格式，参考12类成功／4类安全拒绝，最终组合逐项一致，拒绝不计为修复成功。证据沿用repair-performance-20261113，早期脚本对Catch2退出42的分类错误及原日志保留，没有放宽算法或黄金期望。
- 本轮五轮首修：冻结palette-query，每份现场原件5个独立副本／新进程，共10／10成功，完整有序输出与最初reference-fixed一致。复杂模型1算法中位48.087秒（46.536–48.855秒），复杂模型2为36.121秒（35.753–36.431秒）；CPU修复含解析中位48.386／36.435秒。严格修复中位33.935／20.989秒，颜色平滑3.846／12.546秒。未并行构建，文件缓存并非冷态；该批次未重新交替执行旧版五轮，不与上轮历史基线拼接宣称新的公平提速百分比。完整可用时间、常规模型P95及GUI／GPU仍待验。证据continued-performance-summary.json与palette-query-five-round-runs；同一入口旧运行树19673项摘要已验证，差异文件备份及原完整树可组合恢复。
- 授权／边界：用户批准质量优先、常规模型完整可用 P95≤20秒、争取10秒；复杂模型无20秒强制成功期限。沿 task/mainline-bugfix／f57d0b8b57，保留设备相关未提交成果。按用户选择，等待 VIRTUAL-PRINTER-001 完成并释放 writer 后接回，由 mainline-repair-performance-20261113 单writer实施；本轮交付后转review并释放writer，不提交、推送、打包、生成、打印或操作用户窗口。
- 固定口径：检查受理（含排队）→严格修复／颜色处理→原子发布及凭证→CPU／GUI安装→GPU有效首帧及编辑可用；排除生成和下载。首次处理与凭证复用分开统计，每个现场样本5个独立首修；样本分组在优化前固定，文件缓存是否冷态及其他负载另记。
- 保护／基线：repair-performance-20261113 保存原算法源码、完整差异、冻结旧测试程序、两份真实原件及黄金分区身份、六组历史凭证；writer-handoff 另保存虚拟打印机最终33项成果。旧程序10轮均成功，复杂样本算法中位数88.142秒／172.844秒；期间有并行构建，不作为最终公平提速比或完整可用P95。未找到≤25万面现有生成模型，小型格式控制组不替代常规模型验收。
- 实施顺序：先构建原版有序输出／分段探针，随后分别启用颜色工作上下文（拓扑重试、最终一次几何平滑／导出）、严格检查的数据组织与无修改间隔的结果复用，再补请求到有效首帧诊断。保留原遍历、标签与安装顺序、特征边、几何安全限值、独立严格终检、原增强／CGAL后备；局部TBB arena最多4线程，不更改全局调度器或普通页面限制。
- 当前：颜色工作上下文、精确投影和局部四线程限制已启用；小型纹理控制曾发现浮点原始字节差异，增加平面近零距离的原遍历保护后，三类格式各5轮与原版完整有序输出一致，失败与黄金期望均保留。严格关联数据及无修改间隔的查询复用已接入，34项几何／取消回归通过；组合消费者113项通过、1项Windows符号链接环境跳过。两份真实原件组合优化单轮59.616／64.358秒，有序几何、颜色及分区摘要与冻结原版一致；这是CPU初步结果，不作公平提速比或完整可用验收。
- 五轮对照／计时：冻结原版与组合优化程序完成每样本5轮串行交替、独立副本首修，20／20通过且完整有序输出一致；无同期构建，文件缓存并非冷态。两份复杂模型算法中位数80.107→60.523秒（减少24.45%）、160.597→63.477秒（减少60.47%）；颜色平滑中位数28.610→7.525秒、124.350→30.456秒，严格修复36.569→34.533秒、24.988→21.631秒。证据geometry-candidate-paired-runs及paired-summary.json，均不含发布／GUI／GPU，不能据此标记完整可用目标通过。完整可用诊断已写回并随新DLL交付，检查受理时建立唯一观察时钟，完整GPU首帧与编辑解锁后才结束；离开、换资产及失败撤销旧观察者，不替代原呈现回调。维护规则已写入既有平台架构和映射，用户实窗计时仍待验。
- 后置回归：应用首轮Build20261113-202446-125通过；最终观察者终态清理补修后，CppTest20261113-203708-494共494项、493通过／1项Windows符号链接环境跳过，早期重合选择不重复累加。六组真实历史及两份现场模型的异步交接／已发布成果复用10／10通过，612项受保护文件无变化、零新增成果文件；均为CPU生产消费者，不代表GUI／GPU或首次发布全链路。旧运行树已完整备份，19,673项哈希核验通过。
- 固定入口交付：Run20261113-204743-749以NoLaunch完成catalogs、build、install、runtime-check及python-check五步，19,793项安装记录，未启动窗口。EXE 83c0b4966c3c／DLL 0977f0ce6188与固定构建逐SHA一致，原生身份e5762f51cffd；安装时源码acfa1866fffb与最终交付源码的差异仅为收尾文档，原生身份相同。同一桌面“Honor Forge 正式修复验证”快捷方式、运行配置及数据目录保持；29项原设备源码／资源哈希不变。最终完整差异、暂存状态、文件快照及身份见delivery-source.json，运行、测试、保护及限制见validation.json。映射130／3012／29、README与完整集成守卫通过，无预算或黄金期望放宽；文档worktree检查仅为advisory，不冒充PR声明验收。
- 验收／未结：已覆盖两份现场样本、六组历史及定向格式／破损／取消消费者，有效成果复用未新增修复与成果文件。10–20秒完整可用目标尚未达成／验收；当前最终复杂样本仍需约48.6／36.2秒算法处理，缺少代表性常规模型P95。完整GPU／主窗口、用户视觉及运行中取消／首次发布失败等未覆盖矩阵分别保留；用户承接同一入口实窗验收，不自动操作窗口。原几何差异、旧未验项与架构门禁不放宽。

# VIRTUAL-PRINTER-001：本地虚拟打印机与中控（2026-11-13）

- 授权／身份：用户批准完整方案及跨电脑独立安装，沿 task/mainline-bugfix／f57d0b8b57517195211169843c5c583963e15f08 开发，唯一 writer virtual-printer-01a1d427。此前 CI 收尾及旧验收矩阵保留；本任务不提交、推送或合入。
- 状态所有者：独立 Python 3.12/FastAPI 应用，由 VirtualPrinterSession 唯一持有硬件、文件、打印、温度、耗材、路径、历史与异常；浏览器、Moonraker/JSON-RPC 和服务端摄像头共享状态。中文四页中控、托盘、配置导入导出及模板已实现。默认 1 喷头4槽、256³mm、10×，支持1–8喷头、0–16槽和独立工具映射。
- 客户端范围：只在既有 Honor Forge/Moonraker 发现适配中添加当前用户运行声明、HTTP UUID验证与本机/mDNS去重；DeviceManager、Job、监控和耗材消费沿原链路。此补丁用于无局域网自动发现，独立程序可通过手动地址接入旧客户端。
- 自动验证：34项协议／仿真单测、4项真实独立进程HTTP/WebSocket、冻结EXE同4项网络测试、41项客户端回归及2项生产代理live测试／43断言通过，选择有重合不累加。覆盖约26MiB流式上传、中断请求、忙碌时仅上传、控制／通知／摄像头、端口冲突、重复启动及身份不匹配。原生live的耗材消费者依赖GUI单例，头部测试改为核对真实lane_data输入，实际GUI另证实4槽读取与解析；初次失败日志保留，未因测试环境问题更改生产耗材逻辑。
- 浏览器实测：中文文件上传、文件开始／停止、暂停恢复、四喷头模板和名称保存、独立喷头升温、归零／移动／工具切换／虚拟调平、离线时本机管理、摄像头故障恢复均已观察。最终总览截图 console-final-overview.jpg；旧截图和旧服务仍作历史证据，不冒充最终效果。
- 匹配主窗口：固定目录构建及Run五步通过，独立配置中导入公共20mm方块、原生切片，经既有打印流程自动发现、仅上传及上传并打印成功；实际监控显示动态摄像头／进度／温度。后续从已上传文件重启任务以独立验证主窗口暂停、继续、停止、断线和自动重连，后端回执与截图均留证；耗材映射交互本身未验，实体打印未执行。工程保存为 client-cube-validation.3mf，测试客户端和全部QA后台已正常退出。
- 安装与交付：0.1.0自包含PyInstaller程序、按用户NSIS安装EXE、便携ZIP、离线说明、33项来源清单／源码快照及SHA-256已交付 D:/TEST/packages/current。中文路径安装、运行中升级拦截、退出后的同版本覆盖升级、卸载保留配置／UUID／G-code／历史逐SHA通过；便携ZIP在仅System32/Windows的PATH下启动并复用保留数据。开机启动开关、同机局域网协议和mDNS广播通过，已恢复默认1喷头4槽／本机监听／不开机启动。新包核验后删除current上一版大EXE，旧来源和哈希元数据保留。
- 未验／下一步：保持review／环境验收阶段，干净Windows 10/11标准用户、第二台实体电脑独立安装与跨机局域网、托盘菜单实点和跨版本升级仍需实际环境；当前覆盖升级不能替代跨版本迁移，冻结运行不能替代干净系统。完整身份、验证和限制见 D:/TEST/artifacts/virtual-printer/evidence/validation.json；打包时源码快照与本次收尾文档分开登记，不重复编译业务二进制。

# MAINLINE-BUGFIX-001：PR #71 合入与 CI 补修（2026-11-13）

- 实际合入：用户在本轮排查期间直接合入 PR #71，GitHub 返回 362cfbed7499628fdb2f8318996954adeef89bf8，父提交为 e5a0b3ae09 和 7e4fe9fc31。本地 task/mainline-bugfix 已快进同步，源码树与原 PR head 相同；不重复执行 PR #71 合并。
- CI 根因与范围：原 1344 项离线测试仅退役历史测试失败，runner 使用 RUNNER~1 临时目录，而恢复器按既有安全路径契约返回规范化路径。仅修正测试期望为 model.resolve()，保留资产与禁止重新执行断言。build_all.yml 在 Nightly 冲突整合时遗漏 build_script_changes 定义但保留 needs；恢复官方查询作业，并把本地内部打包脚本及源码身份测试加入差异输入，保留失败时执行测试、hosted runner 和无 secrets 转发的行为。不修改任何产品业务实现。
- 验证：使用 Windows 真实 8.3 临时目录别名复现原失败，修复后 11 项智能生成测试通过；actionlint 1.7.12（官方包摘要核验）确认 build_all 与 team-integration-candidate 两份工作流无错误；完整集成守卫 errors=[]，本轮 diff 无空白错误。远端新的 AI 检查与主线检查分别记录，不把静态验证当作实际构建。
- 远端配置与未验：Team integration candidate 当前 disabled_manually，分支规则 API 返回无规则／保护接口404；本轮不启用工作流、不变更仓库设置，不伪造候选或非作者审批。原真实账号下载、GPU／动态闪屏、12:41退出崩溃、性能／DPI、跨平台和几何差异继续保留。
- 交付路径：沿当前分支提交必要 CI 补修，通过新的小范围 PR 记录其 base／head、检查和实际合并 SHA；此前用户的直接合入授权继续适用于问题收口，不直接 push 集成、不强推或改写历史。未重新编译、安装或启动软件，已验收的产品版本仍为 Honor Forge Studio 1.0.3。
- 负责／证据：mainline-pr71-merge-20261113，单 writer；D:/TEST/artifacts/mainline-bugfix/evidence/pr71-mainline-20261113。整体任务保持集成验证与旧矩阵待验，不以 PR 已合入标记全部功能验证完成。

# MAINLINE-BUGFIX-001：已验收版本提交与开放 PR（2026-11-13）

- 授权／验收：用户明确回复“已验收”，要求当前版本本地提交，对比远端最新主线列出新增与修复，更新并提交开放PR。验收承接本次模型库空白续修，不静默扩展到真实下载、GPU、动态闪屏、退出崩溃或其他未验矩阵；高级页拖动原用户验收继续有效。本轮不再修改业务代码，不操作用户窗口，不生成、付费、打包、部署、打印或合入团队主线。
- 基线／保护：沿task/mainline-bugfix，原HEAD072f52d5e898519a09e283d5d4fab6c36ed24827与待提交MERGE_HEAD93941dc34e8a534ce3966a5979fe1edac002cb68。pr-current-20261113保存1187项完整源码前像、原Git index与merge控制文件、完整暂存／未暂存差异、470项当前模型及网站8项摘要；原stash与此前失败证据保留。当前源码仍对应已交付library-empty-20261113的原生与网页资源，本轮仅更新验收和提交记录，不混入网站独立修改。
- 最新主线：fetch取得origin/codex/team/integration e5a0b3ae09；相对072f52d5e8新增6条历史，净源码树完全相同。先按正常merge收口固定Nightly和现有修复，再合入这些团队历史，保留双方祖先，不reset、重写或强推。本分支没有开放PR，PR #65已合并，因此新建指向codex/team/integration的中文开放PR；说明以最新base／最终head的实际差异为准，不能把主线已有的模型库、日志导出或YOYOClaw接入重复列为新增功能。
- 已有验证／待验：沿用源码匹配的原生704项格式、643项切片、工作台／生命周期／账号／库及历史副本证据；本轮模型库18项网页、58项集成契约、独立浏览器5项与NoLaunch五步记录已完成，用户本轮模型库验收单列。合并提交后重验固定来源祖先与预算门禁，补提交态架构／文档检查；CI绑定最新base／head后另列，不将本地或用户验收当作远端CI通过，仍需非作者评审和维护者受保护合入。
- Git交付：38ef1de32439f5efe593065b0f6ec534e6c9382f以普通双亲合并收口固定Nightly和当前修复；9e14590963287eed7c6ebe1bf90822f011121178合入最新团队主线e5a0b3ae092f47193adeb3b5c7cef90dad7594bf，无冲突、源码树不变。普通推送task/mainline-bugfix后已创建中文[开放PR #71](https://github.com/arsenaltj/OrcaSlicer/pull/71)，目标codex/team/integration，未设为Draft、未合入主线。相对该最新主线1187文件、111387行新增／63616行删除，包含官方257提交和本地成果；最终提交数／head由PR实时记录及本轮证据保存，交付记录追加不改变业务代码。
- 提交态验证：完整集成守卫通过，固定官方与候选祖先、四项原阈值预算均无错误；map125／3012／29与README通过。精确e5a0b3ae09／9e14590963的本地架构分析生成，5张图各9项布局检查通过，静态未解析关系仍明确披露，不冒充业务证明。中文PR文档声明首轮误列进度类设计文档及JSON凭证，校验失败已保留；仅列真实维护文档后通过，未削弱检查。首次普通push在部分克隆补取官方对象时过慢，取消自有Git进程后启用对象协商完成普通推送，无force或历史改写；未结束用户程序。
- 负责／证据：mainline-pr-submit-20261113，单writer；D:/TEST/artifacts/mainline-bugfix/evidence/pr-current-20261113/validation.json。已验收模型库本轮Git交付完成；下一步核对PR #71最新base／head候选CI与非作者评审，未验矩阵和退出崩溃继续保留。源码与原本地验证产物的基础SHA／快照分别登记，本轮不重新构建运行树、打包、部署或打印。

# MAINLINE-BUGFIX-001：生成绘制、模型库与检查交接五项补修（2026-11-13）

- 范围／身份：继续 task/mainline-bugfix；HEAD 072f52d5e898519a09e283d5d4fab6c36ed24827，MERGE_HEAD 93941dc34e8a534ce3966a5979fe1edac002cb68，原Nightly合并及全部未提交成果保留。唯一工作台、编辑会话、共用3D页和两种独立创作会话不变。本轮零生成，不自动提交、推送、打包、部署、打印或操作用户窗口。
- 保护：five-regressions-20261113 保存1181项源码字节、完整暂存／未暂存差异、Git index及merge控制文件；458项当前模型／元数据完整复制并逐SHA保护；网站8项独立修改不触碰。
- 根因／处理：两次严格修复与发布已经成功，第二次预览准备消费已移动的几何而报空。CPU子资源完整一次提交Ready，附加发布凭证不再重复准备；已发布成果重试先完整验证并复用，展示失败不重修。模型库独立init／nonce／文档ready后才发账号和业务；公共、本人、本地及活动分别保留成功来源。下载按队列受理设置busy并恢复所选详情／文件资格，终态解除；同版本同SHA复用。高级同版本已验证图片不反复pending。中央动画自己在双缓冲中绘背景及内容，普通进度不全页刷新或重复布局。
- 自动回归：CppTest20261113-111919-439共438项，437通过／1项Windows符号链接环境跳过；取消归还CPU输入后显式重试的原有断言恢复通过。进度文字按实际尺寸、详情按换行高度判断布局后，115104-661的117项（含GL几何）、115511-491的27项历史和115814-583的24项模型库全部通过，选择有交集，不累加。实际网页脚本16／16通过，匿名平台API 200、12项公共模型；不能据此认定WebView显示或真实下载通过。
- 真实副本：两份当前现场模型分别通过typed异步CPU交接、已发布成果的普通／共享顶点恢复、重复完成和展示缓存缺失保护，均未调用修复。六组旧历史／显式改色／重启恢复及此前两份失败模型的异步交接通过；六组历史保护文件无变化、无新增模型。补充探针曾因nowide::getenv临时缓冲被下一次读取覆盖而误选输入，保留失败记录，修正为先持有字符串／路径后复验通过；未因此改动生产凭证规则。
- 耗时／待验：同机独立副本首次算法分别88.430／175.062秒，严格修复44.155／29.413秒、颜色平滑30.772／138.900秒，发布、GUI和GPU未包含。已发布成果CPU恢复普通／共享路径分别8.140／8.224秒和8.941／8.962秒，不是首次算法提速；算法目标仍待另定，不减弱检测、颜色或几何条件。修正账号探针后只读确认现有access已过期，未刷新／改写登录，真实免费模型下载仍未验。真实WebView、GUI安装／GPU首帧、动态闪屏录像及用户视觉尚待验，原几何差异、非Windows／设备／性能及其他未验项保留。固定Nightly预算通过记录沿用，完整守卫仍有未提交merge的两项祖先失败，不标可合入。
- 构建／交付：Build20261113-120359-726完成；Run20261113-120837-906以NoLaunch完成五步校验，19793项安装文件与资源核验，EXE83c0b4966c3c／DLL88a2c88ba34f与构建一致，原生身份82a6c51e2d22。运行更新时无用户实例占用；同一桌面“Honor Forge 正式修复验证”快捷方式仍指向固定run与data，未启动窗口。最终维护文档与构建时源码身份分开记录，原生身份必须一致；不因文档变化重复编译。
- 最终保护／门禁：458项原模型及元数据、网站8项文件SHA全部不变，零未解冲突；当前测试副本仅4份library-summary-cache-v1.json变更，无新增模型，六组旧历史副本154项仍不变。map125／2977／29、README及文档同步声明通过。本轮30项实现差异的空白检查通过；相对HEAD的完整差异仍有34处继承的空白提示，涉及11文件，已逐字节核对与实施前一致，不改写第三方补丁或原成果。完整集成守卫仍仅两项未提交merge祖先错误；不放宽检查、不标记主线可合入。
- 用户实窗回归补修：用户反馈点击模型库卡死，保留PID43352及sidecar。三次只读主线程上下文／符号候选采样均出现AssetsWorkspace::flush_messages、LibraryWorkspaceService::visible、set_presented、wxWebView::RunScript及wxYield；当前执行点持续在事件／idle派发。wx源码证实同步RunScript内部循环wxYield等待脚本，WebView2另明确禁止在事件回调使用。页面在Show／Freeze中直接同步发送inactive，使导航无法返回；初始化也存在相同调用。两处改用既有WebView::RunScript非阻塞适配，nonce／代次及失败重试保留。新增无同步脚本等待的架构回归已先红，58项集成契约测试通过；上一轮协议测试不能覆盖该原生等待。证据library-hang-20261113保存完整1187项前像、458项当前资产摘要、原日志及三次符号采样，不保存原始栈内存。
- 卡死补修交付：Build20261113-124233-788与Run20261113-124432-084五步通过，19793项安装文件核验，EXE83c0b4966c3c／DLL7bd46625c508与构建一致，原生b79304774fcd。原PID43352于12:41退出，后续已发现对应崩溃日志并保留；更新前无运行占用，同一桌面入口已NoLaunch更新，未启动或操作窗口。458项当前资产无变化／无新增；旧运行EXE／DLL和完整安装身份已备份。本轮只变5文件，map／README／文档及本轮diff通过，集成守卫仍仅未提交merge的两项祖先错误。新版点击模型库、切出／返回的实窗复验及此前下载／GPU／闪屏／性能矩阵仍待用户反馈，不因静态架构回归或编译通过标记验收完成；身份与证据见library-hang-20261113/validation.json。
- 空白列表续修（2026-11-13）：用户截图分类可见、卡片与空态均缺失。独立headless Edge确认 FrameUpdates 以对象方法调用裸 requestAnimationFrame 抛出 Illegal invocation，pending 留为 true；原始脚本完整DOM复现分类可见、12项真实公共目录和本地列表全部不绘制。改为闭包调用 window.requestAnimationFrame；投递异常释放 pending、保留 dirty 及异常诊断。现有测试补浏览器接收者和投递失败恢复，先红4项后18项全部通过；真实浏览器5项（首次空态、12项公共目录、旧身份隔离、本地列表、返回公共页）通过，截图以1440×860记录，未执行账号登录、下载或用户主窗口操作。完整1187项源码前像、458项当前模型摘要、网站8项保护及原日志见library-empty-20261113；固定构建与同一入口更新见下方交付记录。新发现旧实例12:41退出时有ACCESS_VIOLATION日志，保留证据并列未结，不能沿用此前“正常退出”的结论。
- 空白续修交付：Build20261113-130802-817成功；确认原PID29084及sidecar均退出、运行目录零占用后，Run20261113-130910-830以NoLaunch更新同一桌面入口，五步通过、19793项安装文件核验，原生c49be5b4b27d。EXE83c0b4966c3c／DLL7bd46625c508与构建一致，网页资源按实际SHA匹配源码。58项集成契约、map／README／文档及本轮diff检查通过，完整集成守卫仍仅未提交merge两项祖先错误；未启动或操作用户窗口，未提交推送。
- 负责／证据：mainline-library-empty-20261113，单writer；D:/TEST/artifacts/mainline-bugfix/evidence/library-empty-20261113/validation.json，承接five-regressions-20261113/validation.json及library-hang-20261113/validation.json。真实WebView、登录后下载、完整GPU呈现、动态闪屏及退出崩溃继续待验，不以独立浏览器结果替代；下一步由用户手动重开同一入口复验。

## 此前：固定 Nightly 兼容合并与主线准入（2026-11-13）

- 范围／身份：沿 task/mainline-bugfix，实施基线 072f52d5e898519a09e283d5d4fab6c36ed24827 加原137项修改；固定官方 93941dc34e8a534ce3966a5979fe1edac002cb68（2.6.0-dev），移动 Nightly 标签仅作来源观察。产品保留 Honor Forge Studio 1.0.3。PR #65已合并，后续候选使用新PR；本轮不自动提交、推送、创建PR或合入团队主线，不打包部署、生成、打印或操作用户窗口。
- P0：完整差异、暂存状态、文件字节ZIP／SHA、373项资产及运行产物身份保存在 upstream-nightly-20261113；原stash及失败证据保留。团队远端核对仍为072f52d5e8，固定官方对象已取得。用户PID12332及运行树保留。
- P1职责整改及升级前验证：关闭准入／异步排空由 WindowCloseController 持有，MainFrame仅装配确认与原生关闭端口；SidebarWorkflowView持有原生导入进度控件，Sidebar保留原调用API；保存诊断复用轻量计时器，删除已禁用的旧纹理实现。旧Beta基线下四项热点预算全部通过，阈值未变；固定build原生消费者编译及248项定向回归通过，48项独立生命周期（与248项重合，不累加）、53项离线契约通过；证据CppTest20261113-004729-691。源码身份c7a827c15389，尚不代表Nightly升级验收。
- 兼容契约：唯一工作台、编辑会话及共用3D页；智能／高级会话独立；中文进度、历史／模型库入口、强凭证零重复修复、最终预览对象交接、实时导入资格、默认平台URL及覆盖优先级保持。高级模式拖动卡顿由用户明确验收通过，升级后防回归；旧DPI／GPU／性能／几何差异及其他未验项继续单列。
- P2：固定Nightly合并完成冲突处理并保持未提交，35项冲突选择及109交叉文件清单保存；P1 stash已恢复且继续保留，不重复merge。版本兼容2.6.0-dev与产品1.0.3分离，唯一工作台、最终预览交接及去切片实时资格继续保留。
- P3：v5固定提交型来源／候选凭证、完整SHA抓取与消费者同步；56项契约回归、11项来源抓取和14项产物契约通过，HTML14项通过。新旧两份热点测量独立留证，新Nightly预算通过；合并后的旧Beta测量含官方新增行，不能当P1退化或隐藏旧记录。强制升级与通知补齐统一策略；普通CI移除一处上游新增secrets继承，不放宽门禁。涂绘修改器已追加AI接缝排除及层证明身份适配，C++回归待执行。
- 依赖／后续：独立前缀已安装OpenSSL3.5.9、curl8.23.0-DEV、Expat2.10.0及固定wx3.3.2；实际链接及版本探针已由下述最终构建核验，运行树由后续NoLaunch交付核验，配方版本不代替实际结论。实施期间保留用户PID12332，正常关闭后才更新同一入口。自动测试、主窗口与用户视觉分别记录；未提交合并尚有两项Git祖先守卫失败，不弱化检查或制造提交补资格。
- 交叉复核／首轮构建：20261113-015708-534首次应用编译失败，缺失ImGui输入对象和Moonraker同步辅助方法重复声明均已补修；完整失败日志保留。进一步补回官方OBJ原生UV、GL场景缓存／ImGui分层和逐画布工具栏、盘面显隐／IMEX图标及G-code预览状态；保留本地主题、每实例XYZ和首帧捕获。原生修复在私有staging调用官方ModelVolume::repair，覆盖闭合网格方向／拓扑，保留exact-seam、取消／失败不发布；无修改不替换原对象，涂绘修改器宿主不走旧碎片拆分。新增OBJ高层入口与no-op模型身份回归，尚待执行，不代表GUI验证通过。
- 依赖实测：固定前缀静态链接探针报告curl8.23.0-DEV／OpenSSL3.5.9／Expat2.10.0，平台health请求200、证书校验结果0，peer／host／native CA开启。uv原下载TLS失败完整留证，以Windows系统证书校验取得同归档并核对官方SHA后配置成功；不关闭TLS或以配方值代替最终应用链接证据。高级离线92项和YOYOClaw随包依赖34项通过，开发Python缺cryptography首轮失败保留。
- 原生测试复核：20261113-025630-864首轮libslic3r测试构建暴露分片helper缺失，失败保留。对交叉修改的24个测试文件625个官方命名用例逐项核对，补回13个遗漏用例及helper（Model、涂色流、线程调度／面顺序、发布3MF混合槽位）；原本地断言保留。余下4项不是遗漏：3项官方按喷嘴补齐材料语义按用户明确的空闲喷嘴契约保留本地扩展矩阵，1项设备发现测试已扩展代理与所有者组合，原Moonraker场景仍在。映射及原官方源码可追溯至upstream-test-equivalences.json／固定SHA；不把名称审计当作测试通过。原生设备下拉框补用官方地址消歧helper，本地重设计显示规则保留。
- 首轮执行／兼容补修：OBJ18项通过；格式／配置695项中693通过、2失败，完整结果保留。其一是本地旧孤立顶点断言与官方b3f8d0af15副本压缩语义冲突，改为验证转换副本面数／体积及原件不变，开放网格拒绝断言保留。另一项是第四个按工具补齐材料的旧预期，与显式空闲喷嘴契约冲突；扩展为2／4个显式项目材料，覆盖空槽同步。复核同步分支发现新空槽仍会创建通用耗材，已改为只保留现有项目材料或实际加载槽位，映射数组按真实结果对齐。需重跑相关原生回归，不能用修改预期代替该消费者修复。
- 后续兼容补修：自动映射按原调用输入与引擎实际缓存分离，保留官方不变输入与本地恢复不同映射两侧断言，新增喷头库存变化回归；52项MultiFilament与542项原生切片通过。25个交叉测试文件644个官方命名用例无未映射遗漏，5项已说明语义差异完整留证。Help命令按产品更新策略双向断言，涂绘修改器证明夹具采用标准动态配置工厂，未删除原约束。
- 消费者失败与修正：attempt9的1272项中6失败、1环境跳过保留。Moonraker恢复官方端口地址及安全3MF提取，显式切片路径优先且缺失拒绝，合并官方命名安全与本地任务名优先级；通用RawGcode约束不变。预设选择恢复与工程载入共用实际材料归一化，保留多色／映射／混色／清洗数据及空闲喷嘴。69项设备耗材、724项跨套件预设配置、1275项工作台等消费者／1符号链接环境跳过，以及48项生命周期回归通过；这些选择存在交集，不累加。189项插件补充初轮182通过／7跳过，5项NumPy跳过经仅对子进程启用现有CPython3.12／NumPy2.5.3环境的20项绑定回归全部通过，其余2项为Windows符号链接限制；未修改随包运行时或用户环境。
- 真实副本与当前准入：六组真实历史副本恢复严格凭证、154项副本无变化且零新增成果；两份曾失败GLB经生产CPU→GUI数据交接取得最终几何／文件证明，副本不变，不代表GPU或主窗口已验收。四项预算按原阈值通过，map124／2976／29及README检查通过；完整守卫仅剩未提交merge导致的两项Git祖先失败，不能标记可合入。最终原生消费者／应用构建及实际链接核验已完成；运行树更新、升级后GUI／P95／DPI／20轮及非WindowsCI、非作者评审仍待完成。团队远端再次核对仍为072f52d5e8。
- 最终构建与待交付：attempt12以最新原生库重链接，704项格式／配置与643项原生切片全部通过（与上述选择重合）；Build20261113-044912-071成功，源码614171deccac／原生ecaf01bd017f。EXE／DLL、实际静态链接路径及库SHA留证built-artifacts.json，无旧Beta前缀；同库探针实测curl8.23.0-DEV／OpenSSL3.5.9／Expat2.10.0，官方vendored miniz3.1.2的API版本宏11.3.2分别记录。产品Win32版本1.0.3.0，默认平台URL已进入DLL。维护文档声明、map／README及diff检查通过；声明初次Git路径大小写错误已纠正，失败保留。373项原资产及网站8项修改／HEAD再次复核均不变。该次构建收口时旧运行树由PID12332／sidecar33056占用，正常关闭请求与阻塞证据保留；后续备份及NoLaunch交付结果见下条，不自动启动。升级后主窗口、真实账号／网络设备、GPU、P95及其他未验项保持待验，不标记主线可合入。
- 交付收口：最终完整差异、暂存／未暂存状态、删除和未跟踪文件及SHA另存final-source-snapshot，保留merge索引与原stash，不将源码快照冒充提交。validation.json分别记录构建、自动回归、运行目录更新和未验资格；消费者1项及插件补充2项Windows符号链接场景共3项环境限制，NumPy补验通过另列，重合选择不累加。旧运行树仍被用户实例占用时仅交付构建及证据；用户正常关闭后备份匹配旧运行树、NoLaunch更新与五步校验，禁止将仍运行的旧版报告为新版。
- 运行交付（用户正常关闭后）：复核PID12332及sidecar33056均已退出，旧运行树19680文件／624288390字节与25份匹配元数据已完整备份，ZIP逐文件SHA及CRC通过，未复制数据目录。Run20261113-073730-344以NoLaunch完成catalogs、build、install、runtime-check及python-check五步；19793项安装清单／资源与源码一致，EXE／DLL仍为83c0b4966c3c／a5498ea6e324且与构建一致，产品1.0.3.0。22份翻译目录由新官方源码生成，原生身份由ecaf01bd017f变为58d28ecc5b06，逐项差异仅为这些.mo；没有改变原生代码。旧安装清单中20项已废弃文件在核对原SHA及目标路径后移入备份，无递归删除。原桌面快捷方式、配置和数据目录保持；未自动启动或操作用户窗口。完整身份、回滚材料、五步结果及未验资格收于validation.json／runtime-delivery.json，升级后GUI、GPU、性能及主线准入仍待验。
- 负责／证据：mainline-bugfix-nightly-20261113，单writer；D:/TEST/artifacts/mainline-bugfix/evidence/upstream-nightly-20261113。合并保持未提交，原stash、失败、网站8项修改与373项原资产继续保护。

# MAINLINE-BUGFIX-001：同步主线、去切片受理及安装默认账号配置（2026-11-12）

- 授权／基线：沿 task/mainline-bugfix／PR #65，125项原未提交文件、完整差异和SHA已保存至 sync-mainline-20261112；stash 34f278403402233963ef0dd6493c1fc07ba82e7b 保留。已从 b7094b67f1 快进到本次 fetch 的 origin/codex/team/integration 072f52d5e898519a09e283d5d4fab6c36ed24827，32项冲突按行为解决、无未合并项，新增功能仍未提交。
- 合并选择：保留应用级 Role::WorkbenchAssets 唯一实例、独立智能／高级创作会话、共用3D页、生命周期／刷新调度、最终预览成果交接与强凭证校验。合入主线 YOYOClaw 模型目录、队列／失败恢复、多回执及版本1.0.3；四图观察改用 AdvancedModelTaskFlow／Monitor，旧单图只承载创作，WorkbenchModelContext为纯值契约。受理身份先登记Session再通知Shell；组缓存、图片及manifest强校验走有界后台任务，不重新创建工作台或导入链。
- 去切片根因／修复：异步耗材匹配先触发导入回调、后发布解除忙碌状态，使Shell缓存actions.can_import仍为false而静默拒绝。完成时先发布解除忙碌，再核对模型／会话／几何／编辑代次；Shell及异步宿主受理重读当前唯一工作台快照，保留取消、候选、文件摘要、凭证及原生导入保护，成功仍进入切片设置。
- 安装默认配置：HonorSession内置 https://api.cutelion.top；显式环境变量、profile与应用配置优先级保留，无效覆盖仍报错。不复制账号、令牌或开发机私人配置；维护说明同步release/README及平台架构。本轮不实际打包。
- 自动验证：最终CppTest20261112-231407-494为915通过／1项Windows符号链接环境跳过／零失败，覆盖真实TaskRunner完成→当前快照导入受理／取消／资产与摘要变化／新请求失效、高级受理与恢复、跨创作来源、默认地址及原工作台消费者；独立UiLifecycle20261112-231331-369为46／46通过，与整组选择重合，不重复累加。高级离线92／92、YOYOClaw34／34及HTML14／14通过，未调用供应商。首轮220342完整编译成功但旧测试要求暴露英文解析错误，914通过／1失败／1跳过；按既有中文契约同步断言后复验，不改生产错误呈现。此前三次编译失败／中断、测试前像及开发Python缺cryptography的两项错误均保留，不记为通过。
- 真实副本：六组历史CPU回放全部恢复强凭证，原件选中对应修复成果，显式旧版本与改色保持所选版本；154项副本无变化、无新增模型。两份此前失败模型经生产typed prepare／TaskRunner交回最终冻结几何、文件凭证及959660／995066面，副本不变。两组均不代表主窗口安装、GPU上传或首帧已通过，未调用修复执行器或生成服务。
- 构建／交付：固定目录Build20261112-231839-727成功；原PID26680及sidecar已退出，重新核对无占用后Run20261112-232047-847以NoLaunch完成五步校验。同一桌面入口、配置及数据目录保持，EXE／DLL与构建SHA一致；消费者、Build与Run源码身份38b6a37581d4／原生0a691e6f0231一致，内置默认URL已核对进入DLL。交付后仅补维护文档，完整最终身份及差异单列validation.json；未自动启动或操作用户窗口，本轮未打包安装。
- 保护／未验：125项原修改、完整前像和stash保留，无未合并项、暂存区干净；本轮373项原资产无变更或新增，前轮已有4项元数据差异继续单列。map124／2972／29、README、文档声明和diff检查通过，架构仍仅MainFrame.cpp／hpp、Plater.cpp／hpp四项既有预算，不放宽门禁。实窗去切片、工作台安装／GPU首帧、高级页拖动P95、20轮／录像／DPI及旧矩阵仍由用户验收；几何差异、网站未部署接口继续保留。零新增生成，不提交、推送、打包、部署或打印。
- 证据：D:/TEST/artifacts/mainline-bugfix/evidence/sync-mainline-20261112，包含原文件ZIP、完整diff、冲突决策、stash身份及后续测试／产物记录。

# MAINLINE-BUGFIX-001：工作台打开与高级页拖动回归补修（2026-11-12）

- 授权／边界：用户批准本轮实施，继续task/mainline-bugfix／PR #65及HEAD b7094b67f1，完整保留此前121项修改。唯一工作台及共用3D页、智能／高级生成会话、UX和持久化保持；生成预算零，不自动提交推送、打包部署或操作用户窗口。
- 基线：workbench-drag-regression-20261112保存before.patch、121项文件ZIP／摘要、source-before及373项资产摘要；用户PID39948保留，固定build的CMake归属和只读依赖已核对。
- 工作台修复：prepare_history_preview会重选并替换预览shared_ptr，旧完成闭包捕获初始空对象导致CPU准备成功后GUI安装失败。现通过ModelPreviewLoadResult返回最终对象及错误，严格凭证和文件租约不变；取消／过期请求仍隔离，保持旧场景和原回滚／首帧门控。失败日志区分读取、冻结几何、验证、安装与呈现，原笼统呈现错误不再覆盖模型加载原因。
- 高级页补修：纯平移移除WM_ENTERSIZEMOVE递归截图；恢复事务一次采集，标题栏／系统命令去重。高级通知改用既有合并调度，文字与显隐差分，实际几何变化才布局；四图／上传图／历史图后台解码缩放，按资源版本、尺寸和DPI接受结果，保留旧完整位图并暂停隐藏展示。移动诊断聚合消息耗时，沿既有开关记录图片、布局及截图耗时。
- 自动验证／复核：CppTest20261112-192452-216首轮607通过／1环境跳过；收口自身启用状态判断、位图安装失败保留旧图及阶段／历史栏显隐统一提交后，最终CppTest20261112-200953-270仍为607通过／1项Windows符号链接环境跳过／零失败。独立UiLifecycle26项344断言通过，与CTest重合，不重复累加。回归包含真实TaskRunner到GUI数据回调的最终对象／修复重选／回滚／取消／过期和离屏位图缓存；上一轮1091项不替代本轮，也不以数据回调测试声称实际GUI安装／GPU与完整揭示已通过。
- 真实副本：两份本次失败GLB及元数据副本经生产typed prepare和TaskRunner成功交回冻结几何、实际摘要及文件租约，分别959660／995066面；副本字节不变。另六组既有真实历史CPU回放全部恢复有效检查凭证，原件正确选中修复成果、显式改色／旧版本保持原选择；154项副本无变化、无新增模型成果，未调用修复执行器或供应商。373项原保护资产SHA全不变。
- 构建／运行：Build20261112-201513-100成功；核对原运行目录已无占用后，Run20261112-201750-469以NoLaunch完成五步校验，同一桌面入口及配置路径保留，EXE／DLL与构建SHA一致。消费者、应用和运行收据均绑定源码1231e4105638／原生9c6a4b698c7a；交付后仅补维护文档，不改变编译与测试输入。125项修改保持本地未提交，本轮23项差异、原121项完整快照、产物及检查结果保存于workbench-drag-regression-20261112/validation.json；未启动或操作用户窗口。
- 未结／下一步：实际主窗口的GUI安装、GPU上传、有效首帧及整体揭示，两模式20轮、移动录像及P95仍需用户验收，暂未测卡顿占比。高级空态／四图／历史栏两态／已有任务更新时纯平移的截图、布局和重采样零增量仍是实窗目标，不将未测值填为零。map122／2965／29、README及文档检查通过，架构门禁仍仅原四项预算；几何差异、网站接口未部署及旧未验矩阵保留。任务保持review／user_validation，不宣称整体性能验收完成。负责：codex-workbench-drag-20261112，单writer。

---

此前架构迁移交付记录（不替代本轮补修验收）：

# MAINLINE-BUGFIX-001：页面生命周期、后台任务与刷新架构（2026-11-12）

- 授权／边界：用户批准P0–P5渐进实施，沿用task/mainline-bugfix／PR #65及全部50项原未提交成果；工作台和共用3D页唯一，智能／高级生成会话独立。其他UX、文案、业务、持久化及外部API不变，新增生成预算零，不自动提交、推送、打包、部署或启动窗口。
- P0：基线位于D:/TEST/artifacts/mainline-bugfix/evidence/ui-lifecycle-refresh-20261112，保存before.patch、原50项文件字节及摘要、372项模型／伴随文件摘要、EXE／DLL身份。HEAD b7094b67f1保留。固定构建目录源码归属与运行占用已核对。
- P1/P2进行中：页面协调器唯一持有路由、模式及过渡；增加保留页面适配器、挂载租约、任务身份、主线程入口和脏标记调度器。工作台、Shell、智能历史栏与窗口恢复统一提交，普通刷新异步，恢复／首帧才使用呈现屏障。
- P3/P4进行中：可见预览、图片缓存、凭证与最终摘要验证移到有界后台执行适配；CPU属性在后台准备。账号及HTML消息先接入合并，日志导出不再在GUI等待future或Yield。既有执行器继续保留；退出、GPU批次和跨页生命周期仍在审查，不把已接基础当作全部完成。
- 消费者补修：取消令牌在闭包建立前统一创建，旧线程排空即使stop也执行；隐藏surface保留dirty且不排空回调。模型库生产／消费双侧限流；美颜配色核验、保存绑定读取及完整SHA移到TaskRunner，原生发布的后台凭证到GUI安装持有短期只读租约。普通完成和历史切换不再同步join，取消人像处理保留原事务回调及忙碌保护。Shell隐藏结果页通知不能刷新当前工作台。
- 构建检查点：20261112-125918-636消费者构建主动中止以补修取消／队列；20261112-132924-808发现日志导出局部类型初始化的MSVC错误。20261112-135320-035继续发现旧配色控件重复退出调用及历史预览lambda const不匹配，已补修；三次均未执行消费者测试，不记为通过。固定缓存及完整日志保留，按最终源码增量复验。
- 验证状态：UiLifecycle补修后17/17、HTML14/14及本地文档同步声明已通过；新增退出hook前停止受理回归需复验。GUI消费者仍待本轮构建，前轮297项不替代本轮。实窗、性能和用户视觉单列。既有四项预算、几何差异、网站接口未部署和旧未验矩阵保留。
- 源码复核：移除三个递归同步补绘助手；异步模型入口不再走主线程完整哈希缓存命中。切片页工具改用TaskRunner交接，去切片前的严格文件／外观／原生凭证准备移到后台。美颜主要撤销／重做、放弃及点击对比采用后台校验与预览准备，成功安装后才移动历史或清理候选；按住对比、内部异常回滚、耗材适配／逐面重匹配及旧兼容导入已按异步准备／原子提交接入；回滚失败保留候选和时间线，配置过期清除自动进入意图。P3/P5仍需最终消费者、实机和退出矩阵验收，不能只按源码完成判定。
- 负责／下一步：codex-ui-lifecycle-20261112单writer。P1/P2增量编译与定向回归后继续P3–P5；更新既有架构、工程导航、ADR、review-map和短状态，不建立平行进度台账。
- 续接补修：消费者20261112-145233-907编译成功，896通过／1失败／1环境跳过；失败是Windows缺失伴随文件的ENOENT误拒，已修正，原失败收据保留。UiLifecycle专用二进制21/21（256断言）通过；单独构建该套件后按共享标签执行命中过旧消费者，其失败单列，不能替代最终重建验证。新增满队列受理原子性、shutdown末次事务finalizer和最新快照回归；裁切草稿摘要／缓存读写移到后台，取消／预览失败成功恢复后才清理。模型加载的手工颜色与法线在后台冻结，额外法线计入384MiB预算并参与首帧上传门控。待按最终源码复验消费者与真实历史，实窗／P95仍未验；该检查点早于最终异常回滚及兼容导入补修，不作为最终结果。

- 最终补修检查点：20261112-153704-584 GUI库编译成功，新增几何测试误用了不存在的Vec3i导致测试目标编译失败，未执行消费者回归；已改用Vec3i32。17份最终补丁按前像SHA备份后应用，涵盖异常回滚、耗材匹配、兼容异步导入、取消交接背压及真实隐藏控件租约回归。首次基础回归发现旧测试未消费取消回调及wxAppConsole初始化不支持控件，保留失败日志后修正测试条件，不放宽背压；专用UiLifecycle现为23/23、297断言通过。最终GUI消费者仍待重建。
- 续接验证与原生页面收敛：CppTest20261112-162004-518原生编译及906项消费者回归结束，905通过／1项Windows符号链接环境跳过。随后源码复核发现原生切片仍直接更新隐藏控件，已拆为最新展示快照＋同一Shell dirty提交；阶段／终态即时、同阶段100ms，排队后离开与最小化保留快照，原生完成在隐藏时同样解除低优先任务暂停。检查／配色持有原生不可变网格引用，避免GUI完整复制。无等价Windows读锁的平台保留最终摘要复核，大小／时间不能代替内容凭证；补充跨平台篡改及隐藏原生页面回归，待本次最终源码重建。原生配色最终几何校验、跨平台优化及实机P95单列待验，不放宽校验、预算或性能口径。

- 最终编译补修：20261112-165004-084发现Shell监听的既有原生完成事件缺少共享声明，编译失败且未运行消费者测试，日志保留。新增NativeSlicingEvents内部声明供Plater定义方和展示适配器共同引用，完成／取消／错误仍由Plater原处理器负责；延后一轮读取最终运行状态，不用请求受理替代完成。UiLifecycle24项／311断言已通过，本次消费者按补修源码重新编译。

- 消费者复验补修：20261112-171851-767 GUI库和测试EXE编译链接通过，1092项中1090通过、1项Windows符号链接环境跳过、1项配色子面断言失败。该SDK生产实现及测试原均与HEAD一致：测试只登记来源颜色，未设置实际双槽filament_colour，与场景按当前配置色板输出的契约不符。补齐真实双槽配置并保留四个绿色子面及原网格不变断言，增加paletteCount核验，不改变生产颜色解释。高级状态回调统一由post_gui交接后再验证窗口及任务身份；内部原生完成事件头移至既有展示源清单登记，收敛新增CMake预算，不调整门禁。失败收据与修改前摘要保留，最终源码继续增量复验。

- 最终自动验证／交付准备：CppTest20261112-173759-825原生编译链接通过，1092项中1091通过／1项Windows符号链接环境跳过／零失败；独立UiLifecycle24项311断言、HTML14项通过，结果不重复累加。Build20261112-174408-164已生成最终EXE／DLL，构建与消费者源码身份同为2af095788a1b，原生身份312cc3d969af。六组真实历史副本全部通过：原始task／job选中对应修复成果、显式旧修复／改色保持原版本、重启后恢复及最新成果均恢复有效凭证；154项副本文件无变化、无新增模型成果，未运行GUI或供应商。原372项保护文件无模型二进制变化，3项元数据差异单列保留。map120／2963／29、README、文档声明及diff检查通过，架构门禁恢复为原四项预算，无新增类别；既有CRT链接告警保留。P1–P4迁移及P5源码／文档收口已具备用户验证条件，实窗、P95、逐帧、DPI与退出资源矩阵未完成，P0–P5整体验收不标完成。保留用户PID46972及sidecar，待正常关闭后NoLaunch更新原验证入口；完整证据及源码／产物身份收录同目录validation.json。

- 运行交付：用户确认正常关闭后，已核对PID46972及其sidecar均退出；Run20261112-175034-092以NoLaunch完成五步校验，同一桌面“Honor Forge 正式修复验证”入口保持原目标及配置目录。运行源码身份4ac3549dd665，原生身份312cc3d969af；EXE／DLL与构建哈希一致，121项未提交文件及最终diff／摘要完整归档。交付后只有维护文档补记，原生及测试输入不变；不自动启动窗口。用户实窗与性能／资源验收继续单列，任务保持review／user_validation，不提交、推送或标记P0–P5整体验收完成。

# MAINLINE-BUGFIX-001：高级3D受理跳转与中文进度（2026-11-12）

- 授权／范围：用户已明确实施，沿 task/mainline-bugfix／PR #65、b7094b67f1 及40项既有未提交成果继续。整个应用仅一个3D进度／结果页、一个工作台；智能／高级生成会话独立。保留拉手修复，不改其他UX／布局，不新增API或持久化字段。本轮新增生成预算为零。
- 根因／修复：原受理回调先按收据通知、后异步核对登记group，Workspace按旧job拒绝通知且无补发；完整组同步还等待图片缓存。现在先核验Job-v2任务ID、确认计划／收据、creation kind及group身份，再将任务投影登记到现有Session，随后发group／job／epoch／请求代次事件。图片资源仍异步同步；同组核对不重新open，不清四图选择或当前草稿；缓存旧任务／旧时间戳不能回写新投影。
- 路由／所有权：Workspace只转交用户意图、受理事件及只读任务投影；Shell唯一持有前台导航意图和导航代次，匹配任务投影就绪即进入现有3D页，不等待模型生成、下载或检查。临时过渡／最小化结束后沿页面呈现队列重核，成功提交路由才消费；离开、切模式、换组及关闭撤销资格。后台完成不抢页，完成后仍由用户点击进入唯一工作台。
- 中文呈现：共用ModelGenerationStatusText按真实state／phase及结构化错误码生成受理、排队、建模、纹理、格式转换、文件处理、预览、停止／恢复和终态中文。高级模式不套用智能人像准备说明，生成完成不称检查通过；未知阶段／英文服务消息中文兜底，技术名称、任务ID及错误码保留，原始诊断沿已有日志取证。
- 验证状态：生产Session／任务响应解析／路由意图和中文呈现定向回归覆盖受理与组更新两种顺序、旧job、重复通知、缓存延迟、同组保留、恢复旧快照、临时过渡、离开／过期与中文兜底。首轮281／281通过；停止阶段及仅高级3D同组核对补修后的CppTest20261112-104201-088为297／297通过、无跳过，覆盖智能生成、拉手、历史、凭证与保存消费者，两轮不累加。固定目录增量构建及运行树更新继续执行，主窗口验证尚未进行。
- 运行交付：Run20261112-104931-427五步通过，固定run及同一桌面入口已更新，未自动启动；源码身份9f8def139f24、原生身份0f57f8a6a8d8，44项代码／测试与测试构建及运行收据一致，EXE／DLL与构建哈希一致。原160项模型图片在主窗口验证前全部不变。
- 主窗口／验收：用户手动启动PID41304，已观察智能初始页、切换高级、打开已有高级套图及其模型，工作台恢复检查通过，没有修复进度弹窗。已有模型“查看3D模型”沿历史规则直达工作台，不能代替新受理进入共用3D进度／结果页的实窗证据。用户随后明确自行验证，已停止全部自动窗口输入并保留窗口；首次受理跳转、结果页中文、20轮模式切换及拉手展开／收起／最小化矩阵均未完成实窗验收，不以自动回归或此前Tab验证代替。
- 证据／交付：原40项完整差异、文件ZIP及摘要和本轮24项差异、最终源码／产物身份、自动结果及4组GUI截图在 D:/TEST/artifacts/mainline-bugfix/evidence/advanced-model-route-20261112。全新付费受理的实窗验证单列待验，本轮新增生成为零；自动、真实窗口和用户视觉分开记录。原四项预算、几何差异、网站未部署和旧未验项继续保留，不放宽门禁；不提交、推送、合入、打包、部署或打印。

# MAINLINE-BUGFIX-001：智能模式历史栏拉手恢复（2026-11-12，前序保留）

- 授权／范围：沿 task/mainline-bugfix／PR #65 及36项既有未提交成果，实施已确认的共享历史栏归属、重复挂载及局部刷新修复；不新增工作台、历史栏、定时刷新、外部接口或历史字段，不改变其他UX及生成／编辑／保存行为。
- 原因／实施：工作台取回历史栏后，返回高级再切智能仅显隐页面，遗漏重新挂载；Shell模式切换与正常导航在最终布局前共用归属同步。相同宿主重复挂载恢复显隐、尺寸及绘制，不重复加入布局，不抢占导入临时宿主；折叠偏好保持独立。智能页在布局完成后合并一次原生侧栏补绘，执行时复核页面、模式、过渡、导入及最小化状态，同尺寸恢复也补绘。
- 验证：新增定向回归覆盖高级工作台返回智能、展开／收起偏好、20轮重复同步、不同宿主／临时导入拒绝和过期页面资格；已随高级3D路由补修纳入CppTest20261112-104201-088的297／297通过结果，真实窗口尚待本轮执行。原智能／高级各20次是左侧Tab往返，不能代替本轮模式切换矩阵。
- 证据／保护：修改前36文件、完整diff及摘要在 creation-history-handle-20261112/before.json／before-files.zip／before.patch；固定构建目录归属正确，用户PID10552保留，更新运行树前正常关闭，不自动启动窗口。生成预算4／4图像及1／1建模已用满，本轮不提交生成任务。
- 未结／交付：后续补齐固定目录增量编译、定向回归和新版本实际窗口20次模式切换；自动测试、真实窗口和用户视觉分别记录。既有四项架构预算、几何差异、网站未部署及此前未验矩阵继续保留；不提交、推送、合入、打包、部署或打印。
- 用户暂停／需求讨论：用户反馈高级模式实际未进入3D生成页，明确要求暂停编译并保留此前拉手修复。20261112-093911-621自有CppTest构建已中止，测试尚未执行、runtime未更新，11项改动摘要核对保留，缓存未清理。当前只读发现generate_model受理回调先通知job、后异步reconcile更新group，而Workspace通知接收先检查group.model_job_id，存在新任务被按旧会话拒绝且无补发的缺口；09:36:55日志有受理202及reconcile200，不代表页面跳转验收。先确认实际停留状态及行为要求，不改高级源码、不自动续建或新增生成。

# MAINLINE-BUGFIX-001：单一工作台与高级模式贯通（2026-11-11）

- 授权／基线：用户明确实施，从 b7094b67f1／PR #65 沿原分支继续；以 221d078972 原工作台为行为基线，保留后续模型库、账号、日志及高级创作功能。
- 状态所有者：应用宿主唯一持有工作台及可编辑资产会话；智能和高级保持各自创作状态。历史／产物只交接模型、来源、外观与返回上下文，不借智能任务恢复打开高级模型。删除高级工作台所有权和独立导入编排，统一原加载、首帧、检查凭证和切片设置入口。
- 实施顺序：固定智能／高级生成契约与唯一性测试；分离原工作台构造及资产生命周期；补齐高级进度、目录、下载和历史登记；统一Shell导航及切片；相关回归与真实主窗口验收。
- 验收／预算：所有入口同一工作台、活实例≤1，独立代次及取消，未保存／忙锁保护，过期回调不能安装或抢页面。已有高级任务与正常输入副本贯通四图→3D→工作台→编辑保存→历史→切片设置；最多4次GPT图像及1次Tripo建模，不自动付费重试，供应商失败保留证据。两来源Tab各20次及取消／失败／凭证有效零重复修复；自动、真实窗口和用户视觉分别记录。
- 当前实现／自动验证：应用级唯一工作台、独立创作适配和资产交接已实现，删除高级独立容器／导入；初始化、返回上下文回滚、后台路由隔离、历史Loaded资产快照及目录查询代次隔离已回归。Python生成契约86／86；CppTest20261111-200719-666为460通过／1项Windows符号链接环境跳过，六组真实历史CPU恢复凭证、154项副本摘要不变且无新增模型。生成结果下载副本缺索引及同任务task/downloads双向来源补修23／23通过、Build20261111-220743-524完成；两轮有重叠、不累加。原零测试过滤错误及初版重检取消证据保留。
- 全新高级贯通：Run20261111-203348-819主窗口完成新组c6c63b4c-4f56-4479-8417-dbab11dc017c的四图→Tripo任务3c847ca6-ae1e-4c18-9288-90a28157932f→唯一工作台检查通过→美颜改色4697面→未保存保护→保存返回→原始／显式改色历史重开→统一导入到切片设置；未切片或打印。高级来源20次Tab往返、最小化恢复通过，智能草稿保留，高级后台完成不抢页面。预算已用4／4图像、1／1建模，未自动付费重试，禁止新增生成。
- 新版主窗口复验／交付：用户正常关闭旧实例后，Run20261111-225601-912更新同一入口、五步通过，30项源码／测试与构建一致；用户手动启动PID10552。高级历史套图的“查看3D模型”复用原修复副本，恢复通过凭证，无重修弹窗；智能来源20次Tab往返、美颜进入／返回通过。新版已验证入口的日志仅一个owner=0000020360B5BE40、live=1，重开前后22个模型无新增、删除或内容变化。误选独立导入女性副本时无有效凭证，取消检查后交互恢复且未发布成果，此项不作智能模型凭证失效。恢复后收起／展开拉手完整可见，普通／最大化切换及返回高级原套图通过；工具曾无法恢复最小化窗口，恢复延迟和逐帧表现不因此标记通过。原保护163文件最终8项任务元数据／缓存／检查观察记录变化（此前高级贯通时为6项，续验增加导入模型取消记录和智能模型观察记录），几何、图片及外观未变；不擅自恢复这些业务元数据。完整证据D:/TEST/artifacts/mainline-bugfix/evidence/single-workbench-20261111/validation.json。
- 恢复确认补验（2026-11-12）：收到用户“已恢复”后重新选择同一PID10552窗口，展开拉手完整可见；收起后右缘入口可点击，重新展开后贴合侧栏，模型和检查通过状态保留。系统菜单“大小”操作亦未实际缩小窗口，故仍不把窄窗或恢复耗时记为通过；未改产品源码、未重建或新增生成。补充记录gui/restore-followup-20261112.json，当前窗口保持原展开状态。
- 未验／交接：用户视觉、窄窗横向滚动、原生DPI／跨屏及其余未保存／加载超时／关闭等异常实窗矩阵保留；本次拖窗未改变实际尺寸，不冒称窄窗通过，既有自动回归不能代替可见验收。源码修改保持本地未提交，窗口和同一桌面入口保留供用户验收，不要求例行“继续”。
- 边界：不新增API或历史字段、不重写算法／策略、不改其他UX。本轮不自动提交、推送、合入、打包、部署、打印或启动窗口；更新前正常关闭占用实例。原四项预算、几何差异、资源空白及旧未验项保留，不放宽门禁。

# MAINLINE-BUGFIX-001：当前代码远端提交与单一工作台待修复说明（2026-11-11）

- 授权／范围：用户在两轮只读分析后明确要求先提交当前代码到远端并开放PR，说明已实现改动和需修改内容。沿用task/mainline-bugfix／codex-mainline-bugfix-20261109，仅归档当前客户端模型库、共享账号、固定背景、本人作品和日志导出55项改动；本轮补充这两份现有状态文档，不实施工作台重构，不改变业务代码或用户窗口。此前“不自动提交／推送”为各实施轮边界，本次按用户新授权执行特性分支提交、推送与PR，不合入主线。
- 远端／版本：已核对origin/codex/team/integration仍为40680c85f71ef5bdb0fc577b2765dc9d30dad56a，与提交前HEAD相同，无需再合并；本分支远端提交前为221d078972bd8b9f394505ce83d018c86f0b3765。原PR #63已合入，沿原分支新开面向codex/team/integration的中文PR，避免把已入主线的旧人像及工作台修复列为本次新增差异。工作台缺陷与主窗口未验保留，按团队SOP开放草稿PR，不宣称可合入。
- 远端交付：功能提交21b0644445f91e069798f751e5c397254f46c2e4共55文件（+8621／-339）已正常推送，开放[PR #65](https://github.com/arsenaltj/OrcaSlicer/pull/65)，标题“接入模型库和共享账号，修复本人作品展示并增加日志导出”；创建回读state=open、draft=true，head／base与本地功能提交／集成基线一致。中文正文列明已实现内容、单一工作台及路由待修复、生成资源21处空白、网站接口未部署和实窗未验；文档同步声明通过，保留四项门禁预算失败。此后只追加本交付记录，实际最新head及远端检查以PR回读和remote-pr-20261111证据为准；不自动合入。
- 已实现／验证：本次代码范围及原生构建、573／578初轮与补修后24／24、Python83／83、JS12／12、固定运行目录五步验证见下两节。提交前核对既有产物对应的原生／网页源码未变；重跑差异、架构映射、README和PR文档声明检查，保留既有四项预算失败，远端检查与本机证据分开记录，不重复编译或启动窗口。
- 完整暂存检查／新发现：原git diff --check只覆盖已跟踪差异；55项全部暂存后，新增viewer.bundle.js内的第三方着色器字符串报告21处尾空白／缩进空白问题，完整差异检查未通过。保留本次已构建验证资源的内容，PR明确列为后续生成资源清理项，不改属性或放宽检查以伪造通过；架构映射和README仍通过。
- 单一工作台／需修改：只读分析确认高级多视角原方案为隔离智能生成状态，显式创建AdvancedOnly第二宿主，进一步引入独立工作台容器、内部导航和导入回调。高级导入成功直达打印准备；AI创作Tab与内部workbench_open不一致；普通工作台路由未全面隐藏m_pages以外的高级页面。上述代码已在集成基线中，本轮尚未修改。用户要求以合入前221d078972的原工作台行为为基线，两种创作会话保留，后处理工作台只有一个所有者。
- 后续接缝／验收：现有request_open_history及本地历史加载会停止轮询、清当前任务并恢复生成参数，不能直接把高级job载入智能宿主。后续先分开生成恢复和模型资产消费、取消令牌及代次，再让智能／高级／历史／本地／网站产物进入唯一原工作台，统一首帧切换、凭证恢复、返回上下文和原异步切片导入；保留高级四图plan／resume、智能自动推进及旧高级单图。先固定两种生成契约，再覆盖真实Shell两入口、Tab往返、美颜返回、切片、未保存编辑、取消／失败／过期及有效成果不重复修复。详细只读证据保留于workbench-routing-analysis-20261111，不作为修复已验收。
- 未结／边界：真实账号作品与授权下载、网站新增活动／详情SHA接口未部署、原生DPI、旧录像矩阵、几何差异及既有四项预算均保留；网站独立仓库原8项修改不纳入本客户端PR、不部署。PR正文公开说明实现、待修复及验证边界，不上传本地日志、模型、账号数据、私有配置或研究产物；本轮不重构、打包、生成、打印或合入。

# MAINLINE-BUGFIX-001：同步主线、固定模型库背景、本人作品与日志导出（2026-11-11）

- 授权／范围：沿用task/mainline-bugfix／codex-mainline-bugfix-20261109，只实施用户本轮已确认计划；背景按最新补充固定视口、仅内容滚动，不调整卡片或其他UX。不自动提交功能、推送、打包、部署、付费、打印或启动用户窗口。
- 保护／同步：两仓库客户端44项、网站8项原始字节、完整差异、SHA快照保存于D:/TEST/artifacts/mainline-bugfix/evidence/mainline-library-log-20261111；原HEAD221d078972快进到origin/codex/team/integration的40680c85f71ef5bdb0fc577b2765dc9d30dad56a，保留高级多视图。stash 8f654a32a69d52a9000c66bc946fd2ff4485380d保留；代码和构建登记自动合并后按消费者核对，两份维护文档逐段保留主线和本地记录，恢复为未暂存，不将模型库实现提交归档。
- 实施／状态归属：根页面固定渐变统一列表／个人／详情；LibraryCatalog复用现有/v1/me/models完整100条分页，归一化本人公开／私有／草稿／撤回记录，在C++内搜索、排序、分页。LibraryWorkspaceService按账号及代次缓存成功来源，进入或刷新重拉；个人活动各路独立失败，缺统计显示未知，不影响详情；本人可访问版本仅使用账号详情返回。原件摘要关联与独立编辑版本边界保持。
- 日志导出：Developer日志级别下新增原样式按钮，无需开发者模式。DiagnosticLogExport复用保存／ProgressDialog，DiagnosticLogs后台有限快照当前log目录、凭据脱敏及版本／时间／文件／遗漏清单；ZipArchive由故障排查页提取共用。取消、写入及发布失败保护原ZIP，部分读取失败明确遗漏；不扫描模型、历史、账号或完整配置，不上传日志。
- 自动验证：主线合并后CppTest20261111-151139-364完成原生编译及578项定向，573通过、5项新日志用例失败；失败证据保留，Windows ZIP内部路径测试／中文路径转换及带原生前缀的JSON脱敏逐项修正。最终CppTest20261111-155514-553的PlatformLibrary／DiagnosticLogs 24／24通过，含100条多页、账号代次缓存隔离、接口异常与畸形响应隔离、私有详情、中文目录／日志名、实际ZIP读取、运行中日志、轮转／占用、早晚取消与原目标保护。两轮重叠不累加；旧轮755／223不作合并后通过证据。Python高级多视图58／58、四图模型17／17、AI诊断8／8及JS12／12通过，无真实生成或付费调用。
- 展示／门禁：离线1360×820内容区核对首屏／滚动到底、本人状态、详情、空态、追加48卡、窄窗横向溢出及浏览器DPR150%；首8张卡片与标题栏几何同原CSS完全一致，背景同一视口点滚动前后最多1色阶舍入差、底部保持黑色。仅独立组件，不替代1440×860主窗口、原生DPI或账号实窗。MAP_CURRENT116锚点／29能力／2950文件、README_CURRENT；文档advisory无errors，AI门禁仍仅原四项预算，未放宽。
- 交付／身份：Build20261111-155703-230已链接应用（source 8743be938ffe38c5bf9cbc1e065f658fb7a6ebb5d65a7e0e52427345ca93db86），复用原build／run目录。PID47656退出后经复查无占用，Run20261111-155942-496的catalogs／build／install／runtime-check／python-check五步完成，同一桌面入口已更新且未启动窗口。最终回归／Build／Run的native身份一致（1f873ce0f3db3f81928e5f1d15fe7e5367171a4b6f0c44206e41c9681bdc4d47）；EXE／DLL匹配构建、网页匹配源码。收尾只更新维护文档，完整差异、最终源码与产物身份见mainline-library-log-20261111/validation.json；主窗口与用户视觉验收仍待验。
- 未结／边界：既有MainFrame／Plater四项架构预算、几何差异和旧未验矩阵保留，不放宽门禁；网站新增个人活动及详情SHA尚未部署，本人作品读取不依赖其部署，真实账号和授权下载仍需实窗／服务器资格验证。网站原8项修改完整保留，本轮不部署或改写其契约。

# MAINLINE-BUGFIX-001：模型库与网站接入（2026-11-11）

- 授权／范围：沿用task/mainline-bugfix／codex-mainline-bugfix-20261109，以221d078972为客户端基线；网站独立task/desktop-model-library以53d6cb0b16025405975afc8a146b0a12f27e8260为基线。只实施用户批准的模型库／我的模型／详情、应用共享账号、受限内部桥、网站个人记录、下载校验和既有消费链，不合入旧模型库分支、不改其他UX。
- 界面契约：Figma RT3UGdgNumKCUfWKJ2hhLO，1445(node30-7464)公共模型库、1447(node30-8545)我的模型，1440×860；保留既有全局导航。列表、个人筛选、卡片和操作位依设计，详情依网站信息结构，不填示例计数。
- 架构／实施：安装HTML/CSS/JS负责列表、我的模型和详情展示，LibraryWorkspaceService拥有查询、记录、下载与本地映射；PlatformAccountService提供唯一共享Session，AssetsWorkspace只作受限桥与装配，Shell只接导航及原生导入端口。请求绑定代次／账号／资产，隐藏页、取消、注销及过期结果失效；后台暂存、大小与SHA校验后GUI复核身份原子登记，重复原件复用、新版本另存，改色／修复成果独立。GLB／OBJ沿用历史直达和首帧切换，3MF／STL／STEP沿用原生导入；来源摘要不替代工作台检查凭证，原打印结果记录继续使用。网站独立追加迁移039、个人likes/downloads/views与详情SHA，保持旧网页及每日统计兼容，不回填匿名旧历史。
- 自动验证：第一轮CppTest20261111-114254-015为755通过／1项Windows符号链接环境跳过／0失败；随后缓存／隐藏页／去重补修由CppTest20261111-122545-046的223项定向全通过覆盖，两轮有重叠、不累加。JS11/11及语法检查通过；网站typecheck、build、定向格式／lint、OpenAPI契约4/4和隔离PostgreSQL真实HTTP两组通过（个人接口及既有社区十一格式／权限／统计）。架构MAP_CURRENT106锚点／29能力／2920文件、README_CURRENT；文档advisory无errors，未填PR声明按REVIEW_NEEDED保留，本轮不发PR。AI门禁仍仅原MainFrame.cpp/.hpp与Plater.cpp/.hpp四项预算，未放宽。
- 展示核对：整窗1440×860中，保留原80px导航和40px标题，内容区1360×820。离线最终公共／个人列表截图同为1360×820，四列卡片、92px信息区、七筛选、菜单／详情及窄窗已核对；仓库textured.glb副本验证WebGL解析、首帧、缩放和释放。截图实际编码及部分早期尺寸与文件名不同，准确格式／像素另记validation.json。此为独立展示组件证据，不代表主窗口、真实平台授权下载或用户视觉通过。
- 交付／身份：Run20261111-123255-676的catalogs、build、install、runtime-check、python-check五步完成，未启动用户窗口；固定run及原桌面／隔离入口更新，EXE／DLL和安装网页资源按源／构建哈希核对。构建源码a017eedccc37、native f1e5284e0b3a；收尾仅更新本计划与短状态，最终源码、网站OpenAPI及产物完整身份见D:/TEST/artifacts/mainline-bugfix/evidence/model-library-20261111/validation.json。两仓库全部修改保持未提交。
- 验收／未结：公共线上目录、分类和预览已只读核对；线上详情尚无SHA-256且新增个人接口未部署，客户端拒绝无摘要下载，不能冒称真实账号下载已完成。新主窗口的登录／切账号、离线、加载反馈、取消／最小化、GLB／OBJ／3MF实际消费与用户视觉验收均待完成；四项旧预算、独立几何差异及旧录像矩阵继续保留。网站部署不在本轮授权内，后端变更已在独立仓库形成可审查交付。
- 交付／边界：固定本checkout .tmp/dev/build与run，更新同一入口前正常关闭占用；不自动启动用户窗口。现有原件、历史、账号隔离、其他分支保留；新改动不自动提交、推送、合并、打包、部署、付费或打印。四项旧架构预算、几何差异和未完成录像／实窗继续保留。

# 2026-11-07 UX/ADVANCED-MULTIVIEW-20261107：高级模式多视角设计图（当前报告已交付，两项环境验收按用户决定保留未验）

- 2026-11-11 远端同步与PR交付插队（本会话／同编号／安全合并、验证、推送及Draft PR #64创建完成）：用户明确要求获取远端最新代码，与本地新增修改安全合并后提交PR。同步前工作树干净；`git fetch --prune origin`确认远端集成从`406b3b06f3`前进到`a459485314`，PR #62已包含原打印机UX提交，本次仅承接高级多视角提交`062eb0039a`。独立分支`codex/task/advanced-multiview-20261111`普通合并最新集成；9个冲突按“远端新返回类型／工作台生命周期 + 本地高级模式隔离”逐项解决，保留双方架构锚点、恢复规则、Sidecar兼容入口及测试，不使用整文件`ours`／`theirs`覆盖。合并提交`072ab692686a7639e275b0417404a0a60fda7bf0`已推送；Draft PR [#64](https://github.com/arsenaltj/OrcaSlicer/pull/64)以`codex/task/advanced-multiview-20261111`为head、`codex/team/integration`为base创建，创建时GitHub回读head/base分别为`072ab692686a7639e275b0417404a0a60fda7bf0`／`a45948531414c2d55457e96febd8a98cc2107eac`，正文已列冲突策略、验证回执、基线告警及文档同步声明；状态回写推送后回读为open／Draft、mergeable=true，文档、架构与AI检查运行中且整体pending。Python高级多视角、模型生命周期及网关243／243通过；C++ `AdvancedCreation`17／17、`UiRedesign`148／148、`ModelGenerationSubmissionState`7／7通过，收据`.tmp/dev/logs/20261111-115803-979/result.json`、`.tmp/dev/logs/20261111-122532-180/result.json`、`.tmp/dev/logs/20261111-122649-235/result.json`。`Run -NoLaunch`完成catalogs／GUI目标编译／原目录安装／runtime-check／python-check五步，收据`.tmp/dev/logs/20261111-122754-615/result.json`，源码身份`4df53d80f8ad97b3c54dd0b638689f3c46c2886294fb05c240ca8874498ca640`；未启动GUI或调用供应商。集成门禁中本次新增的Sidecar行数及根CMake预算已收敛，只剩远端基线既有且本PR未修改的MainFrame／Plater四项预算。下一步等待PR #64远端检查完成和非作者评审；检查失败时按失败项修正，未获明确授权不转为Ready或合入。插队恢复点仍为下条Tripo错误融合整改待授权，本次不启动该整改、不新增付费生成、发布或合入集成。

- 2026-11-10 高级四视角 Tripo 错误融合根因分析（本会话／同编号／只读分析完成，整改待用户授权）：用户真实鼠标与萌宠两次任务分别为Job`c5e6da59-8f27-469b-8132-e4a4d4a18a88`／Tripo task`bd98cbeb-f931-4c53-8385-60ec6816fe41`和Job`c75f98a1-07a0-4db4-a7b7-2683d9e310fc`／Tripo task`bc58da31-1a45-4077-a062-92b0d8fc4f35`。两份不可变收据均记录`front/left/back/right`四个不同输入哈希且仅一次已受理attempt；`model_provider_gateway.py`逐项上传四图，`tripo_client.py`按Tripo官网推荐的命名对象数组提交，服务端官方说明会归一化为`[front,left,back,right]`，故排除“只传主图和右图”或位置顺序错误。官网同时要求同一物体与一致光照，但未承诺自动校准机位、俯仰、翻滚、透视、主体尺度和裁切；当前高级链路把UI任意“主视角”直接映射为Tripo语义`front`，四图全传时又分别只用对应上传图生成并保留各自相机／构图，建模前只校验四文件存在及哈希，不做共同相机坐标、画布／尺度归一或跨视角刚体一致性门禁。鼠标实际Tripo输入尺寸为`1312x1199／1536x1024／1086x1448／1536x1024`，其中主图是明显俯视而其余图接近水平环拍；萌宠四图尺寸接近但由单主图分别推断，不能保证肢体、遮挡和背面轮廓来自同一刚体。两个供应商返回模型的本地五视图分别证明鼠标后侧重复顶部／正面结构、萌宠背面生成第二张正脸，缺陷已存在于下载几何，不是Orca相机显示造成；证据在`.tmp/dev/review/20261110-tripo-multiview-root-cause/{mouse,pet}/views/model-view-sheet.png`及同目录结构报告。Tripo公开文档没有进一步消除`subject-left`与`camera-left`的术语歧义，但现有白杯真实任务`3b207d55-74ec-4313-bae6-b2d3be794424`提供了本链路的实证：输入`left`完全看不到把手、输入`right`正对把手，返回模型独立渲染的`left/right`也分别保持该关系，证明当前两侧槽位与Tripo融合方向一致，没有固定左右反标；证据`.tmp/dev/review/20261110-tripo-left-right-semantics/cup/model-view-sheet.png`。若未来某套图把两张相反侧视错放，确会使不对称部件镜像、扭曲或重复，但不能解释本次后图已正确传入却仍生成第二正面。`orientation=align_image`只定义输出朝向，`texture_alignment=original_image`只定义纹理优先级，均无证据会选择性忽略左／后图；当前官网未列出的`enable_image_autofix=false`和代码仍用`.com`而官网写`.ai`属于应收敛的协议漂移风险，但`.com`端点仍响应、两次任务均成功受理，不能解释本次方向重复。建议整改为建模前自动生成一套真正的Tripo canonical四视图：综合全部可用上传图，校准到语义正／左／后／右、共同俯仰／翻滚／透视、画布／主体尺度／中心／背景／光照，并做跨视角轮廓、左右特征、前后排他细节与姿态一致性门禁；普通用户拍摄误差由该层吸收，不以要求用户精准拍摄作为主方案。现有`printable_multiview_reference.normalize_multiview_inputs`可复用画布／主体尺度部分，但尚不覆盖相机与几何一致性；Tripo`image-to-multiview`只接受单图，可作缺图候选而不能替代四上传共同约束。门禁不通过时保持当前套图、标记受影响视角待重新生成并继续禁用3D，沿用左上角单项重试，不新增隐式付费重试。离线契约回归`test_obj_generation`126／126、`test_generation_options`16／16、`test_model_provider_gateway`26／26通过；本轮未改产品代码、未启动GUI、未调用GPT／Tripo、未提交、推送或创建PR。

- 2026-11-10 同组输入／风格重新生成与3D资格收口（本会话／同编号／已实施，自动验证、最终安装和真实GUI验收通过）：用户最终确认只有首次创作或点击“新建创作”创建新组；当前套图补充／替换／移除上传图、修改描述或风格都更新原`group_id`。侧车组仓库新增向后兼容的`pending_views`／`changed_upload_views`和同组multipart输入更新，保留旧上传资产、设计版本及任务证据；变化上传视角强制进入待重新生成，新上传图优先、当前设计图其次，上传未变的描述编辑仍以当前设计图优先、原上传图其次。主图替换后用户附加选择的侧视图可读取新主图；风格变化在同组强制四图重新生成。Session自动选择且锁定待处理视角，成功逐项清除，失败保留旧图及原左上角单项重试；本地上传变化立即以草稿失配禁止3D，保存后由待处理集合和Sidecar模型计划继续禁止，卡片显示“待重新生成”。首次缺图后若已更新输入／风格，显式重试改用当前组输入补缺图，其余待处理不清除。Python高级多视角75／75、C++`AdvancedCreation`17／17和`OrcaSlicer_app_gui`目标编译通过，收据`.tmp/dev/logs/20261110-200425-552/result.json`、`.tmp/dev/logs/20261110-200445-669/result.json`、`.tmp/dev/logs/20261110-200602-898/result.json`；实现阶段统一源码身份`296b4328ebbe1ffdf3ab89ecc48120d37bbb1cc6145c7475053107cd38e50c39`。旧PID5964正常关闭后，`./dev.ps1 -NoLaunch`五步构建、原目录安装、运行时及捆绑Python校验通过（`.tmp/dev/logs/20261110-201222-046/result.json`，源码身份`0b698222cc87b278c8ab8e5069e0007a88701d02b10824925b7dd2a313cb624f`）。匹配开发版PID6544的真实主窗口在既有组`01070a0c-f69d-4927-b362-a5d9b17f5e74`确认：右视角换图后组数保持11、同组revision 11→12、右图显示“待重新生成”并自动锁定，3D按钮禁用且提示先重生成；风格改为雕塑后仍是同组revision 13，`pending_views=front,left,back,right`、四卡全部显示待处理且不可取消，3D继续禁用。历史白杯设计组没有原上传主图时，辅助图单独更新按既定主图必填规则返回`missing_front`且未写入后端。Sidecar仅出现组读取、同组输入POST和draft PUT，无GPT／Tripo生成请求；架构映射102锚点／29能力通过，集成门禁只报告已登记且本轮未修改的MainFrame／Plater四项diff预算。2026-11-11按用户授权通过`git commit --amend --no-edit`合入最近提交`feat(ai): add advanced multiview creation workflow`，未新增提交记录、未推送或创建PR。

- 2026-11-10 高级四图建模跳转与等待阶段隔离（本会话／同编号／已实施、定向测试和真实GUI验收）：高级模式确认“生成3D模型”后立即打开本次已受理的同一Tripo Job并进入既有3D模型等待页，不再停留在高级创作页；高级等待投影从“正在生成3D模型”开始，不显示智能模式的2D设计准备／生图阶段。`RedesignShell`分别持有`m_advanced_model_state`／`m_advanced_model_route`，高级模型宿主只接收高级Job的提交、停止、恢复、返回创作和打开工作台事件，智能监听器不能覆盖该页面；智能状态所有者、自动2D→3D编排和历史逻辑未改。正常提交后的Job对账改为静默，受理阶段临时`model_message`不再写入高级页面高优先级消息；用户显式手动恢复仍保留恢复提示。真实高级组`2b4401d7-4db5-4ec6-b90b-c1667bd44ef0`创建Job`09a516ab-5bff-4b21-a2be-31cbe4d64a65`／Tripo task`6fcab64f-6390-4aa3-a7bf-dde65933cbff`，`workflow_mode=advanced`、`creation_kind=advanced_multiview_v1`，四个输入哈希互异，仅1个attempt，最终`ready/100%`并产生31,044,012字节`model.glb`。真实主窗口确认约2秒内进入等待页、全程只显示3D阶段、完成后可打开原3D工作台并返回高级创作，套图／四图／ready状态保留；智能模式只读往返正常。本轮Tripo 1／3、GPT 0。`AdvancedCreation` 15／15、`UiRedesign` 132／132、最终Windows构建／安装／运行时校验／启动通过，收据`.tmp/dev/logs/20261110-173933-701/result.json`、`.tmp/dev/logs/20261110-174121-258/result.json`、`.tmp/dev/logs/20261110-174253-583/result.json`，源码身份`3c1612f6e6ebd49aa5e1b696107eb7cbcdae83d95ee40466d405966ccac7e4ae`；匹配程序`.tmp/dev/run/Honor Forge Studio.exe`、PID11176保留供用户查看。未新增自动重试；当前修改按用户要求通过`git commit --amend --no-edit`合入最近提交，不增加提交记录，准确ID见当前`HEAD`；未推送或创建PR。

- 2026-11-10 中央四视角标题精简（本会话／同编号／已构建，用户GUI待验）：按用户截图反馈，中央2×2卡片标题从带括号的相机说明精简为“主视角／左视角／后视角／右视角”；右侧“设计图”、四格布局、选择、历史、生成及内部0°／左转90°／反向180°／右转90°相机语义均不变。中央使用独立短名称映射，避免改变其它区域继续使用的“正视角”；用户明确由其自行验证GUI，本轮不操作主窗口、不触发供应商调用。首轮构建静态复核发现复用通用名称会把首项显示成“正视角”，已在交付前纠正；最终`./dev.ps1 -NoLaunch`完成编译、原目录安装及运行时校验，收据`.tmp/dev/logs/20261110-163420-678/result.json`，源码身份`333d6cf90873d06ee3a32815f2a9ffffa7df7479afb7d68dafc491ef0b9caa2f`，可执行文件`.tmp/dev/run/Honor Forge Studio.exe`。未提交、推送或创建PR。

- 2026-11-10 高级2D单次生成与历史套图刷新解耦（本会话／同编号／已实施、定向验证和真实GUI验收）：用户正式将上一轮复杂的视觉复核／自动纠偏方案替换为低成本单次生成规则，并把“更换上传图后的重新生成规则”延期到新UX对齐后再处理。`AdvancedCreationWorkspace`右栏刷新签名不再包含完整历史JSON、当前revision、描述或风格，只由套图id／名称和四个设计版本变化触发；当前套图重命名仍读取最新revision。高级首次生成有对应方向上传图时只使用该图；缺少对应方向时最多使用主参考上传图与已生成主设计图，局部编辑以当前目标设计图为第一参考，对应方向上传图可作第二参考。用户随后发现设计图保留来源背景；核对确认`background=opaque`是原流程“替换为统一不透明纯色棚拍背景”的传输契约，回归根因是高级缩水提示丢失原`build_geometry_reference_prompt`核心。现四条高级路径直接复用原图／文字完整image-to-3D提示，恢复主体隔离、原场景背景替换、无纹理／渐变／阴影／光晕、完整轮廓与留白、几何、身份、风格、光照、支撑、裁切及单主体规则；缺图时只窄范围覆盖相机角度和不可见区域推理，不改成透明alpha。每目标最大调用数由2降为1，删除GPT视觉复核、自动质量纠偏和自动第二次生图；供应商失败、停止、恢复、ambiguous、旧图保留和用户显式单项重试保持。Python高级多视角51／51、C++ `AdvancedCreation`、Windows完整构建及配置化Sidecar启动通过，收据`.tmp/dev/logs/20261110-150530-382/result.json`、`.tmp/dev/logs/20261110-152547-689/result.json`、`.tmp/dev/logs/20261110-154035-546/result.json`。PID15456真实主窗口加载组`2b4401d7-4db5-4ec6-b90b-c1667bd44ef0`后，选中右视角并修改描述时右栏四卡不重建闪烁，风格切换／恢复也稳定；操作`47536917-1bb9-45c7-bccf-086786a48fc9`确认最多1张，Sidecar仅1次`/images/edits`、18.844秒成功，无`/chat/completions`或第二次图像请求，右视角版本更新为`e62b57b6-1a01-4d1c-8074-21a538a86b09`且其它三图保持，右栏对应缩略图刷新。背景合同恢复后，配置化Sidecar再次通过`.tmp/dev/logs/20261110-161013-624/result.json`并启动PID33440；同组主视角操作`4c142ae7-1375-41a7-9c3e-73b03df4223a`仅1次`/images/edits`、24.609秒成功，输出版本`41352218-7470-4f27-8cf0-63b6e071e444`已将来源场景替换为均匀中灰色棚拍背景，左／后／右版本保持不变，无文字复核或第二次图像请求。智能模式、上传区、历史套图业务、3D链路均未改；未调用Tripo、提交、推送或创建PR。

- 2026-11-10 四视角方向与姿态一致性整改（本会话／同编号／已实施、定向验证和真实GUI验收）：用户基于多组真实失败和参考会话`01a1c373-c623-7742-b1bc-f31ad7548dd1`确认GPT-image具备能力，授权实施并声明GPT图像调用不受限制。默认仍分别生成四张，不改中央2×2、上传区、历史套图、3D或智能模式。相机契约固定为主参考机位0度、从上方俯视顺时针90度为左槽、180度为后槽、逆时针90度为右槽；提示同时给出旋转角、目标可见侧、人物鼻尖／耳朵等条件性画面校验和禁止水平镜像。参考权威顺序改为目标方向上传图、原始主参考图、主视角设计图、当前／其他设计图；空描述不复用旧单图“不得揭示不可见区域”，局部重生成始终以目标槽位方向覆盖错误旧图。生成后复核方向、镜像、身份、姿态、接触关系、裁切和风格，失败目标最多定向补生成一次，仍失败则初次保留失败占位、编辑保留旧图；复核服务不可用显式记录`unavailable`，不伪装通过。PRO高级复核默认独立使用`gpt-6.1-sol`并请求JSON响应，可由`OPENAI_MULTIVIEW_REVIEW_MODEL`覆盖；legacy仍沿用通用文本模型，原失效`gpt-5.5`配置下的真实诊断返回`passed=true`。Python高级多视角56／56、`git diff --check`和文档同步检查通过；完整架构门禁只报告已登记的`MainFrame.cpp/.hpp`、`Plater.cpp/.hpp`四项既有diff预算超限，本轮未修改这些文件且无新增架构错误。Windows五步运行收据`.tmp/dev/logs/20261110-124742-743/result.json`，原产品源码身份`65f6c8b4d8b0f06a6ffd2ac84c20073b672b4350202521be7399f56813411efa`；最终证据文档回写前的配置化Sidecar同步与运行时依赖校验收据`.tmp/dev/logs/20261110-135105-808/result.json`，源码身份`df612c2b78ba68bf585774ac828374b1214f2233e78962501402baa1139d76a8`，实窗PID16800。肖战组`3b9916bf-bf77-4081-a75f-7fd99481f3a7`的左／右局部操作`dfbc3505-e86d-4591-83c6-67b9c785ac7b`共3次生图：左首图被识别为错误机位后纠偏为鼻尖朝屏幕右，右视鼻尖朝屏幕左，前／后版本ID保持不变。张予曦组`2b4401d7-4db5-4ec6-b90b-c1667bd44ef0`／操作`5a85064f-66c8-42be-afaf-3d0595c40b99`共6次生图：主图与后视首轮失败后纠偏复核通过，右视首轮通过，左视复核格式不可用但实窗方向正确；最终保留原图半身裁切、服装、发饰、抬手和头身扭转，左右机位相反，后视为斜后方而非归正背影。最新真实主窗口确认PRO图像供应商已配置、能力警告消失、生成按钮可用、张予曦整组恢复、左右方向相反、智能模式只读往返及返回高级状态保留；既有逐格加载、历史切换和右栏收展证据继续有效。真实历史中的复核格式波动已如实记录，独立生图随机性仍只能降低而不能消除；既有两项环境未验及其它旧边界不变。未提交私人图片／凭据，未调用Tripo、提交、推送或创建PR。

- 2026-11-10 高级历史套图右栏收窄与卡片居中（本会话／同编号／已实施、定向测试、实窗验收并归入最近提交）：用户确认高级右栏不应在视觉上宽于左栏，并要求单张套图卡片内部的2×2图片区左右留白一致。根因是历史卡片图片区受164 DIP卡片高度限制为约110 DIP正方形，但横坐标固定为左侧8 DIP，卡片宽度较大时全部余量落在右侧。仅在`HistorySetCard`按实际卡片宽度计算图片区居中横坐标，并将高级历史面板固定宽度由352收窄为320 DIP；含24 DIP把手和10 DIP间距的右侧总占用约354 DIP，低于左侧344 DIP面板加16 DIP间距，中央区域释放32 DIP。图片尺寸、卡片高度、4 DIP图片间距、两列×四排、每页8组、搜索、分页、加载、重命名及智能业务不变。`AdvancedCreation` 15/15通过（`.tmp/dev/logs/20261110-103009-853/result.json`），Windows五步运行通过并启动PID40496（`.tmp/dev/logs/20261110-103153-622/result.json`），统一源码身份`4bd4877f7457e0c47216528b6d38c85286e359505df0bd14264b93295de4df13`。真实主窗口使用现有2组历史确认普通／黄色选中卡片的2×2图片区均水平居中、右栏视觉宽度低于左栏、中央四图收起后扩展且重新展开后选中套图／四图／标题／搜索／分页恢复；本次未伪造8组数据，四排纵向结构沿用上一轮证据。当前高级多视角连续修改按用户要求通过`git commit --amend --no-edit`合入最近一条提交，提交数量和说明不变，准确ID见当前`HEAD`；未调用GPT／Tripo、推送或创建PR。

- 2026-11-10 高级右栏空白误判复核（本会话／同编号／已复核并撤回缺陷结论）：用户按此前操作步骤未复现。使用当前匹配版本、包含8组历史套图的真实主窗口连续3轮执行“收起→等待稳定→展开→等待稳定”，标题、搜索框、8张套图卡片和分页均正常恢复。此前单张空白截图不能证明真实产品缺陷，更可能是自动化截图捕获、坐标或界面稳定时序异常；撤回“稳定复现／独立未结项”判定，高级右栏当前可用且无需实施修复。本轮未修改产品代码、未触发生成。

- 2026-11-10 上传提示浅色配色（本会话／同编号／已实施、匹配构建和实窗验收）：用户指出黑色浮层边界不清，要求与截图中的“生成模型”问号系统提示底色一致。仅将`UploadInfoPopup`改为`#F8F8F8`浅灰白底、`#202020`深色正文、`#585858`次要文字及细边框，完整三段内容和悬停触发不变。Windows五步运行`.tmp/dev/logs/20261110-095537-624/result.json`通过，源码身份`c914eb4cb5f5ceda00060bd814e158adab0eda345fbbe285cf85f9a08dc72f42`；真实悬停确认边界清晰、内容无裁切。未点击生成，GPT70、Tripo3／20不变；主体不更新仍按用户决定延期。

- 2026-11-10 上传区等大2×2验收（本会话／同编号／已实施、匹配构建和实窗验收）：按用户最新授权只修改高级2D上传区，不处理主体未更新或任何生成逻辑。上传区改为312×240内四个等大2×2槽位，顺序主／左、后／右；标题、信息图标与右侧黄色“新建创作”同行；信息图标使用深色浮层完整显示主参考语义、操作和格式限制。Windows五步运行`.tmp/dev/logs/20261110-093216-731/result.json`通过，源码身份`c85e890ea996000e40b4344b52c3f589635828d1e0a68c0174a3c6018326a84b`，实窗PID39424。6条上传区增补用例通过：2D／3D显隐、提示浮层、四图cover与删除控件、右槽移除／恢复、主槽替换／恢复、右栏收展时上传区稳定及智能只读回归；未点击生成，GPT70、Tripo3／20不变。验收期间曾捕获一次高级右栏空白截图，后续用户手动操作及当前匹配版本连续3轮实窗复核均未复现，现不作为产品缺陷。主体／马克杯不更新问题继续按用户决定延期。

- 2026-11-09 高级右栏标题同行与四排套图布局（本会话／同编号／已实施、匹配构建和实窗验收）：按用户确认只调整高级右栏UX。“历史套图”与“新建创作”位于同一行且按钮右对齐，搜索区上移；卡片最小高度由184收紧为164 DIP、纵向间距由12收紧为8 DIP、分页外边距由16收紧为12 DIP。分页业务仍为每页8组，加载、重命名、搜索、刷新、历史签名、Session和供应商逻辑未改。Windows五步运行`.tmp/dev/logs/20261109-201225-173/result.json`通过，产品匹配源码身份`3e37c230ba3e08ca6023f744b0f1adbf3561f5774c1189fee9d94cda23068c86`。独立12组数据实窗确认第一页两列×四排完整显示，第四排与分页不重叠，第二页4组正常；单击杯子组恢复四中央图和描述，双击名称进入原地编辑且Esc保留原名；智能“历史模型”只读回归未变化。验收实例已正常退出，未触发生成、提交或推送，原供应商计数及两项环境未验保持。

- 2026-11-09 历史套图四项整改（本会话／同编号／已实施、定向测试和重启实窗验收）：高级右栏“历史套图”标题已匹配智能“历史模型”字体，`1 / 2`与四个翻页按钮垂直居中；当前组revision、独立可选`display_name`及四个version ID进入刷新签名，最终空闲轮询同步持久历史，当前完成组不再保留占位缩略图。单击卡片加载，名称单击按系统双击间隔延迟加载，双击名称取消待加载并原地编辑；Enter／小键盘Enter／失焦保存，Esc取消，空名称恢复描述词自动标题，搜索同时匹配显示名称和描述。实窗发现Enter保存曾继续传播到父卡并触发套图加载，现由编辑框消费保存键，普通卡片Enter加载仍保留。Python 48/48（`.tmp/dev/logs/20261109-193132-139/result.json`）、C++ `AdvancedCreation` 15/15（`.tmp/dev/logs/20261109-195317-319/result.json`）、Windows五步运行（`.tmp/dev/logs/20261109-195511-061/result.json`）通过，最终源码身份`583d183d9cd7c2d8dac032e5175fd5cf156ae1dd37bae3dfe3ddb277bbc3d3f7`。真实杯子组`a36d91c3-31e1-4a16-bc81-550f9d1c77fb`重启后以revision 16保留“杯子套图正式验收”、四缩略图、四中央图和描述；单击恢复、双击编辑、Enter不切组、名称／描述搜索、分页及智能“历史模型”只读回归通过。未新增供应商调用，未提交或推送；智能业务、提示词、上传区、中央四图、3D协议和旧单图数据未改。

- 2026-11-09 模式与历史套图UX收敛（本会话／同编号／已实施、定向测试和实窗验收）：用户确认高级右栏采用“历史套图＋保留新建创作”。顶部智能／高级模式统一为黄色选中态；智能右栏仅将标题从“选择模型”改为“历史模型”，原模型历史业务不变；高级右栏改为“历史套图”，保留新建、搜索、刷新、分页和收展，两列卡片以2×2缩略图展示并整组恢复上传图、四设计图和描述／风格／供应商，旧高级单图数据保留但不展示。活动卡使用黄色圆形加载并移除中央“等待生成”，底部状态及逐格成功更新保持。`AdvancedCreation` 14／14通过（`.tmp/dev/logs/20261109-172017-725/result.json`）；Windows五步运行通过（`.tmp/dev/logs/20261109-173503-529/result.json`），源码身份`b0d16e2f43c4bca4238adeef55ad26fe36844500a42c88a01ed69976c4883a9c`。8条新增UX实窗用例全部通过，包含套图整组恢复、当前黄色标记、无匹配搜索、收展与智能往返。真实加载组`a36d91c3-31e1-4a16-bc81-550f9d1c77fb`4次GPT均成功并确认无中央等待文字、逐格更新；GPT累计70次，Tripo仍3／20。修改仅涉及呈现和既有高级组读取，不迁移／删除旧记录，不改智能业务、供应商协议、3D或原两项环境未验。

- 2026-11-09 相对主参考相机规格变更（本会话／同编号／已实施并完成限定复验）：真实GPT组`82fb3442-dd4e-47ea-93cc-d6eef4919c01`证明旧提示虽保持半身范围和外观，但标准左／后／右elevation会把原图头对躯干转角归零，并把托下巴的物理右手换成近侧手。用户正式确认默认规则改为“主参考图＋相机每次旋转90°”：主图相机为0°且不要求对象语义正面，辅助图只移动相机到左转90°／反向180°／右转90°，对象姿态、物理解剖左右、接触关系及产品／建筑可动和非对称部件冻结。中央固定显示“正视角（主视角）／左视角（左转90°）／后视角（反向180°）／右视角（右转90°）”；内部`front/left/back/right`键、上传区Figma几何、历史与3D协议保持兼容，智能模式不改。高级专用提示、工作流依赖文案、中央卡片和维护文档已同步；Python高级多视角45／45、C++ `AdvancedCreation` 14／14通过，Windows五步运行收据`.tmp/dev/logs/20261109-163729-710/result.json`，源码身份`02ab6108cc35342e48dadb28bd201b19680a86806e387eb6eae5d94beeea93fc`。真实GPT限定组`79f55c4c-96f6-4354-8c36-6c78020dd1f4`／操作`bf302cb0-8252-464d-84ca-0c7dd2ebd15a`以指定样本提交4次且均成功；主视图的身份、裁切、服装和动作保持明显改善，但左转／右转结果仍生成近似同一侧，180°结果仍把头对躯干转角归正，因此“独立2D生成严格冻结同一三维姿态”质量验收未通过。请求提示和参考顺序已包含完整相机／物理解剖约束，当前证据指向GPT图像模型跨独立调用的一致性上限；不隐式重试、不以接口成功冒充质量通过、不自动提交Tripo。实窗已确认四标题在右栏收展下完整、四格自适应、智能模式未变化并可返回原高级组。

- 2026-11-09 原图保真与生成加载增补（本会话／同编号／已授权实施）：用户以真实组`1325e238-9404-4e24-9cd9-ce65525c3a2e`指出高级首次提示把三分之四半身原图强制改成正立全身。已核实根因是高级专用提示中的`FRONT elevation`、放弃参考相机和`full subject`，以及辅助视图仅继承偏移后的`front_design`而排除原始`front_upload`；响应`quality=low`仅是次要细节风险。用户确认主结果沿用旧单图高保真生成、保留原图视角／裁切／姿态，半身四图及后续3D均保持半身，不自动补全；辅助方向只旋转观察方向并同时参考生成主图、原始主图及具名方向图，编辑仍基于当前设计。同步恢复中央四格`queued/submitting`居中黄色圆形加载：首次空卡显示动画，局部编辑在旧图上叠加，逐格成功即移除，失败／停止／恢复状态不冒充生成。修改仅限高级gateway/workflow、先进工作区及定向测试；智能模式、上传区UX、2×2布局、历史、Tripo协议和原两项环境未验不动。指定样本SHA256为`77310b486269b7e3c4916ac6f870d05155394e1ada399bf8b4441d293bfda8d4`；计划一组真实GPT四图和最多1次Tripo，2D额度不限、Tripo基线3／20，不隐式重试。当前状态：实施中，开始HEAD `6b9a0dd486`、工作树干净；完成条件为定向自动测试、Windows匹配构建、真实主窗口加载逐格状态、原图保真四图、右栏收展、智能模式回归和3D输入／半身结果证据，若Tripo擅自补全则保留证据并停止扩展3D业务。

- 2026-11-09 本地提交交付：用户明确要求将当前代码形成提交记录；本轮把同编号高级多视角源码、资源、测试及维护文档作为一笔本地提交，准确提交ID以当前`HEAD`为准。提交前待提交列表61个文件，未包含凭据、私人配置或`.tmp`证据；`git diff --check`通过。沿用`codex/team/integration`，不推送、不创建PR、不触发生成，原两项环境未验和既有门禁边界不变。

- 2026-11-09 高级新建默认值补充（本会话／同编号／已实现和实窗验收）：用户确认高级“新建创作”默认风格改为“多色写实”，图像供应商继续默认GPT；只修改高级`DesignDraft`默认值并增加回归，历史快照仍恢复自身保存风格，不改智能默认或业务。`AdvancedCreation`定向C++测试通过（`.tmp/dev/logs/20261109-140608-632/result.json`），完整运行五步通过并启动PID36848（`.tmp/dev/logs/20261109-141021-733/result.json`），源码身份均为`9d3e01b9ba0b1c592e1281c873971ae5a831070970df82b66937146592878c22`。真实主窗口点击新建后“多色写实”选中且GPT为默认，未发起供应商调用；原74／2、GPT58、Tripo3／20不变。

- 2026-11-09 高级左栏阶段UX实施（本会话／同编号／已实现、构建和实窗验收）：按用户确认规格仅修改`AdvancedCreationWorkspace.cpp`及同编号维护文档。高级左栏新增“生成模型”标题和2D／3D页签，每次进入高级默认2D并回到顶部；保留已验收上传组件。2D页描述／AI润色／风格卡片采用智能同款视觉，图像模型为GPT／YOYOClaw并在列表内显示既有catalog状态，常态只显示2D主按钮；3D页只显示Tripo、100万／200万面、几何／贴图／格式只读信息和3D主按钮，200万联动“精细”，旧30万仅历史兼容。供应商状态只读复用既有catalog，高级Session和智能业务仍隔离，未修改智能源码、上传逻辑、中央四图、历史或生成命令。
- 验证：`./dev.ps1 Build -Jobs 2`通过（`.tmp/dev/logs/20261109-124217-477/result.json`）；`AdvancedCreation`定向C++测试通过（`.tmp/dev/logs/20261109-124459-351/result.json`）；`./dev.ps1 Run -Jobs 2`五步通过并启动PID12448（`.tmp/dev/logs/20261109-124656-519/result.json`），三者源码身份均为`d277d7e7276e30e31c0787728e1ccf0da908289a68d4c85267b54a832eb73c74`。真实主窗口完成2D状态列表、3D页面、100／200万面及“精细”联动、右栏收展、智能界面不变、再进高级复位2D等8条增补验收；GPT未配置、YOYOClaw已连接、Tripo已配置，未点击生成，GPT58／Tripo3计数不变。原76条仍为74通过、2未完整执行；跨窗拖入和其他真实DPI不因本轮改写。

- 2026-11-09 Figma已上传态继续整改（本会话／同编号／已实现、构建和实窗复验）：用户指出上传图片后的缩略图仍与稿件不一致，并明确本轮只关注多视角图片上传，不实现稿中的“一键优化／清除所有”操作行。官方Figma目标改为完整画板`715:19749`、已上传组件`715:19839`、容器`715:19840`和槽组`715:19847`；本地对照图为`.tmp/dev/advanced-multiview-20261108/figma-screen-target-715-19749.png`与`figma-upload-target-715-19839.png`。实现保持312×208容器和原上传交互，主图实际裁切区296×114，左／后／右各93.474×70；四图均以cover满槽裁切、8px圆角绘制，新增本地删除背景／叉号SVG并按Figma将18×18删除控件叠加在各槽右上角。源码不含“一键优化”或“清除所有”，智能模式实现／业务状态未改。
- 已上传态验证：最新运行树`.tmp/dev/logs/20261109-110415-102/result.json`五步通过并启动PID14468，源码身份`62707886b29911f1e0ca95743fbfe5a9f53e5f0e64138a52323458775e8ca042`；`AdvancedCreation`定向C++测试通过（`.tmp/dev/logs/20261109-110242-442/result.json`）。Windows真实主窗口逐槽上传`front.png`、`left.png`、`back.png`、`right.png`后，四图尺寸、间距、圆角、裁切与删除控件位置均按上述节点显示；点击移除右视图恢复空槽，再次上传成功；右侧历史栏收起／展开时左侧组件尺寸与四图状态不变，当前窗口保留展开栏和四图状态供用户检查。未触发GPT、Tripo或其他供应商调用。原MV-UPL-02跨窗拖入和MV-LAY-06其他DPI仍按用户决定保留未验，76条统计仍为74通过、2未完整执行。
- 2026-11-09 Figma上传区整改（本会话／同编号／已实现、构建和实窗复验）：用户指出此前左上多视角上传UX属于自行设计，要求严格按稿重做。官方Figma MCP确认链接节点`172:5577`仅为背景，实际组件为`172:5630`／`172:5666`；本轮以高保真context和312×240原图为唯一视觉目标。高级页改为专用上传画布：标题14px Medium及16×16信息图标；312×208、12圆角黑40%容器；内8边距的296×114主槽和左／后／右三格93.474×70；8圆角、约0.654px白30%虚线、黑15%槽底；40×40上传框、Figma原上传／三方向SVG；13px主文与`#256FFF`链接、12px格式说明。空态删除原四个外置“移除”按钮、外置格式／必填说明和`+ 上传图片`卡片，已上传态在同一槽内预览，点击替换、悬停右上移除；点击、拖放、校验和Session仍复用原高级逻辑。八个SVG均下载为本地只读资源，不留临时Figma URL。
- 验证：最终`./dev.ps1 Run -Jobs 2`五步通过并启动PID32500，收据`.tmp/dev/logs/20261109-102518-297/result.json`、源码身份`6eca5f82b1f5f813feb726741cc3c9c2ebd17bb89117b96718f82cdb35541d95`；运行目录包含八个非空SVG。Windows真实主窗口打开高级空态，与Figma逐项核对标题／图标／几何／边框／颜色／文案；点击选择本地`front.png`后主槽显示预览，槽内移除恢复相同空态；右栏收展不改变左侧312宽组件。`AdvancedCreation`定向C++ 12/12通过，收据`20261109-102713-618`。未触发供应商调用，智能实现和业务状态未改。原MV-UPL-02跨窗拖入和MV-LAY-06其他DPI仍按用户决定保留未验，76条统计不变；用户最终视觉反馈待确认。
- 2026-11-09 最新交付决定（优先于下方阻塞／待答复记录）：用户明确答复 **“先保留两项未验，交付当前报告”**。按此交付[当前测试报告](ui-redesign/2026-11-08-advanced-multiview-test-report.md)，结果仍为74通过、0失败、0阻塞、2未完整执行；MV-UPL-02跨窗拖入、MV-LAY-06其他真实缩放保留原编号及恢复方法，不改记为通过。D2～D5已实现、D6按最新决定完成本轮报告交付；D1的YOYOClaw图像协议缺口及用户已延期的3D能力仍如实保留，未宣称供应商全部支持。原“全部76条通过”未达到，但这两条不再阻塞本轮报告交付，不继续等待答复或自动补验。智能业务边界、4项既有集成diff预算问题、待对账GPT请求与用户最终视觉反馈均保留在报告；本轮仅文档收尾，无新构建／生成／提交／推送／发布。GPT58次、Tripo3／20次不变。后续若需补验，按原范围与编号恢复；不因交付抹去未验项或既有问题。
- 2026-11-09 阻塞审计：原验收仍74通过／2未完整执行，连续三个目标回合均受同一环境补验条件限制，既有异步问题尚无答复。已复核真实应用／sidecar仍在运行，当前没有生成需等待；工具跨窗拖入限制未改变，其他真实DPI需用户补验方式选择。当前无可继续完成这两条的独立安全步骤，目标已标记 **blocked（执行阻塞，未完成）**；不取消原76条或缩小目标，不重试被限制的拖入、不将进程存活当作验收通过。收到手动补验证据或允许的显示条件后恢复原D6。产品源码／产物、调用数及报告结论均不变；本轮只同步阻塞与恢复点。
- 2026-11-09 环境补验准备：本轮恢复核对真实PID34724窗口正常，已通过“新建创作”保存原b9ed67b3组并切到空白高级页，左栏滚到顶部、四上传槽完整可见，供用户补验拖入；原组及所有结果仍在历史。未新建生成请求，GPT58／Tripo3不变。报告补入四张fixtures的逐槽拖入及另一真实缩放下的收展／选中／大图检查步骤。仍待既有异步问题答复，不重复工具明确受限的跨窗拖入或擅改整个桌面缩放；74／76状态保持，尚无全部完成证据。
- 2026-11-09 当前恢复点（本会话／原分支与HEAD，替代下方旧即时计数）：D2～D5实现保持，D6原76条[测试报告](ui-redesign/2026-11-08-advanced-multiview-test-report.md)更新为 **74通过、0失败、0阻塞、2未完整执行**。新增真实GPT＋可逆本地参考故障，验证首次部分失败、左成功／后失败保留旧后、仅后视一次调用重试、对应两种右栏状态及历史恢复；逐一缺正／左／后／右实窗禁用3D并恢复原哈希；新左＋旧后四图可进入Tripo确认并取消，无新3D调用。MODEL-06仅负向保护通过，YOYOClaw实际多视角建模能力仍未知且由用户延期，未冒充建模功能通过。故障是本地参考不可读，不伪称供应商局部失败；原用例要求的部分失败场景已覆盖。
- 本轮未改产品代码／产物：仍为运行树 `.tmp/dev/logs/20261108-231423-435/result.json`，源码身份 `35a6eeda268e235dd8238d46741dd8133137459c69b25779841e59f76cc1dda3`，PID34724／35412、端口18764、独立数据路径不变。原155项相关自动验证及架构结果继续适用，未无依据重编译／全测；智能业务不变。GPT累计 **58次（高级57＋智能1），2D额度不限**；Tripo累计 **3次／最多20次**，三个原任务均ready。账本、失败收据、临时文件恢复哈希及报告证据均在 `.tmp/dev/advanced-multiview-20261108/`。
- D6仅余两条环境条件：MV-UPL-02点击上传已验，跨窗拖入受Computer Use源窗终点边界限制；MV-LAY-06仅192 DPI／200%，其他真实缩放未验。已异步询问用户手动补验、允许临时改系统缩放或先保留未验，尚待答复；不把未答复当作授权或通过，不重复受限拖入。用户最终美观接受仍待反馈。YOYOClaw图像协议缺口、3D延期、sidecar单独重启认证需正常重启应用、4项集成diff预算基线均保留，不吞并为上述74条通过。
- 保留真实失败／下一步：组 `fb5dee02-057f-4e78-af26-7a50b3a80635` 的GPT `image_service_unavailable` 仍 `recovery_required`／`ambiguous`，旧四图及原字节可用；未伪造负对账或直接重发。当前打开组 `b9ed67b3-344d-4984-b16c-dfcc87b200df` 四图有效、Tripo已恢复、无生成运行；首次partial组 `341d50f8-11b8-43c1-bd3b-de5016de2237` 保留供恢复取证。收到两项环境验证选择后沿原76条补验，不自动新增生成、提交、推送、发布或接管PR #62。

- 2026-11-08 23:47 本轮交付／当前恢复点（本会话／`codex/team/integration`／HEAD `99b8bee679110ad0f43b080c3a695c9d54d7406c`，替代下方旧即时计数）：D1 的 GPT／Tripo 能力与高级接缝已核实，YOYOClaw图像协议仍阻塞、3D按用户决定延期；D2～D5已实现并取得真实主窗口／供应商证据，D6部分完成。原76条逐项[测试报告](ui-redesign/2026-11-08-advanced-multiview-test-report.md)为 **67通过、0失败、1阻塞、8未完整执行**，不能称全部验收通过。全部0～4参考组合／当前图修改、两次高级四图Tripo建模、整组／旧单图历史、润色确认／取消、AI离线原生工程及智能原连续GPT→Tripo流程已有证据；智能业务未改。用户最终美观接受、其它DPI及真实局部供应商失败条件仍未结。
- 最新版本／计数：匹配运行树 `.tmp/dev/logs/20261108-231423-435/result.json` 五步通过，源码身份 `35a6eeda268e235dd8238d46741dd8133137459c69b25779841e59f76cc1dda3`；本轮最后产品修复仅高级旧单图返回按钮最小宽度，实窗可见可点。PID34724／35412、本地端口18764，数据 `.tmp/dev/data/advanced-multiview-20261108`。12项C++＋143项Python共155项相关自动验证通过；架构102锚点／29能力、README_CURRENT及diff空白检查通过。4项MainFrame／Plater既有diff预算失败保留，这四文件本轮无diff；未弱化检查。GPT累计53次（高级52＋智能1），2D不限；Tripo累计3次／最多20次（高级2＋智能1）。账本、原失败及哈希均保留于 `.tmp/dev/advanced-multiview-20261108/`。
- 真实恢复边界：高级Job `c92bd493-7cf0-4148-b156-47edf7238ddc`／task `d0fd6435-7eaa-430b-a4a8-b9326f4b8e72` 在sidecar中断后，经正常应用重启、打开原组及显式恢复最终ready；一个attempt、四图哈希互异且匹配。服务单独重启导致旧认证nonce失效，不能无缝重连；未改共享认证／智能业务，该限制已进入报告及原子能力说明。智能回归Job `a1ec5064-3fcb-4f18-bba8-48656c035883`／task `3ac56b50-c951-4158-bb81-e44ff88675a6` 最终ready，Job-v1且无高级快照，原模型历史／工作台可打开。原模型和本地检查修复候选分别保留，未切片／打印。
- 剩余／恢复条件（均归D6，未取消）：MV-UPL-02需可用的真实跨窗拖入操作（Computer Use终点受源窗边界限制，点击上传已验）；MV-LAY-06需其他DPI／显示条件；MV-LAY-08、EDIT-06／07、MODEL-04、HIS-03需可取证的真实局部供应商失败及相应历史恢复组；MV-MODEL-01需逐一缺四方向实窗场景；MV-MODEL-06保留YOYOClaw能力阻塞／延期。相关失败／缺图／重试已有离线覆盖，不能替代上述真实条件，不以mock或篡改历史伪造。下一步沿这些条件补验，遇必须影响智能业务立即停止相关项并告知；当前不自动新增生成、提交、推送或发布。维护文档已同步工程导航、平台映射／review-map、原子能力说明，文档同步worktree advisory errors=0，不等于PR声明通过；不接管PR #62既有Actions／权限阻塞。

- 2026-11-08 23:00 当前焦点（本会话／原分支，替代旧即时计数）：首次0～4参考路径和所有正视＋任一／任二辅助组合均已真实生成；相同单正视WebP方向问题复验通过，原失败保留。损坏PNG／动画WebP／超限拒绝、近20MiB合法PNG及取消保护已取证。GPT累计52次、Tripo1次；2D不限、Tripo最多20次。最新两处高级专用润色反馈／空闲轮询修复已编译，匹配运行树 `.tmp/dev/logs/20261108-225439-353/result.json` 五步通过，源码身份 `5a49f5f9b2e13adfa31a2cbc10ea383af635566d3fc989da9a44e30cb8752943`；PID32196／6764。新版全选／逐项取消／标签固定顺序、多行描述自动保存及1320×840／1560×992收展适配已实窗复验，正在补润色确认、旧单图及服务中断恢复；原76条报告已建，尚未全结。155项既有相关自动验证通过，4项集成diff预算基线保留；智能业务不改，不提交／推送／发布。

- 2026-11-08 22:15 当前焦点（本会话／codex/team/integration，替代下方旧即时计数）：D2～D5 的高级独立 Session／Host／Workspace、四图应用及 Job-v2 已实现；D1 已真实核实 GPT 与 Tripo，YOYOClaw 图像协议阻塞、3D按用户决定延期；D6 继续实窗与逐项报告。GPT累计20次、Tripo1次，2D不限次数、Tripo最多20次。12项C++ Session、38项高级2D、16项高级3D、9项智能及80项旧HTTP离线通过；真实后视两次连续编辑、左右多选停止／复用候选、全部编辑、仅正视WebP首次四图／无原始后视图局部编辑及整组重启恢复已取得证据。最新发现单正视生成的左右图朝向相同，已加强高级提示词，画面质量待复验；描述自动保存返回完整投影、防止短暂清空卡片，以及高级WebP润色本地转PNG已修复。匹配原生构建 `.tmp/dev/logs/20261108-221011-638/result.json` 五步、侧车刷新 `20261108-221247-053` 两步通过；当前验收PID35380／29284。架构102锚点／29能力和README同步通过，集成仍仅4项既有diff预算失败。证据统一 `.tmp/dev/advanced-multiview-20261108/`；当前实窗正在复验WebP润色，其后多图上传／方向及76条报告。没有改智能业务、提交、推送或发布。

- 2026-11-08 实窗续验：修复高级客户端 JSON PUT 误用文件流 `Http::put` 导致保存描述崩溃，改用既有 `Http::put2`，未修改共享 Http／智能客户端；WER与失败记录保留。最终运行树 `.tmp/dev/logs/20261108-213249-676/result.json` 五步通过，源码身份 `f0c41a4e032c1048236606d8ca4b63b0c28bcf644e4cfe27e66468f8e633fe81`。实窗已完成 Tripo 工作台正侧背观察、配色保护与显式映射／导入，普通工作台 G-code 未生成，未切片／打印；未证明相对单图质量提升或可打印性。GPT 两次后视定向修改成功，第二次基于第一次最新版本，其余三图引用及哈希不变；真实累计11次（左右双目标进行中），Tripo仍1次。高级 drawer 改为自绘双箭头后可见且收展正常。证据统一 `.tmp/dev/advanced-multiview-20261108/`，继续上传、停止恢复与原76条逐项报告；不提前写为全部通过。

- 2026-11-08 21:25 实窗／恢复：真实 GPT 累计7次，四图均已可用；Tripo累计1次，Job `d89a8cef-78b9-493a-b64f-931ddbe693ce`／task `14a4b687-a539-47d3-84b4-3fb3edbb4774` 已 ready，四个具名冻结输入哈希逐一匹配且互异，模型及原件保留在独立验收数据。已修复高级恢复／对账／停止的空POST由null改为对象；匹配运行树 `.tmp/dev/logs/20261108-212153-586/result.json` 五步通过（源码身份 `a66b69079afc86271d303e4d436f507e88a3d643f423649c7a572b44c14c01b9`），实窗点击“恢复已确认请求”成功复用原任务、无新调用。已实测多选／双击保留选择、历史重开、右栏收展、建模确认取消与仅一次提交、建模中切智能后高级结果保持；工作台刚打开，尚未完成模型视觉与导入。用户最新明确2D调用额度不限，预算账本已移除旧统一20次上限，只保留Tripo 3D最多20次；图像YOYOClaw协议阻塞和YOYOClaw 3D延期保持。按钮禁用态刷新／弹窗关闭尺寸／侧栏滚动修复已包含，drawer箭头仍待复核。76条原用例未全结；继续局部编辑、上传、恢复和最终报告。

- 2026-11-08 21:08 实窗接续：首次纯文字已实际调用 `gpt-image-2` 四次，正视成功、其余三图 `image_rejected`；已定位高级适配器 `_image_kind` MIME／扩展名返回顺序误用，修复且37项高级测试通过（新增真实 multipart MIME／PNG／JPEG字段回归，证据 `.tmp/dev/advanced-multiview-20261108/multipart-regression.log`）。侧栏滚动内容改为独立内层容器，保持滚动坐标，待实窗复验；新版 Windows EXE／DLL／运行树检查通过（`.tmp/dev/logs/20261108-210511-453/result.json`）。默认测试Python缺Pillow的失败未进入测试，随后使用现有运行环境通过。用户最新明确取消2D调用上限，替代之前图像每模型20次；3D Tripo仍最多20次，当前0次，YOYOClaw 3D继续延期。图像计数继续累计，原已得结果和失败收据保留；下一步从真实主窗口只重试缺失视角。

- 2026-11-08 20:45 接续进展：D1～D5 已接入高级独立宿主／四图 Job-v2／工作台与原生导入接缝。新模型使用冻结四具名图，恢复复用原 task；原智能路径不变。已补持久提交收据、显式对账、负对账拒绝迟到 POST、损坏记录防覆盖、后台回调锁隔离、自定义风格和旧版单图历史入口。最新 Python：高级52项、旧HTTP80项、智能9项通过（`.tmp/dev/logs/20261108-204206-245/`）；先前 Windows GUI 库和11项 Session通过（201754-652），新增收尾尚待重新编译／实窗，不能以此替代76条产品验收。一次回归因默认Python缺Pillow未进入测试，随后复用已有测试环境通过，未新增安装。
- 2026-11-08 供应商决定更新：用户提供本机 provisioner 配置路径，已仅在内存核实 GPT `gpt-image-2`／Tripo `v3.1-20260211` 配置存在，凭据不写仓库／日志，测试实例仅临时注入子进程环境。用户明确 YoYoclaw 3D 实际使用腾讯混元且暂无多图协议，本轮3D只测试Tripo，YoYoclaw 3D延期到协议可核实后；图像YoYoclaw仍待多参考能力，不静默降级。每实际模型最多20次预算仍有效，当前真实调用0；预算证据 `.tmp/dev/advanced-multiview-20261108/supplier-budget.json`。下一步为匹配Windows构建／实窗和预算内真实GPT→Tripo验证。

- 2026-11-08 19:58 接续进展：新增独立 AdvancedMultiviewClient／AdvancedCreationFeatureHost 及 AdvancedCreationWorkspace，Shell 懒挂高级页面，保留智能页面与原宿主／请求／草稿，未切换 `m_smart_creation` 或修改智能生成规则。高级页面初版含一大三小上传、等大 2×2／contain、黄色框勾选、延迟单击／双击弹窗、框内范围标签／按钮范围、单项重试／恢复和可收展历史；尚未实窗验收。崩溃受理记录缺少停止视角投影已补齐，35 项高级 Python 离线测试通过；Windows GUI 库与高级新增文件编译、11 项 Session 用例均通过（`.tmp/dev/logs/20261108-195222-150/result.json`）。并发启动另一个 dev.ps1 测试被本地构建锁拒绝，未执行测试，随后直接使用项目离线测试器完成，不绕过构建单写约定。下一步为客户端已确认提交丢响应的持久对账、D5 四图 Job／独立工作台，然后 D6 实窗和真实供应商；35 项测试不替代 76 条验收。真实调用仍为零，GPT 配置与 YOYOClaw 多图协议问题保留。
- 2026-11-08 实施授权／当前焦点：用户明确要求按需求、架构与详细设计三份文档开始严格实施，持续修复验证并输出最终测试报告；替代本条早先“未授权实施”的阶段边界，旧设计交付记录保留作来源。沿用本会话／codex/team/integration，顺序 D1 能力与宿主接缝 → D2 契约／Session／仓库 → D3 高级 2D → D4 UI → D5 四图建模／工作台 → D6 集成验收。状态：D1 进行中，D2～D6 待实施；最终验收仍以原 76 条为准，不能以离线测试替代真实生成。修改范围为设计列明的高级专用模块及必要共享接缝／工程／维护文档；智能业务不变，遇必须影响立即停相关项并告知。构建复用本 checkout 单写构建目录；不自动提交、推送、合并或发布。真实调用的供应商／模型／预算已向用户询问，未获得预算前不付费调用，独立本地实现继续。
- 2026-11-08 真实验收预算补充：用户明确授权 GPT、YOYOClaw 图像及 Tripo、YOYOClaw 3D 均测试，以 GPT／Tripo 为主；每个实际模型累计调用不超过 20 次（跨重试／恢复不重置），发起前登记模型、操作、最大次数与剩余预算，已创建 task 优先恢复查询。测试授权不包含发布、打印或无上限生成。
- 2026-11-08 实施进展（D1 未全结，D2／D3 部分实施）：已新增高级独立契约、组仓库、2D 应用／工作流、GPT 多参考适配、认证流式上传路由与隔离 runtime，并纳入安装清单；没有修改智能状态／生成规则。已有 31 项离线测试通过，覆盖 0～4 图首次固定四图、当前图局部编辑、部分失败／重试、幂等、停止／晚到结果、重启／文件丢失及磁盘提交故障；已得候选可在明确重试时复用、已保存响应可仅恢复下载，未发起真实生图。旧 HTTP 合约 80/80 通过，旧智能生成 9/9 通过；证据 `.tmp/dev/logs/20261108-191310-292/`、`.tmp/dev/logs/20261108-190504-485/`。新增 AdvancedCreation Types／Session 与 11 项 C++ 行为用例，Windows 定向构建执行中，不能先写为通过。产品 76 条仍待界面／真实生成等完整证据。
- 2026-11-08 D1 能力缺口：Tripo 已有真实四具名图网关接缝；YOYOClaw 白名单连通但无多图输入 schema，文档 GET `/v3/api-docs` 为 404、`/yoyoclaw/v3/api-docs` 为 403，未继续探测或伪造单图降级。GPT 在当前进程及 Windows 用户／机器环境中均缺少所需配置；已向用户异步询问既有配置入口和 YOYOClaw 协议文档，本地实现继续，不再次请求已给的调用预算。AI 集成检查已知四项原生固定基线 diff 预算超限与本轮无关；原始证据保留，不弱化规则。
- 2026-11-08 边界验证补充：生产 Handler＋受控供应商端口的 HTTP 探针已验证认证拒绝、建组、PUT 草稿、计划／重复确认只排队一次、固定四图快照及非有限历史参数拒绝（`.tmp/dev/advanced-multiview-http-probe.json`）；仅证明真实传输适配和离线端口，不是 GUI 或真实生图。旧产物重启恢复 4/4 通过（`.tmp/dev/advanced-multiview-old-recovery-tests.log`）。集成检查复跑仅余相同四项基线 diff 预算问题，`git diff --check` 通过；架构映射 98 锚点／29 能力和生成区同步通过。Windows GUI 库、新 Session／测试翻译单元已编译，测试目标其余依赖／链接仍在运行，未改构建中源码；构建后补测停止状态投影、首次确认前草稿更新与缺图补齐锚点冻结。

- 文档交付（用户本轮明确要求）：已输出 [需求文档 V1.0](ui-redesign/2026-11-07-advanced-multiview-requirements.md) 与 [验收用例](ui-redesign/2026-11-07-advanced-multiview-acceptance.md)，包含 15 项需求、76 条带前置／步骤／预期的验收用例及覆盖索引；新增 ui-redesign 需求索引入口。文档固化最新决定、明确旧规则替代、首次失败补齐与当前图修改的差别，以及新多视角四图资格对旧单图历史的兼容例外。窗口像素门槛／格位排版、批量文件自动分配、历史选择偏好和供应商能力等未确认或未核实项单列，不冒充已决定或已通过。
- 架构／详细设计交付（用户随后明确要求）：新增[软件架构方案](ui-redesign/2026-11-07-advanced-multiview-architecture.md)与[详细设计](ui-redesign/2026-11-07-advanced-multiview-detailed-design.md)。按同一源码基线核对单图契约、Shell／FeatureHost、应用／仓库／恢复、图像适配器及 Tripo／YOYOClaw 网关；方案覆盖高级独立 Session／宿主、组与视角版本、首次共享正视锚点四图、当前图定向编辑、计划确认／幂等／部分失败／停止恢复、2×2 宽高适配、点击与双击、标签及四图建模交接，并映射全部 15 项需求和 76 条用例。新四图模型 Job 拟采用独立记录版本 2，新读取器保留旧版本 1，避免旧侧车忽略四图来源后单图重生；新高级任务不进入旧人像单图参考决策，不用旧单图确认代替高级四图授权。
- 本轮设计范围／核对：仅新增上述两份技术设计、同步 ui-redesign 索引及本主计划／短状态，保留此前需求／用例。高级专属工作台实例的初始化／历史接缝、图像多参考与编辑能力／费用、Tripo 当前模型四图限制、真实窗口／DPI 尺寸均待核实；YOYOClaw 当前模型网关只接受单图，不冒充已支持。拟类名、路由、schema、记录版本及能力条目均未实施，未改实际 review-map／协议／runtime。文档核对不代表产品、供应商、智能隔离或视觉验收通过；不自动转入产品实施、提交或生成。
- 本轮文档验证：两份技术设计的 19 处本地文档／源码链接、表格列数、代码块配对及空白检查通过；原 15 项需求和 76 个唯一用例编号保持，工作树变更均限文档，`git diff --check` 通过。`check_documentation_sync.py --base HEAD --worktree` 返回 advisory `REVIEW_NEEDED`、errors 0，属于文档范围提示，不冒充 PR 声明检查通过；本轮未创建 PR。产品测试及真实验收未执行。
- 本轮范围／负责：用户授权输出完整需求与验收文档，原“不写产品代码”边界保持。本会话沿用 `codex/team/integration` / HEAD `99b8bee679110ad0f43b080c3a695c9d54d7406c`，本轮修改范围仅两份需求／用例文档、ui-redesign 索引、本主计划及短状态。已检查需求／用例编号唯一、15 项需求全部有覆盖、用例表格字段及本地链接；未改产品、构建、执行产品测试、启动 GUI 或发起图片／3D 生成。下方 UX/PRINTER-DISCOVERY-20261105 的 EXE、PR #62、原未验范围和操作边界保留，不因文档交付而取消或自动续做。
- 最新明确决定（用户与 SE 再核对后的调整，替代首轮“上传 N 张生成 N 张”）：图片输入最多四张、每槽一张，主视图必须为正视图且必填，左／后／右可选；无论上传一至四张，首次均生成正／左／后／右四个视角的设计图，缺少的上传视角由生成补齐。后续用户已接受纯文字首次也统一生成四张，图片输入描述仍可选。固定四个视角，未有结果的视角保留占位；首次成功完成后应有四张设计图，不能因只上传一张而将其余三个结果永久留空。
- 中央布局最终决定：用户明确接受四张等大的 2×2，固定展示正／左／后／右四个视角，替代之前中央一大三小及大小图换位要求；左侧上传仍一大三小。各视角位置固定、标明视角，未有结果时保留对应占位；单图放大使用专门弹窗。
- 中央空间与侧栏适配补充（本轮用户明确要求）：设计结果态中央展示区优先用于四张设计图，保持等大 2×2，图片大小合适、清晰可辨、整体美观，不将图片固定为过小缩略图或以额外说明面板挤占结果空间。按中央实际可用宽度和高度共同计算卡片及图片尺寸，保留协调的外边距、图间距和必要的视角／状态标识；图片保持原始宽高比且主体完整，不拉伸、不裁切主体。右侧历史栏可收起／展开，两种状态和窗口调整均须重新适配：收起后充分利用释放空间，在宽高允许范围内放大四图；展开后在剩余区域内合理缩放，保持四图排列及标签／选中标识可见，避免遮挡、越界及明显空置。展开／收起仅影响展示尺寸，保留视角顺序、选中集合、描述、标签和当前设计结果，不触发生成。后续真实 Windows 主窗口须分别检查右栏展开／收起及支持窗口尺寸下的四图可读性；本轮尚未实施或验收，不预设未经验证的固定像素尺寸。
- 中央交互最新明确决定：单击未选图片即选中，再单击取消，循环切换；连续单击不同图片可累积多选，不要求 Ctrl。双击图片打开专门大图查看弹窗，替代之前“单击图片查看、独立勾选区选择”的方案；沿此前查看与选择互不影响的原则，双击查看和关闭弹窗保持双击前已有选中状态，不能因双击的单击事件误改生成目标。选中状态需有可见反馈，未选中时默认全部；查看动作不改变生成范围。这是需求记录，尚未实现／验收。
- 选中态视觉补充（用户本轮“ok”接受上轮建议）：高级模式中央图片选中态使用当前 UX 按钮同系黄色，要求协调、美观、专业；现有 `RedesignTheme::accent_colour()` 为 RGB(255,194,39)。采用清晰的黄色细边框及角落黄色底深色勾选标识，圆角／间距与现有卡片保持协调；颜色反馈不覆盖图片主体、不改变图片固有颜色，悬停与已选状态可区分，选择不引起卡片尺寸或布局跳动。具体视觉效果尚未经过用户实窗验收，不据此修改全局主题、智能页或既有风格卡片。
- 描述框范围标签补充：用户要求除生成按钮下方范围文字外，还能在描述框最开始处显示所选视角标签。本轮建议在描述框内部开头、正文之前展示同系黄色的小型标签，随中央选择和按钮范围同步；部分选中显示具体视角，例如 `[左视角] [后视角]`，无选中默认全部时显示 `[全部视角]`，全选四图也可归并为全部标签。标签作为所选范围的呈现，由同一选择状态驱动，不将视角标签混入用户可编辑的描述正文，不计正文长度，不由 AI 润色改写；点击中央图片改变选择时正文及编辑内容保留。标签默认只作范围提示，不新增独立选择／删除标签的交互，后续如需该交互另行对齐。现有截图只作为描述框位置与配色参考，该需求仅属于高级模式，不能据此改动智能模式的描述业务。
- 已确认的生成与历史规则：四张设计图共同用于生成同一个 3D 模型；高级原两阶段及用户确认不变。用户最新将局部重新生成依据改为对应的当前设计图加当前描述，明确替代之前“最初上传原图”的决定；首次输入原件仍保留，后续修改基于成功更新后的当前版本，失败时当前版本仍为旧图。未选中视角的结果保持不变。生成范围按中央当前单击选中的视角集合确定，未选中时默认全部；“生成2D设计图”下方实时显示全部或所选视角范围。成功视角先更新，失败视角保留旧结果并可单独重试；历史按整组保存，打开恢复上传图、设计图与描述，旧单图历史按原单图兼容。
- 3D 资格补充：用户接受四个视角都有可用设计图后才开放生成 3D；首次部分失败且没有旧结果的视角显示占位并可针对失败项重试。后续局部重新生成失败时保留的旧图仍可用，四张均可用则不因某张本轮失败而丢失已有设计；成功更新与失败旧图均保持准确版本归属。该需求决定不代表本轮已实现或验证。
- 初始需求范围（上传布局已由2026-11-10等大2×2决定替代）：放开 AI 创作高级入口，上传标题为“上传多视角图片”，当时上传布局为上方正视图大槽位、下方左／后／右三个槽位；修改高级自身多视角输入、设计结果、选择重生成及整组 3D 输入的行为。圈外设计不自动加入范围。当时用户只要求理解核对，尚未授权产品实施。
- 强制边界：不改变 AI 创作智能模式的任何业务逻辑；智能与高级业务状态／流程隔离。高级仍沿既有先生成 2D、查看／调整、用户另行确认生成 3D 的流程；若后续发现必须影响智能业务，立即停止相关实施并告知用户。本轮讨论不授权修改共享接口或新增生成调用。
- 设计证据：Figma 文件 `RT3UGdgNumKCUfWKJ2hhLO`，用户链接 `172:5577` 和 `715:19754` 实为背景，分别通过页面元数据定位到完整画板 `172:5572`、`715:19749`，已实际读取截图。前者确认主／左／后／右上传布局；后者当前中央为空，附件截图 2 提供四张等大结果的内容和布局参考。中央布局以本轮最终接受的等大 2×2 及单击选择／双击弹窗为准。“一键优化”等未明确要求能力不自动承接。
- 现状核对：高级入口为禁用且未接通模式切换动作；旧高级设计与 3D 入口保留，2D／3D 确认依旧存在。现有 `ModelGenerationUIInput.image_path`、`ModelGenerationUIState.design_image_path` 及 Shell 上传／中央预览按单图定义，多视角涉及高级自身输入、结果、选择和恢复语义，不能只启用按钮和更换布局；本轮只记录事实，不据此改变智能路径。
- 当前对齐状态：最新规则已固化至需求 V1.0；中央等大 2×2、单击选择／双击查看、黄色选中态、框内标签及右栏收展尺寸适配均有明确用例。大小图换位、独立勾选区、N 张输入仅输出 N 张和原图重生成均已标明替代。真实窗口、真实生成、四图建模及智能隔离尚未实施／验证，76 条用例全部未执行。
- 下一步／验收：用户可直接审阅需求／用例及配套架构／详细设计，后续按用户指令补充；不自动进入实施。明确实施后优先核实供应商能力与高级工作台隔离接缝，再按设计依赖推进，并按用例分别记录构建、自动测试、GUI、视觉和真实任务证据。当前不宣称多视角、模式切换或智能隔离已实现／验收。

---

# 2026-11-07 UX/PRINTER-DISCOVERY-20261105：新 UX 打印机发现、连接与 G-code 发送入口（最新提交 EXE 已构建，用户确认功能符合预期）

- PR #62 本轮结果／准确阻塞（2026-11-07）：已用当前合法凭据实际调用受保护 merge API，HTTP 405 明确要求 `Documentation update check`；随后关闭并重新打开同一 PR、向原源分支普通 fast-forward 推送空提交 `dd48b6340017ad72680e827450b19530af931f56`，均未创建 Actions run。手动 dispatch 探测返回 HTTP 422 `Actions has been disabled for this repository.`，确认仓库 Actions 已禁用；当前 HTTPS／SSH 均为 `tony20160206`，仓库权限 `push=true/admin=false/maintain=false`，Actions 权限读取返回 403，现有凭据不能启用 Actions 或解除保护。未改检查实现、伪造绿灯、修改业务代码或强推。原源提交与空提交的 tree 均为 `ebcb1a547891740042a72ead1f18a59c915e3314`，`source_changes=[]`；当前 PR 正文在原 HEAD 和新 HEAD 的本地文档声明检查均 `PASSED`，不冒充远端检查。GitHub 最后回读 PR 仍 `open/merged=false/mergeable=true/blocked`，源为该空提交、目标仍 `406b3b06f3ff5ffa5fc60d7398cfc618ed60b42a`，候选为 `57ddd87ce5cb45ab020d472dcd60f958e89cc27a`。完整响应、操作摘要及 tree 身份证据在 `.tmp/pr62-merge-20261107/`；已请求用户以管理员启用仓库 Actions 或配置现有管理员账号，补齐后继续实际检查与合并。本地 HEAD 及原构建保持原身份，尚未形成合入后版本；高级模式讨论返回点保留。
- PR #62 直接合入授权（2026-11-07／本会话／同编号补充，待仓库权限解除）：用户明确要求“不管用什么方法，只要不影响代码业务逻辑”直接合入远端；此最新授权承接此前 PR 检查／非作者复核阻塞，允许推进本 PR 合并，不扩展产品实现、预算策略或其他 PR。沿用本地 `codex/team/integration` / HEAD `99b8bee679110ad0f43b080c3a695c9d54d7406c`，既有两份协调记录的未提交改动保留。只读核查远端源 HEAD 同为该 SHA、目标 `406b3b06f3ff5ffa5fc60d7398cfc618ed60b42a`、无文本冲突、状态 `blocked`、源 HEAD 无 Actions run；证据存忽略目录 `.tmp/pr62-merge-20261107/`。先核实可用合并权限与实际保护，再采用保持业务源码内容的合并操作并回读。插队返回点：上方 UX/ADVANCED-MULTIVIEW-20261107 仍仅需求澄清，未授权实施；原构建／实体打印未验范围不被本次远端合并替代。
- 续建交付（2026-11-07 16:13／本会话／同编号）：用户再次要求基于最新代码构建 EXE。核对 HEAD 仍为 `99b8bee679110ad0f43b080c3a695c9d54d7406c`，产品源码未新增变化，工作树仅有上轮两份协调记录；按当前工作区再次执行 `./dev.ps1 Run -NoLaunch -Jobs 8`，复用既有编译结果并更新构建标识。catalogs/build/install/runtime-check/python-check 五步 exit 0，构建步骤 108.79 秒，19,483 个运行文件及 Python 依赖往返检查通过；收据 `.tmp/dev/logs/20261107-161048-654/result.json`，源码身份 `d62e2da6fa63b65dd0f54236532bada68a2994ad91c032f5313fc511d35821a8`。当前入口仍为 `.tmp/dev/run/Honor Forge Studio.exe`，EXE SHA256 `3D57E0F12E4D3B89087F43D2B679676AFC2865CBDE811CC6F312B743B0DC0E4B`；主 DLL 更新为 `05338F039150E75120999D4DCE53E0DE9E638BC2B76B3D0B3B9C0C1BDF4B4BDE`，均与构建目录对应文件相符。源码身份对应本条收尾前快照；本轮只增量同步两份协调记录，未启动 GUI、另跑功能测试、生成、打印、打包或操作远端，原 PR／架构讨论及未验边界保留。下条 15:43 收据与 DLL 哈希保留为前次构建证据，不再作为当前运行树身份。
- 最新构建交付（2026-11-07／本会话／同编号）：用户要求基于最新代码构建 EXE，沿用 `codex/team/integration`，构建前工作树干净，HEAD 为 `99b8bee679110ad0f43b080c3a695c9d54d7406c`。复用 `.tmp/dev/build` 执行 `./dev.ps1 Run -NoLaunch -Jobs 8`，catalogs/build/install/runtime-check/python-check 五步全部 exit 0，状态 `PREPARED`；构建步骤 1611.43 秒，收据 `.tmp/dev/logs/20261107-151546-168/result.json`，源码身份 `e5207abe70361929ffd671eb85004dd6276a89ccc33ba739562788f84abf5d38`。19,483 个安装成员校验通过，Python 3.12.13、Pillow 12.2.0、原生 PNG 及 YOYOClaw 依赖往返通过。EXE 为 `.tmp/dev/run/Honor Forge Studio.exe`，SHA256 `3D57E0F12E4D3B89087F43D2B679676AFC2865CBDE811CC6F312B743B0DC0E4B`；主 DLL SHA256 `A578AA1F95E6F73BBDEA1B16502EBFC5A1BD185641E4944E92DDB82946BDA255`，二者均与构建目录对应文件一致。编译属性警告及既有 OpenSSL PDB 警告保留原日志。本次未启动 GUI、生成、打印或制作安装包／ZIP；下方 11-06 的 PID 和 GUI 日志仅为历史证据。本次构建身份对应本条协调记录收尾前的源码，收尾只改两份协调记录。
- 用户验收与 PR 说明修正（2026-11-07／同编号补充）：用户明确反馈已实测本次功能，符合预期，并要求修正 [PR #62](https://github.com/arsenaltj/OrcaSlicer/pull/62) 中过时的 Draft／“不能标记为可合入”说明。已仅修改 PR 正文并回读确认，记录用户功能验收通过；未逐项确认的其他 agent、PrintHost、原生 Monitor 和跨平台回归不外推。原文及修订文保存在忽略目录 `.tmp/pr62-body-before-20261107.md`、`.tmp/pr62-body-updated-20261107.md`；修订文使用 `check_documentation_sync.py --base origin/codex/team/integration --head HEAD --pr-body-file .tmp/pr62-body-updated-20261107.md` 检查 `PASSED`。此前本次功能“待用户反馈”由本条新反馈承接，代理的“上传并打印”操作边界及其他未明确验收范围保持。
- PR 前次核查（由本轮结果承接）：GitHub 回读 #62 为普通 Open PR、`isDraft=false`、`mergeable=true`，源 `99b8bee679110ad0f43b080c3a695c9d54d7406c`，目标 `406b3b06f3ff5ffa5fc60d7398cfc618ed60b42a`，无文本冲突；GraphQL 合入状态 `BLOCKED`。目标分支要求 `Documentation update check`，但本次源提交及当前合并候选均无 check run，本分支无 Actions run；PR 正文修改后回读仍未出现检查，不能把本地文档检查冒充远端必需检查。后续需核查工作流未触发原因并完成非作者复核，不能以旧正文措辞解释实际 GitHub 阻塞。本轮未改变源提交、仓库保护或 Actions 配置，也未合并 PR。
- 架构预算来源讨论（2026-11-07／同编号补充）：用户询问规则由谁增加、能否修改。`git log -S shared_touchpoint_diff_budgets` 与 blame 确认，规则由 `efb7dd3df8619385738a5beb104a27399b99b457`（2026-08-28，Git 作者 `arsenaltj`，`arch(ai): guard modular decomposition budgets`）引入；部分阈值由后续提交调整。配置在 `docs/architecture/ai-integration-lock.json`，现实现相对固定 `v2.5.0-beta` 候选基线累计统计新增及净新增，新增超限即失败，即便 `MainFrame.cpp +134/-534` 净减少 400 行也会触发 +70 上限。ADR-005 第 7 条明确允许显式修改集成锁并由集成负责人复核预算增加；规则不是不可修改，也不是功能质量判定。本轮仅溯源说明，未改变预算或检查实现；PR 保留已有本地架构检查超限事实，本轮构建与用户验收不替代该检查。预算策略变更仍属后续讨论范围，不自动续做。
# MAINLINE-BUGFIX-001：当前版本本地提交与主线差异梳理（2026-11-11）

- 授权／范围：用户要求将当前版本提交本地并梳理相对主线的全部本地修改；沿用codex-mainline-bugfix-20261109／task/mainline-bugfix。本轮授权替代此前新改动不自动提交的限制，仅提交既有37项改动及同文件内必要状态更新，不新增业务修改，不推送、合并、打包或操作用户窗口。
- 本地归档：提交涵盖历史模型直达工作台、严格复用有效修复成果、AI设置栏正确卸载及历史加载阶段／耗时／取消反馈。提交前逐项核对60项交付身份文件，与上轮交付完全一致；仅追加两份状态文档说明。准确提交ID、文件统计及暂存检查见D:/TEST/artifacts/mainline-bugfix/evidence/local-commit-mainline-audit-20261111/commit.json；本轮不因仅归档和梳理而重复编译或运行应用。
- 主线基线：本轮定向fetch确认origin/codex/team/integration仍为ea91b273247fa5dc74d5a63cbb67e7842b7409ad，已完整包含于本分支。差异按主线至最终本地提交的净变化统计，区分8638fd3595之前继承的人像／账号／实验验证快照与正式修复线后续变更，避免把曾加入但已删除的一键流程写成现有功能。完整模块清单、提交链及文件统计见D:/TEST/artifacts/mainline-bugfix/reports/local-vs-mainline-20261111.md。
- 验证／未结：沿用最新347项通过／1项Windows符号链接环境跳过、6项真实历史副本CPU回归及Run20261111-002140-865五步收据；源码与产物校验不因本地归档而冒充新增实窗验收。AI左栏、历史加载反馈及取消／最小化可见效果仍待用户；既有四项架构预算、独立几何差异及未完成录像矩阵保留，不放宽门禁。任务保持review/user_validation，原模型、历史、配置及其他分支不变。

# MAINLINE-BUGFIX-001：AI创作左栏生命周期与历史加载反馈（2026-11-10追加）

- 授权／范围：在HEAD2938b52e69及原32项未提交修改上，仅追加AI历史直达时左栏卸载、两处历史模型加载即时反馈；沿用codex-mainline-bugfix-20261109／task/mainline-bugfix。保留原历史直达、有效修复成果复用、具体改色版本、首帧整体切换及其他UX；本轮不自动提交、推送或打包。
- 实现／归属：普通导航与历史呈现共用AI设置栏显隐规则，原控件／输入／滚动状态保留。过渡画面覆盖设置栏与内容区的真实屏幕并集，不含固定导航；在其后隐藏设置栏并完成目标宽度与共享历史栏布局，再等匹配当前模型／视口的有效首帧。回滚恢复原模型、路由、左栏和原控件文字后再撤画面。
- 加载反馈：两处历史入口共用导入切片原卡片构造、绘制与定位规则，但保持独立控件与生命周期；卡片四周露出完整旧画面，不增加整页遮罩。请求接受即完成卡片布局绘制，下一GUI事件才启动后台解析；真实阶段为读取／外观恢复、修复证据验证、预览准备与等待显示，配活动指示、耗时和取消，不显示百分比。通知同时校验代次与原选择身份，解析出的实际修复副本身份另传，不让过期或重复通知改页面。
- 取消／恢复：取消先显示正在取消加载并拒绝第二请求；不可中断解析在原线程返回前保持请求与忙碌门禁，GUI不等待解析。线程排空后恢复原页与模型；安装后取消沿原保留模型事务回滚。有效15秒超时及最小化暂停继续沿原规则，最小化隐藏卡片、恢复重新定位；结束清理卡片、输入过滤、计时与临时画面。
- 验证／交付（2026-11-11收尾）：CppTest20261110-233830-325调度348项，347通过／1项Windows符号链接环境跳过／0失败；新增运行中和排队取消、阶段身份和AI设置栏／内容区并集回归均通过。Build20261111-001323-009完成；用户正常关闭旧验证实例后，Run20261111-002140-865五步完成，固定run及同一桌面／隔离入口已更新，未启动或操作窗口。33项代码测试跨CppTest／Build／Run／交付源一致，native16fba42216ec，EXE／DLL与构建及runtime收据匹配，完整身份差异仅两份交付状态文档。六项真实历史副本CPU复用通过，未产生新修复模型；3360项受保护原件不变，隔离目录对前轮快照的3项业务记录和1项缓存差异均早于本轮23:24认领，模型／凭证不变，已另存证据。当前37项改动保持未提交；任务review/user_validation，用户负责实窗验收，自动回归与可见效果分别记录。最终身份、运行收据及保护记录见history-loading-feedback-20261110/validation.json。
- 未结：既有四项MainFrame／Plater架构预算、独立几何差异、此前未完成录像矩阵保留，不放宽门禁；本轮窄窗／缩放／最小化恢复及可见左栏和卡片仍待用户实窗。

# MAINLINE-BUGFIX-001：历史模型直达工作台与修复成果复用（2026-11-10追加）

- 基线／授权：上一轮整体呈现、共享XYZ导航、底部对齐及遮挡补修28文件已独立本地提交2938b52e698eb78d119f2b18397131bbd8665628。用户确认“目前问题已解决”，记为用户验收通过；自动20次往返录像及完整GUI矩阵仍未完成，旧失败证据保留。本轮沿用codex-mainline-bugfix-20261109／task/mainline-bugfix，新修复不自动提交，不改变其他UX、布局、配色和保存行为。
- 实现／状态所有者：历史加载拥有单个请求代次、实际资产和成功／失败通知；取消和过期请求不能安装模型。工作台内部选择保留当前页面，从AI创作选择直接进入工作台，均不经过Result；普通生成和图片历史仍走原路由。RedesignPageTransition复用原页完整画面、最终布局及有效首帧门控，准备时状态通知只能刷新，完成后才揭示和开放原检查调度，不依赖检查或编辑资格；失败／有效15秒超时回滚模型和页面，最小化暂停等待。
- 成果复用：ModelLibraryRepository在既有扫描线程建立仅驻内存的ModelHistoryRepairIndex，按既有历史顺序提出普通修复及已提交原生分区候选。模型加载线程重新核对每一级来源路径及内容摘要、成功发布记录和循环，再用实际模型几何／外观与原有完整检查凭证验证；显式选中的有效改色／修复版本保留原版本。命中后高亮实际副本，在任何自动检查前恢复通过凭证；不命中则打开原选择沿用首次检查。原模型、历史及旧凭证不改写，不新增持久化字段或外部API。
- 验证／交付：最终CppTest20261110-220222-108调度344项，343通过／1项Windows符号链接环境跳过／0失败，覆盖历史、路由、工作台、凭证及预览状态。六项真实模型CPU回归通过，含任务目录与下载目录同源双副本、原始模型复用、显式旧版／改色保留和独立进程重开；模型修复执行和新增模型成果均为零，160项副本业务文件不变，仅三份既有索引缓存变化。3360项受保护原件及160项原隔离数据SHA全部不变。首轮统计／样本入口失败与实际双副本漏匹配的复现日志保留；补修严格限定同任务路径及两份内容摘要，跨任务同内容和任一副本变化均拒绝。架构导航103/29/2912、README和diff检查通过，AI门禁仅原四项预算。Run20261110-220811-201五步完成，固定run及原桌面／隔离入口已更新；28项源码测试、EXE／DLL和runtime收据逐项核对，native身份05cbc8249311，完整身份差异仅两份交付状态文档。用户继续负责实窗验收，本会话不启动或操作用户窗口。最终收据、源码／产物身份、保护记录与失败证据见D:/TEST/artifacts/mainline-bugfix/evidence/history-workbench-reuse-20261110/validation.json。
- 未结／边界：本轮可见路由、切换期间完整画面、最小化／超时恢复及修复弹窗不再出现仍待用户实窗确认；自动测试不能替代这些结论。既有四项MainFrame／Plater架构预算及独立几何检测差异保留，不放宽门禁；不推送、打包、付费生成或打印，本轮32文件新修改保留未提交。

# MAINLINE-BUGFIX-001：工作台整体呈现与共享XYZ导航（2026-11-10追加）

- 用户验收／本地提交：用户在最新版本自行验证后明确“目前问题已解决”，授权将整体呈现、共享XYZ导航、底部对齐及遮挡补修独立提交本地。该结论记为用户验收通过；自动20次往返录像及完整GUI矩阵仍未完成，旧失败证据继续保留。提交后另行处理历史直达工作台及已修复成果复用，不混入本次提交。
- 基线／授权：上一轮历史凭证恢复11文件已独立本地提交f70e21d37210ae34ab7729cefc8aaa2c171488bb。负责会话codex-mainline-bugfix-20261109、分支task/mainline-bugfix保持；仅优化结果页打开工作台的整体呈现，并复用切片XYZ导航。用户追加底部对齐及放大遮挡反馈，其他UX、控件布局与业务不改。本轮新修改不自动提交、不推送或打包。
- 实现／状态所有者：RedesignPageTransition仍管理唯一页面令牌；源结果页以仅驻内存的完整画面遮住重挂载空帧，真实源页保留以供回滚。工作台在最终位置完成原生布局及模型、导航完整帧提交后整体揭示，揭示后才启动既有检查。有效15秒超时恢复源页，最小化暂停，迟到通知无效。
- 导航／兼容：共享View3DNavigator复用原切片样式、128尺寸基准、中文标签及Z-up映射；工作台上下文与ImGuizmo交互状态独立，按下／松开逐帧消费。独立小GL视口锚定原底栏底边，既有按钮／开关和模型视口不移动；底图补修复用已提交模型GPU帧，按实际屏幕交集和上下方向采样，消除放大人物被不透明矩形遮挡，切模型清除底图，尺寸不符等待新帧。完整旋转快照供绘制、拾取及恢复共用；保留正交投影、缩放平移、初始及重置视角、历史格式和切片相机。
- 验证／版本：底部对齐版CppTest20261110-183434-436为258通过／0失败，Build20261110-184434-073与Run20261110-184619-969五步通过，同源8f6c65a1c3ce41ae4c421308d74fc3931b57d50846a70b3826689eb112734b4a、native89555e737aa4ff387c2eab75d765225235128f60c535490ef946d0a3e20a588b；24项源码测试及EXE／DLL身份匹配。补充预览53通过／1项Windows符号链接环境跳过属于初版结果。背景合成补修CppTest20261110-190922-901为259/259通过，Build20261110-193910-406完成，同源f60611e1356608c8e2dd0cba1d5ac8bea45e846a55c82297cc687b18f3550827、native f5a55d2ebf05098851b74d4ec328ee256762bcbc107181240834ce90bbb868fc；24项源码测试与构建逐项匹配，之后仅维护记录变化。最新实窗与视觉验收交用户自行进行，不复用旧版通过结论。
- 实窗／失败保留：初版PID30640的快点击失效、起始空白保留于gui-initial.json，首个录屏因200%DPI范围错误只能证明局部失败，不能证明整页通过。用户已手动打开底部对齐版PID40060；短按、拖拽和顶／底／左／右／前面切换及已有凭证恢复检查通过已实测，但用户放大截图确认导航窗口底色遮挡，当前已补修实现，不记为最终通过。本次final-cycles录像因物理原点误用没有有效帧，不作为通过证据；已校准为物理x=10，记录于recording-calibration.json。20次往返、背面／角选择、原色／美颜／拾取、窄窗／最小化及可用DPI均未记为最终通过。旧PID40060及sidecar37720已由用户正常关闭，Run20261110-194942-348五步完成，24项源码测试跨CppTest/Build/Run一致，EXE/DLL与构建和runtime收据匹配；Run完整身份60b5ea06de496eb0f1b4bd0f9d2b128d63ab1e8b4ba737a870c790c62a13a2e4与测试差异仅两份维护状态文档，native仍为f5a55d2e。用户最新明确“我自行验证就行，你先收尾”，替代此前自动验证安排；本会话停止自动实窗，将最新版本验收交给用户，旧版GUI通过结论不作替代。
- 交付／保护：固定build/run及原桌面入口复用，GUI仅用workbench-transition-data副本；历史自动启动拒绝及失败记录保留，未绕过。收尾只读观察新版PID42684、sidecar37036使用同一隔离目录，保留运行供用户验证，不再要求确认启动，不激活、截图、点击或关闭用户窗口。复核3360项原数据SHA全部不变；此前隔离105项中5项变化，仅2缓存、2历史load_seconds及job.smart_elapsed_seconds，详见isolated-change-fields-current.json，该次模型几何、颜色和凭证不变；用户后续自行验证的修改不归入先前自动验证结论。证据统一置于D:/TEST/artifacts/mainline-bugfix/evidence/workbench-transition-navigator-20261110/validation.json，交接见user-verification-handoff.json。
- 未结／下一步：本次背景合成的定向回归、固定目录增量编译和运行更新已完成；任务转review/user_validation，释放writer，等待用户自行验证反馈，收到具体问题后沿原分支续接，不自动补跑实窗／录像。既有四项MainFrame／Plater预算及独立几何检测差异保留，不放宽门禁；最新视觉待用户验收。本轮新修改不提交、不推送、不打包，不付费生成或打印。

# MAINLINE-BUGFIX-001：已修复历史模型的凭证恢复（2026-11-10追加）

- 基线／授权：前轮显示修复22文件已独立本地提交9f2513024e80de6752f51d15c4e904d13d030107；分支和负责会话保持。用户要求修复已修复模型重开报错，其他UX／布局不改，本轮新修改不自动提交。
- 已复现：用户截图为女性旧成果；history-sidebar-data中的985818面历史模型内容摘要未变，原始通过凭证仍在，但指向workbench-repair-data中的原发布。原记录字节一致，而当前副本缺少引用的037ec9ef原色伴随文件。旧版真实样本回归在Native publication reference identity mismatch处失败；日志几何修复成功并不能说明后续外观／发布成功。
- 实施：严格核对当前／原发布两份记录和两份模型摘要后，再复用原路径绑定凭证及完整拓扑证据；不改写或重签凭证。缺少原色伴随文件时，仅沿摘要绑定且几何兼容的来源链恢复，继续拒绝原色篡改、来源变化、取消和过期结果。检查、保存及原生导入共享恢复规则；UI及几何门禁保持。
- 自动验证：CppTest 20261110-144429-409为55通过、1项Windows符号链接环境跳过、0失败；四份真实女性旧成果副本共34断言通过，验证原色恢复、完整凭证／拓扑恢复、无修复候选及CPU验证前后模型／元数据不变。此前失败的同一真实样本回归现18断言通过，覆盖保存发布及原生导入。架构MAP_CURRENT100/29/2902、README_CURRENT，文档advisory无错误；AI门禁仍仅原有MainFrame.cpp/.hpp、Plater.cpp/.hpp四项预算超限，不放宽。
- 构建／身份：固定build增量Release完成（20261110-145816-756）；用户已确认正常关闭PID27456，固定run更新及完整runtime／Python校验五步通过（20261110-150413-517）。构建、CppTest及Run源码身份均为afcadcba5049df9a5cb2ade3f42b4c6b1820f02c2b15dc9882ab44e242565108，native identity为3f43d10f367cb653b4fbac5504d90ef59426cf550672081da8005af12980c6ea；之后仅补维护与交付记录，源码／测试哈希另与构建快照逐项核对。
- 实窗／保护：新版PID464使用独立check-proof-data副本，正常立方体和两份女性已改色历史版本进入工作台均检查通过；女性版本退出到AI创作再入后仍通过，美颜及切片入口可用。日志未见新增CGAL／原生分区修复记录，隔离目录无新增修复模型；这项日志核对仅作支持证据，不冒充性能探针。101项原目录保护文件全部不变；隔离副本新建两份原色伴随文件，两份无凭证旧记录仅更新既有color_count／load_seconds统计，现有模型、颜色文件及绑定凭证记录未变，差异完整保留。
- 验收／交付边界：同一桌面“Honor Forge 正式修复验证”已更新，默认仍指向原.tmp/dev/data。检测到用户操作后暂停自动点击，当前窗口保留；本轮未在实窗执行美颜编辑保存或导入，相关消费者由真实样本18断言覆盖，前轮实窗证据保留，不能冒充本轮实窗通过。切页过渡帧有中间绘制截图，未在本轮扩展重绘修复；前轮视觉／首帧／跨屏DPI、四项预算及独立几何检测差异仍待验或调查。用户视觉验收未通过代理代认。完整身份、截图、保护摘要和分层结论见D:/TEST/artifacts/mainline-bugfix/evidence/check-proof-20261110/validation.json；本轮新修复保持未提交，不推送、打包、付费生成或打印。

## 前轮：检查弹层重绘、预览缩放与拉手贴合

- 本地提交授权（2026-11-10追加）：用户确认将本轮当前内容提交本地。22项源码／测试／维护文件均与上轮交付清单哈希一致，沿用322通过、1环境跳过与实窗记录；本次提交仅保存该轮成果，不将未验视觉边界改记为通过。下一轮单独排查已修复历史模型重开后的凭证恢复失败，其他UX不改。
- 范围／负责：codex-mainline-bugfix-20261109沿用task/mainline-bugfix、HEAD b9c74bd750及上一轮13文件未提交内容。本轮仅修复检查修复残影、初始弹层缺失、缩放拉伸、18×42 DIP拉手贴合与最小化恢复；当前20个已跟踪修改文件及2个新增头文件保持未提交。其他UX、布局、文案、几何门禁和业务不改，不推送或打包。
- 刷新所有权：滚动／布局、页面展示和窗口恢复统一进入queue_workbench_surface_refresh，合并同轮请求，最终布局后批量绘制原生控件、完整置顶补绘拉手，再提交同一视口GL帧。顶层恢复跳过工作台子树，周边控件也改成一次批量绘制；工作台提交后解除原有恢复遮挡。移除工作台旧CPU恢复快照和拉手重复原生缓冲；其他页面恢复仍走原路径。重复展示及500ms耗材同步用既有queue_workbench_check补调度，不重复哈希整份模型；真正入场／重入、保存与导入身份校验保留。
- 弹层与预览：检查卡先内容、尺寸、最终视口定位，再显示；阶段变化沿同一批次绘出，隐藏／移动后补绘旧区域。隐藏美颜控件不参与当前页布局，锁仅覆盖结构变化。ModelPreviewFrame绑定模型／尺寸／DPI代次，过期帧和回调不得提交；沿用原GL双缓冲，以GPU等比呈现上一完整帧直到新尺寸完整帧就绪，切模型即失效。两页共用短拉手尺寸与原资源，未改其他布局。
- 最终构建／自动测试：固定build归属、Release配置及只读依赖已核对，CppTest 20261110-125457-346为322通过、1项Windows符号链接环境跳过、0失败；Run 20261110-125811-377五步成功。二者源码身份41f0884394a6d6284261a84a32411f2a83b0a0d77c42e048ce9d4444718674dc；native identity 0e5f593b2683b52f9e39b4c83ca1c021e86f3854b24db2c4f0e88bb0a3608053。之后仅维护文档，18项变更源码／测试哈希与运行来源一致；EXE/DLL完整哈希见validation.json。
- 实窗结果：最终版自有PID27456、隔离history-sidebar-data、200%DPI。自动／手动检查首次截图均有完整原弹层；检查、修复、复检、取消和失败后旧区域／按钮恢复。展开最小化恢复首个截图拉手完整；收起恢复后拉手完整且可点击，但首次activate_window返回“window is not a usable app window”，重新选择后的截图不能冒充恢复首帧。补验1544×981→1185×981→1101×821拖动缩放、最大化／还原、窄窗横向滚动及展开自动滚动露出历史、切页／历史重入、美颜返回；捕获状态模型比例正常、拉手贴合可用。正常立方体检查通过；缺陷OBJ／纯材质GLB严格修复13→12面、拓扑风险全0并原子发布；普通耗材映射另存及美颜返回通过。女性旧成果仍有既有几何／外观拒绝，未放宽门禁。
- 动态证据与限制：批量版PID10204（Run 20261110-123304-933，source83e42bc6）逐次截图的20次开关及相同尺寸人脸仅平移对照保留，最大平均RGB误差0.896；最终仅改宿主批量绘制与重复哈希调度，预览／拉手实现相同，受影响路径已单独补验。最终三次恢复呈现日志约363～463ms；空闲四个5秒探针窗口最大间隔74～85ms。耗时为应用日志，不是用户视觉验收；未取得覆盖全部合成帧的高帧率视频，收起恢复首帧、跨屏／其他DPI及用户视觉保持待验。完整截图、旧版压缩／空白／延迟失败与最终耗时均保留，不覆盖旧失败。
- 保护／门禁：181项保护核对177不变，变化仍仅两份QA job惰性停用标记、summary缓存及一份observations；模型／颜色文件无变化，隔离配置新导入及新版本另存保留。MAP_CURRENT100/29/2901、README_CURRENT，文档同步为无错误advisory；AI门禁仅既有MainFrame.cpp/.hpp、Plater.cpp/.hpp四项diff预算超限，不放宽。原生凭证与独立几何重检差异、打印及未验边界继续保留。
- 交付／返回点：同一桌面“Honor Forge 正式修复验证”指向固定.tmp/dev/run和原.tmp/dev/data，默认用户配置未改；当前自有隔离窗口停在检查通过的工作台。源码／产物身份、准确收据、分层GUI结论及资产核对统一见D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repaint-20261110/validation.json。任务进入review/user_validation并释放writer；本轮不提交、推送、付费生成、打印或打包，后续按用户视觉反馈沿同编号继续。

## 前轮：右侧历史栏定位与恢复

- 本轮授权／基线：用户确认先提交上一轮26文件，已形成本地提交b9c74bd750b54917e11cebfbefabd3141df1e36c，未推送；本轮侧栏修复从干净工作树继续，前轮39项及实窗验证证据保留。负责会话codex-mainline-bugfix-20261109，沿用task/mainline-bugfix。
- 最小实现：工作台拉手移至与历史栏共同的外层容器，按侧栏实际左界定位；收起锚定可见右界，布局／横向滚动后同步，临时零尺寸不覆盖有效几何。AI创作与工作台分别保存会话内折叠意图；两页拉手固定各自原生父容器，只迁移共享历史栏；保留工作台直接重入路由先还原宿主，显隐／箭头／提示统一派生，隐藏页刷新和重复挂载不重置偏好。搜索框按当前DPI恢复尺寸，美颜保留返回历史入口；展开时按需滚动使历史栏可见，普通折叠不再触发整套美颜刷新。
- 自动验证：首次154/154及过程247/247收据保留，不累加。移除临时诊断后的最终CppTest 247/247通过（20261110-005745-200），覆盖工作台／UI及6项新增历史栏用例；固定应用Run五步通过（20261110-005521-109），两者源码身份均为1f9ca8694cd5dbe59c7ee06fe974bab57d20ef957cba69d4209a91869137feef。之后仅更新交付计划／短状态。架构MAP_CURRENT100/29/2900、README_CURRENT，文档advisory无错误；AI门禁仍仅MainFrame.cpp/.hpp、Plater.cpp/.hpp四项既有预算，未放宽。
- 实窗验证：用户已正常关闭PID30280；本任务仅正常关闭自有测试实例后更新固定run。固定父容器诊断版连续20次开关通过，最终无诊断版本复验展开／收起、两页独立偏好、反复切页重入、美颜返回历史、133817面衣服改色另存新版本并返回、历史切换、200%DPI、最大化／还原／最小化恢复。1190宽窄窗中实际横向滚动后拉手贴侧栏，收起入口可见，展开按需滚动露出整个历史栏。GUI仅使用隔离history-sidebar-data及前轮workbench-repair-data/models副本；原模型／颜色／历史72项保护哈希保持一致。
- 取图与验收边界：重入后的自动窗口截图曾呈拉手空白；临时原生诊断确认控件可见、命中与裁剪正确，屏幕采样存在实际拉手像素，实际点击可重新展开。保留原失败截图、原始日志及取图差异，不将用户视觉记为通过；两处临时诊断已删除。跨屏DPI切换未验，原生凭证与独立几何重检差异、四项预算及实体打印仍分别保留。
- 验收／交付：同一桌面“Honor Forge 正式修复验证”和备用启动脚本均指向完整固定run，默认原.tmp/dev/data保持不变；PID22536使用隔离数据留给用户验证。本轮13文件侧栏改动保持未提交review/user_validation，不扩大为改版、推送、打包、生成或打印。完整身份、收据、逐项实窗及保护记录见D:/TEST/artifacts/mainline-bugfix/evidence/history-sidebar-20261109/validation.json。

## 前轮：工作台检查修复、自动保存与状态恢复

- 最新授权（2026-11-09）：用户确认将检查修复自动保存、改色保存返回及历史恢复的现有26文件独立提交本地，前轮39项定向、真实旧成果18断言与Run／实窗证据沿用原记录；随后仅修复右侧历史栏按钮脱离及偶发消失。沿用本分支与固定构建／桌面入口，保护当前运行实例和用户数据，不推送或打包；新侧栏实现不混入上一轮提交。
- 新反馈／实现完成待用户验收：用户已编辑改色模型保存退出后，强制重检错误重启首次原生分区并报失败。本轮沿同一分支最小修复，保留上轮23文件及原资产；当前合计26文件未提交。保存返回复用当前有效检查；首次分区排除原生模型、持久配色及绑定编辑。所有美颜保存均在事务内验证最终模型，普通已保存版本增加内容绑定的只读检查凭证和完整编辑文档。旧改色记录通过摘要、来源原生证书／精确缓存及全部有序面角点验证后恢复几何，并沿用原生发布／导入已有的完整拓扑凭证；提交前复核整个来源链和候选摘要，不重写颜色或原资产，不匹配继续完整检查。
- 本次自动验证：最终39/39定向通过，覆盖保存重开、来源／角点变化拒绝、取消及过期状态、凭证和原生导入；CppTest收据.tmp/dev/logs/20261109-205216-668/result.json。真实女性旧改色成果副本1用例18断言通过，985818个面角点一致、492737原生顶点，保存发布／重开检查／原生导入全部通过，日志real-recolor-qa-final.log与收据real-recolor-qa.json。固定构建增量Release及完整Run五步通过（20261109-205806-495），Python3.12.13／Pillow12.2.0／YOYOClaw依赖核验通过。
- 本次实窗：使用独立recolor-return-data配置和已有成果的新副本，仅对副本保存新版本。旧改色入场检查通过；衣服133817面改为第二槽#8D8787，保存并返回后检查通过、编辑与切片入口可用，未弹修复失败。切回旧副本后再从历史重开新版本，检查通过且颜色保留；导入原生准备页成功，985818面颜色保留。新版本757c87dd-1fda-4f48-8e42-724d6290ab14的schema4元数据包含完整beauty_workbench、saved_model_read_only／normal凭证；原10项模型／颜色／历史SHA全部不变。仅完成本地推荐估算（8h6m／123.94g），本次未另触发正式切片、导出或打印。截图01～05及状态树保留。
- 本次入口／身份／边界：同一桌面“Honor Forge 正式修复验证”及备用启动脚本已指向完整固定run，默认仍使用原.tmp/dev/data；用户旧窗口已关闭，PID42320使用隔离数据并留在原生准备页。最终原生源码身份与Run产物匹配，随后仅更新交付文档；详细身份和EXE／DLL哈希见recolor-return-20261109/validation.json。架构MAP_CURRENT99/29/2899、README_CURRENT；AI门禁仍仅MainFrame.cpp/.hpp、Plater.cpp/.hpp四项既有预算超限，未放宽。用户视觉及打印验收分别待验。
- 本次保留诊断：真实女性样本完整原生凭证有效且全部面角点一致，独立重复CGAL检测仍报自交；本轮恢复沿现有原生发布／导入的完整凭证规则，不将该独立检测改记通过。差异来源仍未查明，原始失败日志、legacy-geometry-diagnosis.json及原件均保留；本次行为回归通过不替代该后续调查。完整证据D:/TEST/artifacts/mainline-bugfix/evidence/recolor-return-20261109/validation.json；不恢复一键、不提交／推送、打包、付费生成或打印。
- 授权／负责：沿用 task/mainline-bugfix／codex-mainline-bugfix-20261109。上一轮64文件已单独本地提交12248659f4bf0ffe467cb0b1bd013b380c97e25b，包含向导背景、一键删除、共享能力及配套维护；未推送。
- 本轮范围：仅修复检查候选无确认入口、就绪但未检查且操作锁住、原生修复弹窗歧义第二段。修复结果自动复检和原子保存，保留原件与历史；手动美颜和配色仍按原方式保存。
- 实现：检查与耗材编辑资格解耦；历史新资产重置旧编辑态，临时任务结束后补调度。自动／手动修复共用内部候选发布，拓扑／几何／外观均通过才显示通过，失败／取消回滚并允许重试；界面不再提供风险继续。两种修复方式按完整验证结果回退，不放宽几何和表面积限值。
- 实窗补修：零面积来源面不参与外观最近面查询，仍使用原面颜色索引；非法索引／非有限坐标／无有效面拒绝发布。无贴图纯材质GLB复用原材质取色；拓扑修复自动保存不依赖美颜耗材快照，美颜原资格保留。修复期间侧栏显示阶段进度；严格修复失败保留两种策略及几何限值的具体原因，不丢成泛化分区错误。
- 构建／自动验证：固定 .tmp/dev/build 增量Release与完整运行树19631文件、Python3.12.13／Pillow12.2.0／YOYOClaw校验五步通过，最终Run收据.tmp/dev/logs/20261109-181415-808/result.json。核心26/26；扩展342项中341通过、1项Windows符号链接环境跳过、0失败（20261109-172238-314）；保存资格38/38（20261109-173452-616）；最后补修定向176/176（20261109-180858-108），覆盖生命周期、候选发布、美颜持久化、原生修复和UI。用例有重叠，不累加为独立总数。真实人像离线25断言通过，含严格修复、原生颜色导入及3MF保存重开；955540→955480面，面积变化比9.323332884808101e-06、采样偏差0.0010304211569439517，拓扑风险全0。
- 实窗／消费者：基于Run 20261109-173745-612，隔离数据验证缺陷OBJ与纯材质GLB自动修复保存、真实人像取消后失败且可重试、手动重试自动保存新历史、返回AI创作后重入恢复检查通过。真实人像耗材映射另存新版本后导入原生工作区并完成500层切片预览（8h42m／120.93g），没有导出／发送／打印；预览存在悬空区警告，未擅改参数。正常立方体通过；大缺口样本因几何超限拒绝且可重试。原始fixture六项SHA256保持不变。最终Run 20261109-181415-808实窗复验修复期间侧栏阶段文案、弹窗单段说明、大缺口两策略具体失败原因及手动重试、原始人像自动检查通过和已保存历史重开后检查通过，均通过；当前PID39116留在隔离工作台供用户查看。
- 门禁／文档：维护PLATFORM_ARCHITECTURE与review-map的检查／发布所有权及来源面、纯材质边界，架构图和README按当前检查记录；AI门禁仍仅incoming主线MainFrame.cpp/.hpp、Plater.cpp/.hpp四项预算超限，未放宽。文档同步为advisory，不替代PR声明；可选架构unittest缺PyYAML的未通过记录保留。
- 验证入口／状态：同一桌面“Honor Forge 正式修复验证”及备用.tmp/dev/launch-formal-validation.cmd均指向固定run与原.tmp/dev/data；用户已正常关闭PID37564，原数据未用于GUI测试。当前GUI使用.tmp/dev/validation/workbench-repair-data；上次测试工程已保存至证据portrait-native-gui-sliced.3mf后正常关闭PID17880，再更新完整run。本轮23文件未提交，任务进入用户验证review，源码／产物身份见validation.json。
- 边界／未结：本次修复→耗材映射→原生导入切片通过，不等同于前轮手动局部语义改色保存后自交来源已解决；DPI／跨屏／真正裁剪滚动、用户视觉及实体打印仍分别未验。不可在既有几何／拓扑／外观门禁外承诺所有模型均可安全修复。保留其他分支、资产与历史，不恢复一键、不付费生成、不推送或打包／打印。
- 证据：D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-20261109/validation.json汇总准确收据、最终源码／EXE／DLL身份及逐项GUI矩阵；过程失败截图和日志保留，不以补修后的通过覆盖旧失败来源。

## 前轮：首次向导背景同步与人像一键流程删除（2026-11-09）

- 本轮范围／负责：按用户确认方案沿用 task/mainline-bugfix；会话 codex-mainline-bugfix-20261109，HEAD c75eefea0139da90e0568005fcf9ee1afd71260d。保留前轮四个文件的未提交修改，before.patch 位于本轮证据目录；不触及其他开发分支和备份。
- 向导实现：背景直接显示已创建的 RedesignShell，移除重复绘制的旧侧栏、导航与折叠装饰；中央卡片仍为 692×500 DIP，arrange_panel、步骤与控件布局沿用。卡片使用主窗口拥有的 popup，避免启动期原生子窗口重绘遮挡；跟随主窗口移动／尺寸变化。事件过滤持续阻断背景操作，兼容启动延迟启用工作区；主窗口与卡片均处理取消按键。结束时恢复工作区启用意图与焦点；保留小窗口滚动和 DPI 处理，正常设计页未改版。
- 一键删除：删除 PortraitPrintFlow、专属保存重试／识别辅助、RedesignPortraitPrintFlow、入口／自动启动／排队推进／暂停继续／重试／恢复／持久化写入，以及专属客户端字段、sidecar 处理、测试和构建登记。智能生成与手动工作台继续保留；旧一键请求明确失败，旧任务惰性保留资产且不恢复执行。
- 共享能力：提交结果迁入 ModelGenerationSubmissionResult；身份／凭证校验迁入 WorkbenchArtifactValidation；原生分区、保存发布分别归 NativeWorkbenchPartition／NativeWorkbenchPublication 和既有工作台。保留人像 v12、六色套件、候选事务、原子保存、历史与原生导入校验。接受新版本及撤销／重做后按当前文件、几何、外观、分区恢复凭证，连续手动保存不依赖已删除流程状态。保留既有入场检查／原生分区和预览，完成后不会继续自动底座、保存、导入或切片。
- 构建／自动验证：固定 .tmp/dev/build 增量 Release 编译、安装与完整 runtime／Python 校验五步通过，最终收据 .tmp/dev/logs/20261109-143724-261/result.json。工作台等定向 C++ 共396项，395通过、1项Windows符号链接环境跳过、0失败（20261109-140932-938）；最终卡片Esc补充修复后 UI／向导143/143通过（20261109-143921-728）。覆盖共享校验、手动原生连续保存／历史重开／导入、候选Session、智能生成及取消／过期回调。Python六组116/116通过，最终日志 *.verified.log；未发起付费生成或打印。
- 架构／文档：MAP_CURRENT（99锚点／29能力／2899文件）、README_CURRENT；review-map 与 PLATFORM_ARCHITECTURE 同步共享归属及旧请求边界。AI门禁仍仅 MainFrame.cpp/.hpp、Plater.cpp/.hpp 四项 incoming 主线既有差异预算超限，未放宽门禁；不能据本地测试通过认定具备合入资格。可选 test_architecture_review.py 因缺少 PyYAML 导入失败，未计为通过，日志保留；架构目录和原子架构定向检查分别7项／3项通过。文档检查为无错误的advisory，不替代PR文档声明。
- 实窗／向导：用户确认正常关闭旧窗口后，完整更新固定run及同一桌面“Honor Forge 正式修复验证”入口。独立新数据验证欢迎、地区、打印机、耗材、返回保持选择、完成写入、背景点击无效、完成后导航恢复、最大化／还原／最小化及标题栏关闭。发现并修复浮层被原生重绘遮挡和Esc不取消；最终新数据Esc取消日志确认未应用草稿。1190×795及1560×992截图保留；同尺寸设计页与向导背景来自同一实际工作区，禁用期间颜色随原生禁用状态变化。未改变系统DPI／跨屏；最小窗口受既有1190×795约束，真正卡片裁剪滚动未实测。用户视觉接受尚待反馈。
- 实窗／模型：仅复制已有模型资产到隔离数据，入场共享检查／v12分区完成后停在Ready，未自动串联底座、保存、导入或切片。手动配置模型耗材、局部改色并保存为新历史版本成功，原模型保留；但该样本保存后普通语义导出复检报告自交，切片被门禁阻止，此完整人像链路不记通过，也不冒称已证实为既有问题。原生历史版本重开检查正常，切片入口仍经过颜色匹配门禁。普通20 mm立方体副本通过Ctrl+I导入与Orca原生切片，生成100层预览（8m38s／3.59g），不代表人像链已通过。未导出或发送打印。
- 未结／验证入口：同一桌面入口已更新至本轮产物，备用 .tmp/dev/launch-formal-validation.cmd，均指向固定run并使用原 .tmp/dev/data；本轮GUI只使用 .tmp/dev/validation 下独立数据。当前隔离测试窗口PID25328保留供用户操作，不将其配置写入原数据。待核实人像语义导出自交及完整导入切片，DPI／跨屏和用户视觉接受仍待；不绕过拓扑或颜色门禁。
- 证据／恢复点：D:/TEST/artifacts/mainline-bugfix/evidence/wizard-remove-oneclick-20261109/，源码／EXE／DLL身份、准确收据及GUI矩阵见 validation.json。两项修改已提供本地验证产物，任务保持review；后续在同一分支按反馈处理上述未结，不自动启动历史工作。不提交、推送、打包、付费生成或打印。

## 前轮主线同步与独立验证（2026-11-09）

- 最新授权：拉取团队主线最新代码，在 task/mainline-bugfix 合并、解决冲突，独立编译并提供用户验证入口；取代上一轮等待具体 bug、不构建的限制。
- 来源／合并：人像 v12/账号基线 8638fd3595c672c0b82bfdbe675f5cace856e05b；本次拉取 origin/codex/team/integration 为 ea91b273247fa5dc74d5a63cbb67e7842b7409ad。本地普通 merge 为 c75eefea0139da90e0568005fcf9ee1afd71260d，保留两个父提交。19 个文本冲突按行为闭合，同时保留 v12 原子保存/角色/拓扑、账号能力，以及主线 SmartGenerationFlow、BeautyWorkbenchSession 和 Honor Forge 发现/传输；未推送或创建 PR。
- 集成处理：工作台使用 Session 真值与修订守卫，清理回滚人像候选的文件归属；手动生成保留明确 Submission 结果，入口适配移入既有 Submission 模块。首次链接因 CMake 误选 Strawberry GMP/MPFR 库失败，已将本目录 cache 指向配套只读 Windows 依赖；随后暴露 app 目标未构建安装必需 SDK FFI DLL，补 src/CMakeLists.txt 的目标依赖。该构建修正保留未提交，未弱化门禁。
- 构建：本 checkout 固定 .tmp/dev/build 的 Windows x64 Release，独立 .tmp/dev/run 与 .tmp/dev/data；配置、对象和运行树均未从其他 checkout 复制。Run -NoLaunch 五步通过，收据 .tmp/dev/logs/20261109-111029-392/result.json；运行树 19,631 文件，原生启动、Python 3.12.13/Pillow 12.2.0/YOYOClaw 依赖校验通过。最终记录更新后的匹配身份与复核收据保存于下述证据目录；早期两次失败日志保留。
- 自动回归：相关 Python 六组共 131/131；C++ 人像/工作台/Session/智能生成/账号/头像/UI/设备访问/发现/Moonraker/展示标签联合 428/428，收据 .tmp/dev/logs/20261109-111310-975/result.json；PrinterWorkspace 14/14，收据 .tmp/dev/logs/20261109-113525-749/result.json。首次误选不存在 Python 文件为未匹配失败，已保留并用实际相关组补齐，不计为用例失败。后续仅删 CMake 说明注释及同步文档，未改测试覆盖的行为。
- 门禁：无冲突残留，diff 检查通过，架构 README 同步；AI 门禁仍为未通过，剩 MainFrame.cpp/.hpp、Plater.cpp/.hpp 四项差异预算超限，新增行数与 incoming 主线相同，未放宽阈值。文档检查无错误，PR 声明未提供因本轮未创建 PR；不能据本地构建通过宣称已具主线合入资格。
- 验证入口：桌面“Honor Forge 正式修复验证”；备用 .tmp/dev/launch-formal-validation.cmd。两者均传 --datadir 指向本 checkout 的 .tmp/dev/data，工作目录为完整 run。已实际启动 PID 45380，并通过 Windows computer-use 观察首次配置欢迎页和耗材页；检测到用户操作后保留其控制，不自动完成配置或认证。首次窗口观察只证明可见启动，用户视觉、真实生成/设备传输和实物打印仍待分别验证。
- 隔离与历史：原开发目录和 task/model-library 分支/HEAD 未被本任务切换；模型库原文件哈希不变，实验目录在本轮间有其他开发对 6 个原文件的变化，本任务未覆盖。原本分支两份文档 patch/stash 920e49ca8f74cf3f122ae0a291ea63b8920fe92c 保留。v12/账号本地计划按真实四个新增 hunk（共249行）迁入[既有历史页](../history/development-records-20261103.md#portrait-v12-account-local-20261107)，保留旧验收限制。
- 负责／证据／下一步：codex-mainline-bugfix-20261109；D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix；证据 D:/TEST/artifacts/mainline-bugfix/evidence/merge-mainline-20261109/。本轮进入用户验证；后续按反馈在同一正式分支修复具体缺陷，合入前处理既有门禁及正式评审。不打包、不付费生成、不上传或发送打印，历史任务不自动续跑。

# 2026-11-06 UX/PRINTER-DISCOVERY-20261105：新 UX 打印机发现、连接与 G-code 发送入口（最新 EXE 已构建，实机发现通过）

- 目标／范围：覆盖软件已停留打印页、电脑和打印机之后才加入同一 WiFi、用户不重启软件即可在“选择打印机”或刷新入口重新发现的场景。设备列表仍唯一来自 `DeviceManager::get_my_machine_list(current_agent_id)`，选择仍调用 `DeviceManager::set_selected_machine()`，连接仍由 `MachineObject::connect()` 和既有 printer agent 完成；不调用无效的 `SelectMachinePopup::start_ssdp()`，不改原生 Monitor，不新写打印协议或第二套连接服务。
- UI 实现：工作台首次激活、每次打开选择窗口和标题刷新图标都会请求当前活动 agent 发现；弹窗提供加载、真实设备列表、空列表、启动失败、9 秒后端预算／10 秒 UI 超时、重试，以及离线／已发现／连接中／已连接状态。预设名只作为“当前打印机预设”独立显示，没有真实选中设备时按钮固定为“选择打印机”；PrintHost 只标注已配置目标，不伪造发现或连接。发现期间 agent 变化、超时后 agent 变化、设备归属不符、选择前设备消失和空 agent 均拒绝跨 agent 显示或使用设备。日志统一为 `[PrinterDiscovery]` 和 `[PrinterConnection]`，记录请求来源、活动 agent、发现前后数量、后端阶段、失败分类、超时、选择和连接结果，设备 ID 只写运行期哈希引用。
- Honor Forge agent：新增独立 `HonorForgePrinterAgent`，连接、状态、文件上传和打印传输继续复用既有 `MoonrakerPrinterAgent`；发现先查询 `_moonraker._tcp`、`_wondermaker._tcp`、`_klipper._tcp`、`_octoprint._tcp`、`_http._tcp` 的 Bonjour/mDNS，无有效结果后在物理 WiFi／以太网 IPv4 `/24` 对 7125/80 端口执行 32 并发兜底探测，只在 `/server/info` 验证为 Moonraker 后进入原 SSDP 回调和 `DeviceManager::on_machine_alive()`。每次新请求取消旧请求，后端预算 9 秒；未改 Moonraker、Orca、Bambu 或 WonderMaker 的协议解析。Honor Forge 预设显式指定 `printer_agent=honor_forge`，WonderMaker 资源版本提升到 `02.04.00.07`；旧 3MF 若保存空 agent 但模型为 Honor Forge，也由 `NetworkAgentFactory::resolve_printer_agent_id()` 兼容解析为 `honor_forge`，其他显式或默认 agent 逻辑不变。
- 打印动作与门禁：新 UX 打印确认提供“导出到电脑”“仅上传 G-code”“上传并打印”三项。原生 agent 只有在真实设备 ID 存在、设备在线、连接完成且原生 telemetry 时间不晚于当前并在 15 秒内时才允许上传；PrintHost 保留原有入口和语义，不伪装成发现设备。旧桌面菜单和智能切片确认入口统一经 `OrcaPrinterAdapter`，再复用原生设备确认；原 Monitor、切片、G-code 生成及高级模式行为不变。日志增加 `[PrinterDispatch]`，记录动作、门禁和原生确认结果。
- 传输实现：Honor Forge/Moonraker 通过 traits 声明虚拟 G-code 根目录和 raw G-code payload；“仅上传”继续复用 `SendJob`，“上传并打印”继续复用 `PrintJob` 和 `start_local_print()`。两条路径都从当前 plate 取得 `dst_file`，缺失或不是可用 raw `.gcode` 时明确失败，绝不回退上传 `.gcode.3mf`；日志增加 `[PrinterTransfer] payload_resolved/upload_started/upload_finished/print_start_result`。本轮验收禁止点击“上传并打印”。
- 自动验证：HonorForgeDiscovery 10/10、DeviceAccess 9/9、printer-agent registry 3/3、PrinterWorkspace 12/12、MoonrakerPrinterAgent 16/16、PrinterDiscovery 5/5、UiRedesign 130/130、SmartSlicing／确认回归 334/334 均通过；`python scripts/architecture_review.py --readme update` 返回 `README_CURRENT`，`python scripts/verify_ai_integration.py --json` 返回 `ok: true`，`git diff --check` 通过。中途一次 PrinterWorkspace 门禁用例暴露设备 ID／telemetry 时效缺口，修正后定向与扩展回归通过；没有放宽 Plater 架构 diff budget。
- 最终构建：复用 `.tmp/dev/build` 执行 `./dev.ps1 Run -NoLaunch -Jobs 8`，catalogs/build/install/runtime-check/python-check 五步通过；收据 `.tmp/dev/logs/20261106-113150-807/result.json`，源码身份 `c5e719e5458341e704b37ccb495561ee34dcf4ea87ba4a49d5dbc977ac4ce702`。运行入口为 `.tmp/dev/run/Honor Forge Studio.exe`，仅有既有 OpenSSL `LNK4099` PDB 警告；按用户要求没有新建安装包或 ZIP。
- 实机发现与去重：最终 EXE 用 `.tmp/dev/data` 启动为 PID 4868，日志 `.tmp/dev/data/log/debug_Fri_Nov_06_14_23_24_4868.log.0`。`GUI_App::switch_printer_agent` 切到 `honor_forge` 后，真实执行 mDNS、物理网卡 `/24` 兜底和 506 个 host/port 候选探测；用户确认 `10.80.218.120` 为实际打印机。首次请求在 6789 ms 内于 7125 端口完成 `/server/info` 验证，`validated_count=1`、`emitted_count=1`，随后 `DeviceManager::on_machine_alive()` 创建 `10.80.218.120:7125` 条目。用户手动打开 picker 后再次主动发现，7125 和 80 两个端点均验证成功，日志为 `validated_count=2`、`physical_device_grouped endpoint_count=2 preferred_port=7125`、`emitted_count=1`，证明列表端点去重生效。
- 实机选择与连接：picker 日志记录 `before_count=1`、`selection_requested present=true`，随后真实调用 `DeviceManager::set_selected_machine()`；`connect_started` 后 `server_info_result success=true`、`initial_status_result success=true`、`websocket_started`、`state_ready`，最终状态为 `selected=true/online=true/connecting=false/connected=true/info_ready=true`。打印机持续上报温度和已有 G-code 作业 `RUNNING`，证明 MachineObject 状态链路已通；没有任何 `[PrinterDispatch]` 或 `[PrinterTransfer]`，本轮没有上传或启动新打印。`Unsupported printer type: Honor Forge` 和 `update printer preset name failed` 来自原生机型映射／喷嘴信息，未阻断发现、连接和状态上报，但机型专属消费者仍是待观察风险。
- GUI／实体边界：Windows Computer Use 原生管道在两次规定恢复后仍不可用，因此代理不能声称可见三按钮布局或弹框视觉已自动验收，也没有改用 PowerShell UI Automation 绕过；设备弹框及选择由用户手动操作。待当前打印作业完成或硬件同事确认无干扰后，只执行“仅上传 G-code”并核对打印机端文件；“上传并打印”、断线重连、打印页后接 WiFi、PrintHost、BBL／Orca 实机继续待验。
- 上一包与提交边界：此前 r5 portable ZIP `.tmp/pd-r5/Honor_Forge_Studio_Internal_V1.0.1_printer-discovery-honor-agent-20261106-549656d74b-r5_x64_portable.zip`（SHA256 `8F2CBE398BDF809113F8B6A9F5F353ACB0BDBAD77D2A17FABFB39C2FEDA1D422`）的 CRC、内容扫描和解压哈希已验，但它早于本轮三动作和 payload 修正，不代表最新 EXE。用户明确本轮不制作新安装包或 ZIP，并授权将本轮 46 个文件形成一笔本地提交，准确提交 ID 以 Git HEAD 为准；不推送、创建 PR或外发。

---

# 2026-11-05 UX/N-WORKBENCH-STYLE-20261029：模型选择状态对齐 Figma（已构建并完成限定实窗验收）

- 紧急 ZIP 交付（2026-11-05，同编号）：用户明确要求开始制作可发其他机器的压缩包，复用本节已构建及实窗验收产物，不重新编译。本机当前 `0f6891b3abea2fbfaeea8541da93ef4a938a6a69`，另有 5 个打印机工作区源文件新改动，原样保留且不纳入本包。依据 `.tmp/dev/runtime-state.json` 安装成员及验收哈希逐项封装 19,482 文件，排除 run 下旧版本、非安装成员日志及独立测试数据；另附说明、独立数据目录启动器和准确构建身份，共 19,485 ZIP 成员。输出 `.tmp/dev/packages/HonorForge-status-0f6891b3ab-20261105-144620/HonorForge-Windows-x64-status-0f6891b3ab-internal.zip`，315,786,910 字节（301.2 MiB），SHA256 `b7169f1077efdb51839936a69b505adb879d37f8fc43d711a222bc0adb8937eb`；旁附 `.sha256`、`runtime-archive.manifest.json`、`archive-verification.json` 和 `content-inspection.json`。压缩 246.6 秒，完整逐成员 SHA256 与 ZIP CRC 均通过；现有 `release/verify_package_contents.py` 扫描 19,591（含嵌套）文件，`NOT_DETECTED_WITHIN_SCOPE`、findings/gaps 均 0。检查为有限模式启发式，不证明编码/混淆凭据绝对不存在，不查询供应商。
- ZIP 身份／边界：本包为既有已验证运行文件归档，不是 `release/build_internal.ps1` 重构建的 NSIS/正式候选；该入口会重新配置并编译当前额外源码，不适用于本次明确复用既有构建的紧急归档。保留产物内原 `7e18af366f` 构建标识及原基线加状态修改的 source identity，不冒充 `0f6891b3ab` 新编译；启动器用 `%LOCALAPPDATA%/HonorForgeInternalTest/provider-status-0f6891b3ab` 独立数据，AI 凭据由试用者本机配置。未在其他电脑或本机解压副本执行新 GUI/启动器，原产物 GUI 证据仅按完全匹配文件哈希复用；跨机启动、WebView2、实际生成/打印仍未验。未覆盖用户运行实例、未上传/代发、未提交或推送，当前仅同步两份协调记录。
- 本地归档授权（2026-11-05）：用户明确要求“提交代码到我最近的修改记录，不新增修改记录”。核对当前 HEAD 为本机 merge `7e18af366fe4b09e014237bac49faa0c7ce64215`，仅归档本轮 `RedesignShell.cpp`、Figma 原图标和两份协调记录；以 `git commit --amend --no-edit` 合入当前最近提交，保留原说明、作者及两个父提交，提交数量不变，准确新 ID 以 Git HEAD 为准。提交前身份及差异证据保存在忽略目录 `.tmp/dev/provider-status-20261105/amend/`，归档后核对范围、内容及工作树；沿用本节已完成的构建和 GUI 证据，不重复构建，不推送或创建 PR。该新授权取代本节交付时“未提交”的阶段状态，其他未验范围保持。
- 最新授权／范围：用户提供 Figma `RT3UGdgNumKCUfWKJ2hhLO` 的 `96:4427` 及截图，明确只改模型选择中的状态显示，其他 UX 与业务逻辑不改，并要求代理进行真实 GUI 效果验收。本会话沿用 `codex/team/integration` / `7e18af366f`，原 MERGE-INTEGRATION-20261105 测试程序与提交待用户决定的返回点保留。
- 设计依据：`96:4427` 实为背景，沿其父节点 `96:4422` 定位模型选择 `96:4676` 和独立状态胶囊 `110:15802`。高保真组件为 70×22 DIP、圆角 11 DIP、左右 8 DIP、14 DIP 原图标、图标与文字 4 DIP、12px 中等字重及白色 80% 文字；设计实图内胶囊背景为 RGB(40,40,41)。原件图标 `110:15803` 导出至 `resources/images/redesign_provider_configured.png`，未重画图形；Figma 原页面截图与产品源码前副本保存在忽略目录 `.tmp/dev/provider-status-20261105/`。
- 状态归属／实现：原 AIServiceStatus 与 provider catalog 仍为状态真值，`RedesignShell::refresh_provider_choice` 原判断、文案、供应商索引和请求保持；仅把原拼接名称后的状态移交 StylePicker 的展示属性，闭合框与已选下拉行统一绘制胶囊。既有 ready 结果才显示绿色勾选，检测中／未配置／不可用不显示成功图标；高级及其他选择器无状态时沿原绘制，不改模型名称、选择框几何、其他页面或生成资格。
- 构建证据：复用 `.tmp/dev/build` 执行 `./dev.ps1 Run -NoLaunch -Jobs 8`，catalogs/build/install/runtime-check/python-check 五步 exit 0；完整收据 `.tmp/dev/logs/20261105-124201-255/result.json`。源码身份 `452f30515ebc481e1197ea4af93824ff601855bc82a24da4eeaf50c800941d7b`，native identity `4a7e11f9f0d4c0b1a30c73cf6c26d2ba7ad99cad36cff0041edb13e2dfe0ae3c`；19,482 文件运行树校验通过，EXE SHA256 `3D57E0F12E4D3B89087F43D2B679676AFC2865CBDE811CC6F312B743B0DC0E4B`、DLL SHA256 `6D1087267CE0830F92A6118C34F3E6B206245C311D8D9477DDBC198872418ACC` 均与构建输出一致。原图标源码/安装副本 SHA256 同为 `B553BD9CFA2545873FE82AAA6F2484CA432AA21A12104452FDD0DA6D01E934DE`；Python 3.12.13、Pillow 12.2.0 及 YOYOClaw 原生依赖往返通过。原有 OpenSSL PDB 链接警告保留日志。
- 实窗验收：代理通过 Windows Computer Use 操作本次 `.tmp/dev/run/Honor Forge Studio.exe`（PID 5184），独立数据 `.tmp/dev/data`，1560×992 捕获窗口。已对照 Figma 观察 Tripo 闭合框的“已配置”胶囊、展开列表已选行；点击胶囊正常选择并收起；切换 YOYOClaw 后真实显示“已连接”，闭合与展开均无名称/箭头重叠；最后恢复 Tripo 并移开焦点，原风格、描述、模型历史及生成禁用状态保留。胶囊高度、圆角、绿色原图标、文字及间距的本机可见效果通过；最后窗口留给用户试用。最终实窗图 `.tmp/dev/provider-status-20261105/gui-final.jpg`，构建/源码/范围/验收明细 `validation.json`；原 Figma 图和修改前源文件同目录保留。
- 边界／返回点：其他 DPI/跨屏、未配置/不可用/重连的真实运行状态本轮未触发，不冒充通过；成功图标只依原 ready 条件显示，未改业务判定。无新增镜像测试或全量测试，未改契约/架构/runtime，未重跑无关门禁。维护文档无需调整：本轮仅现有状态外观，无使用流程、接口、状态语义或命令变化；主计划和短状态同步交付证据。仅 1 个产品源文件及 1 个原始图标变化，`git diff --check` 通过。未上传、生图、打印、提交或推送；原 MERGE-INTEGRATION-20261105 用户功能试用与提交决定及其他未结项保留。

---

# 2026-11-05 MERGE-INTEGRATION-20261105：本机手动 pull 冲突合并

- Windows 测试程序交付补充（2026-11-05，本会话／同一分支）：用户要求“构建测试程序，我测试下功能，没问题我就要提交代码了”。以已完成的 merge `7e18af366fe4b09e014237bac49faa0c7ce64215` 为干净源码基线，复用 `.tmp/dev/build` 执行 `./dev.ps1 Run -NoLaunch -Jobs 8`，catalogs/build/install/runtime-check/python-check 五步全部 exit 0。构建耗时 2112.46 秒；完整收据 `.tmp/dev/logs/20261105-112445-056/result.json`，source/native identity 均为 `8f1d2e6342c4ae20ae4ca0dc23e42437794d68e132be520ac321b52a92d0acb8`。运行目录 `.tmp/dev/run` 19,481 文件与源码/构建核验一致；EXE SHA-256 `3D57E0F12E4D3B89087F43D2B679676AFC2865CBDE811CC6F312B743B0DC0E4B`、主 DLL SHA-256 `4B44721805D62F3CF40BBB2D721137183F1A3538429298915759273B666E0F03`，均与构建目录对应文件一致。Python 3.12.13、Pillow 12.2.0、原生 PNG 及 YOYOClaw 依赖往返检查通过。编译中的未使用变量、类型、wxWidgets 和 OpenSSL PDB 等警告保留原日志，不冒充零警告。
- 用户入口与边界：桌面新增“荣耀工坊（合并测试版 7e18af3）”快捷方式，目标 `.tmp/dev/run/Honor Forge Studio.exe`，使用已有独立开发配置 `--datadir .tmp/dev/data`，目标/参数已回读核对。构建前未发现占用运行树的用户实例；本轮未启动应用、操作 GUI、生成或打印，用户功能与视觉测试待反馈，未重跑 C++ 自动测试或单独构建 SDK，不将依赖/文件检查冒充功能验收。构建后仅更新本条和短状态，未再改产品源码；本轮未 commit/push/创建 PR，用户表示测试通过后再提交，旧分支及历史待验边界保持。
- 目标与授权：用户手动 `git pull` 后要求安全完成 merge。本会话沿用当前 `codex/team/integration`，本地第一父提交 `1a28ea2783ee4368c18b16c41456249940cc4cee`，待合入远端 `406b3b06f3ff5ffa5fc60d7398cfc618ed60b42a`；共同基线 `50247bb89ecb9d4af364242bc8c6ba037395e774`。保留本地两笔 UX 提交及远端七笔独有提交，完成此次普通本地 merge，不改写已有提交，不推送或创建 PR。
- 冲突与范围：仅主计划和短状态文本冲突；远端将旧记录迁入历史索引，本地新增 UX 记录仍需保留。沿远端索引结构完整保留 SDK/ARCH 当前项及历史跳转，在本页保留本地新增 UX 正文和双方原短状态，任务状态及各自授权不因合并改变。产品代码保留 Git 三方自动合并结果，重点复核双方重叠的 `ModelGenerationPanel.hpp`、`PostGenerationWorkbenchHost.cpp` 和 `review-map.json`。
- 恢复与证据：合并前 HEAD/MERGE_HEAD/ORIG_HEAD、三个索引阶段、冲突工作副本和 staged/worktree patch 已保存于忽略目录 `.tmp/dev/merge-pull-20261105/`。此前 beta 分支 `codex/exp/honor-forge-beta-validation-20261103` 的本地 amend `c02a4cdb3e` 不属于当前 pull；保留原分支及其 1.0.2 包记录，不擅自并入 integration。
- 验证与下一步：含 Git 的 AI 集成门禁通过（`ok=true`、errors 0），架构 README 为 `README_CURRENT`，93 个锚点/29 项能力/2842 文件映射为 `MAP_CURRENT`；架构定向回归 7/7、智能生成离线回归 9/9、变更 Python 语法及 diff 检查通过。逐文件核实本地独有 49 文件、远端独有 78 文件与各自来源内容一致，3 个自动融合的交叉文件与真实三方合并结果一致；远端完整主计划、本地新增正文和双方原短状态均保留。首次智能回归使用旧配置 Python 因缺 Pillow 未加载，保留失败日志，改用本 checkout 现有 `.tmp/dev/run/python/python.exe` 后通过，未安装依赖或调用供应商。具体收据为 `.tmp/dev/merge-pull-20261105/{merge-validation.json,integration-check.json,architecture-tests.log,smart-generation-runtime-tests.log}`。旧版本构建与 GUI 证据不代表当前合并版本；本轮未执行完整 Windows 编译、SDK 构建或 GUI，未启动或覆盖用户实例，设备及打印验证仍按各原事项边界保留，不自动接管其他会话未结任务。

## 本机 UX 原短状态（合并前快照，非自动执行队列）

# 2026-11-04 当前：智能模式UX修改已并入最近本地提交

主线：UX/N-WORKBENCH-STYLE-20261029 / 本会话 / codex/team/integration / dc89f4bfa9。

本轮：按用户明确授权，将当前智能模式Figma资源、共享3D历史栏、工作台模式条删除、相关路由/展示修正、AI生成声明删除及两份协调记录，一次性并入最近提交`dc89f4bfa9`，采用`git commit --amend --no-edit`保持提交数量不变，准确新提交ID以Git HEAD为准。复用UiRedesign 111/111、Windows Release构建、19,587文件独立运行树及依赖/资源哈希证据；本轮归档不重复构建。

未结：测试EXE仍由用户直接视觉验收，未启动新窗口；高级入口当前禁用，原流程仍不能写成完整GUI已验。其它DPI/跨屏、真实GPT到3D生成及失败恢复、安装包和实体打印仍待；本轮未调用付费服务。

下一步：用户关闭当前占用默认运行树的PID1660后，直接运行.tmp/dev/run/smart-ux-no-ai-notice-20261104-1931/Honor Forge Studio.exe测试；按反馈续同编号，不自动推送或发起生成。

计划变更：同编号补记本地amend归档授权，取代此前阶段性“不提交”限制；不新增提交、不推送，其他模式边界和未验项不变。

## 远端原短状态（合并前快照，非自动执行队列）

# 2026-11-04 当前：SDK/MOBILE-WORKFLOW-20261104远端PR交付

主线：SDK/MOBILE-WORKFLOW-20261104；本次提交现场 task/task-20261104-pr-model-sdk，基于最新integration；原实施现场与SDK08保留。

本轮：用户明确授权commit/push/PR；已移植独立Model SDK/制造桥并保留最新架构文档规则，公开契约和声明支持范围见src/orca_model_sdk/CONTRACT.md。

未结：最新PR CI与非作者审核待验；完整桌面GUI、Android真实JNI/EGL、iOS及实物打印未验，不能以宿主编译通过代替。

下一步：完成当前门禁并创建Draft PR，关联平台与Android消费PR，等待维护者审核；不自动合并/发布。

计划变更：用户新授权替代此前仅本地不提交限制；改动仍限原SDK事项。完整状态见主计划SDK/MOBILE-WORKFLOW-20261104，其他暂停事项不续跑。

---

# 2026-11-03 当前：ARCH-20261102 PR与在线架构交付

主线：ARCH-20261102；用户明确授权提交本轮PR、启用文档必需检查和将五层架构整合到现有GitHub站点。分支codex/task/architecture-maintenance-20261103，目标codex/team/integration；checkout沿用OrcaSlicer-current。

本轮：[Draft PR #60](https://github.com/arsenaltj/OrcaSlicer/pull/60)已创建，普通合并最新集成50247bb89e。文档检查在创建/正文修改均成功，已设为必需且其他原保护保持；源码配置补齐bootstrap/集成锁/服务清单，18/57/53项相关回归通过。五层图已追加原Pages站点，15文件HTTP哈希及5视图9/9通过，旧版本保留。原生复验入口阶段混用的测试已修正并补恢复对照；0f742877ed的Windows构建和桌面链接完成，624项相关C++中623通过、1平台跳过、0失败。追加记录只改文档，源码/CI/图表的当前身份从PR元数据确认，完整证据见主计划。

返回点：前轮R0平台图、R1候选生命周期与文档治理已交付；原构建/测试/独立运行树证据见主计划，版本仍为旧09bd370e0d基线。上游其他会话返回点与未结保持原状态，不自动接管。

未结：PR保持Draft，待非作者复核及R1主窗口/真实服务/实物打印验收；CRT与后续R2—R5边界保持。build_all零job失败与集成基线相同；具体云端状态按PR对应HEAD读取，不以旧结果替代。旧本地file页面浏览器限制未解除。

下一步：通过现有PR检查和同站点报告核对当前提交，维护者按SOP复核与合入；其他PR同步该基线后填写文档声明。后续产品开发返回R1剩余边界。无自动合入、强推、安装包发布、真实服务或付费生成授权。

计划变更：ARCH原编号承接本轮远端授权；继续使用现有站点和报告工具，迁存上游新增历史，未新增执行台账。

---

# 2026-10-30 UX/N-WORKBENCH-STYLE-20261029：工作台与AI创作UX（最新Figma整改已实现并完成限定实窗验收；用户视觉待反馈）

2026-11-04 本地amend归档授权（同编号 / 本会话 / codex/team/integration）：用户明确要求把本地修改提交到最近一次提交记录且不新增提交。当前范围核对为本轮23项产品/资源文件及主计划、短状态共25个已跟踪文件，暂存区和未跟踪文件为空，无额外文件混入；将采用`git commit --amend --no-edit`替换原`dc89f4bfa9`，保留原提交说明、作者和父提交，准确新提交ID以Git HEAD为准。复用已完成的UiRedesign 111/111、Windows Release构建、完整独立运行树、Python/YOYOClaw及资源哈希证据，归档阶段只做diff/提交关系检查，不重复构建或GUI。最新授权仅取代此前阶段性的“不提交”限制，不推送、建PR、发布或触发付费生成；测试EXE、模式边界及所有待验项保持。

2026-11-04 删除AI生成声明及测试EXE交付（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；已实现、自动验证及完整运行树准备完成）：用户截图明确要求移除智能模式左下角“内容由AI生成”并构建EXE供本人直接测试。本轮仅删除RedesignShell智能操作区创建该静态文字及其4 DIP顶部间距，保留原16 DIP底部留白、生成按钮尺寸/渐变/启用资格、动态锁定提示、生成参数和路由；高级模式及其他UX不改。源码src下已无该文字。

验证与产物：`UiRedesign`定向回归111/111通过，结果`.tmp/dev/logs/20261104-192542-996/result.json`；Windows Release主程序构建exit 0，结果`.tmp/dev/logs/20261104-192954-575/result.json`，两者源码身份均为`354e5a93bba15432530b963b9368e2f4729b8e013e16c9576496fb67513eaaa2`。默认运行树被用户PID1660占用，`dev.ps1 -NoLaunch`按保护规则拒绝覆盖，本轮未关闭或干扰该实例；随后把同一构建完整安装到独立目录`.tmp/dev/run/smart-ux-no-ai-notice-20261104-1931`，共19,587个文件。构建与运行DLL SHA256均为`e76b4547340cef46ce043257e785ef8e688ed5fb29f753697cf8036e57a1f174`，EXE SHA256为`f0aec8c495d9aeb2e217e1e91e27db33672085c2e338952431c14583cfb85695`；Python3.12.13、Pillow12.2.0、YOYOClaw原生roundtrip通过，九张风格资源与源码逐项哈希一致，`git diff --check`通过。

交付边界：用户要求直接测试，因此未启动新窗口，也未把编译/自动测试冒充本轮视觉通过；关闭当前PID1660后可直接运行独立目录中的`Honor Forge Studio.exe`。本轮未触发上传、生成、模型打开、切片、打印、提交、推送、打包或发布；此前Figma整改、智能/高级模式隔离及剩余验收边界保持。

2026-11-04 最新Figma整改实施交付（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；已实现、自动验证及限定实窗验收完成）：按用户最终确认只改讨论范围。AI创作智能模式左栏保留现有“全部/雕塑/多色写实/多色风格化”标签及九卡结构，九张图替换为Figma 123:3159对应原图（均1152x928），同步智能模式文字资源，卡片图片按cover横向铺满并以12 DIP圆角裁切；生成按钮下增加“内容由AI生成”及底部留白。中央GPT/3D服务状态全部删除，当前3D供应商的现有配置状态显示在模型选择项（例如“Tripo · 已配置”）；不新增GPT弹框、请求或检测逻辑，生成按钮继续使用原输入、任务及服务业务资格，不改提交参数和GPT到3D生成流程。

右栏与页面边界：AI创作智能模式继续复用工作台3D历史面板，搜索框改为深色，智能页使用18x42 DIP收展柄，收起时从页面布局释放右栏宽度、展开时恢复原搜索/上传/筛选/刷新/数量/模型卡/分页及动作守卫。高级模式仍实例化原ImageHistorySidebar，保留2D图片历史与原交互；高级入口当前禁用，不将其写成实窗通过。工作台所有页面顶部新增的“智能模式/高级模式”显示逻辑已移除，原3D模型/切片/打印页面和流程不改；AI创作页面自身模式入口继续保留。未改变生成、上传、模型打开、切片、打印或供应商契约。

自动验证与产物：`./dev.ps1 Check`通过；Windows Release增量构建exit 0，结果`.tmp/dev/logs/20261104-185500-639/result.json`，构建源码身份`59b2d1666c277fb82e8aa00210c978a0f1aa9946621539764aaa0a2c73abd5ef`。`UiRedesign`定向回归111/111通过，结果`.tmp/dev/logs/20261104-190427-582/result.json`。最终构建及独立运行树主DLL SHA256均为`91cfe0db878c59d09dc734d1844107218516cfc0cfa2028644e62708d0cdf013`；九张运行资源与源码逐张哈希一致，Figma节点及资源哈希记录于`resources/images/smart_creation/SOURCES.json`。

真实主窗口验收：独立运行树`.tmp/dev/run/smart-ux-20261104-1908`、独立数据`.tmp/dev/data/smart-ux-20261104-1908`、PID40172，未覆盖或关闭用户PID1660。实窗确认九张新图/文字、横向铺满及圆角、默认“已选：多色写实”、“Tripo · 已配置”、“内容由AI生成”和底部留白，中央无服务状态；智能模式右栏深色搜索框可见，展开→收起→再展开均正常，收起后中央区域获得宽度，工作台往返后共享右栏重新挂载。工作台页面顶部不再显示模式条，返回AI创作后其自身模式入口仍在。当前进程响应正常，当前PID日志无fatal/crash/unhandled/assertion/exception，新crash日志未产生；未触发上传、生成、模型打开、删除、切片或打印。

剩余边界：本轮实窗覆盖当前窗口尺寸和空任务状态，未覆盖其它DPI/跨屏、长文本/极窄窗口、真实GPT到3D付费生成及断网/失败恢复；高级入口禁用，原2D历史仅由分支隔离、未改文件及自动回归覆盖。用户最终视觉接受、安装包标准用户场景及实体打印仍待。未提交、推送、创建PR、打包或发布，旧运行树、用户工程和资产保留。

2026-11-04 三处UX纠偏实施与模式边界确认（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；已实现并完成自动验证，最终视觉待复看）：按用户确认只处理智能模式三处。SmartStyleCard按图片实际内容区裁切绘制，消除资源内嵌左右空白并保持原纵向卡片尺寸；GPT图片服务与当前3D服务状态移至中央底部，水平起点复用FlowGuideCanvas首列动态位置；AI创作智能模式不再维护仿制右栏，而是把工作台原生3D历史面板及收展控件重挂载到AI页，直接复用搜索、上传GLB/OBJ、四类筛选、刷新、数量、真实模型卡、分页及右键导出/删除。工作台与AI页共享同一面板、模型集合、缩略图和动作守卫，打开模型仍保留AI草稿并走原工作台；不再把生成中/失败任务占位混入模型列表，未扩展格式或改变生成、切片、打印业务。

用户最新再次明确右栏模式边界：上述3D历史面板只属于AI创作智能模式。构建页面时仅m_smart_creation为true才创建挂载host；非智能分支仍创建原ImageHistorySidebar，ImageHistorySidebar.cpp/.hpp相对基线无差异，原2D图片存储、历史打开及高级业务流程不改。restore_smart_model_history不依赖当前模式值，保证未来高级入口开放并切换模式后仍先归还共享3D面板，不把智能右栏残留到高级模式。当前高级入口仍禁用，因此本轮只能以分支、生命周期和未改文件证明隔离，不能把高级完整流程写成实窗通过。

验证：定向C++回归186/186通过（.tmp/dev/logs/20261104-171920-169/result.json）；最终Windows Release增量构建通过（.tmp/dev/logs/20261104-172444-756/result.json），源码身份776947aeaad198d29bcd884f66b6c8436cb7ec37e3dc52f3e780dbb03428122b；verify_ai_integration.py --json为ok=true，git diff --check通过。独立运行树.tmp/dev/run/smart-sidebar-final-20261104共19,481项匹配，EXE SHA256 F0AEC8C495D9AEB2E217E1E91E27DB33672085C2E338952431C14583CFB85695，DLL SHA256 D5C0820ABAC982700A7EE552E27165F33DFFAAE637D93838DB3E9AFEC942367D，Python 3.12.13、Pillow 12.2.0、YOYOClaw依赖及原生roundtrip通过，证据.tmp/dev/smart-library-20261104/smart-sidebar-final-runtime-validation.json。匹配窗口PID23060/侧车37272/端口18793，独立数据.tmp/dev/data/smart-library-20261104；日志确认GPT及Tripo已配置且provider catalog成功，未发起付费生成。

实窗边界：状态文字伸缩修复前的匹配版本已观察风格图横向铺满、服务区位于按钮右侧并与流程首列对齐、右栏为工作台同款选择模型面板及高级入口禁用；观察到状态组最小宽度不足只剩状态点后，已将状态组改为占用剩余宽度并重新编译、自动验证。最终匹配窗口现为最小化，桌面前台由用户使用，为避免抢占焦点未强制恢复，因此“状态点+完整文字”的最终视觉复看仍待；不把自动布局或旧窗口观察冒充最终实窗通过。原用户资产、运行实例和工程保留；未提交、推送、创建PR、打包、切片打印或调用付费服务。

2026-11-04 三处UX纠偏分析（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；仅分析，待确认实施）：用户最新明确①风格示例图横向铺满、纵向保持②双服务状态整体移至“生成3D模型”按钮右侧的中央底部，左边缘与上方流程示意首列相对左栏的间距一致③上一轮AI页右栏方案不可接受，撤回相关自造UX，功能与样式直接复用工作台3D历史右栏，不再自行增加大号文字按钮。只读核对源码、当前截图和Figma 30:21984（该节点本身是1440x1042背景矩形，渲染不含可分解控件）：SmartStyleCard的96x80图像槽与192x160资源同为6:5，绘制没有额外左右padding；实际sculpture.png内嵌左右各36px近背景空白，portrait_sketch/relief/ink_relief/diorama/cartoon/low_poly各16px，realistic为0，因此视觉空隙主要是资源导出/制作偏差，应按Figma图框重裁/重导出，而非改变纵向卡片尺寸。当前状态组在image_center底部360DIP容器内由前后两个stretch spacer强制居中；后续应保留两行状态及查询逻辑，只改为中央底部左对齐，水平起点复用FlowGuideCanvas首列left计算/共享布局值，垂直与左栏底部生成按钮居中对齐，不能凭截图写死屏幕坐标。

右栏根因与替代方案：上一轮给ImageHistorySidebar新增136行并修改29行，使用全宽“上传本地模型”、2x2文字筛选、独立刷新、模型/任务混合记录、手绘卡片与分页；这不是工作台现有组件。工作台已有ModelGenerationPanel::build_workbench_history，使用搜索框旁上传图标、四个图标筛选、刷新图标、真实模型卡/当前与历史及已接受状态、10项分页、滚动和右键导出/删除，并已有mount_workbench_import_history/restore_workbench_import_history可重挂载同一面板。确认实施后先撤回ImageHistorySidebar模型专用UI及其ModelActions接线、smart task混合投影和为该仿制界面增加的薄代理，再在AI页提供host并直接挂载工作台原面板；AI页与工作台因页面切换复用同一wxWindow、同一m_library_entries、缩略图、筛选分页及动作守卫，避免两套UX以后分叉。按“与工作台一样”的最新决定，右栏只显示工作台认可的实际3D模型，不再显示生成中/失败/停止任务占位；本地GLB/OBJ继续走工作台choose_local_model既有流程，打开模型仍保留AI草稿并进入原工作台。标题也按原面板“选择模型”处理，不保留自造“我的3D模型”。高级模式、中央示意图、生成业务、返回/锁定和工作台本身不改。本轮未改产品代码、构建、操作GUI或提交；此前47项/构建证据不冒充纠偏后的验证。

2026-11-04 智能返回与模型历史实施后暂停（同编号 / 本会话 / codex/team/integration / dc89f4bfa9）：用户明确“先停止，我自己测试，开发的UX效果我不满意，可能涉及重新修改”。立即停止窗口输入、后续验证及开发，留当前测试窗口给用户，不自动续跑；等待具体反馈后先分析修改范围。已实现智能返回AI创作文案/独立锁定说明、共享模型历史真实缩略图及原图标识/占位、GLB/OBJ既有导入及搜索/分类/刷新/数量/版本/分页/收展/右键导出删除能力入口、AI草稿保护；高级分支保留，中央原guide/预览/双状态区与本轮前源码块哈希一致。完整实窗验收未完成，用户视觉未通过，不将实现或构建当作UX验收。

本轮证据与恢复点：定向C++47/47通过（.tmp/dev/logs/20261104-152917-161/result.json）；首次启动因新增wxString::Format中文窄字符串转换崩溃，证据保留.tmp/dev/smart-library-20261104/failed-startup/，已用显式UTF-8 tr格式修复并完成Windows增量构建（.tmp/dev/logs/20261104-154252-523/result.json）。AI集成门禁ok=true（ai-integration-final.json），git diff --check通过；最终完整运行树19,481文件身份校验通过（runtime-validation.json）。独立数据.tmp/dev/data/smart-library-20261104、端口18791，EXE .tmp/dev/run/smart-library-20261104/Honor Forge Studio.exe，PID30336/侧车35368。实际启动后观察中央原示意图、GPT/Tripo已配置、14个QA模型/任务、已有真实3D缓存和已接受版本标识可见；搜索输入多次被人工输入检测阻止，刷新观察到用户已切换工作台，故询问避免干扰后收到暂停。只完成上述观察，未完成导入/取消失败/草稿恢复/筛选分页/缓存刷新/导出删除的本轮完整GUI；高级入口禁用，原分支仅源码与相关路由测试覆盖。模型样本为12个明确标记的显示fixture和两个已有模型/有效缩略图副本，不是新生成证据。未付费生成/润色、切片打印、提交或推送，原用户资产未改；原真实生成/供应商恢复/其他DPI/安装包/实体打印未验项继续保留。

2026-11-04 返回与智能模型历史实施授权（同编号 / 本会话 / codex/team/integration / dc89f4bfa9）：用户已明确开始实施修改和验证。按返回文案及锁定说明→智能历史真实缩略图/版本身份/缓存刷新→复用GLB/OBJ导入及工作台右栏能力→草稿保留→定向测试/Windows构建/独立实窗验证推进。高级原流程、生成锁与工程保护不变；保留先前Shell未提交修改，证据.tmp/dev/smart-library-20261104/，不付费生成、不提交或推送。

2026-11-04 第3点补充本地模型与工作台右栏对齐（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；需求讨论，未实施）：用户明确智能AI创作右侧历史还需支持本地3D模型，功能点与截图工作台右栏相同。按完整功能对齐理解：本地模型按钮（现choose_local_model支持GLB/OBJ）、搜索、全部/单色/多色/原始模型筛选、刷新、数量、真实模型缩略图/标题/当前或历史及已接受版本、选择打开、分页/滚动/收展和原右键导出/删除；这些是能力复用，不仅补一个按钮。现本地入口为导入共享历史资产，创建保留贴图的GLB副本及local_import元数据，保留原文件，完成后load_library_entry沿既有模型工作台；不把上传解释为远端上传/生图或3D生成，也不扩展格式到STL/3MF。建议智能页新入口复用相同本地导入和工作台打开路径，AI草稿保留，两页使用同一模型集合/缩略图及导出删除语义；生成/正在停止/加载/导入或其他can_replace保护期间禁用新导入及替换模型，已有未保存/候选保护不变。智能进行中/失败/停止任务原历史继续保留，工作台现有只列已成模型的过滤不能直接抹掉这些任务；真实模型和原图/状态回退按前次方案，内部2D仍隐藏。重用现有按模型资产身份区分多个保存版本，不能仅按job ID合并。导入取消/损坏/缺贴图/不可写/解析失败保持原模型/工程/AI草稿/文件，成功也不自动切片或打印；只承接智能分支，高级及现有工作台不改变。后续确认实施才做共享消费者/持久导入/取消失败/缩略图及缓存更新/搜索筛选分页/生成锁/原工程保护和真实主窗口验证。本轮只读现有侧栏与本地导入实现并更新两份协调文档，无产品/历史修改、构建、GUI、生成或提交；前两点返回文案/锁定提示及既有未验项保持。

2026-11-04 返回/锁定及智能历史缩略图分析（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；仅分析，未授权实施）：用户两截图要求分析①两处返回图像设计改返回AI创作②只读/锁定提示③历史大量空卡。核对Shell中模型页返回按钮、view_only二级按钮及失败/停止回退文案均为旧名；相关工作台工具栏和工程保护确认另有旧名，不做全局替换。建议仅智能模式一致使用返回AI创作，高级原文案/行为保留。截图2本身已在AI页，底部按钮实际是return_to_image_design清除路由/view_only以恢复编辑；生成期间model_generation_return_to_design_allowed因busy/GeneratingDesign/GeneratingModel等明确返回false，侧栏导航允许只读查看但不能解锁。建议按钮仍返回AI创作，另以常驻文字说明模型生成中暂不可编辑；完成/失败/停止后只有满足原can_return条件才可恢复编辑，不能承诺停止即立即可编。若任务已结束但仍view_only，说明当前为只读、点击返回恢复编辑；其他工作台/加载保护原因单独对应提示，不把一切都写生成中。本轮不改变生成锁/停止/原工作台保护或自动导航。

历史根因：read_smart_model_history把ModelLibraryRepository条目的reference_image_path当preview_path，丢弃model_path及现有真实3D缩略图来源；智能job分支亦只用input_path以避免内部2D泄漏。ImageHistoryWorker仅cache.load(entry.preview_path,{},320)，未使用模型库现有library_model_thumbnail_image；缺图/解码失败最终统一画3D模型任务，无阶段/失败/无预览区分。对本机Honor Forge Studio/models只读核对，已有16组model-thumbnails/by-path manifest和对应png，16组源模型/PNG文件大小与记录匹配；未逐个做高精度时间戳/内容/实窗验收，不将16组均存在等同全部有效可用。另有效bitmaps及requested仅按job_id保留，重新扫描只淘汰无效图，任务原图→模型图或同路径内容变化可保留旧缩略图，属于静态确认的刷新缺口，未声称截图已复现。缩略图读头仅PNG/JPEG且受20MB/16MP限制，WebP/缺失/损坏/过大亦可失败，本截图不能直接归因这些。建议仅智能历史优先经现有校验的真实模型缩略图，再以明确原图标识回退上传原图，缺失则按生成中/失败/停止/已完成无预览等明确占位；保留全部合法任务与打开行为，不删除历史，不展示preview.png/raw/model_reference等内部准备图。复用现有模型缓存路径/文件戳失效机制及分页有界加载，不全量后台开模型、不自动付费重生；无缓存旧模型可沿已有实际打开/预览时补缓存的本地路径，若另需批量离线补缩略图应单独明确范围。后续实施才做生成锁/只读→可编辑条件、历史原图/3D优先/缺图/更新/翻页及高级分支回归。本轮只读代码/文件元信息，未改产品/用户历史、未构建/操作GUI/生成/提交；此前未提交Shell修改保持。

2026-11-04 GPT未配置诊断（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；仅分析，无产品修改）：用户指出环境变量已配置，要求分析。只读核对用户注册表与当前工具子进程环境：OPENAI_PRO_API/OPENAI_PRO_URL/OPENAI_IMAGE_MODEL用户级均存在、进程级均缺失，TRIPO_API_KEY两级存在。匹配运行树支持PRO变量，AIServiceManager白名单亦支持；internal启动，无包内默认文件，排除commercial清除和包内覆盖。原PID28924侧车启动日志sidecar.starting记录image_provider_configured=false/image_provider_source=missing/tripo_configured=true，与当前画面一致。测试启动器launch.ps1由工具进程启动主程序及侧车，继承其已有环境，并未显式读取用户注册表；Windows修改用户环境不会回填已运行父进程环境，因此既有用户配置未进入本轮测试进程。以同版安装Python加载实际openai_preprocessor，先验证继承环境available=false/source=missing，再仅在诊断子进程临时载入现有用户变量，实际解析available=true/source=pro、密钥/端点/模型均有效存在，证明无需改变量名或生成业务；仅验证本地格式/配置，不证明远端认证或生成成功。脱敏证据.tmp/dev/smart-status-20261104/image-environment-diagnosis.json，脚本不输出密钥/端点且未联网、未持久化凭据、未改系统环境。建议后续从已刷新环境的父进程重新启动主程序及侧车，或仅在测试启动子进程显式加载受支持用户变量；只重开EXE但仍由旧环境父进程启动不能保证解决。用户本轮仅分析，未重启应用/侧车、未改启动器/产品、未生成/构建/提交；此前产品验证及高级模式边界保持。

2026-11-04 风格标题及双服务状态交付（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；已实现并完成有限实窗验证，用户视觉待反馈）：按用户最新授权只改智能模式两处。已选风格放在“模型风格”标题同行，有实际选择即常显，默认写实/分类筛选/卡片选择/长名/自定义/跨页均保持实际style ID。GPT图片服务及当前Tripo/YOYOClaw 3D服务移至中央底部独立固定两行，生成按钮留左栏，原guide块/素材/原图预览保留。GPT独立查询现有ProviderCatalog，单独缓存及响应序号，回调不应用geometry目录、不改生成选项；既有3D乱序防护保持，无新增轮询、生成或远端探测。所有新布局及GPT查询受m_smart_creation约束，非智能原风格布局/左栏单状态/生成业务保留，高级入口仍禁用。对照本轮前40产品/测试/资源文件，仅Shell.cpp/.hpp变化、38项哈希不变；中央guide块和生成提交/参数同步实现不变。

验证：Windows增量Release构建通过（.tmp/dev/logs/20261104-114948-346/result.json，exit0），源码身份b4ea14e50b72fccda2c373ef3d614cacbe85f00a1cb75a4f51ff4b53094c9d98为最终协调文档更新前快照；40产品文件及两Shell构建源码副本逐项匹配。完整独立运行树19,481文件校验通过，Honor Forge Studio.exe SHA256 f0aec8c495d9aeb2e217e1e91e27db33672085c2e338952431c14583cfb85695，DLL SHA256 8d9af534cd82ccac04080ed9452f283c427bf65216986dfe16079ec3d39c8d49。PID21332/侧车28924/端口18790/独立数据.tmp/dev/data/smart-status-20261104，以20mm立方体和公开CC0猫图副本在真实主窗口验证：默认标题、筛选仍显示当前已选、点选雕塑、水墨版画浮雕长名、自定义输入、工作台往返、历史栏收展、上传只展示原图及清空回原示意图、双状态随供应商切换而独立更新，均通过。高级禁用入口点击保持智能页，仅证明入口约束，完整高级业务按静态分支复核保留而未运行验收。最终回到全部/多色写实/Tripo/0/2000/原示意图，GPT未配置、Tripo已配置；切换YOYOClaw曾显示已连接，不将已配置等同于远端请求成功。实窗及状态树default-smart、filter-retains-selected、selected-sculpture、selected-long-name、selected-custom、provider-yoyoclaw、page-roundtrip、drawer-collapsed、advanced-disabled、uploaded-original-status、guide-after-clear、smart-final，连同源码/范围/运行身份明细保存在.tmp/dev/smart-status-20261104/validation.json、runtime-validation.json、scope-comparison.json及source-snapshot/。一次窗口显示器绑定错误和原生选择器缓存索引错误经重新观察恢复，未作为产品失败；缩窄窗口拖动无实际尺寸变化，不声称窄窗换行验证通过。

剩余：用户最终视觉、窄窗口/其它DPI/跨屏、断线重连/不可用分支实窗未验；此前真实GPT→3D/供应商失败恢复/历史GUI、系统拖拽、安装包及实体打印待验继续保留。本轮局部展示与状态绑定用编译/实窗验证，未新增镜像测试、未重跑历史自动测试或架构门禁；未改契约/模块锚点/运行时。git diff --check通过，测试EXE .tmp/dev/run/smart-status-20261104/Honor Forge Studio.exe。旧运行树、用户实例/工程保留；未提交、推送、发布、付费生成或润色。下方方案待确认/实施授权为历史来源，由本段交付承接。

2026-11-04 双处UX实施授权（同编号 / 本会话 / codex/team/integration / dc89f4bfa9）：用户确认实施风格标题同行常显已选及中央底部GPT/当前3D供应商双状态，并明确仅智能模式、高级模式原流程不变。执行范围Shell.cpp/.hpp展示与查询结果绑定，旧单状态/风格控件布局在非智能分支保持；不改生成业务、参数、供应商实现、工作台/切片/打印。证据目录.tmp/dev/smart-status-20261104/，实施前已冻结40产品文件哈希和两Shell源文件。后续Windows增量构建、完整独立运行树和真实主窗口验证；不提交/推送或付费生成，既有用户实例/工程与旧运行树保留。

2026-11-04 风格标题及双服务状态补充分析（同编号 / 本会话 / codex/team/integration / dc89f4bfa9；仅分析，待用户确认实施）：用户限定两点，其他不动。现m_style_selection_label在卡片下方，且仅筛选隐藏当前选中风格时显示，拟移至“模型风格”标题同行，使用实际选中style ID，默认写实、分类切换、点选和回填均显示“已选：xxx”；分类只筛选不改选择，自定义仍沿用既有输入。现服务状态单控件位于左栏按钮上方，智能模式仅查询当前geometry供应商，拟在AI创作中间image_center底部设置独立固定状态区，两行分别显示固定GPT图片服务和当前Tripo/YOYOClaw 3D服务；空态/上传原图/历史抽屉切换均保留，生成按钮留左栏。状态复用现有ProviderCatalog及侧车连接事件，各自异步结果/序号隔离，旧3D响应不得覆盖新选供应商，GPT回调不得调用会修改geometry选项的apply_provider_catalog；不新增生成/远端探测/定时轮询，不把“已配置”写成远端“已连接”，不改变生成守卫及流程。限定Shell.cpp/.hpp展示和状态绑定；中央原guide/素材/上传预览、参数、历史、工作台/切片/打印及高级模式不承接改造。建议状态区两行左对齐、整体水平居中，底边与中央可用区域对齐，复用12px字号/状态点并自适应换行。后续授权实施才做Windows增量构建及新版本真实主窗口，检查默认/分类/选中回填/跨页，双状态独立、切换供应商、未连接/未配置/不可用和窄窗口布局；真实请求成功不由配置状态或离线验证代替。本轮未改产品代码、构建、操作应用或调用生成，中央内容只在未来为底部状态区预留必要高度。

2026-11-04 本地提交授权（同编号 / 本会话 / codex/team/integration）：用户明确“先提交当前修改的代码形成提交记录”。将9944ba0474以来本会话已完成的智能模式GPT→3D连续流程、分类风格与WebP支持、左栏Figma整改及中央原示意图恢复形成普通本地提交，提交ID以Git HEAD为准。提交前40个产品/测试/资源文件与.tmp/dev/center-guide-restore-20261104/validation.json的SHA256逐项一致，另含架构映射和两份协调文档，共43个文件，无额外未登记修改。复用既有Windows Release、定向自动测试/集成检查及各轮有限实窗证据，本轮仅核对快照、diff和提交，不重复构建/测试。用户最终视觉、其它DPI/跨屏、真实付费生成及供应商恢复/历史GUI、系统拖拽、安装包和实体打印未验项继续保留。本次授权承接此前阶段性的“不提交”，仅本地记录，不推送、建PR或发布；忽略的运行树、配置、模型、截图及完整证据不纳入提交。

2026-11-04 中央示意图恢复交付（同编号补充 / 本会话 / codex/team/integration / 9944ba0474；已实现并完成有限实窗验证，用户视觉待反馈）：用户指出范围仅左侧栏，明确要求恢复中间原示意内容。根因是智能模式初始实现中的flow_canvas->Show(!m_smart_creation)误隐藏原FlowGuideCanvas，并新增文字摘要替代；原控件/资源未删除，前次范围复核遗漏中央回归。按最新决定恢复与HEAD原guide块逐字一致的标题/间距/三步示意图，删除替代摘要及其刷新/成员；四张原示意图片与HEAD字节一致。仅Shell.cpp/.hpp改动，对照上版40个产品/测试/资源文件，其余38个哈希不变，无新产品文件；左栏已确认内容、上传原图预览/清空切换及生成业务保持。

恢复验证：Windows增量Release构建通过（.tmp/dev/logs/20261104-111407-733/result.json），完整新运行树19,481文件校验通过。源码身份465380ea561b259720dfc584e7639de8e09954a7d119806ba1316de112e6069d为最终协调文档更新前快照，40产品文件均与构建清单匹配。PID 24452 / 端口18789 / 独立数据.tmp/dev/data/center-guide-restore-20261104，用立方体和公开CC0图片副本完成真实主窗口：空态原三步内容/箭头/示意图、历史抽屉展开收起、纯描述仍显示原示意图、7汉字=21/2000、原生选择器载入后中央只显示上传原图、清空图片回到原示意图且保留描述、工作台往返保留示意图/草稿/计数/写实/Tripo，全部通过。最终清空本轮测试描述，留在AI创作智能模式/全部分类/默认写实/0/2000/原示意图；测试EXE .tmp/dev/run/center-guide-restore-20261104/Honor Forge Studio.exe。证据.tmp/dev/center-guide-restore-20261104/validation.json、restoration-source-check.json、runtime-validation.json、source-snapshot/和guide-restored-final、guide-drawer-collapsed、guide-text-only、uploaded-original、guide-after-image-clear、guide-page-roundtrip截图。git diff --check通过；纯局部恢复未重复历史自动测试或架构门禁。保留全部旧运行树和用户窗口，未提交/推送/发布/调用付费服务。其它DPI/跨屏、用户最终视觉以及原真实生成/恢复/历史GUI、系统拖拽、安装包与实体打印未验项继续保留；前次有限验证不冒充本次中央回归通过，现由本轮匹配构建实窗证据承接。

2026-11-04 左栏三项修复交付（同编号 / 本会话 / codex/team/integration / HEAD 9944ba0474146d4caf0bd5d789bba2848f1a068e）：依用户“实施时逐项修复并做实窗验证”授权，完成上传两段13px文字同22DIP行框和顶端对齐；描述312×100框内恢复右下角12px实时容量/2000，独立预留计数行和框外超限提示；多色写实替换为Wikimedia的CC0猫肖像Cat portrait (Unsplash).jpg（Anton Petrov），按主体裁为384×320并以实际96×80核对。保留2000 UTF-8字节业务上限，悬停说明汉字通常3、英文1，超限显示真实占用、保留全文；不采用800字符限制。仅修改RedesignShell.cpp/.hpp、realistic.png、SOURCES.json及协调记录；对照上次交付40个产品/测试/资源文件，36个未变、4个变动，无新增产品文件，生成/提交/供应商/历史/Python/测试源及风格ID、默认值和请求逻辑未变。

验证与修正：首轮Windows增量构建及实窗发现2001回到1998后计数残留红色，已保留失败截图并添加局部Refresh()修复，最终增量Release构建通过（.tmp/dev/logs/20261104-104722-764/result.json）；完整匹配运行树19,481文件校验通过。最终源码身份07d877f4d8dd163ac3196b3b36d1afa2929d69be8b5f774ad8d2896c5b2ed1e6为本段协调文档更新前快照，40个产品文件均与构建清单逐一匹配；EXE/DLL哈希、源码快照、范围比较及验证明细保存.tmp/dev/sidebar-fixes-20261104/validation.json、runtime-validation.json、scope-comparison.json、source-snapshot/。git diff --check通过；本轮纯局部UI/资源改动未新增镜像测试、未重跑历史93项C++/220项Python及AI架构门禁，原证据不冒充本轮结果。

实窗范围：最终构建PID 4448 / 独立数据.tmp/dev/data/sidebar-fixes-20261104 / 端口18788，以20mm立方体副本启动。上传文字同基线、框内0/2000、猫咪缩略图及默认写实选中可见；猫abc=6/2000，667汉字完整保留=2001/2000红色且框外提示/润色及生成禁用，退格至666汉字=1998/2000恢复灰色、提示消失且润色可用；长文本滚动不遮计数，清空回到0/2000并禁用润色。四分类及筛选保留风格、工作台往返保留猫abc/6/2000/写实/Tripo通过。点击上传打开原选择器并取消在首轮相同上传代码上验证，最终只追加计数重绘；未调用付费润色。最终截图及状态树smart-final、mixed-counter、over-limit、under-limit、draft-roundtrip、cleared-counter和realistic-filter在新证据目录；pre-repaint-fix-under-limit保留首轮失败，不覆盖为通过证据。

剩余与恢复：本轮三项实施及本机有限实窗验证完成，用户最终视觉反馈、其它DPI/跨屏待验；此前真实GPT→3D/供应商失败恢复/历史GUI、系统拖拽、安装包和实体打印未验项继续保留，不扩大本轮授权。测试EXE .tmp/dev/run/sidebar-fixes-20261104/Honor Forge Studio.exe，PID 4448留在AI创作智能模式/空描述/全部分类/默认写实。此前测试运行树和用户实例保留；首轮本轮QA实例正常保存独立测试立方体工程后关闭以更新同一运行树，未覆盖用户工程。未提交、推送、发布或新增付费生成。下方“未实施/仅分析”是来源历史，已由本次授权和交付承接。

2026-11-04 三项修复实施授权（同编号 / 本会话 / codex/team/integration / 9944ba0474）：用户明确“实施时逐项修复并做实窗验证”。执行上传两段同22DIP行框/垂直起点→描述框内实时容量/2000及独立超限提示→替换已核许可写实候选并按96×80查看→Windows增量构建/匹配运行树/真实主窗口。保留2000字节与已有提交守卫/业务流程，限定Shell局部控件及realistic资源/来源，旧证据及用户实例保留。新证据.tmp/dev/sidebar-fixes-20261104/；无代理、提交、付费生成或远程操作。

2026-11-04 左栏新增三项视觉反馈分析（同编号 / 本会话 / codex/team/integration；仅分析，未改产品代码、构建或操作应用）：用户指出蓝色点击上传下沉、描述框无0/800、写实例图含义不清。复核源代码及Figma只读会话1988d97d-baf3-4c37-85a5-925906f4c4cf的30:22160/30:22210：两段均13px/22px行高/同起点，而当前只有m_upload_status设置22DIP最小高度，m_upload_link保持原生最佳高度，wxALIGN_CENTER_VERTICAL仅对齐控件矩形，造成蓝字约2–3DIP下沉；建议两段同字体、同22DIP行框和同垂直起点，保留原点击/拖拽。计数缺失来自此前用户明确选择隐藏常驻计数，非漏刷新；本轮用户先确认保留2000字节且显示0字，随后提出“显示原来的0/2000怎么样”，最新分析建议改为输入框右下角12px/45%白、距边12、实时UTF-8占用/2000（汉字通常3、英文1），用悬停解释容量规则，超限显示真实2001/2000等并保留原框外精简提示，不截断，不增加800字符限制。预留底部计数行避免正文重叠，外框312×100保持，输入/润色/恢复/历史等程序更新同步刷新。此建议承接0字方案，尚未实施。

写实例图：旧图为CC0实拍猫，但主体偏小、灰褐毛色与树木石地背景接近，在96×80缩略图失去辨识度，也与其它棚拍/模型风格卡片不协调。建议重选主体大、真实毛色清晰、背景简洁且可随包使用的资源，按实际96×80复核后仅替换realistic.png及来源/哈希，不改realistic风格ID、默认值、请求参数或模型结果。已只读检索Wikimedia并下载CC0候选File:Cat portrait (Unsplash).jpg（Anton Petrov）到.tmp/dev/sidebar-figma-20261104/realistic-candidate-portrait.jpg；候选及元数据仅作审核资料，产品图片未替换。另一个三花猫候选背景仍杂，不推荐。未来实施需实窗检查同基线、计数正常/超限/程序回填、换图后的卡片尺寸与选中/跨页保持；本轮不重复应用测试。上版实现与有限验证保留为历史证据，本次反馈未通过前不认定最终视觉验收完成。

2026-11-04 左栏四项整改交付（同编号 / 本会话 / codex/team/integration / HEAD 9944ba0474146d4caf0bd5d789bba2848f1a068e；已实现、有限实窗验证，用户视觉待反馈）：依用户授权完成局部UI/资源整改。删除整行“试试示例 / 图片说明”、UploadExamplesDialog、绑定/样本填入/换批链路及8张仅供弹层的example-*图片和派生来源字段；不另迁移入口，9张原风格图片与普通上传/WebP保留。侧栏344/左右16，上传312×130/40图标框/精确Figma SVG，分段蓝色点击上传及格式文案；描述312×100/内距12/圆角12/精确占位文字，标题14px、主文/标签/卡片13px、说明12px、模型14px、生成16px，按px到pt换算并沿用主题字体回退。保留四分类、九风格、默认写实、AI润色和风格在模型上方；标签实测宽度避免挤压，卡片96×106。修复实窗发现的AI润色文字截断（96×28）与原生文本忽略alpha（按实际父表面合成颜色）；描述占位仅改显示颜色，不替换wx原有文本/焦点处理。2000 UTF-8字节校验及所有提交/润色守卫保持，隐藏常驻计数，仅超限提示且不截断。

范围复核：对照2026-11-03交付哈希，34个原产品/测试/资源文件不变，变动仅RedesignShell.cpp/.hpp、RedesignWidgets.hpp、SmartCreationControls.hpp及上传SVG/资源来源/删除弹层专用图。生成Host/Panel/Submission/进度/历史、Python供应商/任务编排、图片校验/转换和测试源码均未修改；无本轮业务规则/接口变更。旧运行树和用户数据保留，本轮独立配置/模型副本，不新增付费生成、设备发送、提交或远程操作。

验证：最终Windows增量Release构建通过（.tmp/dev/logs/20261104-100744-284/result.json），完整运行树19,481文件校验通过。源码身份86b9b61f92c93cf272be4dfc253783e56b929fd4f05dafcbc9e54b1e1eeaf027为最终协调文档更新前快照；40个产品/测试/资源文件均与运行源清单逐一匹配，EXE/DLL哈希、完整快照及diff保存.tmp/dev/sidebar-figma-20261104/validation.json、runtime-validation.json和source-snapshot/。git diff --check及删除引用检查通过；未为纯局部界面修改重复此前93项C++/220项Python和AI集成门禁，原证据保留且明确未重跑。

实窗：最终运行树核对无整行入口/弹层，上传/描述等宽与文案、字号/卡片/标签完整、正常无计数、默认全部+写实及禁用高级模式；上传说明/占位颜色和润色完整显示已最终复验。相邻构建实测667汉字=2001字节完整保留并提示/禁用润色，退格至666=1998字节提示消失且润色可用；纯文字摘要、筛选保留选中、静态透明WebP原生选择与缩略图/中央原图、Tripo/YOYOClaw参数规则、工作台往返保留原图/描述/风格/供应商、再次点击缩略图可替换及动画WebP拒绝后原输入保留通过。最终构建只追加父表面文字颜色计算，复用相邻构建未改动行为证据；不把实窗有限覆盖写成真实生成验收。截图与状态树smart-final、over-limit、under-limit、webp-loaded、provider-yoyo、draft-roundtrip、animated-rejected、invalid-retains-draft均在新证据目录。

剩余/恢复：用户最终视觉反馈、其他DPI/跨屏、系统拖拽未新增验证；真实GPT→3D、供应商真实失败/恢复及历史GUI、实体打印/安装包仍未验，需明确范围/素材/预算再续。前次切片/打印准备证据仅作为未变业务的历史证据，本轮未重新切片或发送打印。测试EXE .tmp/dev/run/sidebar-figma-20261104/Honor Forge Studio.exe，数据.tmp/dev/data/sidebar-figma-20261104，PID 8120留在AI创作智能模式；原暂停项不启动。此交付承接下方实施中状态，旧弹层方案已由用户最新删除决定替代。

2026-11-04 左栏整改实施授权（同编号 / 本会话 / codex/team/integration / 9944ba0474）：用户已授权按上述四项分析实施并验证，要求UX与Figma一致、既有业务流程保持，发现业务风险及时告知。当前执行删除整行入口及弹层专用链路/资源→按344/312宽度、上传130/图标40/描述100和14/13/12/16px字体校准→保留2000字节校验，仅超限提示→Windows新运行树实窗验收。沿用code与项目规划技能，只修改局部UI/资源及协调记录；原生成、供应商、接口和质量/恢复逻辑不调整，不新增真实付费请求。先前未实施状态由此授权承接。

2026-11-04 描述计数口径确认（同编号 / 本会话；讨论补充，未授权新实施）：用户明确选择保留2000 UTF-8字节业务上限，界面去掉技术性字节计数，仅在超限时提示。此决定解决下方四项分析中的计数待定，不采用Figma的0/800，不调整接口上限；超限保留完整输入并提示精简，沿用现有提交/润色校验，不静默截断。四项整改仍待实施指令，本轮仅记录决定。

2026-11-04 左侧栏四项反馈分析（同编号 / 本会话 / codex/team/integration；仅分析，未修改产品代码或构建）：用户明确先分析。最新决定撤销新增“试试示例 / 图片说明”整行按钮及其整套弹层业务，后续实施时应删除按钮/绑定、show_upload_examples声明与实现、UploadExamplesDialog双页/换批/选样本填图填描述及仅供弹层使用的example-*资源与来源派生字段；风格卡片共用素材与普通上传/WebP保留。新增整行入口属于此前将同步弹层需求扩展后的实现判断，Figma实际是标题旁的小图标，不存在该整行按钮；不另行迁移或恢复已要求删除的弹层。其余三项核对Figma RT3UGdgNumKCUfWKJ2hhLO / 30:21979下可见节点30:22160、30:22210、30:22227、30:22254、30:22279、30:22329（只读会话1988d97d-baf3-4c37-85a5-925906f4c4cf）。设计侧栏344、统一内边距16/内容312；上传区312×130、图标框40×40/上传图标16，文案“将图片拖到此处，或”+蓝色“点击上传”、格式说明12px；当前复用旧上传160DIP高/68DIP加号框，未按稿调整。设计描述框312×100/内距12/圆角12、提示“描述你想创建的3D模型，例如一只可爱的小猫”、计数0/800；当前旧118DIP文本区外加计数与边距，左右仅8DIP而上传21DIP，导致描述框更宽。Figma字体标题14px Medium、上传主文/描述13px（行高22）、说明/计数12px、风格标签及卡片13px（选中Medium）、模型值14px、生成按钮16px Medium；当前标题13pt Bold、标签和卡片8pt，卡片直接Swiss字体绕过主题回退，造成层级和中文观感失衡。后续按px/DIP与pt换算及实际文本测量对齐，不能把13px直接写成13pt；四个已确认分类、风格在模型上方和AI润色保留，不因稿中其他内容改回。唯一涉及业务口径的待定为0/800与既有前后端2000 UTF-8字节上限冲突，已提问保留原上限隐藏技术计数或智能改800字符并适配契约，尚未收到决定。此前限定功能验证保留为历史证据，不能视为本轮视觉问题已通过；下一步等待本轮分析反馈/实施指令，原真实生成等待项不续跑。

2026-11-03 智能模式实施交付（同编号 / 会话01a1a0b3-5603-74a3-9fc7-e85771a8039c / codex/team/integration / 基线9944ba0474146d4caf0bd5d789bba2848f1a068e；已实现、定向及有限实窗验证完成，真实生成未验）：用户明确“严格按照上述顺序实施和验证”，按模式状态→界面/WebP→连续生成→防重恢复→进度历史→定向/Windows实窗顺序单代理完成。修改范围为RedesignShell/局部控件及离线图片资源、模型生成Host/Panel/Submission/客户端/展示与历史、Python任务应用/仓储/生命周期/图片请求消费者、定向测试和架构锚点；缺少智能字段保持旧契约，原高级两步确认入口保留且高级模式仍禁用，普通Orca/切片/打印边界保持。未提交、推送、发布或新增付费请求。

实施结果：智能默认多色写实，保留三种输入与描述/AI润色；四标签筛选九种原风格及自定义，筛选不改选中值，风格在原Tripo/YOYOClaw模型参数上方。中央只显示原图或文字摘要，新增上传示例/图片说明/换一批和渐变生成3D模型按钮；雕塑/写实示例取自Wikimedia CC0，其余复用Figma，离线打包并保存SOURCES.json来源和哈希。静态WebP校验签名、尺寸、20MB和完整解码，明确拒绝动画，保留原件及无损PNG派生关系。一键智能请求固定已配置GPT准备，免两次生成确认并路由工作台，只衔接一次3D提交；保留质量/四视图/配色守卫、停止意图、失败分阶段重试、持久身份/指纹防重及不明提交禁止盲重提；读历史/重启不自动发起新的付费阶段。整体进度按准备0–30/生成30–90/本地加载90–99映射，本地可用才100，失败冻结；智能历史仅3D任务投影，不展示内部设计图。

自动验证：93项C++定向用例，Python智能9、图片117、侧车契约80、原子能力6、smoke4、fallback4通过；含Git检查的scripts/verify_ai_integration.py结果ok:true，架构README生成区检查和git diff --check通过。Windows增量Release构建通过（.tmp/dev/logs/20261103-224132-600/result.json），完整运行树校验19,488文件。源码身份9d5b87eca1fd8984399a22819cc64c4d7eb7ce0f191b7e37bd1da79455e35bea为最终文档更新前快照；47个产品/测试/资源文件逐一与构建清单匹配，补充源码快照及product.patch保存在.tmp/dev/smart-creation-20261103/。完整身份、EXE/DLL哈希、测试与限制见同目录validation.json和runtime-validation.json。

实窗验证：独立配置与匹配侧车、模型副本，核对智能默认/高级鼠标键盘禁用、九卡片四分类及筛选保持选择、自定义与折叠排版、真实文字输入和润色入口、静态透明WebP文件选择/原图预览、动画/损坏拒绝后保留原输入、弹层双页/关闭/显式样本保留描述风格和YOYOClaw、原供应商参数显隐、GPT未配置阻止生成且不回落。20mm模型实际显式切片100层/0.20mm，去打印由禁用变可用并进入工作台内原打印准备页，往返保留AI草稿；未点击发送打印。最终构建仅追加换一批最小尺寸修正，已在最终运行树复验按钮可见、切换六个随包示例、关闭不改草稿；其余实窗结果复用紧邻上一构建的相同业务源码。截图print-page.png、sample-retains-draft.png、webp-invalid-retains-original.png、upload-rotate-final.png、smart-final.png在上述证据目录。

剩余与恢复：真实GPT→3D生成、供应商真实失败/恢复及生成历史GUI链路尚未验证，需明确素材/服务/预算后续验收；离线测试不替代该实测。系统拖拽未新增实窗覆盖；其他DPI/跨屏和用户视觉验收、实体打印/安装包验收未完成。原暂停项不续跑。内部测试EXE为.tmp/dev/run/smart-creation-20261103/Honor Forge Studio.exe，独立数据.tmp/dev/data/smart-creation-20261103，最终已启动留在AI创作页（启动身份见launch.json）。本轮不创建新提交或安装包，后续先承接用户视觉反馈及明确授权的真实生成范围。

2026-11-03 智能模式整体修改方案（同编号 / 本会话 / codex/team/integration / 9944ba0474，历史提案，已获后续授权并由上方交付记录承接）：以下保留原十二项方案及验收边界；原待确认状态已被用户“严格按照上述顺序实施和验证”替代，实际完成与剩余以上方实施交付为准。沿用本分支，不创建新计划台账、分支、代理、提交或远程操作。

1. 模式与状态隔离。AI创作默认智能，高级仍鼠标/键盘禁用；工作台原模式条禁用规则保持。原两步图像/3D页面及确认、供应商/风格默认、历史交互留给高级分支；智能新草稿单独默认realistic、过滤全部、沿用现有3D配置规则，历史恢复用其保存值。共用原业务服务与模型工作台实例，模式来源、草稿、输入版本、任务身份独立记录，不能用全局免确认或全局默认风格改写旧路径。历史无模式字段按旧流程解释，不因升级自动执行新连续流程。

2. 智能AI创作表单。顺序固定上传图片→描述/AI润色→风格→3D模型选择及现有参数→底部生成3D模型渐变按钮。三种输入均有效，空白输入不可提交；自定义必填沿用原校验。隐藏2D供应商、参数、生成图预览、2D计时/阶段与原2D引导。中央有图只展示原图，图片+文字仍只展示原图；纯文字显示描述摘要，无输入显示简化引导。改风格不替换原图、不触发生成；润色沿用原交互及迟到结果保护，不作为隐式前置收费步骤。生成后回AI显示提交快照/只读忙态，原稿与3D参数跨页保留。

3. 风格数据及控件。四标签全部/雕塑/多色写实/多色风格化仅筛选，卡片单选真正style ID；全部九项：雕塑sculpture、多色写实realistic、肖像速写portrait_sketch、手办cartoon、低多边形low_poly、浮雕relief、水墨版画浮雕ink_relief、微缩场景diorama、自定义custom。后七项归多色风格化；六项示例沿Figma，自定义单独文字示意卡。筛选不隐式改选中值，顶部保留当前风格说明，点击卡片才更改；默认全部+realistic，键盘/焦点/选中/禁用态明确。自定义描述仅选中时展示并保留草稿。雕塑与写实网络候选复核缩略图辨识度后裁切/适配，保留出处/许可，不把示例作为生成效果保证；资源随包离线，不在用户运行时下载图片。

4. 上传弹层与WebP。上传信息入口复用Figma试试示例/图片说明两个页签、关闭与换一批展示；弹层打开、切页、悬停、关闭不改输入或生成。显式点选例图走原图片导入，只替换参考图，保留已输入文字/风格/模型选择；例图描述仅在描述为空时填入，换一批仅切换随包样本。说明含三种输入、有效格式/20MB/原最小尺寸、清晰主体与背景建议。扩展PNG/JPEG到静态WebP，入口包含选择/拖拽/缩略图/大预览/输入同步/服务请求/持久化/恢复，按实际字节与成功完整解码验证，不信后缀。利用已配置wxWidgets内置WebP和既有Pillow管线，原件保留；对外发送需要时转无损PNG派生副本并保存原件关联，像素方向/颜色/透明处理沿现有规范。动画WebP明确拒绝并提示改静态图，不静默取首帧；损坏、伪后缀、超大、解码失败保留上一有效输入。PNG/JPEG高级路径维持原行为，不引入新图片运行服务。

5. 两阶段编排与明确提交。FeatureHost下增加可定向测试的智能流程控制器；Shell只发意图与显示状态，面板原确认和实际提交拆成保留默认确认的高级入口及智能显式一键入口，供应商调用/图像处理仍归现有ModelJobApplication/网关。点击时先本地快照/校验输入、风格、3D选项、GPT与3D配置可用性、原工作台保护；受理后立即进入工作台生成页，从准备模型开始，后台依输入选择现有文字或图片GPT准备；设计结果质量通过且真正可供建模、未停止、快照匹配后自动提交一次所选3D供应商，之后沿原下载/检查/加载和编辑工作台。智能2D/3D生成确认均省略，不用模拟点击高级按钮或全局关闭确认；按钮固定生成3D模型，重复点击/回车同步锁住。GPT固定现有配置，不回落YOYOClaw或跳过设计；生成中具体设置锁定，服务中断保留恢复入口，不要求用户查看设计图。

6. 质量与等待状态。保留原模型输入/质量/配色/四视图等技术守卫，不把设计图Ready等同于可建模。可继续的提示转工作台可读说明；阻断条件、需修改输入/补充条件转准备失败或待处理及返回修改，不能停在隐藏的设计确认页、不能绕过硬性守卫或自动付费重生。现有后台四视图/转换等已包含步骤仍归准备/3D阶段，产品不增加新默认生成或重试策略，也不自动替用户修改打印机耗材。

7. 整体进度。单一智能flow贯穿准备0–30%、3D生成30–90%、下载/检查/加载90–99%，本地模型可实际打开才100%；此为阶段权重而非耗时承诺。准备完成以设计可建模为准；服务3D完成不等于本地预览完成。沿用现有供应商真实进度/估算来源再映射，未知阶段用活动态或明确估算并在阶段上限前等待；显示全流程已用时，不编造总剩余时间。一次任务阶段切换、重复状态、断线恢复不倒退，停止/失败冻结进度；显式重试保留已完成阶段，新的从头生成才重置，新attempt和旧迟到回调隔离。高级仍沿用旧进度；所有可见进度/标题/计时使用同一智能状态源。

8. 防重与持久恢复。保存flow ID、模式、输入/参数指纹、阶段/attempt、request ID、关联job/远端task/转换task、已成中间件、停止意图及进度检查点。现有创建接口虽接收request_id，不据此假定已持久去重：在ModelJobApplication/任务仓储入口为智能调用增加受锁和持久记录保护的幂等处理，同request相同指纹返回同任务，不同指纹拒绝；高级无新字段保持原路径。用户点击确定的意图供当前智能流程连续推进，单靠GUI绘制/状态监听不可多次建模。提交响应丢失先按身份核对；远端已创建先恢复查询，无身份且状态不明禁止盲重提，未提交才可由用户明确重试。停止立即撤销后续自动衔接，即使GPT迟到成功也不再自动发3D。重启只恢复记录/查询，不因读历史或状态刷新自动创建未发的新付费阶段；需要继续时由用户显式恢复当前任务。兼容旧job、历史及不含智能字段的消费者，不削弱现有会话认证/任务状态守卫。

9. 失败与路由。准备失败留在工作台，支持重试准备/返回修改；3D失败复用原设计，只重试或恢复该3D阶段；模型下载/本地预览失败只重试相应步骤，不重跑GPT/3D。更换图片/描述/风格使准备快照失效，更换3D选项使建模快照失效，仅显式新生成/重试启动；所有回调校验flow/attempt/输入版本/当前任务，不能覆盖新结果或草稿。沿用现有单任务与忙态导航限制，不扩大为并行生成。已有工程/模型/切片结果保留，原有保存/放弃保护继续有效，不受智能免生成确认影响；选择取消保留页面/工程。完成接回原模型查看/编辑/切片/打印；不自动导入至盘、不自动切片/发送打印，侧栏工作台及模式条保持。

10. 历史及展示泄漏。智能右侧仅3D任务/结果，隐藏2D筛选及纯2D条目，新智能进行中/失败/停止亦作为同一3D任务呈现，缩略图在有3D结果前用原图/通用占位，纯文字无图用占位，不拿内部设计图展示。标题、摘要、缩略图、详情、错误、恢复入口均按智能投影过滤2D交互，不只藏中央预览；高级完整历史及内部原图/设计/质量证据保留。打开历史仅查看/恢复，不触发重新生成；保存风格及模型参数按历史恢复，缺原图/损坏结果明确提示并保留记录，不从当前草稿偷换来源。模型库和其他既有资产管理不做整页重设计。

11. 修改范围与顺序。预计涉及RedesignShell与局部样式/上传弹层控件、ModelGenerationFeatureHost/Host与新增智能控制器/进度策略、ModelGenerationPanel相关输入/提交/状态适配、AIModelGenerationClient、ModelJobApplication/Repository/Lifecycle/输入类型消费者及随包静态资源；只在新增源注册时调整CMake。阶段顺序为模式及状态契约→风格/上传/静态WebP→一键编排及幂等恢复→工作台进度/错误/历史→专项回归及Windows完整运行树。每步产物与验收对应下段矩阵，不拆新分支、不新增第二份业务流程实现；如调整契约/模块锚点，更新架构review-map及生成README区域。预计不改libslic3r切片算法、预设、打印输出、外部供应商策略或全局数据目录。

12. 验证矩阵与交付。定向C++：模式默认/旧路径确认、三输入/风格分类/自定义、编排仅衔接一次/硬守卫、阶段映射与总时钟/乱序回调/停止后迟到/重试和恢复、历史投影；Python离线：智能请求持久防重/指纹冲突/响应丢失/重启/并发、GPT不可用/不回落/失败不自动付费、静态WebP含透明/旋转/损坏/伪后缀/动画拒绝和旧PNG/JPEG消费者。运行含Git的AI集成守卫，必要时同步架构锚点。Windows按dev.ps1增量构建，完整匹配EXE/DLL/资源/Python/侧车校验；真实主窗口独立配置核对表单、分类/卡片、弹层/关闭/样本换批/输入保留、文件选择/拖拽/预览、渐变按钮焦点/禁用、智能历史及旧模型编辑→显式切片→原打印页往返；真实生成须已有明确素材/服务/预算，未获对应授权时只用离线用例验证编排并将新GPT→3D真实端到端列未验，不以fixture/旧结果冒充。记录源码/产物身份及局限，不默认冷构建/全量测试/多DPI认证/实物打印。最终交付本地EXE目录、验证证据和剩余项；本方案不包含提交/推送/PR/打包/发布。用户确认本方案后再实施，本轮仅方案文档及diff检查。

2026-11-03 智能模式十二项确认（同编号 / 本会话 / codex/team/integration / 9944ba0474，需求已收敛，产品待实施）：用户逐项回复承接下方分析，最新决定优先。①AI创作与工作台高级入口此次仍禁用，现有两步页面交互/业务逻辑完整保留在高级模式，后续开放；②输入沿用图片、文字、图片+文字三种，描述与AI润色保留，空输入不可提交；③标签为全部/雕塑/多色写实/多色风格化，全部显示所有示例，后三类对应原风格分类；卡片单选最终风格，选风格不触发生成，中央有图时只显示原图；④保留全部现有风格及自定义，智能默认多色写实（realistic），不修改高级默认；⑤现有3D供应商/可选模型/参数及显隐规则沿用；⑥后台固定现有配置GPT图像模型，不暴露2D参数，GPT不可用时提示并阻止开始，不替换供应商或跳过准备；⑦智能模式省略2D与3D确认弹窗，显式点击生成3D模型即执行两阶段连续流程，该决定替代下方建议的首次统一确认，高级确认保持；不等于授权代理使用真实用户素材/付费额度作验收；⑧点击后进入工作台，使用准备模型→生成3D模型→加载模型简化阶段文字，不展示中间设计图，总进度必须涵盖GPT与3D，不直接沿用原3D单阶段百分比；⑨失败按阶段重试，3D失败复用已成设计，远端有任务先恢复，不自动重复付费请求，保留停止边界；⑩沿用输入锁、任务身份/跨页保持及已有工作台工程保护，不静默替换或清空；⑪智能历史仅3D任务/结果，纯2D隐藏，内部原图/设计中间件/关联保留恢复，高级历史能力保留；⑫同步上传示例/图片说明弹层、WebP支持及生成3D模型渐变按钮，中央引导同步去掉2D步骤，积分等未要求内容不承接。风格在模型选择上方；原模型编辑/切片/打印路径保持，不自动切片或打印。

实施解释与验证范围：纯文字输入没有上传原图，中央显示描述摘要/无图提示，不暴露GPT生成图；智能新草稿默认realistic，恢复历史以原任务风格为准。总进度按完整任务阶段映射，跨阶段不归零或倒退，未知进度显示活动状态/明确估算，模型下载及加载完成才100%，重试只继续失败阶段；高级保持原进度。WebP须覆盖选择器/拖拽、解码预览、尺寸与20MB限制、同步/上传/服务端类型检测与历史恢复，透明或不支持的动态输入须明确处理，不只改后缀/提示；尽量在输入适配边界复用现有静态图片管线、保留原文件。验收覆盖三种输入、四分类/全风格/默认/自定义、示例弹层与原上传信息不覆盖草稿、3D参数与GPT不可用、两阶段无弹窗/状态衔接/总进度、失败停止恢复与防重、智能历史过滤和高级旧流程隔离，仍以定向离线/Windows真实主窗口为准，真实生成另按明确素材与预算授权。

资源准备：按用户要求搜索网络并下载两项Wikimedia Commons CC0候选，雕塑Caracalla侧面头像、写实猫照片，来源/作者/许可/哈希保存在忽略的.tmp/dev/smart-mode-requirements-20261103/style-candidates/sources.json，两文件已解码并目视核对，仅候选未接入产品。Figma六项风格与上传说明的既有画板截图保留；本轮只固化用户确认、核对输入/进度消费者并准备网络素材，未改产品/测试、构建、启动GUI、生成或提交；不把资源候选标为最终视觉验收通过。

2026-11-03 AI创作智能模式新需求分析（同编号补充 / 本会话 / codex/team/integration / 9944ba0474，讨论与澄清中，未授权新实施）：用户要求智能模式精简为上传原图→选择风格与3D供应商→生成3D模型，点击后进入工作台串联GPT设计图与Tripo/YOYOClaw建模，不展示2D设计过程、结果及其参数；AI创作中央仅原图，风格在模型选择上方，以标签/示意图替代下拉。原两步页面及业务流程保留为高级模式，何时启用高级入口待确认；此前已提交的导航及工作台切片/打印路径保留。Figma同文件RT3UGdgNumKCUfWKJ2hhLO，本次30:21984实际为背景Rectangle 2，已通过0:1页面元数据定位父画板30:21979并读取完整截图；风格有分类标签和六张示例卡，另有上传示例弹层/2D-3D历史/旧引导，不能默认全量承接。截图留忽略目录.tmp/dev/smart-mode-requirements-20261103/。

源码核对：当前Shell按DesignReady切换2D/3D供应商，设计与建模分两次提交，request_generate_model仍要求设计就绪并弹付费确认；工作台生成视图目前仅承接3D阶段。新智能流程需单独编排两阶段、路由、跨阶段确认与重试，不能仅改按钮文案或隐藏设计预览；高级流程保留。待确认：高级入口此次是否仍禁用；图片必填/纯文本与描述AI润色保留；风格分类/全部筛选与单选卡片/原九项及自定义/default映射；3D参数显隐与默认；固定GPT模型及不可用行为；一键连续提交和确认时点；工作台是否允许阶段文字及生成时原图显示；失败按阶段重试/停止恢复/离页与已有工作台项目保留；智能历史隐藏范围及内部设计留存；设计稿上传示例/webp/积分/渐变按钮等圈外范围。推荐从初次明确确认覆盖两阶段，保留同任务身份、3D失败复用已成设计、不自动付费重试；结束仍复用原编辑/切片/打印且不静默切片。上述为建议，未视为用户决定；仅增量更新主计划与短状态，未改产品、构建、启动GUI或发起生成/提交。

2026-11-03 本地提交授权（同编号 / 本会话 / codex/team/integration）：用户明确“提交代码形成提交记录”，承接已验的三处局部UX及工作台模式条纠正，形成一个新的普通本地提交，标题`feat: unify sidebar navigation and workbench modes`，准确哈希以Git记录为准。提交范围为RedesignShell.cpp/.hpp、RedesignModelWorkflow.cpp、四项honor_navigation图标及两份协调文档。七项产品文件与最终验证快照逐项SHA256一致，复用前轮Windows构建、18项回归、完整运行树核对及实窗切片→原打印页证据，不重复构建。短状态收敛为当前五项，完整历史状态保留在主计划。最新授权替代前文“不提交”的阶段边界，不推送、建PR或打包，忽略的配置/模型/运行产物及证据不纳入提交。

2026-11-03 工作台模式条纠正（同编号 / 会话01a1a0b3-5603-74a3-9fc7-e85771a8039c / codex/team/integration / 50247bb89e基线，已实现、限定验证完成）：用户最新明确并授权实施与验证，替代下方旧“3D模型/打印”顶部切换方案。工作台顶部与AI创作复用智能模式默认选中/高级模式禁用的模式条，原3D模型/编辑/切片流程保持；切片完成通过原“去打印”进入工作台内原打印页，左侧工作台和顶部模式条保持。侧栏再次进入工作台默认原3D模型页，保留既有业务状态。本次相对上一交付仅改RedesignShell.cpp/.hpp的模式条构建/显隐与协调记录；复用既有路由守卫和打印就绪条件。

限定验证：Windows dev.ps1 Build通过（.tmp/dev/logs/20261103-192245-414/result.json），WorkbenchNavigation/ModelGenerationRoute复用匹配回归二进制18/18通过；独立.tmp/dev/run/workbench-modes-20261103完整19,470文件、EXE/DLL/资源/Python/侧车核对通过。构建源码身份91a6865697dfbb96b583a70d73ed16cadfe77f7934daf730e4deb538f9e5ed27，native身份9d9c04a5c771527c162d78edb076c30641150d030c2a298fc0e99efcdf696a01；EXE SHA256 f0aec8c495d9aeb2e217e1e91e27db33672085c2e338952431c14583cfb85695，DLL cb8e7221dff48c5f615f1f293ae9476c065a1525fbc5132d5cf830be8f627e19。独立同名datadir、端口18785、PID11084/侧车19636，真实主窗口载入仓库20mm方块副本并完成切片（100层/0.20mm），原去打印由禁用变可用，进入原打印准备页显示validation-box.gcode。工作台/打印页均显示智能默认、高级禁用，点击智能不重置、鼠标不能启用高级且Tab跳过；AI输入跨页保留，侧栏回工作台仍保留切片预览并能再次进入打印页。样本原件/副本哈希相同，七项产品快照与构建清单逐一匹配；仅随后补协调文档。证据.tmp/dev/workbench-modes-20261103/{validation.json,runtime-validation.json,print-page.png,source-snapshot,product.patch}。QA留在工作台切片预览供本地查看；保留旧运行树与数据，未主动关闭用户实例。未发送设备或实物打印、付费生成；其他DPI/跨屏、用户视觉和既有生成历史守卫待验边界保持，不提交/推送/打包，不续跑旧暂停事项。

2026-11-03 三处局部 UX 实施（同编号补充 / 会话 01a1a0b3-5603-74a3-9fc7-e85771a8039c / codex/team/integration / 50247bb89e，已实现、限定验证完成）：用户明确授权实施与验证。仅替换侧栏顶部 Logo、将导航收敛为模型库/AI创作/工作台、增加智能模式/高级模式 Tab；智能模式沿用现有图像页，高级模式禁用。工作台默认原3D模型页，内部保留3D模型/打印切换并复用已有实例、路由守卫与业务状态。圈外设计不承接，旧任务不续跑。设计来源为 RT3UGdgNumKCUfWKJ2hhLO / 30:16061，用户红框与最新确认优先于稿中“普通生成”文案。修改范围限定 RedesignShell、相关工作流导航同步及四项 Figma 图标资源、两份协调文档。新增控件复用现有 Button 的鼠标/键盘处理，统一导航选中态；实窗发现的导航面板取色及图标外部不透明底色已修正，保留原始导出作证据。不提交、推送或打包。

限定验证：最终 Windows dev.ps1 Build 通过（.tmp/dev/logs/20261103-180701-281/，其前原生重链接 20261103-180412-269）；WorkbenchNavigation/ModelGenerationRoute 18/18 通过（20261103-175243-192，之后仅绘制与图标背景修正）。独立 .tmp/dev/run/ux-navigation-20261103 完成19,470文件、EXE/DLL/资源/Python/侧车完整哈希核对；构建时源码身份73ffd19b7f88dd0a8dd19c1e447e936c7b61362561514ebaacf1e92160757ce2，native身份911120af08a99b25e8c2074b62e4b2f73cd661200e9c562f495070246dd3c8e5；EXE SHA256 f0aec8c495d9aeb2e217e1e91e27db33672085c2e338952431c14583cfb85695、DLL 2381759da1b85b7c66a19b014a3dbb1e91545958970ae9d8ec07738197359bf3。独立datadir同名、端口18784，最终PID40756/侧车31260实窗确认：Logo/三导航/蓝色选中、智能默认与高级禁用、Tab跳过高级、模型库原图库和资产页、描述及参考图/预览跨页保留、工作台→打印→侧栏工作台默认回3D模型，六色3MF几何/颜色保留；原始样本哈希未变。既有真实资产副本列出正常，但“打开设计图”被原业务守卫拒绝，生成结果历史恢复未验；未新增生成/付费请求、主动切片/发送或模型编辑保存撤销验证，其他DPI/跨屏和用户视觉验收待完成。QA窗口留作本地查看。证据与七项产品文件快照 .tmp/dev/ux-navigation-20261103/{validation.json,runtime-validation.json,source-snapshot,product.patch}；最终仅补协调文档，不将未提交快照称为集成提交。旧任务取消及暂停边界保持。

2026-11-03 最新源码 EXE 授权与旧任务取消（同编号 / 本会话 / codex/team/integration）：用户要求检查远端更新、必要时 pull/merge 并构建最新 EXE，随后明确“不用再执行旧任务了，直接停止”。已立即停止此前 GPT internal 安装包及 C++ 回归进程树，保留 .tmp/dev/gpt-internal-package-20261103/ 的冻结快照、包、扫描和 GUI 证据；build-result 标为 STOPPED_BY_USER，最终整套打包验收未完成，不再续跑、补测或重打包。旧候选曾完成 Windows 应用、EXE/ZIP 扫描、19,572 文件运行核对和独立实窗 GPT 已配置，未调用生成；这些限定证据不替代最终安装验收。远端 origin 已 fetch --prune，本地与 origin/codex/team/integration 均为 50247bb89ecb9d4af364242bc8c6ba037395e774，ahead/behind=0/0，无需 merge；不合并未入集成的其他分支或官方上游。检查时三份旧未提交文档已恢复 HEAD，未恢复其旧改动，旧快照保留。当前仅记录最新范围，复用 dev.ps1 Run -NoLaunch 与 .tmp/dev/build，准备完整 .tmp/dev/run 运行树和最新 EXE；构建/运行文件身份核对待完成，不启动用户实例、不提交或推送。证据 .tmp/dev/latest-integration-exe-20261103/；旧 Preview 白屏及其他暂停/视觉/实物边界保持。

2026-11-03 最新 EXE 交付续记（同编号 / 本会话 / codex/team/integration / 50247bb89e）：交付前再次通过 ls-remote 核实远端集成完整 SHA 仍与本地一致，无新提交需合并。dev.ps1 Run -NoLaunch 的运行树保护发现旧 PID1660，未开始构建或覆盖；保留该实例，改用 dev.ps1 Build 增量构建（11.78秒、exit 0，.tmp/dev/logs/20261103-161551-829/result.json），再在同一构建锁下 CMake install 到独立 .tmp/dev/run/latest-integration-20261103-50247bb89e。复用 dev_runtime.verify_runtime 的独立目录参数完成19,466文件哈希、EXE/DLL、资源、Python及侧车与当前构建/源码核对，结果 PREPARED；新程序未启动，未增加 GUI、旧回归、付费生成或安装包任务。EXE SHA256 f0aec8c495d9aeb2e217e1e91e27db33672085c2e338952431c14583cfb85695，DLL SHA256 135a05be6e976db550bbe42335e99528f9fea0d837b634c5d1bea3ac561602b5；internal 通道及 application_commit 均已核。当前产品代码与远端 HEAD 一致，构建前仅两协调文档变更，构建后仅补本交付记录，不冒充干净 HEAD 构建。旧打包/测试取消状态保持，不恢复；用户后续需求基于此代码与独立 EXE。完整证据 .tmp/dev/latest-integration-exe-20261103/{sync-check.json,runtime-verification.json,delivery.json}，无提交、推送或新分支。

---

# 开发主计划与记录索引

<a id="windows-gui-regression-pilot-20261129"></a>
## QA/WINDOWS-GUI-REGRESSION-20261129 · Windows 实窗回归试点

目标：将首批 Windows 主窗口回归用例与产品代码放在同一仓库，由同一套定义生成用例表并承接实窗证据和 HTML 结果。首批为创作模式切换与退出、已有历史交接工作台、固定多色 3MF 原生切片。

状态：2026-11-29 用户确认开始实施，本会话单写者，`codex/team/integration` 基线 `99b6fcc401`。范围为测试用例、样本引用、校验与报告入口、团队 Skill 和相关维护文档。状态和结果由原 GUI、Creation Session、工作台和 Orca 切片流程提供。

验收：三条用例能够校验和生成可审查表格。实窗结果注明实际运行身份、样本、证据和未执行步骤。真实生成走原授权和预算流程。

本轮结果：新增 [团队 Skill](../../.agents/skills/windows-gui-regression/SKILL.md)、[用例维护入口](../../tests/gui/README.md)和[生成表格](../../tests/gui/CASE_INDEX.md)。用例引用与索引一致性校验通过，定向工具测试 10/10。旧运行树被前置检查拦截，报告显示 3 条未执行。

实窗证据：同 checkout 增量 Windows Release `dev.ps1 Run -NoLaunch` 成功，执行基线 `99b6fcc401`、源码快照 `0b8a9ff2b1b0`、完整运行树摘要 `92e074e0a07b`。本轮核对 19,609 个运行文件，三个独立配置均从匹配程序启动。

- 智能／高级来回切换后关闭，退出码 0。高级单图历史恢复可旋转 GLB，进入工作台后自动修复，手动复检通过，修复产物来源与原任务一致，生成 POST 计数为 0。
- 多色 3MF 原生切片、层滑块和本地导出通过。G-code 有 140 个层变化及 T0、T2，样本保留原哈希。测试关闭时出现项目与预设保存提示，所列三项预设值与输入和导出一致。三例共 10 步通过。[运行报告](../../.tmp/dev/evidence/windows-gui-pilot-20261129-live-01/index.html) · [构建收据](../../.tmp/dev/logs/20261129-003847-223/result.json)。

首轮有人监督的实窗证据及当时用例定义归原报告。

自动执行阶段（2026-11-29）

团队 Skill 增加 `qa.py run` 和 `nightly.ps1` 入口。Windows 控件驱动在测试进程外执行，以受测进程及其窗口限制输入。中文用例复用 UI Automation 定位。自绘历史卡片、3D 标签与层滑块结合相邻控件或窗口画面定位。每例复制绑定样本并验证摘要，记录退出、耗时、截图和产物。

- 同版连续三轮每轮 3/3，共 30 个步骤。基线提交 `99b6fcc401`，试点源码快照 `9500d93b255a`，实际运行树摘要 `92e074e0a07b`。切片验证 140 层、T0 与 T2，历史模型同源复检且生成 POST 为 0。工作台自动检查的单步记录为 128–129 秒，供响应时间基线参考。工具定向测试 18/18。[三轮验证收据](../../.tmp/dev/evidence/windows-gui-automatic-20261129-qualification.json)
- 受控执行把层数期望改为 141，并移除历史样本绑定。实窗导出仍为 140 层，报告记录断言失败并注明样本预期变化。历史用例阻塞，随后创作运行并通过。[受控报告](../../.tmp/dev/evidence/windows-gui-automatic-20261129-negative/index.html)
- PowerShell 7 夜跑入口完成一次构建及全套 3/3，入口快照 `5901595599e5`，运行树摘要一致。缺清单时生成阻塞报告并返回 2。[完整夜跑报告](../../.tmp/dev/evidence/windows-gui-nightly-20261129-100922-841/index.html) · [缺清单报告](../../.tmp/dev/evidence/windows-gui-nightly-20261129-101423-664/index.html)

2026-11-29 团队执行方式调整。用户明确由团队成员在各自 Windows 电脑空闲时运行回归。已验证的一键入口与夜间入口用于个人按需执行。各机独立构建、运行配置、样本副本及证据，同一交互桌面串行测试。原专用测试机部署项由团队成员机器上的实际运行验收承接。

飞书共享用例提案（讨论中）。评估通过飞书电子表格的模块 Sheet 管理场景、稳定 ID、P0/P1/P2、样本、操作、逐步预期、负责人和启用状态。飞书官方提供工作表查询和多范围读取接口。仓库保留已验证运行器、公共动作与断言、样本绑定和结构校验。建议在每轮开始冻结当前表格内容，按用户指定模块及优先级筛选并转成现有 JSON 结构。已有执行映射直接运行，缺少动作、断言或样本的用例保留待接入或阻塞状态。报告关联源码及运行身份、用例快照、样本摘要、执行人和本轮证据。实际飞书权限与转换入口列为后续方案验收内容，当前处于设计评估。

飞书用例源试点（2026-11-29）。用户提供共享工作簿并授权在现有两个 Sheet 写入和读回首批用例。本会话在同一工作区维护 `tests/gui` 与团队 Skill。用例主数据由飞书维护，运行器继续使用已有动作、断言和独立样本。本次用两个 Sheet 验证 P0/P1/P2、单模块和全量筛选，报告冻结输入快照。

《Honor Forge Studio自动化用例》的 AI创作-智能模式与 AI创作-高级模式 Sheet 已填入三条启用用例。智能模式 P0 切换退出与 P1 入口，高级模式 P0 历史恢复并复检。重新加载浏览器后逐格读回，快照 SHA-256 前缀 042461198fbe。负责人待团队分配。

增量 Windows Release 版本 99b6fcc401，源码快照 7bc3e2feecce。从读回快照加载并全量实窗执行，3/3 通过，共 8 步。核对智能 P1、高级 P0、两个模块 P0、P2 无匹配和全量五组筛选。工具测试 25/25。[本轮报告](../../.tmp/dev/evidence/windows-gui-feishu-20261129-live-01/index.html) · [筛选核对](../../.tmp/dev/feishu-qa-20261129/selection-check.json)

官方 API 读取入口和本机工作簿配置已准备。API 使用获授权的访问凭证。缺授权的实际试跑生成阻塞报告并返回 2。[缺授权报告](../../.tmp/dev/evidence/windows-gui-feishu-20261129-no-api-auth/index.html)

2026-11-29 只读 API 复验。用户确认本轮按 API 只读访问共享工作簿。本会话在 `codex/team/integration`（基线 `99b6fcc401`）核对两个已配置 Sheet 并执行 `qa.py select --feishu`。本机缺读取令牌或应用凭据，读取停在本机预检，退出码 2。凭据就绪后，直接读取两张 Sheet，核对模块、用例 ID、优先级以及现有自动化映射。[复验日志](../../.tmp/dev/feishu-qa-20261129/api-readonly-20261129-181424-845339.log)

同日核对链接读取方式。未登录直接访问共享链接返回 HTTP 302 并跳转飞书登录页。既有登录浏览器读回的快照可由 `qa.py select --sheet-snapshot` 复用，本轮复核选中 2 条 P0、1 条 P1，均有执行映射。`qa.py run --sheet-snapshot` 可执行已准备的快照。

2026-11-29 团队提交。用户授权提交代码并推送 PR 至 `codex/team/integration`。分支 `codex/task/windows-gui-regression-20261129`，基线 `99b6fcc401`。交付范围包括 `tests/gui`、团队 Skill、工程导航和快速开发说明。飞书测试用例由已登录的浏览器只读取数，快照、凭据、样本及实窗报告由各成员在本机管理。三个仓库用例及索引检查通过，工具测试 25/25，AI 集成校验通过。

剩余　当前 PR 候选检查、非作者评审与维护者合入、团队成员机器试用、飞书正式 API 授权实测及持续画面采样。卡顿判定及业务扩围保留在后续试点。

<a id="creation-first-advanced-switch-20261201"></a>

### 2026-12-01 首次由智能模式切到高级模式（已复现实窗卡顿）

承接 `CRE-MODE-SWITCH-EXIT` 的首次切换性能验证。本会话在 `codex/team/integration`（`e043154d5c`）复用本机 Windows V1.0.5 运行树 `512f37d40ca9`，按构建收据核对了 19,609 项运行文件。采用 200% 缩放和同一空闲配置副本，计时从点击到高级模式输入区与四视图稳定显示。

5 个独立进程均复现。智能页就绪后首次切换的 3 轮为 2.31–2.32 秒，额外停留 8 秒再首次切换的 2 轮为 2.14–2.16 秒。同进程内再次切换 10 次为 0.24–0.35 秒。首轮点击约 2.1 秒时仍显示智能页，五轮均正常退出。[计时和逐帧证据](../../.tmp/dev/evidence/creation-first-advanced-switch-20261201/latency.html)

首次切换在点击处理里创建高级创作宿主和页面，随后切换复用页面。[切换入口](../../src/slic3r/GUI/Redesign/RedesignShell.cpp#L1669)

同日完成分段计时。Windows V1.0.5 诊断快照 `2fa286830af4` 和 `9c23a251f111` 在 200% 缩放和同一空闲配置中分别完成 3 轮主阶段计时、2 轮控件细分。主阶段高级宿主 0.20–0.26 毫秒，高级页面构造 1.91–2.11 秒，挂载、显示和主窗口布局至提交呈现 88–104 毫秒，切换处理返回至高级页完整显示 192–205 毫秒，其中第一次页面状态刷新 16–22 毫秒。控件细分测得 3D「生成设置」下的几何质量、贴图质量、输出格式三行占 832–956 毫秒。五个有效测试进程均正常退出。诊断打点已撤回，保留独立运行树和数据。[分段耗时与实窗证据](../../.tmp/dev/evidence/creation-first-advanced-phases-20261201/latency-phases.html)

风险评估完成。启动时同步构造整页会占用主界面线程，预先激活宿主会提前触发能力、目录和历史刷新。后续若采用预创建，验证智能页首帧、立即切换、不同 DPI 屏幕往返、有历史和待恢复任务、首次进入 3D，以及未进入高级时直接退出。预创建后的实窗表现待方案验证。

追加两轮 Windows V1.0.5 诊断快照 `806df526034c`，同一空闲配置和 200% 缩放。分别采用连续画面采样和切换期间暂停采样，三行六个文本控件均在 2D 首屏前同步创建。两轮三行共 770–777 毫秒，其中 `wxStaticText` 创建合计 391–401 毫秒，`SetFont` 合计 374–377 毫秒，字体对象构造合计不足 1 毫秒，加入布局约 0.04 毫秒。前面的 3D 供应商、面数及标题区域约 356–377 毫秒，底部操作区约 20 毫秒。使用同一 wxWidgets 构建的同机独立小窗执行六个控件的构造与设置，合计约 16 毫秒。主窗口上下文中两个调用内部的耗时路径待定位。诊断打点已撤回，两个有效测试进程均以退出码 0 结束。返回 Windows 实窗回归试点。[逐控件计时](../../.tmp/dev/evidence/creation-first-advanced-phases-20261201/text-control-probe/in-app/text-timing-summary.json)

<a id="creation-first-advanced-release-comparison-20261201"></a>

同日完成发布版对照与原因定位。本会话在 `codex/team/integration`（`6a9678db1f`）测试用户指定 `.tmp/dev/run` 的完整运行树 `c7da1c18dc79` 和本机 V1.0.5 发布包 `bbc8e3b2ea`。发布 EXE 与 DLL 匹配交付收据，当前运行树 19,609 项文件通过哈希核对。在同一 200% 缩放窗口位置、同一空闲配置副本和智能页就绪后停留 2 秒的条件下，两版各以三个独立进程换序测试。发布版首次为 0.72–0.95 秒，当前版为 2.31–2.38 秒，中位数相差 1.60 秒。重复进入为 0.24–0.36 秒。

`14fd22a47f` 为修复风格分类闪烁，在高级模式左侧滚动区创建后立即启用 `SetDoubleBuffered(true)`。滚动区的 Windows 子窗口合成覆盖下层的 2D 输入和 3D 参数。对同一诊断 DLL 各做两轮对照，开启时首次为 2.17–2.72 秒，跳过该调用时两轮均约 0.75 秒。高级页面构造由 1.87–2.34 秒降到约 0.35 秒，既有 3D 生成设置的三行文本由 713–842 毫秒降到 18–22 毫秒。记录同时确认滚动区 `WS_EX_COMPOSITED` 的实际状态。诊断用临时改动已撤回，十个有效测试进程均正常退出。修复阶段的分类防闪烁和不同缩放复验沿用原用例。返回 Windows 实窗回归试点。[发布对照和单变量计时](../../.tmp/dev/evidence/creation-first-advanced-release-comparison-20261201/latency-comparison.html)

<a id="creation-first-advanced-fix-20261201"></a>

2026-12-01 用户确认实施与验收。本会话在 `codex/team/integration`（`6a9678db1f`）移动 `AdvancedCreationWorkspace::Impl` 内的高级左栏 Windows 双缓冲启用点。原生子控件全部构造完成后，在主窗口呈现高级页之前开启合成。页面由高级工作区管理，风格值继续由创作会话提供，分类显隐与重排沿用现有绘制锁。改动范围为 [高级创作工作区](../../src/slic3r/GUI/Redesign/AdvancedCreationWorkspace.cpp#L2434) 与本节验收记录。

Windows V1.0.5 本地运行树 `112dee935f97` 增量构建、启动检查和 19,609 项文件核验通过。修前运行树 `c7da1c18dc79` 保留独立副本。使用同一空闲配置和 200% 缩放各交替启动五次，首次进入高级模式中位数从 2.32 秒下降至 0.69 秒。候选首轮 4/5 在 1 秒内，单次为 1.042 秒。追加五轮为 0.623–0.825 秒，均在 1 秒内。全部候选 9/10 在 1 秒内。同进程重复进入 11 次为 0.239–0.340 秒。智能页可操作时间的配对中位数为修前 7.61 秒、候选 8.09 秒，逐轮波动保留在报告中。

实窗采到构造期间关闭合成，首次分类前已开启。高级模式首次分类约 155 毫秒，修前约 175 毫秒。智能和高级各 16 次分类切换，共 1,654 帧，异常帧计数为 0。快速切换与选中态、两种模式独立描述、高级自定义描述、2D／3D 设置、已有套图只读恢复和切换退出均通过。100%／200% 双屏用例等待第二块有效显示器，当前只识别到一块 192 DPI 显示器。返回 Windows 实窗回归试点。[验收报告](../../.tmp/dev/evidence/creation-first-advanced-fix-20261201/acceptance.html)

<a id="smart-creation-style-filter-flicker-20261130"></a>

2026-11-30 智能创作风格卡片闪烁诊断。本会话在 `codex/team/integration`（`da69209488`）核对原录屏、日志和本机实窗。1.0.3 录屏 6.100 秒从「多色风格化」切回「全部」时，同一缩略图占据新旧两格，6.232 秒的下一帧恢复。同期风格输入同步日志显示 `busy=false`、`download=false`、`image=false`。

本机 Windows 1.0.5 开发运行树来源 `a798323966`，Git 树与当前提交一致，运行收据中的 19,609 个文件哈希通过。用独立配置在空白智能创作页采样。「多色风格化」切回「全部」8 次中 6 次采到新旧布局混合帧。同一分类内交替点选雕塑和多色写实 10 次，采样期间图片主体保持稳定。分类变化时 `RedesignShell` 先显示新可见的卡片，再重排整组子窗口，画面可短暂露出重排中的新旧位置。诊断完成，修复后按相同路径复测。[原录屏帧](../../.tmp/dev/evidence/smart-style-flicker-20261130/reported-frame-124-comparison.png) · [智能修前实窗帧](../../.tmp/dev/evidence/smart-style-flicker-20261130/live-v1/stylized-to-all-08.jpg) · [智能修前实窗记录](../../.tmp/dev/evidence/smart-style-flicker-20261130/live-v1/live-result.json) · [运行树核验](../../.tmp/dev/evidence/smart-style-flicker-20261130/runtime-verification.json)


2026-11-30 用户确认按风险复核后的范围实施。本会话使用 `codex/team/integration`（`da69209488`）。改动在 `RedesignShell.cpp` 与 `AdvancedCreationWorkspace.cpp` 的分类显隐和左栏布局提交处。智能输入由模型生成宿主接收，高级草稿和套图视图勾选由高级会话管理。高级模式修前独立实窗往返 8 轮，「全部」切到「多色风格化」5 次采到混合帧，切回「全部」7 次采到混合帧。[高级修前采样](../../.tmp/dev/evidence/smart-style-flicker-20261130/advanced-before-v2/result.json) · [中间帧](../../.tmp/dev/evidence/smart-style-flicker-20261130/advanced-before-v2/stylized-to-all-08.jpg)

验收按两种模式分别采样分类往返，核对卡片数和选中状态，再验证自定义描述、滚动、既有高级套图和模式切换。首轮仅加绘制锁仍采到中间帧。隔离测试实例开启左侧滚动区的 Windows 子窗口合成之后，智能和高级各 16 次分类切换均仅采到完整布局。将双缓冲落到两个左栏的构建入口，待以实际编译产物复测。[智能试验](../../.tmp/dev/evidence/smart-style-flicker-20261130/smart-composited-probe-v2/result.json) · [高级试验](../../.tmp/dev/evidence/smart-style-flicker-20261130/advanced-composited-probe-v2/result.json)

修后验收完成。Windows 1.0.5 增量开发运行树源码快照 `f421d4cc3795`，编译、安装及 19,609 项运行文件核验通过。「全部」与「多色风格化」往返时，智能、高级各 16 次切换，合计 2,134 帧，混合和空白闪帧均为 0。两种模式四分类分别显示 9／1／1／7 张，筛选后的已选标记、普通点选、自定义描述往返、左栏滚动和模式切换通过。已有高级套图恢复同源 GLB 并进入工作台，通过自动检查后返回原套图的只读页面。此时点选雕塑仍显示多色写实，恢复编辑后成功选中雕塑。生成提交 0 次，现有自定义草稿与高级套图设计目标更新用例 2/2 通过。[构建收据](../../.tmp/dev/logs/20261130-151858-193/result.json) · [智能实窗](../../.tmp/dev/evidence/smart-style-flicker-20261130/smart-final/result.json) · [高级实窗](../../.tmp/dev/evidence/smart-style-flicker-20261130/advanced-final/result.json) · [只读恢复](../../.tmp/dev/evidence/smart-style-flicker-20261130/advanced-history-final-v4/result.json)。

<a id="advanced-creation-mixed-dpi-20261130"></a>

2026-11-30 高级创作跨屏字号诊断。用户观察窗口在主屏正常、拖到笔记本副屏后标题与上传格文字放大、拖回即恢复。本机会话在 `codex/team/integration` 核对 Windows 1.0.5 开发运行树 `f421d4cc3795`。外接主屏 100%／96 DPI，笔记本副屏 200%／192 DPI，当前窗口的 Per-Monitor V2 生效。高级创作的自绘标题及上传占位使用 `figma_font()`，在 `SetPixelSize()` 前先按窗口 DPI 调用 `FromDIP()`，随后 wxWidgets 绘制字体时又按目标绘制 DPI 换算。用运行树同版 wxWidgets 做离屏同窗口往返，13 逻辑像素的当前实现分别为 13／52／13 物理像素，按逻辑字号设点数的对照为 13／26／13。定位范围为截图内自绘标题和空上传格，其他界面按具体控件待查。[同窗口往返测量](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/wx-font-probe/metrics-move.log)。

2026-11-30 启动画面补充诊断。Windows 1.0.5 开发运行树 `f421d4cc3795` 的两份启动日志均记录 `StartupSplash` 为 1180×1180、200% 缩放。`StartupSplashView::font()` 同样先调用 `FromDIP()` 再设字体像素值。运行树同版 wxWidgets 的离屏绘制测得，20 逻辑像素的启动状态字在 96／192 DPI 下为 20／80 物理像素，固定点数对照为 20／40。根因与高级创作字号一致。[启动字号数据](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/wx-font-probe/metrics-splash.log)。

<a id="settings-startup-dpi-crash-20261130"></a>

2026-11-30 副屏启动崩溃诊断。本会话在 `codex/team/integration` 核对同一运行树及用户原始日志。Windows 应用程序事件于北京时间 16:15:38.873、16:16:04.911 记录 PID 4732、54896 的 `0xC0000005`，两个崩溃转储指向相同的 DLL 位置，均读取 `0x2d8`。主窗口构造期间恢复设置对话框位置，触发 `SettingsDialog::on_dpi_changed()`，其中 `MainFrame.cpp:4379` 访问仍为 `nullptr` 的 `m_tabpanel`。诊断完成，启动崩溃修复及混合 DPI 启动验收待后续实施。[事件与调用栈](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/startup-crash-evidence.json)。

2026-11-30 用户确认实现。当前会话在 `codex/team/integration`（`da69209488`）保护 `SettingsDialog` 对可选标签容器的 DPI 回调访问。`RedesignTheme` 提供固定逻辑字号入口，供已有智能创作字号助手、启动画面、加载页、首次配置向导和高级创作使用。独立配置验收覆盖 100% 主屏、200% 副屏、原窗口位置恢复、向导步骤、高级创作跨屏往返和风格分类。原焦点为 Windows 实窗回归试点。

首轮源码快照 `e5ee1663d20a` 的实窗完成原失败窗口位置、主屏与副屏正常启动、保存副屏位置再启，以及高级创作跨屏文字测量。200% 副屏直接进入首次配置时，欢迎卡片可见内容裁成左上角，遮住「开始」按钮。将向导的外层尺寸按宿主主窗口 DPI 换算，并同步滚动视口。保留首轮的实际阻塞和截图。[副屏首轮向导](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/fixed-secondary-setup-native/setup-native-welcome.png)。

修后验收完成。Windows 1.0.5 增量运行树 `56713d7d1fbc` 编译、安装、原生启动检查及 19,609 项文件核验通过。原失败窗口位置启动后进入主窗口，100%／200% 实窗可启动，副屏保存位置后可在同一副屏重开。9 轮启动与交互的测试进程均正常退出，对应 PID 无新的 Windows 崩溃事件。设置页在 96→192→96 DPI 可切换常规和开发者页。启动画面和加载页双屏可见，现行逻辑字号入口的离屏测量为启动状态字 20→40 像素，高级上传占位设计字号 13→26→13 像素。实窗占位字可见宽度 36→73→36 像素，副屏直接进入高级模式可显示上传提示。两屏首次配置均验证欢迎、地区、打印机和耗材，返回再进入后完成并保存测试预设。首次配置既有逻辑用例 11/11 通过，智能和高级风格往返合计 8 次未采到混合帧。[构建收据](../../.tmp/dev/logs/20261130-170538-430/result.json) · [原崩溃场景](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/final-original-geometry/result.json) · [设置跨屏](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/final-settings/result.json) · [高级跨屏](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/final-cross-screen/result.json) · [副屏首次配置](../../.tmp/dev/evidence/advanced-mixed-dpi-20261130/verified-setup-200/result.json)。

2026-11-30 混合 DPI 补查。用户要求排查其他入口。本会话在 `codex/team/integration`（`da69209488`）复用 Windows 1.0.5 开发运行树 `56713d7d1fbc`，用隔离配置对照外接 100% 主屏和笔记本 200% 副屏。两项实窗发现挂在 `advanced-creation-mixed-dpi-20261130`，修复待安排。

- 耗材颜色选择器的色号与颜色名使用 `SetPointSize(FromDIP(8))`，在 200% 下把 8 pt 先换成 16 pt，再由 wxWidgets 随窗口 DPI 绘制。组件诊断使用 Windows 1.0.5 开发 EXE，从 PowerShell 给测试进程临时传入 `ORCASLICER_UI_REDESIGN_SHELL=0`，并在隔离的 `--datadir` 配置中设 `default_page=1`，因此启动到 Orca 原生「准备」页。两屏直接打开相同 Bambu PLA Basic 颜色目录，`#26A69A` 字形宽度 51→199 物理像素，相邻耗材名 97→191。[字号实现](../../src/slic3r/GUI/FilamentPickerDialog.cpp#L309) · [旧布局测试](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/native-preset-200/result.json) · [主屏](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/filament-picker-100/filament-picker-100.png) · [副屏](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/filament-picker-200/filament-picker-200.png)
- 用户确认可见界面统一走新版 UX。保留新版外壳时，同样的 `default_page=1` 实窗进入新版工作台。上项色号截图保留为组件诊断，产品回归统一以新版 UX 为入口。新版工作台「配置打印机耗材 → 选择实物色号」有同一选择器的调用，需从该入口完成双屏复验。[新版启动对照](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/native-200-entry/result.json) · [新版耗材入口](../../src/slic3r/GUI/AI/Orca/OrcaFilamentSelection.cpp#L406)
- 智能和高级创作共用的错误提示在 `Move()` 前按提示窗口当前 DPI 测量，换屏后 Windows 更新外框，内层黑底仍用移动前的 `m_body`。高级模式留空主视角并点左视角触发本地校验，副屏直接打开和往返后的第一次显示均复现文字在黑底外，切回主屏的第一次提示也有偏移。副屏同屏第二次显示黑底恢复，文字和主屏同屏第二次均为约 129×13 物理像素。Windows 分层位图用 `font.GetPixelSize()` 创建绘制字体，与按窗口 DPI 测量的布局使用不同的字号。验收覆盖副屏直开、跨屏后首次提示和同屏再次提示，并带上智能和高级入口。[测量与绘制](../../src/slic3r/GUI/Redesign/GenerationCompletionToast.cpp#L140) · [测试数据](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/toast-200-and-cross-repeat/result.json) · [副屏错位截图](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/toast-200-and-cross-repeat/error-toast-0-200.png)
- 高级上传说明弹窗实测 200%→100%→200% 为 566×370→283×185→566×370。工作台人像优化进度卡已有 125%→200% 放大记录。当前代码在浮窗移动前从宿主计算最小尺寸，显示后混合 DPI 的重新布局仍待实窗复验。[上传说明证据](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/popup-200-direct/result.json) · [人像优化旧记录](#mainline-bugfix-portrait-cancel-20261126)
- 主窗口恢复位置时，笔记本控件与 Plater 已创建。旧设置对话框仍共用 `window_mainframe`，启动时跟着恢复位置，写入该键还要求对话框收到关闭事件。当前可见设置走重设计入口，旧窗覆盖保存值待确认触发路径。8 轮完成的实窗探查进程均以 0 退出。另一次主屏直开的提示补测因测试窗口失去前台中断，随后通过副屏直开、跨至主屏并再次触发取得对照。[几何持久化](../../src/slic3r/GUI/GUI_App.cpp#L5962) · [本轮证据](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/)

2026-11-30 用户指定优先排查新版创作的顶部错误提示，仍归 `advanced-creation-mixed-dpi-20261130`。本会话在 `codex/team/integration`，基线 `da69209488`。借助用户截图和 Windows 1.0.5 开发运行树 `56713d7d1fbc` 的既有双屏证据，定位截图中「请上传参考图或填写模型描述。」为 `empty_input`，经 Shell 进入智能和高级创作共用的 `GenerationCompletionToast`。截图内提示字形约 13 物理像素高，同画面「等待生成」约 22 物理像素高。独立隐藏窗口探针使用同版 wxWidgets 和该句原文。在 96／192 DPI 下 `wxClientDC` 测得 196×17／392×33，当前 `wxImage` 分层绘制均为 196×17。`GetPixelSize().y` 两屏都给出 14，离屏画布报告 96 DPI。把目标窗口换算的 14／28 物理像素交给绘制后，两屏测量与绘制分别一致。此轮取得离屏数据，保留既有正常 UX 的实窗对照。[同版字体探针](../../.tmp/dev/evidence/mixed-dpi-followup-20261130/toast-render-font-probe/metrics.log)

<a id="toast-dpi-proposal-20261130"></a>
### 顶部错误提示混合 DPI 修复（已实施，验收通过）

2026-11-30，本会话沿 `codex/team/integration`／`da69209488`。目标是在新版智能与高级创作中，按当前屏的 DPI 显示顶部错误提示。用户已批准实施与验收。返回点为 Windows 实窗回归试点，耗材色号另待新版工作台复验。

- 范围为 Windows 的共用 `GenerationCompletionToast.cpp` 及所需的私有声明，附对应定向测试与维护说明。该组件拥有提示的文字排版、图标、位置和显示周期，从新版创作宿主读取当前窗口 DPI 和屏幕工作区。智能、高级模式通过现有 Shell 入口传入提示内容，生成资格、命令、草稿和任务生命周期由各自的现有模块管理。[共用展示入口](../../src/slic3r/GUI/Redesign/RedesignCreationModel.cpp#L134)
- 先以宿主窗口的 DPI 计算本次字号、行高、内边距和图标。字号规格为 14 逻辑像素，在 100%／200% 屏传给 Windows 分层位图的字体分别为 14／28 物理像素。宽度计算与换行复用现有 `generation_toast_lines()`，测量与绘制使用相同的图形渲染器、字体及像素字号。分层通路失败后，恢复普通窗口样式，用目标屏上的普通绘制字体和对应测量显示提示。[当前绘制](../../src/slic3r/GUI/Redesign/GenerationCompletionToast.cpp#L76)
- 根据目标 DPI 得出的完整外框尺寸（含阴影）计算水平居中及显示器工作区限位。窗口落到目标屏后，用本轮计算的最终尺寸校准弹窗并提交分层画面，确保首次 `Show()` 使用同一套位置和尺寸。已显示时沿用宿主移动、尺寸、DPI 事件，复用弱引用延后重排，并检查当前提示仍属于有效显示周期。重排延续原截止时间，重新触发提示才开始新的 3000ms 周期。[当前位置与计时](../../src/slic3r/GUI/Redesign/GenerationCompletionToast.cpp#L161)

| 修改风险 | 影响与控制 |
| --- | --- |
| 中 · 跨屏事件顺序 | 移动、改尺寸和 DPI 回调可能连续到达，造成首帧错位、抖动或已关闭提示重现。布局和画面取同一次宿主 DPI，丢弃过期回调，检查拖动时的首帧及反向跨屏。 |
| 中 · 长文案和边缘 | 字号恢复后能放下的文字可能变少。按实际绘制字体折行，用含阴影的窗口外框做限位，核对极窄窗口与靠边位置。 |
| 中低 · 同窗复用与分层失败 | 成功提示复用该窗口，样式恢复顺序异常会出现黑块、透明残留或空白。回归成功→错误→成功和分层绘制失败的普通绘制回退，核对焦点、阴影与图标。 |
| 低 · 生成与草稿 | 改动集中在展示层。用空输入的原有拒绝规则复验实际入口，按点击前后日志与界面状态确认草稿保留以及无新增生成组或任务。 |

实窗采用同一份独立配置，使用新版创作主窗口和 100% 主屏、200% 副屏。空输入用例沿用 TG-05 与 TG-11，智能模式无图无描述时点击「生成3D模型」，高级模式同样留空并点击底部「生成2D设计图」。前置条件为两模式按钮满足原点击资格，相关模型配置检查已经结束。短文案预期为「请上传参考图或填写模型描述。」。记录提示所在 DPI、首帧、字形裁图、外框和日志。200% 的字号应为 100% 的约两倍物理像素，对照同一字体并允许字形取整。空输入路径使用本地预检，成功及分层回退用真实 wxWidgets 提示组件做对照。

| 用例 | 操作 | 通过条件 |
| --- | --- | --- |
| TOAST-DPI-01 | 两模式各在 100% 主屏触发空输入提示 | 文案、布局、颜色、阴影和位置与主屏基线一致，确认暂无生成任务新增。 |
| TOAST-DPI-02 | 两模式在主屏先显示一次，等提示关闭，拖到 200% 副屏，先后触发两次，再拖回主屏立即触发 | 首次弹出即按所在屏比例绘制，红叉和文字在黑框内，同屏两次尺寸一致，拖回主屏恢复基线。 |
| TOAST-DPI-03 | 保存副屏位置，智能、高级模式各用独立新进程从副屏进入新版界面，分别首次触发提示 | 首个提示在副屏即可读且居中，窗口和图标均按目标 DPI。 |
| TOAST-DPI-04 | 提示可见时立即跨屏和移动窗口，验证两个方向 | 提示随宿主定位，经过屏幕边界时无持续错位、重影或抢焦点，以本次最初展示时间为计时起点。 |
| TOAST-DPI-05 | 两屏将窗体收窄到支持的尺寸，触发实际提示，用同组件补测必定换行的长中英文文案 | 正常排版和多行完整显示，图标、文字与黑框对齐，外框留在可见工作区。 |
| TOAST-DPI-06 | 3 秒内连续两次触发提示，再做切换模式、切页和最小化恢复的对照 | 同一时刻只有一个提示，最后一次触发后约三秒收起，切换或最小化立即收起，恢复时旧提示不重现。空闲时录屏按原 ±300ms 口径。 |
| TOAST-DPI-07 | 在提示显示或 DPI 重排排队时关闭测试主窗口 | 提示随窗口关闭，测试进程正常退出。 |
| TOAST-DPI-08 | 组件级执行成功→错误→成功，再检查分层绘制失败后的普通绘制 | 正常成功提示文字、图标与布局可见，分层样式准确恢复，普通绘制兜底的文字可读且显示生命周期正确。 |

审批后复用现有 `GenerationClickFeedback` 定向测试验证换行和计时，进行 Windows 增量构建，再用源码匹配的运行树完成实窗用例。交付本轮运行身份、对照截图或录屏和用例结果。回退单元为本次提示组件和对应测试补丁。

2026-11-30 完成修复与 Windows 内部验收。同一顶部提示组件以宿主 DPI 对错误排版和 Windows 分层位图应用一次像素转换。首个提示在移动至目标屏后校准最终物理尺寸。可见提示在移动和尺寸事件中跟随宿主，DPI 回调延后校正并用本次提示身份及到期时间排除过期重排。[实现](../../src/slic3r/GUI/Redesign/GenerationCompletionToast.cpp)

最终 Windows 1.0.5 运行树的源码身份为 `6e64ddd46e16`，DLL SHA-256 为 `63f9c45d9f751eae528ef30e9cdf61c96852c7aa76ce11cbdd3a34da17509b18`，19,609 项安装文件通过完整性验证。用例 `TOAST-DPI-01`～`08` 全部通过。新版智能和高级模式主屏→200% 副屏→主屏字形分别为 185×13→372×26→185×13 物理像素。副屏冷启动及跨屏后首个提示均已覆盖。四次显示中往返拖动的录像采样，在主窗口完整进入目标屏的首个样本里，提示已匹配目标屏。窗口跨着屏幕边界重排时仍有短暂过渡，实际收起用时 3002～3334ms，计时从首次显示开始。静止状态重复触发后用时 3010～3014ms，切页、模式切换和最小化恢复均清理旧提示。6 个最终产品测试进程均以 0 退出，对应 PID 无 Windows Application Error 事件，测试期间生成提交及新模型产物均为 0。[构建收据](../../.tmp/dev/logs/20261130-190230-741/result.json) · [用例报告和截图](../../.tmp/dev/evidence/toast-dpi-fix-20261130/index.html) · [退出检查](../../.tmp/dev/evidence/toast-dpi-fix-20261130/clean-exits.json)

计时和换行复用原 `GenerationClickFeedback` 的两条用例，使用当前源码头文件定向编译，通过 23 条断言。原测试目标触发较多无关文件重编译，已结束自有该次构建，保留其日志。使用同版 wxWidgets 和两个产品 SVG 对成功→错误→成功、长文本和真实 Win32 分层失败回退做组件验证。两个 DPI 下成功提示前后截图相同，普通绘制回退可读。耗材仍待新版工作台复验，返回 Windows 实窗回归试点。[定向逻辑测试](../../.tmp/dev/evidence/toast-dpi-fix-20261130/logic/result.log) · [组件测试](../../.tmp/dev/evidence/toast-dpi-fix-20261130/component/delivery/component-result.log)

## SDK/MOBILE-WORKFLOW-20261104：独立模型与制造SDK

目标：交付独立Model SDK、共享Core/SmartSlicing制造桥与公开ABI，供平台Worker和Android封装显式消费；与普通桌面构建解耦。

状态：SDK08本地独立编译、消费者、公开符号、依赖和声明工程样本已由开发、独立检视、第三QA验证。Windows x64与Android arm64-v8a具备可消费制品；完整桌面GUI、iOS、手机真实JNI/EGL和实物打印未验，不以SDK编译替代产品验收。

本轮：用户于2026-11-04授权提交远端PR，并要求基于最新远端。提交现场基于integration abb26f03848dd2da99315fe9b779a3f21df945dd，保留远端新架构/文档维护规则，移植已验SDK源码；平台与Android分别提交关联PR。原开发worktree和不可变包保留，不将旧包冒充最新远端重建。

范围：src/orca_model_sdk、mobile-slicing独立构建、src/orca_mobile_slicing_sdk薄适配及VertexColorRegionEditor可关闭计算接点。公共ABI不泄露GUI/私有核心类型，不为SDK重写桌面工作流。未知工程语义/缺面身份映射的精确修改明确拒绝，原件只读。

验收与下一步：保留已完成SDK编译、C消费者、ABI/架构/依赖和原生工程往返证据；同步后的源码及文档运行当前门禁。创建Draft PR后等待最新CI、非作者复核和维护者确认；不自动合并、发布或线上迁移。真实厂商和设备/实体质量后续联合验收。


当前状态唯一入口为[短状态](../../docs/coordination/current-development.md)。本页保留当前工作项、稳定编号及既有标题跳转；完整旧记录在[既有开发记录](../history/development-records-20261103.md)。归档包含未结事项，不改变其状态、授权或恢复条件。

| 入口 | 用途 |
| --- | --- |
| [ARCH-20261102当前项](#current-arch-20261102) | 平台架构、R1返回点、本轮文档治理与PR文档同步 |
| [文档同步机制](../coordination/documentation-sync.md) | 每次PR更新相关维护文档，或填写无影响理由 |
| [上游返回点快照](../history/development-records-20261103.md#upstream-state-50247bb89e) | 合并保留的其他会话状态与未结，非本轮执行队列 |
| 下方既有任务标题 | 保留旧链接；按所选任务读取原记录，不通读全部历史 |

<a id="current-arch-20261102"></a>

# 2026-11-02 ARCH-20261102：最新主线基线与平台架构梳理

<a id="independent-pr-review-handoff-20261202"></a>

**2026-12-02 独立 PR 审查交接补充。** 承接 [PR #92](https://github.com/arsenaltj/OrcaSlicer/pull/92)。成员反馈只在 PR 看到审查发现，并遇到审查后代码被修改。规则要求主会话先在开发者当前会话逐条报告问题、证据、影响和建议，再按现有授权同步到原 PR，等待开发者决定本次修、先验证、延期或反证关闭。选择先验证时，结果回到会话供开发者决定是否修改。

本会话将已核查的五份规则差异同步到 `D:/OrcaSlicer-version/OrcaSlicer`，在 `codex/team/integration` 自 `beb2713881f521d45dc16052dcf35d2d54bf684f` 形成独立本地提交 `5967e0e33fa8164c51f2895e8cecd8e9b84bbc86`。范围为根规则、独立审查技能、PR 模板、架构评审说明和团队 SOP。已核对两处工作树规则差异一致。技能格式、文档同步 25 项回归、本地链接及该提交的 PR 同步声明样例均通过。该提交随 [PR #95](https://github.com/arsenaltj/OrcaSlicer/pull/95) 合入。[审查交接规则](../coordination/architecture-review.md#独立-pr-审查试点)

**2026-12-02 PR #95 首次交接验证未通过。** 基线 `317ef83891b21e8331fe6ec4651fbd7ee4afcdaf`，候选 `535d393a07c29c0e0348ddf7a6466651c618479e`。原创建会话核对了候选差异和自动检查，用户可见交付缺少审查结论、已审范围或未执行状态。PR 正文将独立只读审查列为待发起。GitHub 两条评论均为架构图，正式 Review 与行内意见均为 0。合入记录归属飞书机器人账号，飞书端非作者复核证据待核对。会话汇报、PR 同步与逐条处置保留待后续验收。

**2026-12-02 自动审查三项要求复查（分析完成，整改待决定）。** 用户明确目标为创建并提交 PR 自动启动审查、由专门的代码与架构专家 Agent 审查、主会话先逐条编号交付发现再同步 PR，由开发者决定处置。本会话单代理在 `D:/OrcaSlicer-version/OrcaSlicer`、`codex/task/windows-desktop-sync-20261202`、HEAD `535d393a07c29c0e0348ddf7a6466651c618479e` 核查当前规则、固定候选及 GitHub 记录，保留原两份协调文档修改和云端客户端计划草稿。

- `PRR-01`：入口仍为高风险、团队按需在第二会话调用，见审查 skill 的 description、架构评审第 2 步及团队 SOP 第 63 行。仓库现有 PR 工作流执行文档同步、架构影响图和集成约束，没有接入专家审查调度。创建 PR 可以完全跳过该 skill。建议明确 PR 创建和候选更新的必经调度入口，并区分 Codex 会话创建与 GitHub 网页／其他 CLI 创建，后者需要 PR 事件执行器。
- `PRR-02`：现有 skill 是供已存在的独立会话使用的审查指令，没有主会话创建专家子 Agent、记录其身份、等待返回并收集结果的步骤。建议由 PR 调度入口创建一个只读代码与架构审查 Agent，以完整 base/head 和相关消费者为范围，主会话等待结果；专家不递归创建审查 Agent，不能静默退回作者自审。
- `PRR-03`：skill 第 4 步和末段已包含问题、证据、影响、建议及先会话后 PR 的要求，但没有自动链路核对本次专家是否完成、零发现是否报告、PR 同步是否成功。PR 模板允许尚未执行，且发现表只在有发现时提示填写。建议每次交付明确的未启动／进行中／完成（发现数）／失败状态，绑定候选版本、专家身份、会话交付和 PR 意见链接。网页／云端发起的审查还需关联开发者会话，不能假定 PR 评论自动回到本地会话。

再次通过 GitHub API 核实 #95：正式 Review 0、行内意见 0、普通评论 2，后者均为架构图；当前 head 的 Actions 只有文档、架构影响、集成约束及标签／取消流程。#95 正文原文为“独立只读 Agent 审查待需要时由团队发起”。`5967e0e33f` 只补交接约束，没有改动自动触发与专家创建；不能把本次遗漏归因为成员未手动调用，也不能据此宣布审查零发现。账号侧的 Codex 云端自动审查配置和飞书端人工复核仍未取得证据。

建议验收覆盖有发现、零发现、Agent 失败、PR 同步失败、追加提交后旧结果过期及两种 PR 创建入口；一般发现仍由开发者逐条决定，合入阻塞沿现有非作者评审标准。下一步由开发者决定整改范围。本轮交付限分析及既有计划状态更新，审查规则与自动化配置保持待整改，#95 不补记为已完成专家审查。原 Windows 实窗跨屏采样等返回点沿原专项保留。

**2026-12-02 模块业务与 UX 审查范围补充（仅分析）。** 用户进一步明确专家应按模型库、智能创作、高级创作（用户称专家模式）、工作台、切片和打印等实际业务模块判断修改与回归，目标是减少修复旧问题时引入新问题。本轮继续同一会话／分支／HEAD，只读核查审查 skill、工程导航、平台映射和 CODEOWNERS，新增范围缺口 `PRR-04`，承接上述自动执行与交付缺口。

- 已有覆盖：skill 第 2～3 步要求查状态所有者、事件／文件／协议／缓存／异步及未修改消费者，覆盖旧数据、失败、取消、迟到结果、撤销和恢复。`review-map.json` 的 `landscape.capabilities` 已有创作、工作台、模型库、智能及原生切片、工程配置和打印的源码范围、状态归属、契约与测试入口；工程导航区分智能与高级的状态所有者及共享文本能力。现有五个 `landscape.scenarios` 是配色、供应商、账号、资产和切片参数的验证提示，不能等同于用户上述各业务模块已经逐项完成审查。
- `PRR-04`：通用消费者回归审查和模块地图已存在，但 skill 未明确要求装载受影响模块的业务／UX基线，输出直接修改与间接受影响的模块清单，分别核对智能／高级消费者，以及逐模块记录原有功能、交互前后差异与证据。部分 UX 边界分散在工程导航、平台架构及业务契约中，尚未组成每次专家审查必交付的模块覆盖结果。CODEOWNERS 主要分模型生成、智能切片和共享区域，负责人匹配不能证明这些细分业务已审查。
- 最小建议：复用现有 `review-map.json` 和维护文档，要求专家按实际 diff 与具体依赖找到受影响模块；逐项记录“原有业务／交互—本次变化—潜在回归—已有证据／缺口—最小建议”，重点核对共享能力的多个消费者和模型库→创作→工作台→切片→打印的实际交接。补 UX 检查维度，包括输入保留／回填、确认与取消、按钮及忙碌态、导航与历史恢复、错误反馈、焦点／布局／DPI和窗口生命周期，按本次影响选取，保留已批准的模式差异。必要时由模块负责人在既有维护源中补专项规则，再由 skill 引用。

验证建议为历史已知回归回放与真实 PR 对照，分别覆盖公共文本修改影响两模式、资产／历史修改影响创作和工作台、共享预览修改影响页面生命周期，以及切片／设备修改影响正式结果与目标任务。源码推断、匹配版本自动测试、实窗 UX 和真机证据分别标注；只审既有证据，缺失作为待验证项交开发者决定，不为补齐审查自动代修或构建。专家审查用于降低回归风险，不能把静态无发现等同于全部业务和 UX 已验收。本轮只续记分析，规则整改与实施仍待明确决定。

**2026-12-02 统一整改方案评审稿待确认。** 用户要求先在会话交付方案、等待确认。方案合并 `PRR-01`～`PRR-04`：创建／更新 PR 的必经入口、一个只读代码与架构专家的创建与等待、直接及间接模块的业务／UX覆盖、当前会话及 PR 的同编号报告、版本与执行状态校验、开发者逐条处置及团队规则共享。拟复用现有 skill、模块地图和协调文档，按需补模块规则参考与交付校验脚本／定向测试；规则正文、skill、脚本及远端配置仍未实施。Codex 会话入口先完整打通；网页／独立 CLI 的 PR 事件执行器及原会话关联另作为同方案的明确验收项，先验证执行身份与支持的回传方式，未贯通不得宣称所有入口完成。验收含真实 PR 与 #95 固定版本回放、有发现／零发现、共享能力跨模块、专家失败、同步失败、版本过期、重复触发及延期处置。一般发现不新增强制修复门槛，合入阻塞沿原非作者评审标准。详细评审稿仅在本轮会话输出，主计划只保留状态和范围；原四项缺口及产品返回点保持。

**2026-12-02 两项目标可达性评估。** 用户继续评估自动触发 skill 和当前会话／PR 双端问题汇总，本轮仍为方案讨论。Codex 当前会话内创建及更新 PR 的路径，基于明确的入口委托、专家创建与等待、主会话汇报及 PR 发布核对，可作为整改必达验收目标，开发者无需再次手动请求审查。网页或独立 CLI 创建的 PR，需要事件执行器、有效执行身份及开发者会话关联与投递通道；尚未验证的回传能力不能承诺已覆盖。仅修改规则或只在 GitHub 开启云端审查，都不等同于本仓库 skill 已自动执行并完成双端交付。验收须使用真实 PR 对照专家身份与候选 SHA、当前会话可见报告、同编号 PR 清单及同步回执；零发现与失败也须有状态。跨入口目标在外部会话回传未通过前保持部分待验收，不标全部完成；实施仍等待用户确认。

**2026-12-02 用户收敛整改范围（实施待确认）。** 用户明确本次只覆盖“在 Codex 当前会话中创建、更新 PR”。此决定取代前述方案中的双入口验收要求：网页／独立 CLI 创建 PR 的事件执行器、外部执行身份及原会话关联与回传移出本次范围，不自动转为后续执行项，也不再作为本次完成条件或阻塞。Codex 会话内仍需自动启动一个只读专家、核对直接及间接模块的业务／UX影响、先向发起 PR 的当前会话逐条报告再以同编号同步原 PR，并明确零发现、失败、过期及同步状态；开发者无需再次手动发起审查，是否修复及补测仍由开发者逐条决定。本轮仅更新范围和状态，`PRR-01`～`PRR-04` 的规则与执行链路整改仍待用户确认实施，既有 #95 结论和其他产品返回点保留。

**2026-12-02 收敛方案获准实施。** 用户明确“确认实施”。沿本会话、D 盘既有分支及未提交状态推进 `PRR-01`～`PRR-04`：根入口委托、现有独立审查 skill 的主／专家职责、六类模块业务／UX规则、固定版本与双端报告校验脚本及定向测试；验证专家实际运行、零发现／失败／重复／过期及候选不被审查修改。仅覆盖 Codex 当前会话内创建、更新 PR，未授权自动代修审查发现、扩展网页事件执行器或变更合入门槛。原协调文件差异、云端客户端草稿及产品返回点保留；实现与验证证据随后在本条续记。

**2026-12-02 本地实施与定向验证完成，真实新 PR 双端验收待进行。** 本会话在 D 盘既有分支落实根 AGENTS 必经委托、仓库 skill 的主／专家职责及隐式发现配置、六模块业务／UX与团队增规入口、固定 base/head／规则摘要／专家身份／工作树保护的 `scripts/pr_review_handoff.py`，同步架构评审、团队 SOP、PR 模板与工程导航。父会话负责报告和同步，专家只读核对候选和既有证据；零发现也报告，失败／过期不冒充完成，普通问题仍可由开发者延期。新增 26 项真实隔离 Git 历史上的离线回归，覆盖两模式独立分类、全文与目标一致、先会话后 PR、Agent 失败、同步异常、base/head／规则过期、同候选去重与跨会话再报告、并发编辑保留及开发者既有决定；已接入现有文档检查任务，不增加 Windows 构建或新合入门槛。原 25 项文档同步回归、skill 格式、当前 148 锚点／29 能力映射、README、本地链接及 diff 检查通过。首轮 skill 校验因系统 GBK 解码失败，改用 Python UTF-8 模式后通过；没有修改产品源码、执行原生构建或重跑已有产品验收。

实际只读专家 `01a235fe-2f4d-7212-bd82-7a38d497e52a` 按 #95 的完整 base/head 回放 27 文件差异及未修改消费者，分别记录六模块，返回零证据充分的具体新增缺陷。父会话校验结果并生成报告后，在当前会话交付零发现摘要、模块覆盖与证据缺口；未将摘要冒充脚本要求的逐字全文会话回执，未发布或伪造 GitHub 评论回读。历史回放不补记为 PR 创建当时审核。原生 353 通过／1 跳过和实窗三条十步来自读取同版既有记录，不是本轮重测；跨屏、逐帧、完整预览矩阵、云端生成和真机仍有缺口。旧审查包因交付校验器修正而过期并保留，专家重新核对当前格式后按新包规则摘要交付，未复用旧规则结论冒充新结果。

本轮证据位于 `.tmp/dev/pr-review/validation-20261202/`（26 项与 25 项测试日志、GitHub #95 原始元数据及专家 JSON）和 `.tmp/dev/pr-review/arsenaltj-OrcaSlicer/95/0004f8648661ef47942dfd5dbbe98180194d998938626790724a2feb72334842/`（包与完整报告）。规则自动选择依赖 Codex 执行仓库入口，不是平台级事件拦截；脚本只能校验如实提供的会话确认及 API 回读。新 PR 自动触发、当前会话完整报告、GitHub 实际发布／回读的全流程仍列待验收；当前无新 PR 提交授权，不自动提交／推送、创建测试 PR 或向已合入 #95 发布测试评论。原协调差异、云端客户端草稿和产品返回点保留。

**2026-12-02 本次审查整改远端交付获准。** 用户明确要求提交 PR 审查相关改动、创建 PR 并推进远端合入，替代上轮未授权远端提交的状态。本会话沿 `codex/task/windows-desktop-sync-20261202` 快进同步已合入 #95 的集成基线 `5c40eb50baced959dc843497d4dfebdc7e2236c6`，保留 D 盘协调文件中的其他事项与云端客户端草稿，只提交本次审查规则、交付脚本、测试及维护说明。PR 创建后自动委派一个真实只读专家，完整交付当前会话报告，再同步原 PR、回读并校验；此轮不复用 #95 的历史结论。当前鉴权身份为 `tony20160206`，现有同分支无打开 PR；合入按对应候选 CI、非作者复核及维护者流程核实，不修改保护或冒充审批。产品源码和既有 Windows 验收输入未变，不因此重建或重跑产品测试。审查发现仍交开发者选择，提交授权不扩展为自动代修／补测；本轮执行与最终 PR 证据存于忽略目录 `.tmp/dev/pr-review/submission-20261202/`。

最终本地复验续记（2026-11-03）：受测提交0f742877ed完成Windows Release增量构建，624项相关C++用例623通过、1项符号链接平台条件跳过、0失败（116.68秒）；工作台标准化和启动预设补齐的两条回归均通过，未修改产品恢复行为或删除原断言。桌面应用链接亦成功，收据`.tmp/dev/logs/20261103-193625-871/`和`.tmp/dev/logs/20261103-194225-737/`，保留首次失败收据。没有安装/启动本候选或刷新在用运行目录，真实主窗口、服务与打印仍未验收。追加本段及短状态仅记录结果；产品和测试输入与受测版本一致，最新PR源HEAD和云端/图表身份由对应GitHub元数据确认。

PR交付续记（2026-11-03）：[PR #60](https://github.com/arsenaltj/OrcaSlicer/pull/60)已创建为Draft，目标集成50247bb89e；当前分支为codex/task/architecture-maintenance-20261103。文档检查在创建及修改正文后均真实通过（41614084996、41618620376），已通过API将其设为集成必需检查并限定GitHub Actions提供，修改前后回读确认其他既有保护字段不变。仓库原策略只登记Windows构建；本次将文档项同时加入bootstrap/集成锁/服务示例及校验，保留Windows策略而未重新应用整套远端保护。文档声明只检查PR HEAD，已合入基线继续验证构建。18项bootstrap、57项服务/适配器、53项集成守卫定向回归通过；其余运行与授权边界不变。

在线图续记：[同一站点的PR入口](https://arsenaltj.github.io/OrcaSlicer/pr/60/)已加入五层平台图，保留原业务画布与状态图。首次完整版本绑定实现提交1e761a8e07、成功Actions任务41614151851；人工用同版发布助手追加现有网页分支，Pages提交72ae4c39af构建成功。15文件HTTP哈希、5层/29能力、5视图各9/9且零错误警告及原69条历史记录核验通过。默认分支助手须随本PR合入才升级白名单，本轮不是自动合入/发布流程验收；后续源HEAD变化时按对应新Actions版本追加，不覆盖原版本。证据`.tmp/architecture-audit/docs-refresh/`。

合并后原生复验续记：共享头文件/配置使核心、GUI与测试目标重编译；核心与GUI库及测试程序编译通过（5641.38秒），623项定向回归621通过、1失败、1平台跳过（116.48秒）。失败用例将启动/切换时补齐预设列表的update_filament_count混入已加载工程的清洗矩阵标准化，与现有PresetBundle恢复契约冲突；保留全部耗材/配置断言，改为工作台实际使用的update_multi_material_filament_presets，并补伴随用例保证原生选择补齐行为不变。产品实现未因此修改；增量复验及应用链接结果由上方最终续记承接，失败收据保留`.tmp/dev/logs/20261103-174628-118/`。旧CRT警告、主窗口/真实服务/实物打印及既有build_all零job失败继续独立保留。

远端交付授权（2026-11-03）：用户明确要求提交本轮PR、将文档同步检查设为必需，并将五层架构图更新到现有GitHub架构站点。保存本轮39文件为5e383e5707后，普通合并最新集成50247bb89ecb9d4af364242bc8c6ba037395e774；源码冲突合并保留耗材配置快照与Session Ports收口，自动合并部分保留主线模型修复/套装同步。上游新增141行计划及原短状态完整迁存历史，不接管其未结事项。当前使用codex/task/architecture-maintenance-20261103，目标codex/team/integration，不直接推送或合入受保护基线。合并后的构建/回归、远端PR/CI、保护设置和在线图发布按本轮真实证据更新，前轮构建不冒充新候选验收。

当前授权与交付（2026-11-03，DOCS-PR补充）：用户明确要求落地前轮文档建议，并增加每个PR同步相关文档的机制。本轮完成根AGENTS日常架构/文档维护原则，保留原授权、验证和原件保护边界；工程导航补齐后处理、账号、资产、CAD/SDK与DFX，快速开发清理固定模型档位/旧样本约定及自动提交歧义。根规则的安装目录故障复盘迁入既有记录页，稳定约束仍在根规则。

主计划整理：原2582行、435304字符保留当前项与原标题，完整旧正文迁入`Docs/history/development-records-20261103.md`；146个原标题顺序保留，145个跳转定位对应原记录，旧锚点继续可用。原文除相对链接重定位外保持一致，未结/延期及原授权不变；校验与迁移前快照在`.tmp/architecture-audit/docs-refresh/`，不新增执行台账。

PR机制：新增`check_documentation_sync.py`、25项真实Git历史/CLI回归、只读`PR documentation sync`工作流与PR模板段落。每个PR选择已同步或无需更新并说明；已同步必须列出该PR实际改变内容的维护文档，进度/历史、纯改名、删除及换行符变化不计入。候选文档帮助定位，语义由复核人确认；修改PR说明也触发轻量重验，不自动生成/提交文档或发送评论。验证：25项回归通过，当前230处维护文档引用/历史跳转、README同步、92锚点/29能力映射（2844文件清单）及diff检查通过；本轮未改产品行为，不重建原生应用。

交付与未结：修改保留本地，未提交/推送/开PR，GitHub新检查未取得远端运行证据。工作流、脚本、测试、模板和文档需一起进入团队分支；维护者将`Documentation update check`配置为必需后才构成强制合入门槛，本轮未修改远端保护设置。规则/文档治理本子步已完成；R1产品返回点及GUI/CRT未结保留于下文，后续路线不自动扩展。

目标与授权：用户要求基于最新主线编译后继续开发，并从大到小梳理 Orca、AI 工作流、3D 后处理、账号、模型库、DFX 等架构，审查 PR #57 旧图、调研 GitHub 方法并提出解耦路线。用户明确 DFX 为诊断、日志、故障定位、性能与可靠性。本会话 / `codex/team/integration`，当前 checkout `D:/Workspace/20_3DMaker/OrcaSlicer-current`；旧工作区和未结历史保留。本轮范围为架构模型、报告工具、相关检查和文档，没有将历史产品优化建议整体转成实施队列。

已完成基线：重新取得远端集成 `09bd370e0dc6e2572069469036d81863591bbab3`，前轮 Windows VS2022 x64 Release 的 catalogs/build/install/runtime-check/python-check 五步通过，源码身份 `dd4859562abb3d02e5802611330868382a14f6458fdfbdd8b4fb2216ca358496`，证据 `.tmp/dev/logs/20261102-160809-960/result.json`。产物 `.tmp/dev/run/Honor Forge Studio.exe`，EXE/DLL 哈希和私有依赖补齐证据保留于该 checkout 的 `.tmp/dev`；没有把本轮图表工具变动当作产品源码变化重复编译。CRT 链接警告和 GUI/真实业务/实物打印边界仍独立保留。

本轮 R0：沿用 review-map、code-review-graph 2.3.8、Archify 2.16.0，建立五层、29 能力、源码/测试入口、状态归属、真实构建边界和需求检查范围；目录默认归属与符号解析覆盖分别公开。旧页及 report.json 返回404，改为核对原提交的77个源码锚点与当前源码，修复2处失效锚点、1处悬空业务引用和3条安装目录旧说明。新增 `--check-map` 检查、离线导航回归，扩展原CI但不发布；README同源生成。首次全平台索引因临时SQLite超过1GiB且未完成而停止，保留文件清单、采用重点边界解析，不伪称全仓完整调用图。

验证与交付（R0已完成）：架构Python回归31项、离线DOM遍历36个下钻视图、89锚点/29能力映射、README同步、AI集成守卫（Git未跳过）和diff检查通过；5张独立图均9/9且零错误/警告。平台概览四种桌面尺寸浅/深色检查及截图人工复核通过，交付副本与受检HTML哈希相同。清单2841文件，符号解析866文件；861文件按明确路径、1644文件按目录默认归属，不能当作逐文件完成业务解耦。内置浏览器策略禁止直接打开file://，交互页无浏览器实测结论。图和verification.json保留于 `.tmp/architecture-review/platform-20261102/`，工作区交付入口 `D:/Workspace/20_3DMaker/output/architecture-platform-20261102/index.html`；本地静态工具检查不冒充新云端CI运行。

2026-11-03 R1第一步（用户“继续下一步”授权，实现与自动回归完成）：沿用本会话/分支，从“配色候选生成→接受/放弃→撤销”收紧既有BeautyWorkbenchSession边界。候选基线、历史/文件检查点和发布文件改为Session私有状态；宿主调用start_draft/complete_accept/discard并通过Ports恢复预览/清理文件，接受回调增加草稿revision检查。同步迁移共享该入口的修复/耗材/人像调用；供应商协议、保存格式与原生提交校验沿用既有实现。耗材保存失败恢复不成功时保留候选与历史，并移除恢复快照中未提交的原生配置，便于安全重试。

R1验证与交付：Windows Release GUI库与slic3rutils目标编译通过，相关286项回归全通过（50.08秒），包括新增8项无GUI对象的Session行为用例；新增8项在随机顺序/同一进程下109断言通过。集成守卫ok且Git未跳过，映射92锚点/29能力和README检查通过。测试源码身份`b0c6260a5c4cbb7e07ff2c2d7e5cd608ac8b6fd834cce648373e36fafa1b488f`，原生身份`fc030bba951b38244cc87c9fe72e8dc432ef89a94fa6a6f74caa9fb28d6dcb83`；证据`.tmp/dev/logs/20261103-110521-993/`及`.tmp/dev/architecture-r1-20261103/`。应用EXE/DLL增量构建通过（`.tmp/dev/logs/20261103-112919-609/result.json`），独立安装19,642文件并通过现有运行树/Python校验，原生身份与受测版本一致；产物`.tmp/dev/architecture-r1-20261103/run/`，完整回执`verification.json`及`trial-runtime-state.json`。原`.tmp/dev/run`被进程占用，刷新脚本在写入前停止；保留在用目录与进程，另行准备本轮目录且未启动新应用。首次沙箱内MSVC出现C1902，授权沙箱外构建后通过；保留原有LNK4098 CRT警告。主窗口真实操作/服务/实物打印未验收。

下一步与验收：R0已交付；R1本轮只实施上述一个生命周期接缝，验收成功、取消/保存失败、过期回调、放弃恢复失败、接受后撤销/重做和文件保留。后续R1扩展及R2—R5仍按 [平台路线](../architecture/PLATFORM_ARCHITECTURE.md) 保留建议，不自动展开。全部改动本地未提交，未推送/开PR/发布；旧PR #52云端事项保留在下方历史，当前不自动接管或声称其已通过。

2026-11-03前轮文档维护评审（以下保留评审时结论，本轮实施见上方DOCS-PR）：用户要求评估AGENTS及其他文档是否需要优化。核对根规则、工程导航、主计划、快速开发、架构/协作/交接说明、PR模板等12份核心入口及本地引用。根规则已有分级验证、集成守卫、映射同步、原件保护与授权边界；建议把日常架构维护的状态所有者/消费者/依赖方向写得更明确，将故障复盘与长期规则分层，清理快速开发中的模型档位/阶段资产约定，补齐平台业务导航，并改善2578行主计划的当前项与历史定位。上述规则重组及历史迁移均为评审建议，根AGENTS与既有授权范围未改写，不视为下一轮自动执行队列。

本轮可确定修正：平台说明的2处ADR链接按Git实际大小写定位；架构评审说明统一五层首页与旧业务画布的入口、补齐第5张图/回执说明；打印与颜色边界按现有客户端默认GLB及OBJ/GLB载入、导出实现更新，保留OBJ ColorIntent与项目3MF的边界。修改限文档与本段/短状态，按本地引用、内容/源码依据和diff验证，不重建应用或重跑产品回归。R1原生构建、测试、运行目录及未结验收继续按上段证据保留。

<!-- prior-records-index:start -->

# 2026-10-28 UX/N-HONOR-AUTH-20261024：荣耀账号 PR #52 远端提交

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-001)

# 2026-10-28 UX/N-HONOR-AUTH-20261024：最新集成分支与荣耀账号本地合并构建

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-002)

# 2026-10-28 UX/N：荣耀账号整改（已授权实施）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-003)

## 已确认的接入条件与范围

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-004)

## 页面及状态行为

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-005)

## 客户端 OAuth 与会话模块

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-006)

## 代码组织与实施步骤

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-007)

## 首版验收及交付边界

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-008)

## 首版历史验证（最新指定回调结果见本节顶部）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-009)

# 2026-10-27 新模型结果页修复卡显示时机整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-010)

# 2026-10-27 本地语义模型轻量化与纯净包交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-011)

# 2026-10-27 当前提交纯净安装包交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-012)

# SMARTSLICE-CLOUD-20261024：智能切片增加本地与 YOYOClaw 云端推荐来源（三目标保留，底部布局统一已构建并完成本地界面检查）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-013)

# MERGE-PR40-20261024：GUI 工作区恢复修改已合入本地最新 integration（已构建验证，未推送）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-014)

# BUILD-20261022：同步远端最新代码，仅保留两个本地提交（合并与 Windows EXE 构建通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-015)

# 2026-10-26 工作台 AI 配色与荣耀套装同步 PR #45

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-016)

# 2026-10-26 AI 配色色数滑杆悬停重复绘制修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-017)

# 2026-10-26 色数输入、荣耀语义进度与浮动卡层级修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-018)

# 2026-10-26 荣耀人物套装 V2 语义约束配色（代码、构建及 GUI 成功/回退分支已验证）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-019)

# 2026-10-26 荣耀耗材套装六实体色（实施完成，四头 GUI 已验证）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-020)

# 2026-10-26 原始外观证据与 AI 配色恢复整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-021)

# 2026-10-26 一键修复稳定性与纯净打包门禁同步默认分支

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-022)

# 2026-10-25 当前 3D 工作台版本纯净内部包交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-023)

# 2026-10-25 3D 工作台自动检查弹窗时机与圆角修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-024)

# 2026-10-25 3D 工作台 CGAL 自动修复崩溃整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-025)

# 2026-10-25 PR #43：生成后 3D 工作台完整整改与 CI 收尾

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-026)

# 2026-10-25 PR #42：YOYOClaw 合入 3D 工作台分支（本地完成）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-027)

# 2026-10-24 3D 工作台耗材与模型双向映射整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-028)

# 2026-10-24 3D 模型历史菜单与原子页面切换整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-029)

# 2026-10-23 3D 工作台细节修复与历史缩略图整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-030)

# 2026-10-23 3D 美颜工作台与色卡直导整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-031)

# 2026-10-23 3D 工作台侧栏、自动修复、耗材试色与底座整改

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-032)

# 2026-10-22 3D 模型工作台原色对照开关刷新修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-033)

# 2026-10-22 3D 模型工作台顶栏与防闪烁整改（已实施、实机烟测通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-034)

# YOYOCLAW-20261024-PR：生成能力与多模态 AI 润色 PR 已创建（待复核与 CI）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-035)

# 2026-10-22 PR #38：候选推送与 integration 冲突处理

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-036)

# 2026-10-22 远端 integration、候选验收修改与人像工作台分层组合

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-037)

# 2026-10-21 v2.5.0-alpha 候选分层同步：工程验证完成，待用户视觉与实体打印验收

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-038)

# 2026-10-20 UI-08 补充：Tab 与方案卡片视觉间距、选中边框（已修改并构建，待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-039)

# 2026-10-20 UI-08 补充：模式入口、原生标题栏与参数滚动条（已实现、构建及本机实窗验证）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-040)

# 2026-10-20 BUILD-20261020：最新集成代码 Windows EXE（已完成）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-041)

# 2026-10-19 Redesign 智能切片详情内嵌（已实施、已安装，待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-042)

# 2026-10-17 Redesign/原生 Gizmo 深色主题可读性（已实施，待 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-043)

# 2026-10-17 Redesign 切片页进入时相机首帧跳变（已实施，已安装，待 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-044)

# 2026-10-16 SmartSlice：完成事件到预览路由竞态修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-045)

# 2026-10-15 UI-10：返回图像设计后的生成按钮分流（实现及限定 GUI 通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-046)

# 2026-10-16 SmartSlice：连续切片状态同步修复完成

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-047)

# 2026-10-15 SmartSlice 架构说明与优化路线确认

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-048)

# 2026-10-21 PC-01 原生配色基准、色卡映射与按需自动划区

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-049)

# 2026-10-21 3D 模型历史记录打开闪退修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-050)

# 2026-10-21 PC-01 自动建议 4～6 色槽位身份与滑杆自动重优化

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-051)

# 2026-10-21 PC-01 V2 最终实现状态（代码完成，GUI 待人工验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-052)

# 2026-10-16 PC-01 人像颜色连通块后处理（代码验证完成，GUI 待验）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-053)

# 2026-10-14 SmartSlice：详情弹框单一自绘内容面板已实现，待视觉复验

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-054)

# 2026-10-14 SmartSlice：详情弹框滚轮重绘异常定位

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-055)

# 2026-10-14 SmartSlice：详情弹框滚动条主题修正交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-056)

# 2026-10-14 SmartSlice：方案详情折叠与状态文案收敛

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-057)

# 2026-10-13 SmartSlice：重启 Codex 后 Computer-use 重试结果

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-058)

# 2026-10-13 SmartSlice：预检不阻塞原生切片、估算校准与本轮验证

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-059)

## 2026-10-13 SmartSlice：真实 GUI 验收重试及工具阻塞证据

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-060)

## 2026-10-13 SmartSlice：预检阻塞与轻量/正式并发修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-061)

## 2026-10-13 E2 / UX-08：最新 integration 融合版已构建安装（待用户测试确认后再提交 PR）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-062)

## 2026-10-13 E2 / UX-08：工作台导入摆盘居中（实现、Windows构建及本机实窗验收完成）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-063)

## 2026-10-12—13 E2 / UX-08 / N5：Figma 配色弹窗 UI 收敛（实现/构建已完成，最终实窗待恢复）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-064)

## 2026-10-12 E2 / UX/N：切片导航入口澄清与修复（本机验证完成）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-065)

## 2026-10-13 A.3 / E2：当前资产与导入修复远端PR交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-066)

## 2026-10-13 A.3 / E2 补充：截图模型最终导入及3MF重开精度修复（已安装，构建/原生测试/真实GUI导入通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-067)

## 2026-10-12 3D资产稳定刷新与中央导入加载（本地实现/构建完成，GUI部分验证）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-068)

## 2026-10-12 用户验收后同步与PR交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-069)

## 2026-10-12 授权续修：五项工作台体验与事务修复（新版已安装，实际GUI与样本切片通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-070)

## 2026-10-12 A.3 / E2 补充：生成后拓扑修复与风险导入反馈

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-071)

## 2026-10-12 E2 / UX/N：本机四次 UX 提交融合与撤销崩溃修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-072)

## 2026-10-11 E2 续做：配色会话、图库与 GUI 组合边界

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-073)

## 2026-10-11 E2 当前优先：按文件拆分原子能力与极简界面组合

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-074)

## 2026-10-10 A.3 六次非人像 3D 对照与可编辑提示词框架

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-075)

## 2026-10-10 A.3 原图前处理：非人像覆盖与打印尺度优化

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-076)

## 2026-10-10 PR24 未合入原因核查（承接提交主线）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-077)

## 2026-10-10 轻量回退和旅程修复提交主线（承接 UX/N 与 C.4）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-078)

## 2026-10-09 轻量分区回退、主要旅程与性能显示检查（截至 10-10，承接 UX/N 与 C.4）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-079)

## 2026-10-09 UX／人像与本地优化融合（用户授权，承接现有 PR24）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-080)

## 2026-10-09 图库优化与主要用户旅程（用户反馈，承接资产及 UX/N）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-081)

## 2026-10-08 资产保存与模型图库（用户授权，承接模型/配色/工程及 UX/N）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-082)

## 2026-10-08 同事新增 UX 与交互提交整合（用户授权）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-083)

## 2026-10-08 美颜工作台手动填色与画笔恢复（用户反馈）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-084)

## 2026-10-08 真实生成旅程修复与后续 UX PR（用户授权）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-085)

## 2026-10-07 指定 UX 分支功能增量整合（用户授权）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-086)

## 2026-10-06 整体 UX 迁入 PR20 后主线（用户授权）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-087)

## 协作基线交接与本候选验证（2026-10-05）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-088)

## 2026-10-05协作基线：PR18后续UX接入

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-089)

# 当前优化计划：性能、架构轻量化与后续功能评审

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-090)

## 0. 当前任务台账与连续性（2026-09-26 对账）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-091)

### 当前自动推进顺序（替代下文旧排序）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-092)

### 2026-09-27 本机 GUI 补充验证（A.2/A.5/C.3/C.4）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-093)

### C.4 操作级性能覆盖与响应探针（2026-09-28，L）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-094)

### 负责方、版本和证据口径

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-095)

### 逐项状态、验收与去向

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-096)

### 两台 PC 执行边界

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-097)

### B.1 本机回归入口（2026-09-26）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-098)

### B.1 / C.4 本机性能基线（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-099)

### C.4 GLB 加载单点优化（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-100)

### C.4 新范围首轮：表面构建分配优化（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-101)

### C.4 编辑/保存前记录编码（2026-09-27 自动续跑）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-102)

### C.4 校验归因 / E3 旧执行计划退役（2026-09-27 自动续跑）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-103)

### B.2–B.3 六模型软件质量诊断（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-104)

### B.3 分阶段归因与消融对照（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-105)

### B.3 局部保色测试候选（2026-09-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-106)

### E1 文档轻量化结果（2026-09-26）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-107)

### 共享 PR（2026-09-27 分支纠正）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-108)

### 本轮决定与恢复点

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-109)

## 1. 2026-09-25 审查依据（历史快照，当前状态见第 0 节）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-110)

## 2. 合并两份分析后的取舍

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-111)

## 3. 固定产品主线和三类状态

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-112)

## 4. 原任务验收规格（按第 0 节决定是否执行）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-113)

### A：验收 PR16，形成新的可信起点

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-114)

### B：先解决普通实体耗材下的外观问题

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-115)

### C：先能编辑，再补充识别结果

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-116)

### D：把“生成准确”拆成能定位的质量问题

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-117)

### E：分开处理维护成本与发布体积

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-118)

### F：在实际材料上验证，再扩展叠色

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-119)

## 5. 验证按改动选择

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-120)

# 2026-10-11 打印机耗材配置与应用逻辑修复（实现及代码验证完成，GUI 待验）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-121)

## 2026-10-13 SmartSlice：端侧规则分析与三模式推荐（代码完成，GUI 验收受 CUA 阻塞）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-122)

## 2026-10-14 SmartSlice：确认弹框内容模式隔离与构建交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-123)

# 2026-10-13 SmartSlice 截图反馈：轻量结果/正式候选分层修正

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-124)

# 2026-10-14 UI-09：3D 生成结果页与工作台候选状态隔离（实现及构建完成，GUI 待验）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-125)

# 2026-10-16 SmartSlice：拓扑检查状态与 AI 模式切换解耦（已安装，GUI待复验）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-126)

## 2026-10-16 SmartSlice：连续切片结果不刷新根因定位（待实施）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-127)

## 2026-10-16 SmartSlice：连续切片 Preview 路由修复（已实现并安装，待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-128)

## 2026-10-16 SmartSlice：模式卡片保留最近成功切片状态

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-129)

## 2026-10-16 Redesign：切片页面移除多色、美颜与两处浮层（用户 GUI 验收通过）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-130)

## 2026-10-16 Redesign：切片页初始相机正面取景与缩放修复（10-17 用户反馈问题已修复）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-131)

## 2026-10-17 Redesign：切片页原生模型编辑工具栏（已实施、待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-132)

## 2026-10-17 Redesign：切片页进入时相机首帧跳变（只读分析，待授权）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-133)

## 2026-10-17 Redesign：切片页取景与原生 Gizmo 居中（已安装，待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-134)

### 原分析记录

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-135)

## 2026-10-17 Redesign：切片进度浮层与左下 3D 导航器水平对齐（已安装，待用户视觉验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-136)

# 2026-10-19 AI 智能切片精确预估交互（已实施、已安装，待用户 GUI 验收）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-137)

# 2026-10-14 打印机耗材应用后的原贴图恢复与自动建议数量隔离（实现完成，GUI待验）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-138)

## SDK-BASE-01：移动 SDK 与 v2.5.0-alpha 集成基线同步（2026-10-23）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-139)

### SDK-BASE-01 补充：原生 Moonraker 候选适配（2026-10-26）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-140)

## SDK-SMART-PR47：共享 SmartSlice PR 冲突同步（2026-10-27）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-141)

# 2026-10-27 远端 integration 同步与冲突修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-142)

# 2026-10-27 c500 纯净轻量安装包交付

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-143)

# 2026-10-27 配色不匹配向导排版与操作层级修复

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-144)

# 2026-10-28 官方 v2.5.0-beta 升级候选

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-145)

# 2026-10-30 UX/N-WORKBENCH-STYLE-20261029：切片浮层避让与标题栏白线（已实现，有限实窗验证；Windows包已构建，发布验收未完成）

[完整原记录（含状态、未结与证据）](../history/development-records-20261103.md#record-146)

<!-- prior-records-index:end -->
<a id="v102-native-pr-integration-20261127"></a>

# 2026-11-27 1.0.2 原生来源按最新远端集成

`V102-NATIVE-PR-INTEGRATION-20261127`。用户授权本任务关联所有本地修改提交正式 PR，并要求基于最新远端适配。负责流 `task-20261127-v102-native-pr-integration`，独立分支同名；base `7c7298edc895b1655138f2736bff563d339221aa`。源码最终来源为 SDK `0a86364f85d807ee24250789b74440b22f74c1b5`、SDK 工具 `7b03dbf3dc77636fcc67e7fce75623dde0792d01`、虚拟打印机 `819e4e609c6f136f5458f7d6304a7d452874f44b`。

SDK 来源已包含远端 base；以其最终净差为共享 C++ 真值，再按共同祖先仅合入工具与 VM 的最终有效差异。工具分支额外两份进度文档属于旧 prepared/fix1 阶段，逐路径登记而不覆盖现有状态；旧共享源码差异由 SDK 来源保留，不倒灌。文档维护同步在模块 README、领域边界与既有工具/VM 协议说明中，PR 填写文档同步声明。

本轮状态是源码集成与纯测试自测，尚待不同 Agent review 后第三 QA。只运行轻量 Python、图谱/架构及文档检查，无 Windows/原生编译、服务、手机、VM 服务、AI 或实体打印。旧真机、SDK、APK 与制品报告仍只证明其固定来源，不作为本合流提交的动态资格；GLB/受影响 AI、16KiB 动态资格、实体打印及未完成手机路线继续明确保留。提交不含大型制品、数据库、运行日志或私人配置。

下一步：冻结单一提交与全来源 coverage、验证/首错记录，释放唯一 writer；协调者安排独立 review→QA 后才 push/正式 PR，目标 `codex/team/integration`，不自动合并。原桌面 UX 与 held 专项按下方返回点保留，不恢复执行。

# 2026-11-27 CI shared color guardrail fix1

**主线**　`V102-NATIVE-PR-INTEGRATION-20261127` / `NATIVE-PR-SHARED-GUARD-PATH-01`，PR90 / run46022779649 / job140586381831 原1355项中1失败保留。

**本轮**　只适配测试的GUI转发入口与canonical共享实现联动，保留原physical-channel/兼容性断言；新增缺失/空实现及错误转发负例，完整guardrails59项通过。生产算法/SDK原件未改。

**未结**　fix1独立review/第三QA及更新后的CI待执行，不以本地59项替代全1355或新源码动态资格。

**下一步**　冻结本地测试修复提交并释放writer，交独立复检后由Root普通push更新PR90；不运行Windows/native/服务/设备。

**计划变更**　原CI首失败作为initial0保留，当前fix1尚待独立验证；不删断言、不恢复held流程。
