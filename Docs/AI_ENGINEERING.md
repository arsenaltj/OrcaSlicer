# 工程导航

本项目在OrcaSlicer上增加创作、后处理、账号、模型库与智能切片等业务，由Orca管理原生工程、打印配置、切片和预览。本页保留原文件路径，作为全平台任务导航；状态归属与实际构建边界以[平台映射](architecture/PLATFORM_ARCHITECTURE.md)为准。先按任务选择入口，不必通读历史报告或整个仓库。

## 有效入口

- [短状态](../docs/coordination/current-development.md)指向唯一[主计划](plans/2026-09-25-product-convergence-and-lightweight-plan.md)；实现以注明版本的源码/测试为准。
- [快速开发](coordination/quick-development.md)：本机独立增量构建和验证；机器路径以 checkout 的忽略配置为准，不照抄历史 `D:/Workspace/11_3DDY_Continue` 或其他机器路径。
- [架构评审](coordination/architecture-review.md)、[集成锁](../docs/architecture/ai-integration-lock.json)、[打印与颜色边界](domain/printing-color-boundaries.md)：按修改范围读取。Accepted 设计不代表已实现/验收。
- [平台分层与解耦路线](architecture/PLATFORM_ARCHITECTURE.md)：业务到源码、状态归属、实际构建边界、DFX 与渐进优化；结构化映射维护于 review-map.json。
- 高风险方案或 PR 可从架构影响报告出发，沿现有业务入口复核实际消费者和回归。试点由团队按需发起。[独立只读审查](coordination/architecture-review.md#独立-pr-审查试点)
- [团队 SOP](coordination/team-integration-sop.md)仅用于明确请求的远程协作；[交接流程](coordination/validation-handoff.md)仅用于相应交付。
- [PR文档同步](coordination/documentation-sync.md)：随相关代码维护说明，PR声明与CI核对实际文档差异；主计划/历史不代替维护文档。
- [配色历史证据](plans/model-coloring/README.md)和 `Docs/audits/`、`Docs/history/` 保留版本结论，不提供另一套当前待办。[续建来源](../CONTINUATION.md)解释已退役入口的 Git 追溯方法。

`Docs/` 与 `docs/` 有历史 Git 大小写差异，按目标实际拼写链接，不批量改名。忽略目录中的模型、用户资产、运行实例及证据不因文档清理而删除。

- 团队通过 `$windows-gui-regression` 选择飞书快照或仓库用例，操作 Windows 主窗口并生成本地 HTML。详见 [Windows 实窗回归](../tests/gui/README.md)。

### YOYOClaw 桌面设备身份与会话

Windows 设备身份存储、共享认证和刷新故障诊断见 [Sidecar 运行契约](../tools/ai/README_atomic_capabilities.md#yoyoclaw-desktop-auth)。

## 按任务定位

历史删除反馈沿 `ModelGenerationLibraryRemoval` → 共享 `ModelLibraryRemovalState` → 既有刷新调度；文件提交和清理仍在 `ModelLibraryDeletion` 后台事务。当前工作台必须同时核对原始选择与实际解析资产，完整卸载后才沿原历史加载器选择邻项；不能只删除卡片或清空路径。自动检查／拓扑修复通过 `WorkbenchLibraryBinding` 延续原选择，显示与登记别名仅按精确资产路径识别；显式保存版本独立，删除排除键和凭证规则不扩张。

当前能力文件、同事分工及后续极简界面组合入口见 [原子能力说明](../tools/ai/README_atomic_capabilities.md)。模型生成应用层以 `ModelJobApplication` 为入口；不要在 HTTP Handler 或新视图里再写一份设计/生成/恢复规则。能力目录会明确原生接口和仍依赖旧面板的工作台。

| 任务 | 先读 | 再沿调用链阅读 |
|---|---|---|
| 生成界面/结果交互 | [ModelGeneration FeatureHost](../src/slic3r/GUI/AI/ModelGeneration/ModelGenerationFeatureHost.hpp) | `ModelGenerationPanel.cpp`、`ModelGenerationPresentation*`、`ModelGenerationArtifactFlow.cpp`、`AIModelGenerationClient.cpp` |
| AI 创作描述与润色 | [AITextFeatureHost](../src/slic3r/GUI/AI/Text/AITextFeatureHost.hpp)、[AITextClient](../src/slic3r/GUI/AI/Text/AITextClient.cpp)、[文本应用](../tools/ai/text_capability_application.py) | 两模式共用文本能力与请求序号。智能模式由 `RedesignShell` 分别保留图片与文字草稿，生成只提交当前 Tab 的输入，魔法棒只润色文字。用户从智能页打开旧生成模型时，工作台先完成历史切换，创作页在可编辑返回时接收该记录的原输入。高级 Session 持有共享图文草稿和三页签选择。高级文字页只发送描述，图文页可附当前主视图。高级全局 2D 计划按本次页签冻结输入，规范化描述与编辑器原文分开，回读核对具体参考图身份。纯文任务关联的待存参考图留在本地草稿。高级 Session 按实际任务目标更新逐视图尝试状态。Sidecar 快照从生成当前版本的操作投影纯文来源。客户端用版本来源和图片校验保留可用设计，重开受影响的旧草稿时也采用同样的核对。首次提交的本地回执记录未参与提交的草稿，同一任务正常受理或核对后合并恢复。完成资产在独立工作台浏览，高级历史命令先校验目标再切换。 |
| 高级多视角创作 | [高级独立宿主](../src/slic3r/GUI/AI/ModelGeneration/AdvancedCreationFeatureHost.hpp)、[原子能力说明](../tools/ai/README_atomic_capabilities.md) | `AdvancedCreationSession`持有全局草稿／3D偏好／确认窗候选，`AdvancedCreationWorkspace`消费投影并只在内存维护四格／单图预览及局部浮层；`advanced_multiview_application.py`区分all_inputs与严格single_view，冻结相机／单次调用及独立局部文字，局部受理／恢复不改全局提交基线，workflow／repository编排版本、失败保留和显式重试，独立Job-v2冻结主图必选的1～4图，单／多图分派；AdvancedModelTaskMonitor观察明确Job，共享产物获取后显式进入唯一编辑工作台；智能仍走原连续流程 |
| 创作页内3D与编辑交接 | [共用展示](../src/slic3r/GUI/Redesign/InlineModelGenerationView.hpp)、[来源适配](../src/slic3r/GUI/Redesign/RedesignCreationModel.cpp)、[平台说明](architecture/PLATFORM_ARCHITECTURE.md#统一工作台与生成来源2026-11-12) | 智能／高级在各自中央显示任务及真实模型；来源／任务／成果与有效首帧控制完成动作，状态刷新不导航。等待首帧时由创作页现有定时器请求画布消费待重绘标记，画布可见、尺寸有效且 DPI 布局就绪后异步重绘。显式进入工作台沿原资产校验及呈现／回滚事务，Tab直达编辑；原Host／Session仍拥有提交、资格及恢复，Plater拥有工程及下游 |
| Provider/任务/质量 | [Gateway](../tools/ai/model_provider_gateway.py)、[任务应用](../tools/ai/model_job_application.py) | `model_job_lifecycle.py`、`model_job_repository.py`及对应能力/供应商模块；HTTP与界面调用应用入口 |
| 后处理/配色/候选历史 | [BeautyWorkbenchSession](../src/slic3r/GUI/AI/ModelGeneration/BeautyWorkbenchSession.hpp) | TransactionController、`ModelGenerationBeauty*`和预览/文件Ports；候选生命周期与原生工程撤销分别定位 |
| 账号与本机会话 | [PlatformAccountService](../src/slic3r/GUI/Redesign/PlatformAccountService.hpp)、[HonorSession](../src/slic3r/Utils/HonorAccount/HonorSession.hpp) | 账号页和模型库共享Session；HonorClient/Store保有凭据，HTML只接身份展示投影 |
| 模型库/资产与历史 | [LibraryWorkspaceService](../src/slic3r/GUI/AI/ModelGeneration/LibraryWorkspaceService.hpp)、[ModelLibraryApplication](../src/slic3r/GUI/AI/ModelGeneration/ModelLibraryApplication.hpp) | 安装HTML通过受限桥展示线上目录、本人上传和账号活动。原子下载登记后，Repository/Loader 供 AI 创作和工作台共用的右侧历史读取。可直导的原生格式复用 Orca 导入。详情按模型、版本、文件及摘要匹配已下载原件。 |
| 导入与颜色保真 | [导入契约](../src/slic3r/AI/Contracts/IModelArtifactConsumer.hpp)、[ColorIntent](../src/slic3r/AI/Contracts/ColorIntent.hpp) | [OrcaWorkspaceAdapter](../src/slic3r/GUI/AI/Orca/OrcaWorkspaceAdapter.cpp)、OBJ/Model/ObjColorUtils；查消费者是否实际使用元数据 |
| 智能切片 | [SmartSlicingCoordinator](../src/slic3r/AI/SmartSlicing/Application/SmartSlicingCoordinator.cpp) | `AI/SmartSlicing/Domain`、`Ports`、`GUI/AI/SmartSlicing`、`GUI/AI/Orca` |
| 原生尺寸/底座与 AI 连续流程 | [原生 UX 审查、修改前后与回归表](audits/2026-09-08-native-ai-workflow-ux.md) | `GUI/AI/Orca/OrcaModelPreparation*`；几何计算先于原生快照提交，既有涂色和原件保留；实际 GUI 验收与离线引擎测试分开记录 |
| 页面生命周期／刷新／UX 改版 | [平台架构](architecture/PLATFORM_ARCHITECTURE.md#页面生命周期后台任务与刷新2026-11-12)、[ADR-008](architecture/ADR-008-ui-lifecycle-and-refresh.md) | `GUI/Presentation/UiLifecycle`／`UiRuntime`／`WindowMountLease` → `RedesignPageCoordinator` → Shell 和工作台 Presenter；唯一工作台／3D 页不变。先构建ui_lifecycle_tests并直接运行其[UiLifecycle]用例，再重建GUI消费者；CTest共享标签可能命中旧二进制，不能替代重建。实机延迟与视觉另验 |
| 桌面组合/运行时 | [AIDesktopFeatureHost](../src/slic3r/GUI/AI/AIDesktopFeatureHost.cpp)、集成锁的 ownership | MainFrame/Plater、AIServiceManager/AISidecarClient、network_policy；共享入口需遵守既有集成所有权 |
| Plater 组合入口职责 | [私有状态](../src/slic3r/GUI/PlaterPrivate.ipp)、[工程生命周期](../src/slic3r/GUI/PlaterProjectLifecycle.ipp)、[桌面打开](../src/slic3r/GUI/PlaterDesktopFileOpen.ipp) | 工程导出 `PlaterProjectExport.ipp`、切片完成及动作 `PlaterSliceCompletion.ipp` / `PlaterSliceActions.ipp`、传输 `PlaterPrinterTransfer.ipp`、颜色及耗材映射 `PlaterFilamentMapping.ipp`，由 Plater.cpp 同编译单元包含。 |
| 原生切片/配方 | [Print](../src/libslic3r/Print.cpp)、[ColorDecomposeRecipe](../src/libslic3r/ColorDecomposeRecipe.hpp) | PrintConfig、GCode、ToolOrdering、Format；先与锁定基线对照，区分继承与本地增量 |
| CAD/原生编辑 | [DesignPanel](../src/slic3r/GUI/CAD/DesignPanel.cpp)、[几何内核](../src/libslic3r/CAD) | CAD文档/求解、Model/GLCanvas；沿用原生工程与撤销边界，兼顾上游同步 |
| 桌面上传与打印 | [上传弹窗](../src/slic3r/GUI/SendToPrinter.cpp)、[上传并打印弹窗](../src/slic3r/GUI/SelectMachine.cpp)、[共用进度区](../src/slic3r/GUI/Redesign/PrinterTransferProgress.hpp) | `SendJob` 仅上传，`PrintJob` 沿原路径启动打印；耗材对比只读当前切片盘和已确认身份的虚拟机 `config.tools[].slot`，不按料槽顺序猜测。读取失败或差异不参与提交检查，不改写 G-code 或设备映射。定向回归用 `printer_workspace_tests` 的 `PrinterTransferFilaments` 标签；同版本虚拟机联调与 Windows 连续录屏单独验收 |
| 设备与移动SDK | [设备SDK](../src/orca_mobile_device_sdk/CMakeLists.txt)、[移动切片](../mobile-slicing/CMakeLists.txt) | 各target及其API/适配器；桌面编译不证明移动端或实机打印通过 |
| 移动GLB修复来源与资源 | [Model契约](../src/orca_model_sdk/CONTRACT.md)、[资源账本](../src/orca_model_sdk/repair_core/RESOURCE_ENVELOPE.md) | `EnhancedGlbCarrier.inc`保存释放前源面数/作者法线事实；`glb_repair_v2_test.py`通过实际CABI和私有receipt核4面反绕序、5→4去重及有/无NORMAL；兼容完成不授制造安全 |
| DFX诊断/定位/性能/可靠性 | [AI诊断](../tools/ai/ai_diagnostics.py)、[日志导出](../src/slic3r/Utils/DiagnosticLogs.hpp)、[侧车客户端](../src/slic3r/GUI/AISidecarClient.cpp) | 设置 → 开发者 → 更改日志目录可选择上级目录，应用在其下创建 `Honor Forge Studio Logs`，重启生效。恢复默认后写入配置目录下的 `log`。启动前可用绝对路径 `ORCASLICER_LOG_ROOT` 指定上级目录，优先于已保存选择。导出读取本次启动生效的目录，后台完成脱敏快照和 ZIP 写入。启动保留最新 30 份原生滚动日志，故障排查中的清理保留最新一份。两处保留归档、崩溃报告、其他文件和链接。文件日志遇到 I/O 失败时暂停 30 秒，之后随下一条日志重试。回归使用 `DiagnosticLogs`。按request/job/产物定位日志和版本 |
| 已有模型质量复评 | [model-generation-evaluation Skill](../.agents/skills/model-generation-evaluation/SKILL.md) | 按 SOP 读取已有模型、报告和对应测试 |
| 模型生成团队协作 | [团队 SOP](coordination/team-integration-sop.md) | 只在明确请求团队提交或集成时加载 |
| Codex 会话内 PR 自动专家审查 | [审查技能](../.agents/skills/independent-pr-review/SKILL.md)、[交付流程](coordination/architecture-review.md#独立-pr-审查试点) | 创建／更新 PR 后自动委派一个只读专家，先当前会话逐条报告，再同步原 PR 并回读；模块规则按仓库共享，审查不自动代修／补测 |
| 打包/发布 | [release runbook](../release/README.md)、根 AGENTS 发布条款 | 当前操作涉及的准确产物、授权记录、检查脚本和 CI；导航不是授权来源 |
| 翻译 | [localization 规则](../localization/AGENTS.md) | 仅加载涉及的子项目资料 |

在仓库根目录运行 `npm ci --prefix tools/model-library-web` 和 `npm run build --prefix tools/model-library-web` 更新模型库的 Three.js 查看器及 Markdown 渲染包。生成包与 HTML/CSS/JS 随安装资源交付。网页回归使用 `node --test tests/web/test_model_library.cjs`。模型库、账号和本地资产原生回归使用 `./dev.ps1 CppTest -TestSuite slic3rutils_tests -TestLabel 'PlatformLibrary|HonorAccount|HonorServices|ModelLibrary|ModelHistoryOpen'`。网站 OpenAPI、迁移 039 和线上兼容验证由网站仓库维护。

桌面发布会话管理文件校验、草稿和预览。打开更新时即绑定作品 ID，原文件恢复成功后才能继续。平台鉴权请求返回 401 时由模型库调用共享账号会话刷新，同账号刷新保留表单、草稿和文件回执。提交发布绑定同一个服务端草稿，只有收到当前请求的有效发布回执才进入成功页。响应中断后，查到原草稿可重试同一次提交。草稿无法查到时提示到「我的模型」核对。WebView 接收文件标识、进度及预览数据。[发布会话](../src/slic3r/GUI/AI/ModelGeneration/LibraryPublishSession.hpp) · [发布客户端](../src/slic3r/Utils/PlatformLibrary/LibraryPublication.hpp)

Windows 账号凭据使用当前系统用户的 DPAPI 加密，按配置档案和凭据用途绑定到 `%LOCALAPPDATA%/OrcaSlicer/HonorAccount/v2`。旧版分块凭据在首次读取时迁移，保存和退出只处理对应的旧键。覆盖及退出采用原子替换。旧索引或分块在迁移读取期间失效时，优先读取另一实例已写入的凭据或退出记录。[凭据存储](../src/slic3r/Utils/HonorAccount/HonorStore.cpp)

智能切片画布按当前视图的对象信息卡边界对齐进度浮层，并避让全部通知。布局复用 [CanvasNotificationLayout](../src/slic3r/GUI/CanvasNotificationLayout.hpp)，边界由通知管理器在渲染后发布。模型编辑页负责网格检查修复与导入资格，切片页进入后直接显示切片设置，正式切片由 Orca 原生校验当前盘与配置。

新增模型经 Plater 导入时按摆放朝向测量 XYZ 尺寸。最长边上限为 100 mm，打印范围较小时进一步等比例缩小。当前盘找不到合规空位时，新模型留在盘旁，可移动或删除。桌面打开带受支持 Honor Forge 标记的 3MF 工程时恢复保存的尺寸和位置。无标记的外部 3MF 直接追加几何和可读颜色，沿用当前预设并保留模型尺寸和盘内相对摆放，不适用 100 mm 新模型限制。

智能切片、Orca 原生切片和重试共用 [PartPlate](../src/slic3r/GUI/PartPlate.cpp) 的盘归属和越界判定。手动擦料塔交由 Orca 原生处理，工作台的额外位置检查服务于自动找位。预览和通知从当前盘的有效 G-code 结果读取诊断。警告定位在渲染回调结束后重新核对盘和结果，再使用原生选择。预览超时时优先说明已知冲突和越界情况，仍有效且没有诊断的结果可重开预览。

新切片页的「开始切片」及其快捷键共用正式切片准入。当前盘已有匹配的正式结果时复用刀路，输入变化后由原生失效流程恢复切片资格。左侧「切片」回到当前工程。工作台再次「去切片」按原生事务接受的对象和实例核对复用资格。本次交接的成员都在原盘时直接进入，保留工艺和摆放编辑。成员缺失、跨盘或无法确认归属时提供继续、重新交接和取消。外部 3MF 采用原生按盘追加规则，事务只登记本次新增的对象，已有对象不会被算作这次交接的成员。

Honor Forge 六头机在工作台读取外部 3MF 时，按模型使用的原色和材料类型准备共享耗材草稿。材料匹配本机兼容预设，六色及以下逐色使用实体耗材，超过六色用六种原色作为叠色底色。应用耗材或确认去切片后提交草稿，沿用当前打印机和工艺。已有模型和支撑引用的耗材须保留可用。

工作台智能切片的多盘准备画布通过 [新工作台适配](../src/slic3r/GUI/Redesign/RedesignModelWorkflow.cpp) 启用局部专注显示并复用原生盘位卡片。Orca 原生切片使用原生多盘焦点规则、主工具栏及视图工具，并挂载带对象树的原生工艺区。卡片回调在执行前核对页面、工程、稳定盘 ID 和正式切片状态，再调用原生选盘。局部呈现状态存于当前画布。退出原生工具时，画布先关闭可变层高编辑和剖切，再收起工具栏。已保存到模型的层高曲线继续随工程使用。盘网格重排后重新取景，场景同步后按盘刷新图像。

重设计界面的设计稿字号用 `RedesignTheme::logical_font()` 接收 96 DPI 的逻辑像素，由 wxWidgets 按目标 DPI 绘制。尺寸、间距和图标用窗口的 `FromDIP()`。字号回归覆盖直接在高 DPI 屏打开控件和跨屏重绘两条路径。窗口位置恢复可在主窗口构造期间发出 DPI 事件，回调访问可选子控件前检查当前绑定状态。Windows 顶部创作错误提示按宿主窗口 DPI 进行定位、换行和分层绘制，离屏图形字体使用该屏换算出的物理像素。回归包含智能和高级模式在跨屏后的首个错误提示，以及提示可见时的跨屏和关闭。

## AI 模型预览相机

智能与高级生成结果、工作台显式启用俯视到仰视的拖拽策略。[相机状态](../src/slic3r/GUI/AI/ModelGeneration/ModelPreviewCamera.hpp)保存朝向与极点处的俯仰轴，工作台导航器接回拖拽及美颜视图恢复均使用同一状态。独立配色预览沿用默认策略，原生切片视口由 Orca 相机管理。定向测试使用 `ModelPreviewState` 标签，Windows 实窗检查两个端点的反向响应、导航器接管及仰视下的笔刷命中。

## 选择验证范围

命令从仓库根执行，使用已有可用 Python 和构建环境。按实际改动选择，不要求每个文档任务运行全量构建。

| 改动 | 验证入口 |
|---|---|
| AI 架构/契约/运行版本 | `python scripts/verify_ai_integration.py --json`，保留 Git 检查；缺历史对象应报告，不能把 skip-git 的结果称为完整验证 |
| PR文档同步 | `python scripts/check_documentation_sync.py --base HEAD --worktree`提示范围；带`--pr-body-file`检查声明，见[机制说明](coordination/documentation-sync.md) |
| 单个 Python 模块 | `./dev.ps1 Test -TestPattern test_<对应模块>.py`，或 `python scripts/run_ai_offline_tests.py --pattern test_<对应模块>.py`；确认测试已 mock 提供商 |
| AI 集成 Python 回归（影响集成时） | `python scripts/run_ai_offline_tests.py`；保留离线防护，真实生成脚本不属于该命令的替代品 |
| 页面任务身份／刷新调度 | `./dev.ps1 CppTest -TestSuite ui_lifecycle_tests -TestLabel UiLifecycle -Jobs 2`；消费者在 slic3rutils_tests 按实际标签运行，重点含 ModelHistoryOpen／ModelPreviewLoad／AdvancedCreation；模型库 HTML 用 `node --test tests/web/test_model_library.cjs`。`ORCASLICER_UI_LATENCY_TRACE=1` 采集 UiTask／UiCommit／UiWindowMotion／UiRestoreSnapshot／UiAdvancedLayout／UiImage；纯移动不得截图、布局或重采样。离屏测试不代替 GUI P95、GPU首帧和视觉验收 |
| C++ AI DTO/面板/智能切片 | `slic3rutils_tests`；按 [tests/AGENTS.md](../tests/AGENTS.md) 配置、构建和运行，Windows 需 `-C Release` |
| 网格/格式/颜色数据 | `libslic3r_tests` 中对应测试；产生切片/G-code 的行为用 `fff_print_tests` |
| GUI/导入/组合流程 | 使用确定的可执行文件、datadir、端口和模型 SHA；核实导入无隐式切片/配置改变，以及 AI 关闭/离线时普通 Orca 流程 |
| 团队内部包与实际验收 | `release/build_internal.ps1 -SourceManifest <handoff/manifest.json>`；完整主程序、EXE/ZIP、3MF/profile 和真实主窗口证据。无需先推送或提交；当前不做正式发布验收。 |

## 维护导航

新架构决策继续放已有 architecture/ADR 体系；通用知识不写成 Skill。只有反复发生且可明确输入、步骤、输出的一类任务才新增 SOP。历史 phase/plans/proposal 按需读取，不当作当前完成状态。

已有 Git 路径混用 `Docs/` 与 `docs/`；新链接按目标的 Git 拼写定位。跨平台归一化应另立可验证改动，不顺手批量重命名。不要将用户照片、生成大文件、包或供应商配置复制进导航或 Skill。

固定官方 Nightly 的来源／版本契约见 [ADR-003](architecture/ADR-003-upstream-lineage-ai-integration.md)。更新来源时同时维护 v5 集成锁、`verify_ai_integration.py`、`fetch_ai_provenance.py`、产物消费者及两条候选工作流；移动标签只留观察证据。原生新体类型进入 AI 消费者前检查实体筛选与快照身份，`PAINTED_MODIFIER` 的宿主、深度和涂绘不能遗漏。


## 退役边界

2026-11-16 清理后，当前页面入口只在 RedesignShell／FeatureHost／WorkbenchOpenRequest 注册；旧导航、旧输入布局、静态 model_gallery、测试空壳和无调用包装已删除。后续 UX 不接回这些旧路径，仍复用唯一工作台及共用3D页。

历史删除沿 `ModelGenerationAssetsView` → `ModelLibraryDeletion` → 现有 `TaskRunner`，GUI确认前不扫描文件。被引用模型移除历史项时保留依赖及原始凭证，`.removed` 记录阻止重新登记；`ModelLibraryRepository` 仍向修复索引提供保留的隐藏来源。修复保形／原生兼容策略在 `MeshRepair` 产出明确结果，`NativeRepairGeometry` 统一恢复与原生导入的凭证消费，不在页面复制一套几何成功规则。

历史移除只清理独占文件和已空目录。主动重新下载通过既有 `StagedDownload` 完整校验及登记后恢复同一资源卡片，普通扫描不清除删除记录；恢复失败保持已登记文件可重试，不重复传输已验证内容。

Windows 人像识别仅使用 [原生运行时配置](../cmake/OrcaSemanticRuntime.cmake)及其精确清单；旧 FaRL/Torch 权重准备、推理子进程和 raster 安装不再支持。离线诊断实际引用的网格、边界和样例验证工具继续保留，不属于生产安装资源。当前包装规则见 [发布维护入口](../release/README.md)：内部包同样要求完整集成检查零错误，旧预算例外参数直接报错。


历史新增同步入口：ModelGenerationLibraryCommit.cpp负责生成记录后台原子保存和已提交条目准备，ModelGenerationFeatureHost分发到工作台／创作历史／本地资产；ModelLibraryApplication合并提交代次与扫描，删除投影始终生效，无新增提交时保留原浏览顺序。队列拒绝和写入失败同时更新当前历史错误快照；恢复任务不消费新生成的清筛选／高亮资格。回归标签ModelLibraryPublication覆盖空列表新增、重复／乱序完成、扫描与删除交错和原子保存失败。View3DNavigator的实际视口定位使用View3DNavigator标签；切片预览局部遮罩、最小化等待和过期帧使用PreviewPresentation标签。

以ORCASLICER_UI_LATENCY_TRACE=1启动隔离配置，复用已有模型，核对导入／检查／美颜保存后历史变化、美颜进出XYZ位置及原生切片与已有G-code重开。HistoryPublication记录归档／提交／条目准备，SlicePreviewRoute记录累计原生加载／布局／GUI提交，差分后才是单段耗时；RedesignPreview的staged→presented不是输入到反馈时间。UiCommit的history-removal标签也用于新增合并，workbench标签包含同步原生／GL呈现。隐藏页面queue_ms、模态确认框停留和自动化工具往返不能当输入延迟；实窗、连续录像和固定样本P95需单独验收。使用独立配置和副本，不为补测新增生成或发送打印。

## 原生修复兼容专项维护（2026-11-17）

严格／原生接收、v12／v13 与分块缓存契约见 [ADR-009](architecture/ADR-009-native-repair-acceptance.md)。核心验证使用 libslic3r 的 `MeshRepair|NativeRepairCompatibility|StrictMeshRepair|ModelVertexColors`，消费者使用 slic3rutils 的 `PortraitNativePartition|NativePartitionRetry|NativePartitionChunks|NativeRepairGeometry|WorkbenchArtifactValidation|ModelPreviewState|ModelFinishing|OriginalAppearance`。`NativePartitionRetry` 核对连续发布失败及全部解码字段变化，OBJ外部材质／图片变化也必须使复用失效。隐藏 `OfficialRepairReference` 逐完整原生体执行对照，`NativeLargeModel` 验证容量边界，不能用隐藏CPU性能用例替代完整首帧验收。性能测量串行交替旧／新程序，期间不构建；首次处理与凭证复用分列。当前专项证据位于任务 evidence/native-repair-compatibility-20261117，不覆盖原基线或失败记录。
