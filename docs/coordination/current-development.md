# WORKSPACE-TABS｜单盘切片与工作台交接

**焦点**　`PR111-002` 本地修复通过 Windows Release、22 项定向测试和层高及剖切实窗复验。智能与原生双向重切主流程通过。 [复验报告](../../.tmp/dev/evidence/pr111-native-tools-fix-20261212/index.html) · [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#pr111-native-tool-exit-20261212)

**返回点**　`SLICE-03` 的独立对象场景通过。共享实例 Z 同步与刀路失效已在 [OrcaSlicer 2.5.3 原版实窗](../../.tmp/dev/evidence/orca-253-shared-instance-20261212/index.html) 复现。原生导出后立即切回智能的组合、`PR111-003`、目标笔记本及跨屏 DPI、团队基线 CMake 问题保留在各自记录。

**下一步**　按用户决定沿用 Orca 原生的共享实例 Z 同步。将 `PR111-002` 修复提交到原 PR #111。

---

## YOYOClaw 桌面认证

[主计划与用例](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#yoyoclaw-desktop-auth-20261213) 当前范围为 Windows SN 和 Sidecar Token 复用。登录采用原三个 JSON 字段及原 `X-Client-ID`。单机真实服务四个业务入口的可用性查询只登录一次。Windows 实窗已修复 `pythonw` 读取 SN 的无效标准输入句柄。10/10 次真实请求均为 200，其中 1 次登录。文字润色、云端推荐到 140 层刀路及图像和 3D 目录通过。累计 46/50 次真实 HTTP 请求。原单图 3D 任务 `1523873871912034304` 已完成，GLB 下载并在主窗口工作台导入预览和检查通过。高级主视角历史重开、局部重生成、纯文字和图文润色通过。待验高级多图、智能 3D、其余生图组合、双机及自然刷新。候选交付分支 `codex/task/yoyoclaw-desktop-auth-20261214`，团队集成基线 `c233670002`。

# SOURCE-SUPPORT-EXECUTION｜实体槽与叠色执行域（2026-12-11）

当前PR114兼容fix1：001同R114-V1-SUPPORT-001恢复v1 support目的及原逻辑ID双selector；002统一整数版本门禁，浮点2.0拒，ordinary缺字段不晋级。最新integration57ee已正式merge8656ab1，双方GUI/source事项保留。14/155/296/51主机检查通过；完整配置helper TU编译过而链接仍缺原38符号未执行。新source制品和新增v1公开CABI链待独立review/QA后构建验证；旧82e的145/6slice与61f九库资格仅限旧source/字节，不冒新源码已制造成功。

R-SDK-SOURCE-READBACK-DOMAIN-003 fix1：r4真实slice在Native回读后失败；统计和预览move已是logical filament域，SDK二次按tool逆映是源缺陷。统一生产helper保逻辑ID，严核direct/已验证物理闭包/唯一绑定/CoreRouting双向一致，实际G-code物理T不变。旧001/002及r4失败保留；主机helper、原125/296与新SDK制品/目标制造分列，待独立review→QA→新source构建/审批/运行。

R-SDK-SUPPORT-INHERIT-002 round1：v2完整supportRoutes两字段各自可null/current（Native0），direct ID0仍Native1；完整库存仍要求显式对象，旧原域/v1门禁保留。prepare/配置/plan指纹与actual evidence绑定相同routes。主机生产helper与Native选项验证、完整装配链接及实际SDK/runtime分别记录，待独立review→QA。

关联 task-20261211-source-support-execution-palette，自63712ce保原3MF逻辑/paint/配方，按桌面六实体与虚拟混色分别计数；v2保全部确认实体库存，显式supportRoutes，原3direct+2mixed可执行为6direct+2mixed。[协议](../mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md)。主机生产函数与定向TU验证、完整SDK构建/实际C ABI切片/目标设备分列；独立review→QA→冻结后协调者正式构建，尚无原件制造通过结论。

同R-SDK-SOURCE-SELECTOR-DOMAIN-001初次检视round0后，round1补统一九selector全作用域与真实MMU paint原材料域检查；仅全局支撑允许显式v2替换，descriptor只提示待确认不授制造许可。主机边界/编译与完整runtime继续分列，待原review复检后才QA/build。

---

# 648202｜Windows 恢复绘制

**主线**　`task/workbench-ai-color-mixing@8e009e977d` 本地补丁。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-648202-restore-paint)

**本轮**　补上原生绘制转发后的控件与注册校验。Windows Release 构建与 10 项恢复绘制定向回归通过。 [测试结果](D:/TEST/artifacts/windows-648202-restore-paint/evidence/fixed-restore-capture.log)

**未结**　V1.0.5 崩溃函数待符号定位，合盖唤醒待原机实测。

**下一步**　在原测试机分别复测切片准备和刀路预览页的合盖唤醒。

**计划变更**　登记绘制期间销毁窗口的回归和问题单验收范围。

---

# 工作台 AI 配色与荣耀套装叠色

**主线**　`task/workbench-ai-color-mixing`，团队集成 PR #113。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-ai-color-mixing)

**本轮**　修复 PR113-001 和 PR113-002。Windows Release、AI 集成检查、290 项工作台回归及 16 项 Honor Forge 回归通过。萌宠实窗取消保留空盘，一次撤销和重做同步恢复模型及 6／9 槽。重做后的 3MF 回读确认三条配方和第六支撑槽。 [验证记录](D:/TEST/artifacts/workbench-ai-color-mixing/evidence/pr113-review-fixes/verification.md)

**未结**　合入依赖当前候选 CI 和非作者评审。人物语义命中的实窗锁区和实体色差待验证。

**下一步**　在同一 PR 上完成独立复审和团队合入检查。

**计划变更**　确认「去切片」后按候选配方准备模型，耗材和几何共用一次原生撤销。外部 3MF 未编辑实例沿用原生精确匹配与待确认流程。

---

# 外部 3MF｜工作台去切片

**主线**　`task/external-3mf-workbench-handoff` 基于 `1e3a3d071d8`。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#external-3mf-workbench-handoff-20261210)

**本轮**　工作台交接按盘追加 3MF 的几何、颜色和美颜涂色，沿用当前预设。Windows Release 构建及运行检查通过，22 项定向回归通过。

**未结**　隔离主窗已载入带工程标记的双盘样本，实窗交接和另存回读待验证。

**下一步**　在隔离主窗点击「去切片」，核对两盘、颜色和当前预设。

**计划变更**　工作台统一按外部模型交接。完整工程恢复由桌面「打开工程」承接。

---

## 平板专业原生工程接续（2026-12-11，源码候选待独立审查）

本分支已由 `19400ff9` 快进至当前远端 `8c2695ba`，17 项冲突已语义合并。保留最新几何、严格参数编辑、资源限制、源材质计划和纹理操作；原生会话仅作为调用方持久历史的可重建候选缓存。当前 8 个原生编译单元通过语法检查，catalog 来源回归 7 项及源码交付边界/Core 清单检查通过。

本批尚未生成新 SDK、运行 APK 或完成 M1/M3 验收。内部 `PlateData` 布局有增量变化，必须按同一冻结源码实际重建 Core 与 SDK。材质/纹理计划的会话恢复及 plate 参数写入仍明确不支持，属于未完成项。公开 ABI 1.0/execute schema 2 保持，上游版本字符串为 1.0.0；本地完整工程/会话扩展必须以新 manifest/锁和独立批准识别，不能复用旧 23e/SDK14 资格。

完整证据与下一构建批次建议：`D:/Codex/artifacts/task-20261112-tablet-pro-project/reports/test-report-latest-remote-source-dev-v1.md`。下面保留上游协调信息及历史平板证据，历史通过结论不等于当前组合版本通过。

# SDK-SOURCE-DELIVERY｜构建依赖外置（2026-12-11）

**主线** 关联任务 task-20261211-sdk-source-dependency-boundary，正常源码供给与固定外部依赖分开。

**本轮** 正常合入最新团队目标 `ac75460b0085` 为 `9ced6ddfc57f`；修复 PR112 三项 CI 外部输入准备、两 CAD 容器 verifier 挂载及源码 ZIP Git 执行权限。Flatpak 的离线沙箱通过仓外构建归档供给，最终运行包清除输入目录。[源码交付](../../Docs/sdk-source-delivery.md)。

**未结** 本组合独立 review、QA 与受合并影响的 SDK 编译待执行。旧 `c4a7` 完整 Slicing 编译属于旧源码；真实 Windows/macOS/Linux/Flatpak CI 及 Unix 解压后直接执行未验，不能由 Windows 元数据测试替代。

**下一步** 冻结三项修复交独立检视，通过后由协调者安排针对新源码的验收及必要 SDK 编译；沿原 PR112 更新，不改移动端运行字节。

**计划变更** 用户明确源码不随带构建依赖或过程证据，保必要源码、配方、补丁及许可证。既有 SDK 行为任务和失败历史继续保留。

---

# SOURCE-PLAN-CONFIG-REPLAY｜完整有效配置恢复（2026-12-10）

**主线**　关联任务 task-20261210-source-plan-config-replay，基准SDK2280241a；原Mobile/SDK现场保留。

**本轮**　源计划执行以真实ConfigOption恢复完整canonical配置，独立重算plan/config身份；普通patch仍沿原merge。保原sourceConfig、paint、配方及对象/几何命令。[契约](../mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md#complete-effective-configuration-replay)。

**未结**　完整链接与真实Native prepare/update/inspect/slice链、正式新ARM64制品与原模型G-code未验证。

**下一步**　冻结源码后独立review→QA；正式构建与用户真机按任务控制面协调。

**计划变更**　用户诊断source-only动态字段回流的新证据恢复；历史失败不清零，当前宿主类型/TU证据不冒真实切片通过。

---

# SOURCE-MODEL-SLICING｜源3MF混色与GLB纹理制造（2026-12-08）

独立 task-20261208-source-model-slicing-sdk，自当前移动批准 SDK 的 b1a96fce 基准实现 source logical/recipe 与 physical inventory 分域、原生重算证据和普通GLB纹理制造候选。[协议](../mobile-slicing/SOURCE-MATERIAL-PLAN-v1.md)。当前源码/定向边界验证阶段，尚无完整链接、正式新SDK摄入及两个原模型的真实G-code通过声明。总体状态以控制面task.json为准。

---

# SDK-DESKTOP-PARITY-001｜桌面切片 SDK 基础（2026-12-03）

**主线**　独立 task-20261203-sdk-desktop-slicing-parity，分支 task/task-20261203-sdk-desktop-slicing-parity；不接管历史主线或旧 producer 恢复。

**本轮**　逐项能力族/契约、作用域参数编辑、共享 Core 模型准备与几何候选接缝；显式命令信号、真实Print预检与新source producer守卫/组包；独立检视反馈持续修复。只有词法与源码子集有有限结论，完整 Native/Core/平台未验。

**未结**　新制品、租约、完整参数/多盘/3MF/制造/移动组合及允许的运行环境。旧保存/GLB hold 不因本任务解除。

**下一步**　按控制面保存的固定代码版本继续串行 dev→review→第三 QA，先推进独立项；正式构建保内存与磁盘守卫。

**计划变更**　用户明确新增独立目标。实际状态唯一源为 [task.json](D:/Codex/control/tasks/task-20261203-sdk-desktop-slicing-parity/task.json)；本页只作工程入口，完整范围和证据见主计划新任务段。
---

# PR #106｜外部 3MF 美颜保存

**主线**　`task/upstream-backport-followups-20261205@d65fe33b30` 的本地修复。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-pr106-external-3mf-paint-20261209)

**本轮**　外部 3MF 应用返回、历史同盘重开和原生切片交接已实测。底板资源包完成序列化回读回归，原生导入按实际快照回滚。Windows Release 已更新，CTest 314 项通过、3 项跳过。 [验收记录](/D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-beauty-publication-20261209/verification.md)

**未结**　首帧失败有自动化覆盖。检查与保存重叠、真实生成的首次预览待实窗补验。下载协议的实窗启动被自动审批拒绝。

**下一步**　从现有隔离验证入口试用外部 3MF 涂色。 [打开 PR106 当前验证版](</D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-review-fixes-20261209/desktop-open/打开 PR106 当前验证版.cmd>)

**计划变更**　保存版本随盘绑定到原面索引，用于极窄三角面上的细分涂色交接。

---

# WORKBENCH-RECHECK-BEAUTY｜外部模型复检与美颜蒙层

**主线**　`task/upstream-backport-followups-20261205@d65fe33b30` 的本地改动。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-recheck-beauty-20261209)

**本轮**　外部模型复检回到同一结果表。美颜蒙层重新布局展示卡，释放历史栏宽度，窄窗工具栏避让 3D 导航。Windows Release 和 55 项定向回归通过。 [实窗与构建记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workbench-recheck-beauty-20261209/verification.md)

**未结**　旧分区样本的耗材映射发生卡顿。复检取消和切换模型后的迟到结果仍需实窗核对。

**下一步**　从现有隔离入口验证美颜卡及复检。 [打开 PR106 当前验证版](<D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/pr106-review-fixes-20261209/desktop-open/打开 PR106 当前验证版.cmd>)

**计划变更**　追加右侧黑块和窄窗色块遮挡修复。

# WORKSPACE-TABS｜工作台、切片与打印

**PR #106 修复**　桌面 3MF 工程确认替换后可在无进度回调时提交。首次生成预览支持没有历史元数据，美颜界面使用画笔可用的耗材槽位。Windows Release 和 365 项定向回归通过，桌面工程实窗取消与重试见本页首项。既有原生计数器并发审查项待处置。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-pr106-review-fixes-20261209)

**主线**　`task/upstream-backport-followups-20261205`。当前改动提交为 `2d11b5e558`，同步团队集成 `18ea321dae`。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workspace-tabs-team-sync-20261208)

**本轮**　同步团队的智能和高级创作页签。合并参考图文件框、历史输入回填和工作台首帧事务，保留外部 3MF 盘组、当前预设及顶部提示。

**未结**　运行中切换到 125% 时已有预览一度偏移，重切后恢复。工程暂存后的首帧失败与取消、工作台和导航的完整缩放走查仍待实窗复测。

**下一步**　从隔离入口试用。源版本和实窗覆盖见验证记录。 [合并验证](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/team-integration-sync-20261208/verification.md) · [隔离入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/workspace-tabs-20261208/打开三页签隔离验证.cmd)

**计划变更**　导入和原生工程交接复用已验收的 3MF 规则，创作页输入由原历史选择回填。 [3MF 导入规则](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-3mf-policy-20261208)


---

# BEAUTY-OVERVIEW-SYNC｜美颜总览与 3MF 分盘

**主线**　本地候选 `3be93fb097` 已合入团队集成 `430fe958a17`，包含远端开发主线 `12c4f82d594`。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#beauty-overview-sync-20261207)

**本轮**　修复安装版外部多色 3MF 预览描述超限和读取期间停在切片页。Windows Release、358 项定向回归、原复现样本 962,590 面回读、隔离主窗冷启动与工程切片交接通过。新版安装包和便携包已生成并完成核验。 [验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/installed-import-fix-20261208/verification.md) · [交付记录](D:/TEST/packages/current/beauty-workbench-import-fix/delivery.json)

**未结**　新安装包的资源管理器冷启动、已有窗口及文件选择的加载阶段实窗，取消和错误后重试。切回已切片盘的原生侧栏文案、切盘取消和 100%/125% 完整走查待复核。旧包及 CPack 中间文件清理受到自动审批拒绝。

**下一步**　安装修复包，用资源管理器和软件内文件选择补验读取阶段工作台显示及失败重试。 [新版安装包](D:/TEST/packages/current/beauty-workbench-import-fix/Honor_Forge_Studio_Internal_1.0.0.6_20261208-3be93fb097-snapshot-1f009e65c4_x64.exe)

**计划变更**　外部模型接受时即进入工作台，沿用历史打开事务提交和恢复模型。原生多色预览改为保序顶点色编码。 [安装版故障修复](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#installed-external-import-fix-20261208)

---


# EXTERNAL-WORKBENCH-IMPORT｜外部模型单文件导入

**主线**　`task/upstream-backport-followups-20261205@27155a443ea`。[主计划](../plans/2026-09-25-product-convergence-and-lightweight-plan.md#external-workbench-import-20261207)

**本轮**　接通 Windows 单文件入口、源文件归档、只读检查和多盘 3MF。固定 Release 和 105 项定向回归通过。

**未结**　安装关联和 DPI 矩阵。同步团队主线后的集成与文件关联自动检查已通过。

**下一步**　用当前候选补资源管理器关联实窗。双盘切换、历史重开和去切片已在最新隔离版验收。[验证记录](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/beauty-overview-sync/verification.md)

**计划变更**　外部来源的拓扑检查提供风险信息，工程与原始几何通过原生读取器交接。

---

# WORKBENCH-IMPORT-20261207｜工作台导入等待与重试

**主线**　后三笔回补本地候选 `task/upstream-backport-followups-20261205@f7ea1c779c1`。[主计划](../plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-import-20261207)

**本轮**　修复工作台计时器绑定。两套 Windows Release 重建，73 项原生定向回归通过。新版隔离窗口的同一进程连续导入两份模型，两次均提交工作台。

**未结**　原复现 OBJ 文件框重叠、取消和坏文件后重试，以及历史重开。

**下一步**　从隔离入口完成剩余实窗用例。通过后更新原候选入口。[隔离入口](D:/TEST/artifacts/upstream-backport-followups-20261205/evidence/gui/打开导入修复隔离版.cmd)

**计划变更**　首帧超过 15 秒显示慢加载提示，模态退出后继续当前请求。

---

# JOURNEY-BREAKPOINTS｜工作台到本地导出（2026-12-05）

**主线**　复用 `task/mainline-bugfix` 向 `codex/team/integration` 提交，实窗基线为 `16337e566b`。[主计划与证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#journey-breakpoints-20261205)

**本轮**　修复擦拭塔复检、普通窗口布局、保色续接和默认六色减色。Windows Release、248 项定向测试及首次智能导出实窗验收通过。

**未结**　单样本仍见本地分区等待和下腹深色区域。云生成重跑、长时性能、实体打印待单独验收。

**下一步**　本轮候选和验证证据保留于隔离目录，可从主计划按 E2E-05、19、20 回查。

**计划变更**　后续沿用现有主线修复分支。减色保留目标色数约束，工作台和 Orca 校验沿用原有跨模块契约。

---

# 工作台原生切片三处控件接入（2026-12-09）

**主线**　[原生控件可行性与拟验收范围](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-native-controls-20261209)。
**本轮**　24 项 Windows 用例通过，16 双槽回读、19 热切 DPI、21 同一工程往返和正常关闭均已补验。最终 Release 同步到 `.tmp/dev/run`，系统缩放已恢复 200%。[逐项证据](../../.tmp/dev/evidence/workbench-native-controls-20261209/index.html)。
**未结**　本轮计划用例已结清。高级创作审查沿原记录跟踪。
**下一步**　以完成验收的 Windows Release 运行树为交接版本。
**计划变更**　主计划记录最终构建、实窗及集成检查。

---

# UX/ADVANCED-MULTIVIEW-20261107｜智能与高级创作 PR #104（2026-12-08）

**主线**　[同步、验证和审查状态](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#creation-input-pr-104-20261208)。
**本轮**　`PR105-001` 已修复并通过 Windows 实窗验收。旧主图在重开历史、新尝试及停止后均可见，3D 计划引用原版本。C++ 125 项、Sidecar 118 项通过。[验收证据](../../.tmp/dev/evidence/pr105-pure-text-fix-20261209/index.html)。
**未结**　`PR105-002` 和 `PR105-003` 沿原处置跟踪。
**下一步**　使用本地 `.tmp/dev/run` 运行已合入版本。
**计划变更**　PR #107 已合入。Windows Release 运行树已更新到远端集成 `7cca436b80`，启动和 Python 环境检查通过。[构建记录](../../.tmp/dev/logs/20261209-113507-303/result.json)。

---

# UX/ADVANCED-MULTIVIEW-20261107｜左栏标题合并（2026-12-08）

**主线**　[高级模式左栏标题合并与内容上移](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-sidebar-heading-20261208)。
**本轮**　阶段切换和标题行上移 36 DIP，Windows 实窗 5/5 通过。
**未结**　本轮验收结清，模型调用 0 次，原 200% 缩放已恢复。
**下一步**　新版已部署到 `.tmp/dev/run`，可在独立测试窗口查看。

---

# UX/ADVANCED-MULTIVIEW-20261107｜图文页占位文案（2026-12-08）

**主线**　[高级模式图文页描述框文案](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-image-text-hint-20261208)。
**本轮**　图文页显示指定占位文案，Windows 实窗 5/5 通过。
**未结**　本轮验收结清，模型调用 0 次，原 200% 缩放已恢复。
**下一步**　新版已部署到 `.tmp/dev/run`，独立测试窗口停在高级图文页。

---

# UX/ADVANCED-MULTIVIEW-20261107｜统一顶部模式按钮（2026-12-08）

**主线**　[两页顶部模式按钮统一](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#creation-mode-appearance-20261208)。
**本轮**　智能页移除深色底座，两页复用尺寸和绘制规则。Windows 实窗 7/7 通过。
**未结**　本轮验收结清，模型调用 0 次，原 200% 缩放已恢复。
**下一步**　新版已安装到 `.tmp/dev/run`，测试实例正常退出。

---

# UX/ADVANCED-MULTIVIEW-20261107｜顶部模式按钮圆角（2026-12-08）

**主线**　[高级页顶部模式按钮底色](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-mode-button-background-20261208)。
**本轮**　高级页顶部两按钮使用父容器画布色，Windows 实窗 6/6 通过。
**未结**　本轮验收结清，模型调用 0 次，恢复原 200% 缩放。
**下一步**　可在新版主窗口查看高级页顶部圆角。

---

# UX/ADVANCED-MULTIVIEW-20261107｜四格和单图预览（2026-12-08）

**主线**　[高级模式中央预览布局](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-preview-sizing-20261208)。
**本轮**　等比放大两种预览并对齐切换组。Windows 实窗及 C++ 高级创作 113/113 通过。
**未结**　本轮验收结清，模型调用 0/10。
**下一步**　候选实窗停留在已保存套图的四格预览，保留原运行实例。

---

# UX/ADVANCED-MULTIVIEW-20261107｜高级模式输入 Tab（2026-12-08）

**主线**　[高级模式三页签](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-creation-input-tabs-20261208)及[智能描述框底行和高级上传区微调](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#creation-input-layout-20261208)。
**本轮**　移除高级「清除所有」，合并智能魔法棒和计数行。Windows 7/7 和 C++ 123/123 通过，实窗正文由 3 行增至 5 行。
**未结**　本轮验收结清，新增模型调用 0 次。
**下一步**　`.tmp/dev/run` 的本轮候选已启动，可直接使用。
**计划变更**　`ADV-TABS-08` 由单槽移除承接。追加底部同行、正文增行和三个页签新建回归，证据见 `.tmp/dev/evidence/creation-input-layout-20261208/index.html`。

---

# UX/N-WORKBENCH-STYLE-20261029｜智能模式输入 Tab（2026-12-07）

**主线**　沿用原 AI 创作 UX 事项。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-creation-input-tabs-20261207)
**本轮**　新候选 87 项定向回归通过。悬停提示、离线润色修复和高级 2D 实窗证据已保存。累计模型调用 5/20 次。
**未结**　12 条场景合计 10 条通过。跨窗拖放待人工操作。高级 2D 的图文、套图恢复和原润色入口已补验，独立图像创作对应入口待确认。
**下一步**　正常配置的修正版与验收样本窗口已并排摆放，图片上传区可见。等待人工分别向图文两页拖入本地样本，并确认独立图像创作入口。
**计划变更**　追加新候选的离线润色、页签提示及旧壳入口证据。

---

# PORTRAIT-DELIGHTING-20261205｜人像参考照按需去光影

**主线**　人像 2D 参考图，`codex/task/portrait-delighting-prompt`。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#portrait-delighting-20261205)
**本轮**　按需减弱明显投影、强反光和光源偏色，保留人物固有色及细节。112 项定向离线回归通过。
**未结**　候选的独立评审与集成检查。正式提示词的真实生图效果待后续现场验证。
**下一步**　按团队流程提交并复核候选。
**计划变更**　将 5 组实窗对照的结论接入生产提示词。

---

# MAINLINE-BUGFIX-001｜人像优化取消与底座耗材（2026-12-04）

**主线**　`task/mainline-bugfix` 沿用团队集成 `0d14ca12ae` 及萌宠分流修复。

**本轮**　固定 Windows Release 和 614 项定向回归通过，1 项符号链接用例跳过。新版实窗验证普通检查取消、人物分区取消及重试。萌宠六色保存的 3MF 中，主体和底座均使用第 3 槽。

**未结**　实窗已看到识别阶段的「取消优化」入口。Esc 停止自动操作，识别中止后的回退与重试待补验。

**下一步**　用已分区的人物副本复测识别中止后的状态。旧底座字段和待续接取消由原生测试覆盖。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-workbench-cancel-base-20261204)

**计划变更**　所有工作台底座统一继承主体，已有 3MF 工程按工程记录打开。

---

# MAINLINE-BUGFIX-001｜萌宠六色误进人像优化（2026-12-04）

**主线**　`task/mainline-bugfix` 已快进到团队集成 `0d14ca12ae`。

**本轮**　萌宠六色沿用近色匹配，人物六色按需准备人像分区。固定 Windows Release 和 479 项原生定向回归通过。

**未结**　自动审批拒绝启动实窗验证。人物识别取消入口及底座槽位跨套装残留已从源码定位。

**下一步**　用已准备的原模型副本核对冷启动、切换套装和历史重开。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-workbench-pet-suite-20261204)

**计划变更**　等待所选套装的配色输入准备完成后再切换，保留原配色和撤销资格。

---

# 智能切片试切调度与参数日志（2026-12-05）

**主线**　沿原审批范围实施 `SS-EST-01～08`、`SS-LOG-01～03`。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-slicing-parameter-log-and-estimate-20261204)
**本轮**　11 项原定用例与侧栏补充场景通过验收，390 项定向 C++ 测试通过。Windows 测试程序完成 19,619 个运行文件的校验。 [逐项验收](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-slicing-20261205-acceptance)
**未结**　全仓 AI 集成检查仍报告既有 Plater 差异预算问题。
**下一步**　经过验收的 Windows 测试程序可供本机试用，原开发事项返回点保留在下方。
**计划变更**　试切调度、正式切片参数日志和侧栏连续显示一并归档到本地代码提交，验收证据及运行版本见主计划。

**当前焦点**　侧栏连续显示通过 Windows 实窗验收。原马模型对照中，新版连续三次平移保留数据和位置，最后一次试切回填统计。正式切片交接、故障恢复与显示归属通过复验。 [.tmp/dev/run 测试版本、截图与结果](../../.tmp/dev/evidence/smart-slicing-sidebar-20261205/index.html)

---

# ai-commit-report｜聊天需求与代码变更核对（2026-12-03）

**主线**　`codex/task/ai-commit-report` 已同步团队集成 `6dfdf873a6`。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#ai-commit-report)

**本轮**　项目技能已接入。首份聊天记录存于本机，Git 钩子已安装。八项端到端用例及 Edge 桌面和窄屏验证通过。PR #97 改用本机会话钩子安装模板。

**未结**　新版 PR 待原初审流程复核。Codex 项目与会话钩子待客户端信任。

**下一步**　按团队流程复核 PR 候选。在受信任的 Codex 会话复验轮次标识。

**计划变更**　会话钩子的安装文件改为本机配置，PR 提供模板和安装说明。

---

# 2026-12-02 当前 · PR 自动审查机制复查

**主线**　`ARCH-20261102` 对照自动触发、专家 Agent 审查、会话及 PR 逐条交付三项要求复核。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#independent-pr-review-handoff-20261202)
**本轮**　已实施 Codex 会话内 PR 自动专家调度规则、六模块业务／UX清单、双端交付校验及离线 CI 回归。26 项交付与 25 项文档回归通过；实际专家完成 #95 固定版本历史回放，零具体发现，已在当前会话报告范围和缺口。
**未结**　新 PR 的实际自动触发、完整会话回执及 GitHub 评论发布／回读待本轮真实验收；合入仍需当前候选检查、非作者复核及维护者处理。#95 回放不补记为创建时已审核。
**下一步**　用户已明确授权提交审查相关改动、创建 PR 并推进远端合入。沿现有分支同步集成 `5c40eb50baced959dc843497d4dfebdc7e2236c6`，只提交本次范围；创建 PR 后自动委派专家并完成先会话后 PR 的全文交付。
**计划变更**　提交／推送／PR 的边界改为已授权，审查发现仍须开发者逐条决定，不能据此自动代修或补测。网页／独立 CLI 事件入口保持范围外。原 Windows 实窗和跨屏未结保留在[回归试点](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-gui-regression-pilot-20261129)，云端客户端草稿及其他协调差异保持原状态。

---

# UX/ADVANCED-MULTIVIEW-20261107｜高级多视角与 3D 预览首帧（2026-12-03）

**主线**　高级多视角与 3D 首帧修复。PR 审查返回点见本页首项。
**本轮**　首帧调度修复已部署到本地 Windows 1.0.5 开发运行树。鼠标和坦克历史首开、双向跨 DPI、离页返回均显示正常。22 项定向测试通过，新增生成 0 次。[实窗证据](../../.tmp/dev/evidence/advanced-preview-first-frame-final-20261203/index.html)
**未结**　真实新建任务完成后的页内预览及故障态重载按钮待实窗补验。智能历史已验证交接到工作台。跨屏过渡记录了一帧局部未重绘，稳定后恢复。
**下一步**　用下一次已授权的真实建模补验任务交付后的页内首帧。已有重现证据可用于重载按钮的专项回归。
**计划变更**　左右视角、提示词和首帧修复已纳入当前分支的本地提交。原小节保留测试范围和覆盖缺口。前轮 v4 鼠标四图及一次 Tripo 建模证据已归入同一主计划。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-multiview-side-minimal-proposal-20261203)

---

**3MF 多盘显示**　`3MF-10` 已实施。工作台默认逐盘显示，16 项验收和 3 项 C++ 定向测试通过。最终 DLL `d9abb3ddc247`，本机可试用。全仓集成检查仍有既有 Plater 差异预算问题。[实窗报告](../../.tmp/dev/evidence/3mf-10-focus-20261205/report/index.html) · [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#desktop-3mf-turntable-plate-display-20261205)

**团队集成候选**　`codex/task/windows-workbench-integration` 已同步集成 `d71721459ecb`，候选包含桌面 3MF 导入、智能切片侧栏、多盘工作台及模型文件关联。合并只需手动合并本页状态条目，相关行为在候选版本继续核对。

**Plater 架构整改与文件关联**　Windows 1.0.0.6 回归 61/62，PL-62 部分验证。FA-13 跨版本默认项保留通过。FA-14 已实测正式安装冲突回滚及卸载路径归属保护，保留静默卸载外层退出 0、子进程退出 10 的发现。当前产品已恢复。返回点为 FA-01，WHPX 已验，评估镜像下载后继续标准交互安装。原 `3MF-10` 返回点保留。[续验报告](../../.tmp/dev/evidence/file-assoc-final-20261206/report.html) · [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-model-file-association-20261205)

---

# MAINLINE-BUGFIX-001｜PR #94 审查修复（2026-12-01）

**主线**　`task/mainline-bugfix` 接续 PR #94，目标为 `codex/team/integration`。

**本轮**　处理更新目标、登录续期、Windows 凭据迁移和发布回执四项 P2。323 项原生与 26 项网页回归通过，两项符号链接用例跳过。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-pr94-review-20261201)

**未结**　首次保存草稿的回执丢失待平台支持，真实断网和发布更新待实窗复测。

**下一步**　按团队流程复核最新 PR 候选。

**计划变更**　发布结果以当前请求的有效回执确认。原草稿可查时重试，响应无法确认时可退出向导核对个人作品。

---

# MAINLINE-BUGFIX-001｜历史模型去切片耗材确认（2026-12-01）

**主线**　`task/mainline-bugfix` 沿用固定 Windows Release。

**本轮**　确认耗材映射后保存版本并进入切片页。124 项原生回归通过，实窗验证近白不匹配、同色多槽、取消和已有绑定。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-history-filament-import-20261201)

**未结**　故障报告原模型待现场复测。

**下一步**　返回模型库发布页实窗验收。

**计划变更**　去切片确认入口复用现有精确匹配、保存及导入。

---

# MAINLINE-BUGFIX-001｜模型库发布页适配（2026-12-01）

**主线**　`task/mainline-bugfix` 从 `7a4d9ac252` 继续。

**本轮**　固定 Windows Release 更新模型库发布上传。文件 PUT 使用 15 秒连接上限及 60 秒无进展超时，确认和查询可沿用原文件 ID。81 项原生、25 项网页通过，实窗完成真实模型上传并进入资料页。

**未结**　真实断网重试、草稿保存与恢复、发布和更新待实窗验收。

**下一步**　沿新版实窗继续核对草稿、发布和更新。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-library-publication-20261201)

**计划变更**　沿用现有整文件 PUT，部分传输失败仍需要重发该文件。按字节续传需要后端分片或偏移接口。

---

# MAINLINE-BUGFIX-001｜切片判定和错误提示（2026-11-30）

**主线**　`task/mainline-bugfix` 从 `7a4d9ac252` 继续。

**本轮**　两种切片模式按当前盘的 Orca 规则校验摆放，区分模型实例和擦料塔路径冲突，预览超时显示当前结果的诊断或重开预览。

**未结**　本轮内部实窗已验收，待用户用实际工程试用。

**下一步**　用本轮独立 Windows Release 试用。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-slice-diagnostics-20261130)

**计划变更**　实窗补修了冲突定位时的渲染重入，以及手动擦料塔被工作台额外门禁拦截的问题。

---

# MAINLINE-BUGFIX-001｜切片导入尺寸和满盘摆放（2026-11-30）

**主线**　`task/mainline-bugfix` 从 `7a4d9ac252` 继续。

**本轮**　新增模型按 XYZ 最长边限制到 100 mm，按较小打印范围等比例缩小。找不到当前盘空位时放到盘旁，支持选择、删除和拖回。

**未结**　前轮的骑毛驴原件和同驱动双屏切换仍待现场复测。

**下一步**　使用固定 Windows 验证入口试用，回归记录见[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-import-sizing-full-plate-20261130)。

**计划变更**　模型库、工作台和普通文件导入共用尺寸和摆放规则，打开完整 3MF 工程按保存的尺寸和位置恢复。

---

# MAINLINE-BUGFIX-001｜同步团队主线及代码管理规范（2026-11-30）

**主线**　`task/mainline-bugfix` 合入团队主线 `da69209488`。

**本轮**　工作台原色保存和切屏修复先提交为 `431967f198`。合并保留创作草稿恢复、模型库原生导入及双方记录。

**未结**　骑毛驴原件和同驱动双屏切换待现场复测。

**下一步**　本轮合并后的构建和定向验收见[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-team-integration-20261130)。

**计划变更**　采用主线的独立 PR 审查试点和 Windows 实窗回归目录。

---

# MAINLINE-BUGFIX-001｜工作台原色保存与切屏崩溃（2026-11-30）

**主线**　`task/mainline-bugfix` 从 `28c65dc4ee` 继续。

**本轮**　原色接缝保存和 Windows DPI 重入修复已更新到原快捷方式。Release 构建、88 项 C++ 回归和本地模型实窗验证通过，1 项符号链接用例跳过。

**未结**　骑毛驴原始 GLB 和双屏切主屏、跨 DPI 移动待现场复测。

**下一步**　取得原件后重跑原色对照，在同驱动双屏环境复测切屏。

**计划变更**　按用户要求复用已关闭的原运行目录，以独立配置完成实窗验证。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-workbench-original-color-dpi-20261130)

---

# MAINLINE-BUGFIX-001｜登录主题与模型历史（2026-11-27）

**主线**　`task/mainline-bugfix` 的基线为 `7c7298edc8`，接续本机账号角色兼容改动。

**本轮**　固定 Windows Release 构建、199 项原生与 22 项网页回归通过。独立实窗核对了登录等待和取消、找回密码深色、未登录线上模型库，两处历史和三种原生格式导入。2026-11-28 用户授权将这些修复及前序账号角色兼容形成本地提交。

**未结**　真实测试账号的已发布和未发布作品及换号待核对。首次点击已通过实窗进入登录页，连续录屏覆盖重新登录。

**下一步**　测试账号就绪后核对线上子标签、作品状态和换号隔离。

**计划变更**　按用户确认保留线上活动标签，移除本地打印筛选，本地模型统一进入共用历史。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-login-library-history-20261127)

---

# MAINLINE-BUGFIX-001｜同步集成与 Windows V1.0.5 构建（2026-11-27）

**主线**　`task/mainline-bugfix` 已同步团队集成 `7c7298edc8`，保留此前的账号角色兼容改动。

**本轮**　固定 Release 增量构建和 467 项定向回归通过。原配置已启动 V1.0.5 主窗口，账号配置读取正常。

**未结**　真实账号授权待实测。

**下一步**　通过「Honor Forge 正式修复验证」复验账号授权。

**计划变更**　Electron 对照窗口仍使用旧运行目录，原快捷方式已指向固定构建目录内的完整 V1.0.5 运行文件。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-sync-build-20261127)

---

# MAINLINE-BUGFIX-001｜平台账号角色兼容（2026-11-26）

`task/mainline-bugfix` 的桌面端已支持平台返回的 `developer` 角色及新增角色。

固定 Windows Release 构建通过，账号和模型库 66 项定向回归通过。

修复已同步到原运行目录，原快捷方式启动后账号配置读取正常。真实账号授权待验证。

登录、会话刷新和恢复共用角色格式校验，权限由平台业务接口判定。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-platform-roles-20261126)

---
# 2026-11-29 当前 · Windows 实窗回归试点

**主线**　[QA/WINDOWS-GUI-REGRESSION-20261129](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-gui-regression-pilot-20261129)。
**本轮**　试点准备提交团队集成 PR。分享链接、快照筛选和运行说明已补齐。工具测试 25/25，AI 集成校验通过。
**未结**　PR 候选验证、非作者评审与维护者合入。成员机器试用、飞书正式 API 实测及持续画面采样仍待验证。
**下一步**　在 `codex/task/windows-gui-regression-20261129` 验证提交候选，提交 PR。
**计划变更**　团队成员优先通过分享链接取快照。既有快照实窗 3/3、8 步通过。[本机实窗 HTML](../../.tmp/dev/evidence/windows-gui-feishu-20261129-live-01/index.html)
**返回点**　2026-11-30 智能和高级模式风格分类闪烁已修复并通过 Windows 1.0.5 开发运行树复测。两种模式合计 32 次切换的采样均无混合帧，已有高级套图可从只读恢复编辑。返回 Windows 实窗回归试点。[诊断和证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-creation-style-filter-flicker-20261130)
**跨屏诊断**　高级创作自绘字号在 96→192→96 DPI 往返中出现 13→52→13 像素的重复缩放。[定位证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-creation-mixed-dpi-20261130)
**双屏修复**　启动空指针和重复字号缩放已修复。Windows 1.0.5 的原崩溃位置启动、双屏字号、向导、设置页及高级创作验收通过。返回 Windows 实窗回归试点。[日志定位](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#settings-startup-dpi-crash-20261130)

**跨屏补查**　新版智能、高级创作的顶部错误提示已修复，Windows 1.0.5 运行树 `6e64ddd46e16` 的 8 条用例通过。耗材色号仍待新版工作台复验。返回 Windows 实窗回归试点。[实窗报告](../../.tmp/dev/evidence/toast-dpi-fix-20261130/index.html)

**完整预览**　已恢复高级单图外框与原控件布局，四格和单图在卡内等比完整显示。同图对照和选图实窗通过，100%／200%跨屏待双屏条件。[实施与证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-complete-design-preview-20261201)

**智能切片预计时间**　AI 估算已合入时间行。200% 实窗和定向测试通过，100% 与跨屏待补。返回 Windows 实窗回归试点。[验收记录](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-slicing-ai-time-20261202)

**首次切到高级模式**　已延后高级左栏合成。同机首切中位数 2.32→0.69 秒，候选 9/10 在 1 秒内。两种模式分类回归通过，双屏待接入第二块显示器。返回 Windows 实窗回归试点。[验收记录](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#creation-first-advanced-fix-20261201)

---

# Latest desktop7c7298 + skirt repair2 source combination (2026-11-27)

Mainline: Android nonGLB SDK adaptation; separate repair2 commit0a443086c3, repair1 review failure1 retained.
This round: merge fixed integration7c7298. Keep both historical plan sections and GUI-free palette wrapper; transfer incoming palette changes into the existing shared implementation (normalized premerge shared equals mergebase GUI). Core printer-route/embedded-selection/log privacy changes retained.
Open: source-only; Model now has shared palette code changes in addition to source marker, Slicing has incoming shared Core input changes. Old b5f raw remains immutable, new Android normal producer/package/phone qualification not run. No Windows native/held retry.
Next: independent full combination review, then normal same-owned-cache Android configure/build with new real source identity and unchanged flags/deps, immutable new package and Mobile consumer pair.
Plan change: explicit latest-desktop integration including relocated shared implementation; not a claim GUI-only0impact or existing binary qualification.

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

Mainline: original Native task and same B6 issue, pre-arbitration3/post-arbitration1 failures preserved; next actual failed verification would be post2.
This round: only empty physical({},0) rejection's expected string changes AMBIGUOUS→REQUIRED, per independent e8/406/01 same-blob contract proof. Empty input/rejection, two other negatives, all13 real exports/assertions/order and production code unchanged.
Open: own01 Windows normal producer passed; post1 generated13Gcodes then target failed this oracle, not a whole-suite pass. Old outputs/failedtarget remain immutable. No new source compile/SDK/selftest has run.
Next: clean freeze and exact v6 identity-only source/successful-own01 predecessor/fresh Core+cooling output paths/environment review, then root newGO. Original five process PATH prefix/6DLL identities remain scoped and reversible, no globalPATH change.
Plan change: correct one proven test oracle without weakening mapping safety; snapshot currentWin01 before editing, no intermediateobject copy or new generic framework.

## Prior repair retained
# NATIVE-HOST-B6-THERMAL-01 round3 test ownership (2026-11-25)

Mainline: same Native task/writer; original406 thermal failure, round1 beda source failure and round2_87 C2280 compile failure remain. Next repair round3; actual Core exports still0. A further failed repair/verification requires root arbitration before another repair.
This round: only the test Export holder explicitly moves its GCodeProcessorResult through the existing move-assignment API; all13 inputs/assertions/order and production temperature code remain unchanged. Prior Win87 files/CL logs/generated/projects/source-header metadata captured before editing, without copying intermediate objects.
Open: source-only fix, no rebuild/Core/SDK execution. v5 must bind Win's exact own failed87 predecessor and cumulative406 GCode change, while other three stages remain406; normal wait for an observed descendant must not invent a failure.
Next: clean freeze, narrow source/tool review and necessary fixture QA then fresh root normal-build GO. No old saved verification matrix repeat or automatic source/package relabelling.
Plan change: necessary compile-fixture ownership correction, no weaker thermal oracle/budget/GLBheld change; B5prepared needs future exact newsource/package binding.

## Previous correction retained
# NATIVE-HOST-B6-THERMAL-01 zero-delta correction (2026-11-25)

Mainline: same Native dev writer/task; source fix1 independent review failed1 and dynamic repair-validation0 remain recorded.
This round: within the strict SDK startup branch, use noninitial idle/standby target only with nonzero standby delta, matching the existing restore path. Keep all ten export controls and add delta0 idle177/235/0 real-export test sources.
Open: source-only correction; compilation/13 actual exports, four-source producers/new package and independent affected Host QA are not run. Both custody foreign-resource failures and their immutable4151/619 mappings remain incomplete evidence.
Next: freeze corrected source, different source review and new producer-tool identity review; actual resource operations require a new root GO and separately approved custody validation.
Plan change: narrow confirmed SOURCE_OOZE_ZERO_DELTA_IDLE_TARGET repair; no global desktop ooze behavior, profile/template/oracle or original B5 evidence change. B5 prepared beda binding needs the new source/package later.

## Earlier source preparation (review failed; retained)
# NATIVE-HOST-B6-THERMAL-01 fix1 (2026-11-24)

Mainline: task-20261124-v102-desktop-sdk-sync, authorized Native dev writer; preserve immutable406 bundle and original851/411 failure evidence and all issue histories.
This round: only exact SDK Honor mapped-template independent Klipper multihead exports initialize actual sliced-tool-order participants after START_PRINT through the existing logical-to-physical Writer once; keep source/mapped templates, config, initial tool, user/ooze and normal-layer semantics. Add a permanent actual-Core export boundary target.
Open: source prepared; compilation, public SDK self-tests, four exact-source normal producers/new immutable sdk-resource-complete bundle and independent review/affected nonGLB QA remain pending. No runtime success is asserted.
Next: freeze source, provide resource/producer plan with old raw/object custody before reusing any build site; fresh root GO before any compiler or SDK operation. No Mobile, device, service, GLB/held/collector restart.
Plan change: necessary real thermal-initialization repair after B5 standalone18-call diagnostic closure; original B5 qualification driver/oracle/profile and samples remain unchanged.

# SDK-V102-FILAMENT-VARIANT-01 (2026-11-22)

Current repair2: independent review v2 rejected68d/0c5b because ordinary generic singleMaterial logical1 with self1 still published logical0 temperature/fan/flow. Failed repair1/pre-arbitration1 is retained separately from Cooling/resource/Mobile histories;68d/0c5b and the actual counterexample remain immutable and unconsumable.
This batch: all SDK slice entries validate interpretable logical/variant ownership, allow legitimate repeated logical IDs with distinct variants plus explicit singleton/per-material broadcasts, derive a detached canonical execution layout and check Print::apply material/routing preservation unconditionally. The desktop Core fallback and generic authority flags remain unchanged. New ordinary public-CABI regressions preserve the legal differing-material PE control and require malformed layouts to publish no executable artifacts; real Core drift is also checked by the postcondition unit.
Open: normal-cache single-compiler WIP build/unit passed. One final same-production-input batch passed the public ordinary6-positive/9-negative suite (all negative cases without executable outputs), Honor3 routes, fullbridge36 negatives and mixedsupportT3/5+1. Earlier test const compile error, optional-GUI-metadata false rejection and fixture/oracle corrections remain preserved; singleton self1 is shared across variants only for an actual one-material domain. WIP HEAD68d markers are not qualified producers. Next: freeze the final source and rebuild four real markers/new immutable SDK, then different review and third QA. No current SDK consumer or Android approval.

### Earlier first-correction record (review failed; not current qualification)

Mainline: the same native resource/manufacturing task and dev writer. The ca592/c74 complete SDK remains immutable evidence; its actual PLA/PETG C ABI output exposed temperature/fan/flow copied from logical0 during variant gathering. Independent SE confirmed initial0 as a separate manufacturing blocker.
This round: select the trusted material variant for the resolved physical machine tool, flatten one row per logical material with self IDs1..N, reject unknown/ambiguous/malformed variants, and verify authorized material parameters after Print::apply. Keep the Core's general fallback unchanged.
Open: the normal one-compiler WIP build, strict variant/normalization-guard unit, Cooling16, full bridge36 negatives, and mixed PLA/PETG complete C ABI identity/sparse/permutation plus supportT3/5+1 all passed development self-tests. Effective220/255, fan100/20, flow.98/1, slow4/8 and self1,2 remain correct; actual fan/F sequences match across physical mappings. WIP DLLs retain the old HEAD marker and are explicitly unqualified. Independent correction review/QA and final exact-source producers remain open; other issue histories are unchanged.
Next: freeze once, normally rebuild four exact-source producers and a new immutable complete SDK under the coordinated window, then different review and third QA. Android/consumer qualification remains pending; ca/c74 is not a consumable release.
Plan change: necessary authoritative-material repair in this unfinished flow. Honor's catalog stays DD Standard/1.75mm; non-first machine selection is internal fixture coverage, without new production presets or client authority exceptions.

## Earlier records retained
# SDK-V102-SPARSE-COOLING-01 (2026-11-22)

Mainline: the same task-20261122-v102-model-resource-closure; af0/40ee remains immutable history. Independent Host QA accepted the Model2M resource subset and requested manufacturing changes for physical/logical cooling-tool confusion, initial round0.
This round: restore logical ownership in both cooling phases and nonzero pressure equalization, using the strict Honor inverse map plus active membership. Preserve physical output, original mapping, generic valid behavior and existing caps; add unequal fan/speed/diameter Core integration regressions.
Open: normal new Core build and the actual small integration test passed (PID28472, 16 raw G-code files), including nonzero PE adjustment/diameter sensitivity and invalid tools. Original af0 Core baseline exhibits T5 using logical0 fan values and missing logical1 slowdown. Test-fixture/environment failures remain preserved; no independent correction round has completed.
Next: freeze this source once, normally rebuild all four real source markers and a new immutable complete package under the root-authorized bounded window, then different review and third QA. Android and consumer gates remain separate; no device operation was performed.
Plan change: necessary manufacturing regression repair within this unfinished flow; Model resource partial success and all Mobile issue rounds retain their identities.

## Earlier records retained
# SDK-MODEL-2M-BUDGET-01 (2026-11-22)

Mainline: task-20261122-v102-model-resource-closure, independent child of the frozen1b SDK; round0 existing v1 face coefficient rejects every2M input.
This round: stream original double accessor values and u32 indices, reserve dense storage, retain full topology/EPICK/appearance/source checks; inspect has a separate phase-live-container admission under the unchanged768MiB cap. Limited v1 repair retains its conservative admission; it is not newly qualified for2M.
Open: final exact-source host/Android producers, immutable full SDK, independent review and third QA, then Android4K/16K and consumer qualification. Initial development Windows closed2M inspection performed all checks and verified; this is not final frozen-source or Android acceptance.
Next: complete targeted negative/cancel/precision/resource regressions, freeze actual source and new package, hand off; old1b/fd16/8480 and active Mobile QA remain untouched.
Plan change: only the necessary Model inspect resource path; no higher caps, v2 substitution, Slicer algorithm change, Mobile prep root-cause inference or device access.

## Earlier records retained
# V102-16K-MEMORY-01 (2026-11-22)

Mainline: task-20261120-color-model-sdk, MOB-V102-16K-MEMORY-01 round0; correct Linux/Android resident memory accounting without raising the existing budget.
This round: VmRSS uses explicit KiB units rather than kernel statm pages multiplied by potentially emulated userspace page size. Strict parsing rejects missing, duplicate, malformed, unknown-unit and overflowing measurements; unavailable measurements fail closed as SLICING_FAILED / MEMORY_USAGE_UNAVAILABLE. Windows behavior, 2 GiB default, 2M geometry limit and manufacturing/tool routing remain unchanged.
Open: new exact-source immutable package, independent review and artifact QA, then updated Mobile consumer and actual 4K/16K six-tool runtime. Same-shell fourfold discrepancy is observed; the original App did not have simultaneous RSS sampling and its failure is not declared uniquely explained yet.
Next: build and freeze new package; keep8480/aec369 unchanged; no phone/AVD/physical print or paused desktop algorithm work.
Plan change: native fix is now necessary for the approved runtime gate; no resource-limit increase or desktop918 feature port.

## Earlier records retained
# MOBILE-COLOR-SDK-20261120

Mainline: isolated task-20261120-color-model-sdk, merged desktop reference f9d52e76ba via d6ba6e4153. User authorized mobile color workbench and native manufacturing implementation; no push, deployment or physical print.
This round: share the existing desktop Direct/CIEDE2000 core with transactional Model commands, authoritative native project export/rebind and native material config preparation; preserve current process and explicit model/support routing.
Open: independent review and different QA, final Android producer bundle/runtime qualification, real device/visual/physical loading and printing. Enhanced repair stays bounded; the separate full strict repair path is unsupported.
Next: finish sparse physical-tool G-code/file-readback and support regressions, freeze exact source/manifest, then independently review and accept the combined mobile consumer.
Plan change: original project remains unchanged; device/process/material configuration applies only to the derivative. Trial colors are preview/draft-only and require a new confirmed native match before manufacturing.

## Earlier records retained

## Latest desktop incoming records retained (7c7298ed)

# 2026-11-26 当前 · 高级首次建模已验收，V1.0.5 修复包已构建

**主线**　`UX/ADVANCED-MULTIVIEW-20261107`／`ADV-2D-06`。[首次建模修复、验收与打包](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-3d-first-submit-race-verified-20261126)

**本轮**　高级模式主图单图、主加左两视角均在首次提交后生成可旋转的 GLB。单图成品通过历史恢复与工作台检查。实单 3 次 2D、2 次 3D。验收后完成 V1.0.5 Windows x64 内部 EXE 和 ZIP，快照 `bbc8e3b2ea`。

**未结**　Program Files 安装后的标准用户模型写入待独立 Windows 环境。原专项其余验收保留原返回点。

**下一步**　用 `.tmp/dev/package-v1.0.5-20261126-r3/` 中的修复包交付转测。后续在独立环境补标准用户安装写入。

**计划变更**　沿原编号登记两条首单实窗、自动回归、两种包的版本及 SHA-256。修复及版本配置已纳入本轮本地提交。前序 r2 包保留原交付证据。[本轮打包收据](../../.tmp/dev/evidence/advanced-first-submit-race-20261126/package-receipt.json)

---

# 2026-11-26 前序 · 远端已合并，V1.0.5 r2 Windows 安装包已构建

**主线**　`DELIVERY/WINDOWS-INSTALLER-20261126`。[合并与交付证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-installer-v1.0.5-20261126)

**本轮**　合并远端 `9e40c707f7`，本地合并 `fdddc4bb2b`，兼容修正 `5d43bcaed3`。Windows x64 V1.0.5 内部安装 EXE 和便携 ZIP 已生成并通过内容和哈希检查。包内程序完成启动、模型导入及四头换六头。

**未结**　后续切片实窗停在系统防火墙许可提示。`Program Files` 安装权限验收待补。

**下一步**　可用包位于 `.tmp/dev/package-v1.0.5-20261126-r2/`。按原专项返回点续接补验。

**计划变更**　登记本地合并、修正、完整快照和实窗范围，保留设置 UX 等原专项证据。 [GPT 生图传输失败日志核查](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#installed-gpt-image-transport-20261126)已记录，具体中断点待网关日志确认。

**附加返回点**　[高级“进入工作台”日志定位](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-workbench-handoff-log-20261126)：测试运行 V1.0.4／`dc76651`／快照 `6a2ecdefd2`，未含 `7b113a2728` 修复。旧历史投影覆盖已准备模型摘要，使交接被静默拒绝；生成、解析与预览已有成功日志。当前 V1.0.5 已包含修复，待测试机用同一历史模型换包复验。本轮仅分析并补记，无产品改动或新增生成。

---

# 2026-11-26 当前 · 设置 UX 核心验收及本地提交

**主线**　`UX/PRINTER-SETTINGS-20261125`。[本次整改与实窗证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#printer-settings-ux-polish-20261126)

**本轮**　设置深色黄主题、文字页签、六槽滚动、语言及日志弹框通过实窗核对。工作台三项新增控件已撤掉。齿轮从四头换六头后回到同一模型，完成原生六色切片预览。定向 C++ 18/18。核对构建源码清单后按用户授权形成本地提交。

**未结**　纯键盘焦点、高 DPI 组合及原 38 项专项的剩余分支按用户安排顺延。

**下一步**　核心验收已收尾。后续补测按主计划恢复，优先覆盖原生导入、发送和真实 AI 任务联测。

**计划变更**　原编号内登记本地提交、构建和实窗证据，保留前序专项结果和高级创作返回点。

---

# 2026-11-26 前序 · 高级 3D 按选图生成原候选

**主线**　`UX/ADVANCED-MULTIVIEW-20261107`／`ADV-2D-06`。[开发方案与转测用例索引](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-3d-selected-design-approval-20261126)

**未结**　候选包及自动测试已完成。自动审批拒绝启动候选，四条核心实窗和 `Program Files` 标准用户安装待验。用户现场核心-02 首单失败，同图重试出模。已离线复现等待动画读任务文件与后台替换同文件的竞态，溯源到 2026-11-17 动效提交 `d36337eccf`。[现场诊断](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-3d-job-state-save-failure-20261126)

**下一步**　[修复方案及单图、多图首次建模用例](../../Docs/plans/ui-redesign/2026-11-24-advanced-2d-description-preview-development-design.md#advanced-3d-first-submit-race-design-20261126)已在本轮修复候选完成实窗验收和打包，见本文当前焦点。原候选产物和 SHA-256 见 [验证记录](../../.tmp/dev/evidence/advanced-selected-views-20261126/validation.json)。其余工作沿各自返回点。

---

# 2026-11-25 当前 · 高级创作两项高优先级修复已验收

**主线**　`UX/ADVANCED-MULTIVIEW-20261107`。 [两项修复及 Windows 验收](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-creation-exit-model-gate-verified-20261125)

**本轮**　修复退出崩溃和终态未知辅助图的建模限制。独立实窗 6 次干净退出，两家均完成主图单图实单并能重开成品。C++ 107 + 57 项、Python 147 项通过。Tripo 累计 3/5。

**未结**　本次两项的专项用例已验收。前序点击等待、历史缩略图及原验收缺口仍在主计划。

**下一步**　Windows 内部验收版已备妥，收据 `20261125-213104-384`。

**计划变更**　在原编号记录 11 条专项用例结果、任务回执和退出证据。相关改动已并入本节所在的最后一笔本地提交。

---

# 2026-11-24 此前 · 高级模式可变视角及补修本地提交

**主线**　`UX/ADVANCED-MULTIVIEW-20261107`／`ADV-FLEX-03`补修及文案补充；单代理，`codex/team/integration`。[方案、用例、复核及返回点](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-flexible-views-review-20261124)

**本轮**　按用户“提交代码，形成代码提交记录”的最新要求，将高级可变视角、首次导航、独立建模选择／草稿、两家单多图、M1～M3、验收日志补修及相关测试／文档形成本地提交，标识以本节所在Git提交为准。构建前清单56份源码／测试／资源逐SHA核对56/56一致，覆盖全部33份变更代码及测试文件；复用C++109/109、Python188/188、LogPrivacy5/5、完整Windows运行树及4路真实任务证据。点击分析8次采样已存档，交互未改。

**未结**　新增24条中的13项分支缺口保留，包括初始Logo瞬时帧、精确竞态及未制造的异常／只读W；不能宣称全部验收通过。用户现场持续2秒尚未复现；新方案同步本地保存是条件风险，当前无秒级归因证据。原92条86齐全／6部分、平台拒绝边界及Toast D5返回点独立保留。

**下一步**　交付本地提交标识及记录。即时反馈／持久化移出反馈关键路径仅为候选建议，待用户明确确认后实施。测试组偏好已恢复，自有PID3608于12:09正常退出；不新增生成或自动续跑历史队列。

**计划变更**　新增本地提交授权，开发范围、验收门槛及返回点不变，优化尚未实施，116仍是定义数。本专项Tripo10/15、YOYOClaw13次（12 ready／1 stopped），本轮2D7次；不新增模型任务、不推送。

---

# 2026-11-24 此前 · 高级模式实施保留，剩余6项验收受阻

**主线**　`UX/ADVANCED-MULTIVIEW-20261107`补充`ADV-FLEX-01`～`03`；单代理，`codex/team/integration`／`d7f04859f65d`。[已确认需求与源码核对](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-flexible-views-review-20261124)

**本轮**　[开发设计V1.1](../../Docs/plans/ui-redesign/2026-11-24-advanced-flexible-views-development-design.md)及[92条用例V1.1](../../Docs/plans/ui-redesign/2026-11-24-advanced-flexible-views-test-cases.md)已交付并继续验证。两供应商各8种合法集合均真实成功及历史重开；审计86齐全／6部分。r7真实主图后台成功后，以oplock暂缓新缓存正常写入53.844438秒，实窗保持2D；解除后同一次写入成功、SHA匹配，未切Tab或重取即自动3D，NAV-04闭合。21份模型Job逐SHA未变，r6停止保护与r5日志补修证据沿主计划保留。

**未结**　92条尚未完整验收；SEL-13／14、ERR-01／07／10、COMP-08的6项分支见主计划。原UX没有独立模型版本选择器、几何／贴图／格式只读，YOYO空环境回退内置配置，对应实窗口径仍待文本答复。目录故障注入启动被平台执行前拒绝，未产生实例或故障环境，不得换入口重试；原失败及过晚截图保留，不作精确时序证明。

**下一步**　目标转为受阻，等待已提出的现界面／接口分层验收问题答复及其余规定实窗条件，取得后沿原六项恢复。r5身份`487a86cb1085578528ea0a6b3001187ccc268d9f467730201b220d35b4d1c108`，收据`20261124-083045-932`；本轮自有33072及sidecar3280正常退出，缓存辅助27240已释放，无活动生成或未恢复故障，DPI原200%。返回点仍为Toast D5，其余主线不接管。

**计划变更**　授权范围与92条定义不变；r5／r6／r7连续保留的条件缺口在本轮独立NAV-04补验后成为阻塞，不表示用户暂停或取消。本专项Tripo8/15、YOYOClaw3D11次（10 ready、1 stopped），42个operation的2D调用60次。本轮只补原用例证据与文档，未改产品／测试源码或构建，不新增UX。旧Toast账独立，不自动提交／推送。

---

# 2026-11-24 此前 · 生成按钮错误Toast本地提交，验收完整通过12/40项

**主线**　`UX/SMART-GENERATION-CLICK-FEEDBACK-20261123`；单代理，`codex/team/integration`；高级交接修复基线`7b113a2728`。[详细方案与TG-01～TG-40](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smart-generation-click-feedback-20261123)

**本轮**　用户要求先提交当前修改，Toast实现、错误图标、相关测试及维护文档纳入同一本地提交，记录见主计划第11.3节及本次Git提交。核对匹配运行树的56项文件后，仅主计划与本短状态有后续变化，产品／测试／资源源码一致；复用267/267定向自动回归及已有真实链路证据，未新增构建、实窗测试或生成调用。40项业务验收仍完整通过12项（30%）、其余28项部分覆盖，不能记作全部通过。

**未结**　40项尚未全过：完成区、部分配置／竞态及非生成冒烟仍欠G，不能全归为阻塞。第2秒替换／显示中操作受两cell约10秒往返限制，跨屏缺第二显示器；其它DPI尚未切换验证环境，部分非法参数被原UI规则阻断。无需新授权，预算仍Tripo3/5、图像2D11次且不限、YOYOClaw0次且不限。

**下一步**　代码存档后按主计划第11.1节继续可达实窗缺口；短时／跨屏证据待具备对应操作或设备条件。在闭合前不宣称40/40。自有补测实例39716／2484正常关闭，不新增3D调用补截图。

**计划变更**　按用户最新要求，当前Toast改动先形成本地提交；已授权功能范围与验收门槛不变，D5保留剩余。模型信息面板继续取消，非生成操作只冒烟；不推送，不接管原切片返回点。

---

# 2026-11-23 此前 · 其余未提交改动已回退，仅保留高级交接修复

**主线**　`UX/LOCAL-CHANGE-REVIEW-20261123`评审决定执行；单代理，`codex/team/integration`／`918c137399`，独立保留原`MI-03c`高级“进入工作台”修复。[决定与验证](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-workbench-handoff-only-20261123)

**本轮**　按用户项目会议结论回退四项面板、左对齐、相关构建／测试，移除已盘点的Windows验收工具及转测说明；产品代码只保留高级资产准备身份修复及4项回归，架构说明同步。增量编译与62/62定向回归通过，[本轮收据](../../.tmp/dev/logs/20261123-170115-616/result.json)。最终仅5个文件差异，索引为空、无未跟踪交付文件。

**未结**　本次回退范围已完成；现有运行目录未刷新，未新增实窗结论。原切片工作台、SS-01／SS-36、REQ-08等返回点不接管。

**下一步**　交付已核对的源码范围；后续按用户明确指令执行，不自动提交／推送／打包／新增生成或启动用户实例。

**计划变更**　面板及剩余验收取消并回退；未实施的智能按钮3秒Toast需求随其余范围取消。旧方案／证据仅作历史，保留交接修复独立状态。

---

# MAINLINE-BUGFIX-001｜人像配色回退与取消（2026-11-26）

`task/mainline-bugfix` 的 Windows Release 已同步到原运行目录，并通过原快捷方式启动验证。

狮子手办自动应用近色回退并显示 `5/6 色`。人像样本成功应用人物套装。164 项定向回归通过，200% 最大化和 125% 窄窗均确认「取消优化」居中可点，任务退出后保留原配色、耗材和检查记录。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-portrait-cancel-20261126/validation.json)

运行中从 125% 改到 200% 时，进度卡曾异常放大。在 200% 下重启后尺寸恢复。[实窗截图](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-portrait-cancel-20261126/cancel-200-after-dpi-change.jpg)

应用内复核以原快捷方式启动的 Release 为准。

实窗验收补充了窄窗进度卡留边和近色回退状态换行。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-portrait-cancel-20261126)

---

# MAINLINE-BUGFIX-001｜人像优化提示与默认六色首帧（2026-11-26）

**主线** `task/mainline-bugfix` 固定 Windows Release 已从原入口启动。

**本轮** 244 项定向回归通过。带贴图 GLB 在工作台切入前提交配色帧，六色减到五色后重置，六个色值与顺序恢复。899×701 的 125% 窄窗显示人物六色优化提示。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-first-palette-portrait-20261126/validation.json)

**未结** 人像首次分区与取消由定向回归覆盖，实窗核对了缓存命中的识别阶段。

**下一步** 原运行窗口已恢复 200% 缩放和最大化，可查看人物六色结果。

**计划变更** 未配色模型的默认匹配在首帧前提交，后续分区只更新仍在使用此次默认配色的模型。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-first-palette-portrait-20261126)

---

# MAINLINE-BUGFIX-001｜去切片配色不匹配卡片（2026-11-25）

**主线** `task/mainline-bugfix` 去切片交接已本地提交 `e0984a8b34`。

**本轮** 配色不匹配改用工作台详情卡，在 125% 的 905×703 窄窗验证长表滚动及按钮可达。187 项定向回归通过。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-import-color-comparison-20261125/validation.json)

**未结** 配色卡保留在本地工作树。实窗验收到两项配色操作可达。

**下一步** 新版已从原入口启动并停在多色测试模型工作台。

**计划变更** 表格沿用色卡详情的深色滚动条，表头和操作按钮固定。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-import-color-comparison-20261125)

---

# MAINLINE-BUGFIX-001｜去切片画面交接（2026-11-25）

**主线** `task/mainline-bugfix` 固定 Windows Release 已同步原运行目录并使用原配置启动。

**本轮** 小模型 200% 最大化逐帧核对通过，300 项定向测试通过。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-slicing-handoff-20261125/validation.json)

**未结** 狮子手办切页与 125% 窄窗实测待验。

**下一步** 用户接手当前新版窗口验证切页。

**计划变更** 实窗验收由用户接续。Windows 进度卡与保留画面同步撤下。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-slicing-handoff-20261125)

---

# MAINLINE-BUGFIX-001｜手动试色保留与启动首帧（2026-11-25）

**主线** `task/mainline-bugfix` 固定 Windows Release 已同步到原运行目录。

**本轮** 小模型与狮子手办均通过手动保留和减色验证。200% 最大化与 125% 窄窗上，主窗从深色加载页开始显示。237 项定向回归通过。[验收记录](/D:/TEST/artifacts/mainline-bugfix/evidence/workbench-manual-retain-startup-20261125/validation.json)

**未结** 实窗覆盖本机 DWM 路径。同次拖动内回拉由自动回归覆盖。

**下一步** 按 PR #85 合入后的集成基线提交模型库、工作台和启动修复。正式修复验证入口使用本轮产物。

**计划变更** 冷启动沿用恢复窗口的绘制交接，手动试色沿用 AI 配色的保留行落位规则。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-manual-retain-startup-20261125)

---

# MAINLINE-BUGFIX-001｜色卡换色、六色重置与加载弹框（2026-11-25）

**主线** `task/mainline-bugfix` 通过固定 Windows Release 构建和 53 项定向回归。

**本轮** 手动试色可点色块或色值换色，重置恢复默认六色 AI 配色。工作台加载弹框跨阶段保留打开时的位置。小模型、狮子手办和 Windows 125% 的 894×700 窄窗已实测。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-picker-20261125/validation.json)

**未结** 原运行目录仍有旧进程占用，桌面验证入口使用固定 Release 产物和原配置。

**下一步** 通过「Honor Forge 正式修复验证」使用本轮构建。

**计划变更** 重置目标改为当前模型的默认六色。增补模型加载弹框定位修复。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-palette-picker-20261125)

---

# MAINLINE-BUGFIX-001｜色卡重置与 Windows 任务栏（2026-11-25）

**主线** `task/mainline-bugfix` 已用固定 Windows Release 编译和实窗验证。

**本轮** 保留即时反馈、尾部保留色顺序、完整初始试色恢复已验证。任务栏品牌图标、色卡最小化恢复重绘和窄窗历史栏收起后的左侧归位已修复。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-reset-20261125/validation.json)

**未结** 旧进程 PID 23744 仍占用原运行文件。运行中切换系统缩放时曾显示通用图标，原 200% 下重新启动已恢复品牌图标。

**下一步** 桌面「Honor Forge 正式修复验证」已启动新版，使用原配置，实窗停留在工作台色卡详情。

**计划变更** 补测 Windows 主窗口与浮窗的最小化、恢复和任务栏表现。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-palette-reset-20261125)

---

# MAINLINE-BUGFIX-001｜色卡详情与实时调色（2026-11-25）

**主线** `task/mainline-bugfix` 使用固定 Windows Release 构建和原配置。

**本轮** 色卡详情可从标题拖动，滑杆同时可用。固定 Release 与 622 项回归通过。小模型和「狮子手办」均记录到松手前更新。125% 的 891×699 窄窗核对了长列表、颜色保留和关闭重开。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-palette-live-20261125/validation.json)

**未结** 原运行目录仍有旧进程占用。实窗已改用同一 checkout 的固定 Release 产物，并沿用原运行目录和配置。

**下一步** Windows 缩放已恢复为 200%，新版停留在「狮子手办」色卡详情。

**计划变更** 在历史切换截取过渡画面前关闭色卡，并让色数限制提示在窄窗内完整显示。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-palette-20261125)

---

# MAINLINE-BUGFIX-001｜工作台拓扑明细（2026-11-24）

**主线** `task/mainline-bugfix` 复用固定 Windows Release 构建和原运行配置。

**本轮** 「检查修复详情」显示异常计数、连通组件和自交状态。手动检查浮层显示一句拓扑结论。Windows Release 和 82 项定向回归通过。125% 缩放的 901×700 实窗已验证明细分行、定位高亮和关闭。重复面立方体修复后从历史重开，最终 Release 复验了「狮子手办」历史重开和手动检查。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-topology-details-20261124/validation.json)

**未结** Windows 的运行目录检查仍列出旧进程 PID 23744。线上网关实际限速配置仍待核对。

**下一步** 新版使用固定 Release 产物及原工作目录和配置，窗口留在「狮子手办」检查修复详情。系统缩放已回读为原 200%。

**计划变更** 补回拓扑明细，统一详情展示与问题面定位的模型摘要校验。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-model-library-20261124)

---

# MAINLINE-BUGFIX-001｜工作台修复详情与模型库响应（2026-11-24）

**主线** `task/mainline-bugfix` 已在固定目录增量编译 Windows Release。

**本轮** 检查修复详情使用工作台浮层，显示简短结果、面数和下一步。实窗覆盖「狮子手办」修复保存、历史重开、取消、失败及问题面高亮。125% 的约 896×698 窄窗中可点击定位和关闭，验收后已恢复 200%。原生 274 项和网页 28 项通过。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-details-20261124/validation.json)

**未结** 线上网关的实际限速配置待核对。旧进程仍占用原运行入口，`dev.ps1` 的同步检查报出 PID 23744。

**下一步** 新版从固定 Release 产物使用原工作目录与原配置启动，窗口留在「狮子手办」工作台。

**计划变更** 顶部、侧栏和详情共用检查结果。公开列表复测 0.68–1.99 秒，单张 2.38 MB PNG 封面 15.54 秒。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-model-library-20261124)

---

# MAINLINE-BUGFIX-001｜工作台修复提示与独立暂存（2026-11-24）

**主线** `task/mainline-bugfix` 的已验收 Release 产物已同步到原运行目录。

**本轮** 原目录和原配置启动新版，「狮子手办」的修复版从历史重开显示「检查通过」。EXE 与 DLL 的 SHA-256 匹配受测构建，345 项定向回归通过。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-repair-short-staging-20261124/validation.json)

**未结** Windows 仍列出退出挂起的旧试用进程，原 DLL 已移出并保留为备份。

**下一步** 新版窗口保留在已重开修复版的工作台。

**计划变更** 工作台修复使用用户临时目录和短文件名，校验后登记至现有模型库。实窗验收到工作台历史重开为止。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-model-library-20261124)

---

# MAINLINE-BUGFIX-001｜模型库四页与下载交接（2026-11-24）

**主线** `task/mainline-bugfix` 已使用原 Windows 运行目录与数据启动右栏进度版。

**本轮** 50.6 MB OBJ 续期前持续写入约 95 秒，后台续期后同页自动重传并完成登记。复验了版本与三维视角、125% 缩放、工作台打开和两份 3MF 直达切片。网页 28 项和原生 183 项通过，另有 1 项环境跳过。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/model-library-download-feedback-20261124/validation.json)

**未结** 3MF 实窗未捕捉到读取中的取消时机。真实换号与平台上传、评论和关注写入仍待已确认的测试账号。

**下一步** 用更长读取样本补验原生导入取消，有测试账号后核对平台操作。

**计划变更** 进度与操作并入右侧详情卡片，超时以连续 20 秒未收到文件数据判定。

---

# MAINLINE-BUGFIX-001｜模型库四页（2026-11-24）

**主线** `task/mainline-bugfix` 基线为 `e098a95028`。固定运行目录已使用原配置启动新版。

**本轮** 四页改版、下载后打开或导入、缺失原件重试已实现。实窗确认已下载按钮禁用，3MF 采用页内进度直达切片准备。网页 27 项和原生 148 项通过，原生 1 项环境跳过。[验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/model-library-20261124/validation.json)

**未结** 读取中的实窗取消及测试账号的换号和线上写入待验。

**下一步** 用测试账号补验线上操作，并补齐原生导入取消的实窗用例。

**计划变更** 按用户反馈加入重复下载拦截、缺失重试和页内导入进度。[主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-model-library-20261124)

---

# MAINLINE-BUGFIX-001｜工作台底座和模型信息（2026-11-24）

**主线** `task/mainline-bugfix` 已推送 `e098a95028`。PR #85 指向集成分支 `918c137399`。 [PR #85](https://github.com/arsenaltj/OrcaSlicer/pull/85)

**本轮** 底座保留主体尺寸，模型信息显示组合尺寸，耗材提示收拢。固定 Windows Release、304 项工作台回归、602 项切片核心回归及 3MF 对照通过。

**未结** GitHub 显示可合并，已运行的检查均通过。团队候选构建处于停用状态，PR 等待非作者复核。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/remote-pr-20261124/validation.json)

**下一步** 维护者在复核后处理合入。桌面「Honor Forge 正式修复验证」可用原配置启动本版。

**计划变更** 按用户反馈将「模型信息」按钮改为「关闭」。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-workbench-round-base-20261124)

---

# MAINLINE-BUGFIX-001｜同步团队切片工作台（2026-11-23）

**主线** `task/mainline-bugfix` 在 `16b3108ad5` 合入 `origin/codex/team/integration` 的 `918c137399`。

**本轮** 先提交本地 `d3ef60b5a8`。两份进度文档冲突已解决。Windows Release、431 项定向回归、智能切片实窗和 3MF 往返通过。

**未结** 原配置实窗复验待做。此前用验收配置完成智能切片和重开重切。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/integration-918c137399-20261123/validation.json)

**下一步** 桌面「Honor Forge 正式修复验证」已指向合并版 `16b3108ad5`。退出旧窗口后可通过同一入口使用原配置启动。

**计划变更** 承接团队切片工作台的新实现。 [主计划](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#mainline-bugfix-integration-20261123)

---

# MAINLINE-BUGFIX-001｜工作台首帧导航（2026-11-23）

**主线** `task/mainline-bugfix`，HEAD `cdc9290079`，沿用固定 Release 目录。

**本轮** 修复底栏重绘遮挡导航。Windows 实窗覆盖两个历史版本的首次打开、来回切换、导航点击和「正面视图」。12 项定向回归通过。

**未结** 等待用户复验。

**下一步** 已更新并用「Honor Forge 正式修复验证」入口打开新版，沿用原配置。

**计划变更** 底栏右侧以布局留白。视口过窄时，导航移入视口右下角。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-navigator-first-frame-20261123/validation.json)

---

# MAINLINE-BUGFIX-001｜历史色卡、缩略图和工作台加载（2026-11-23）

**主线** `task/mainline-bugfix`，HEAD `cdc9290079`，本轮改动保留在工作树。

**本轮** 版本色卡、原位保留、缩略图补建和历史场景复用已实现。固定 Release 构建通过，原生 268 项通过、1 项环境跳过。原历史栏 22 个可见版本完成首帧与配色计时。最终构建复测贴图样本，验证独立阶段耗时和重开跳过解码与上传。

**未结** 两个已删除任务的下载副本仅有离屏基线。独立 GPU 计时已记录代表模型。新生成路径使用原生回归，实窗使用已有历史和本地样本。

**下一步** 目前桌面「Honor Forge 正式修复验证」入口指向本轮构建，原配置可直接启动。

**计划变更** 合并用户提出的历史色卡、缩略图和逐版本耗时要求。原模型文件核验一致，安全修复过程中生成的派生版本由工作台保留。 [验收记录](D:/TEST/artifacts/mainline-bugfix/evidence/history-palette-preview-20261123/validation.json)

---

# MAINLINE-BUGFIX-001｜切片盘正面（2026-11-23）

`task/mainline-bugfix` 以拉手所在的 −Y 边定义切片前方。工作台新模型放置时朝向拉手，已保存工程沿用原摆放。固定验证入口使用原配置。 [构建与实窗证据](D:/TEST/artifacts/mainline-bugfix/evidence/slice-front-palette-20261123/validation.json)

AI 配色详情的初始颜色和「保留」开关留待下一轮按原贴图减色与映射流程讨论。

---

# MAINLINE-BUGFIX-001｜工作台入口与默认正视（2026-11-23）

`task/mainline-bugfix` 本轮完成工作台入口收拢、3D 美颜编辑冻结和默认正视调整。普通工作台页头保留当前工作台操作，旧的返回创作和美颜入口已移除。左侧「AI创作」负责返回创作页，历史美颜成果按普通资产查看并可继续进入切片准备。

工作台模型首次显示按 `+X` 为前、`+Y` 为右、`+Z` 为上的约定对齐正视相机。底部「正面视图」与导航立方体共用展示基准，手动旋转后切页返回保留视角，切换资产清除前一模型的问题高亮。检查详情中的「定位问题区域」只读显示橙色问题面，不进入美颜编辑。

- 固定 `.tmp/dev/build` 的 Windows Release 增量构建完成，原生回归 198 项通过、1 项环境跳过。构建收据为 [result.json](D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix/.tmp/dev/logs/20261123-111213-973/result.json)，原生回归为 [cpp-tests.log](D:/TEST/worktrees/OrcaSlicer-upstream-v2.5.0-alpha/mainline-bugfix/.tmp/dev/logs/20261123-101705-646/cpp-tests.log)。
- 使用「Honor Forge 正式修复验证」入口和本轮隔离数据，非对称 OBJ 的首帧、正面按钮、右视图、导航立方体、手动旋转后切页返回、历史版本去切片和问题面只读高亮均已实窗核对。截图与样本保存在 [workbench-front-20261123](D:/TEST/artifacts/mainline-bugfix/evidence/workbench-front-20261123)。
- `front-wide-wedge.obj` 和 `open-diagnostic.obj` 的输入哈希已登记，导入切片只验证姿态和现有原生流程。跨屏 DPI 和真实加载失败回滚尚未在本轮实窗覆盖，相关代码路径保留原恢复逻辑。

本轮改动作为第二笔本地提交收录。未推送、未打包、未操作实体设备和用户模型。

---

# MAINLINE-BUGFIX-001｜虚拟打印机「上传并打印」回归（2026-11-22）

`task/mainline-bugfix` 的默认 Windows Release 已通过实窗「上传并打印」回归。虚拟打印机 0.2.2 收到切片 G-code 后启动一条新任务并报 100% 完成，客户端收到完成状态。 [设备回执](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-validation-20261122/default-virtual-print-result.json)

本轮虚拟打印回归已收口。固定版 ONNX Runtime 空缓存下载通过，U2NetP 空缓存续传留待复验。

---

# MAINLINE-BUGFIX-001｜官方 Nightly 定向回补（2026-11-20）

本地 task/mainline-bugfix 从 f9d52e76ba 按官方 0c62aa085e 回补已批准的 19 项。 Windows Release 定向构建、766 项原生回归、8 项 CLI、21 项模型库网页测试与 AI 集成检查均通过。 [验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/nightly-backport-20261120/validation.json)

固定版 ONNX Runtime 下载超时。自动审批以 blocked by policy 拒绝隔离 GUI 启动，实窗对照待验。 此前桌面审查和账号验收状态见下文。

---

# MAINLINE-BUGFIX-001｜桌面版本远端审查（2026-11-20）

`task/mainline-bugfix` 已推送至 `f9d52e76ba`，相对集成基线 `c50da0ef6e` 变更 69 个文件。原生 261 项、18 项两组及网页 21 项通过，远端 ShellCheck 复跑通过。[PR #83](https://github.com/arsenaltj/OrcaSlicer/pull/83)

后续核对当前 PR 的集成检查和非作者评审。实窗重登和真实换号待补验。

# MAINLINE-BUGFIX-001｜桌面账号头像（2026-11-20）

Windows 原入口和原配置实测头像保存、各处同步、重启忽略旧头像及退出恢复访客头像。后端回读确认已恢复原头像。网页 21 项及原生 66 项通过。

内嵌荣耀登录页已验证加载，未收到扫码登录回执。补验需重新打开授权页，有第二个测试账号时核对实际换号。

# MAINLINE-BUGFIX-001｜同步团队主线（2026-11-20）

`task/mainline-bugfix` 快进至 `c50da0ef6e`，原桌面账号、打印和模型库改动已恢复。网页回归与架构检查通过，关闭原生前景分割后 Windows Release 编译和原生回归通过。

默认 Windows 构建等待固定版本的 ONNX Runtime 下载恢复。桌面账号验收仍需测试账号完成正式授权。

---

# 2026-11-21 此前 · 切片工作台同步远端与 Windows 合并候选

**焦点**　`MAINLINE-BUGFIX-001` 从 `0fc72966b6` 同步远端 `516f19bc9e`，在 `codex/task/workbench-slicing-20261121` 准备 Windows 运行版和集成 PR。 [同步记录](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#workbench-slicing-integration-20261121)

**返回点**　SS-01 原现场 3MF，SS-36 实物验收。REQ-08 多盘缓存隔离按单列计划。

**未结**　同档换推荐来源的打印匹配、同工艺原生重复开切和缓存依赖待定向验收。TC-07、TC-22 待匹配工程或设备配置。

**下一步**　合并候选首轮 Windows Release 已构建。增量复核图注修正后的版本及切片、打印交接，向集成分支提交 PR。

---

# 2026-11-20 此前 · 智能切片后续修复清单评审

**焦点**　`MAINLINE-BUGFIX-001` 采用新版智能切片，按现行门槛校验所选档的有效试切证据。[修复与优化清单](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-next-fixes-review-20261120)

**返回点**　SS-01 原故障 3MF、SS-36 实物验收。

**未结**　连续换档、自动塔位和双盘隔离的修复范围待评审。

**下一步**　评审首批修复及 Windows 工作台验收场景。

---

# 2026-11-20 此前 · 切片工作台三项 UX 用户验证通过，已本地提交

**主线**　MAINLINE-BUGFIX-001，`codex/team/integration`。

**本轮**　用户确认进度浮层对齐、移除检查区和「返回模型编辑」三项修改验证通过。本地提交 `63a1e34401`。[修改与验证](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-progress-and-check-review-20261120)

**未结**　旧现场 3MF 与实物验收按 SS-01、SS-36 追踪。[现场复验结果](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-field-qa-feedback-20261120)

**下一步**　取得原现场 3MF 或实物反馈后，回到对应验收项。

**计划变更**　结项本次三项 UX 改动，登记用户验收与提交记录。

---

# 2026-11-20 此前 · 智能切片整改需求复核

**主线**　MAINLINE-BUGFIX-001，`smartslice-implementation-acceptance-20261119`。当前分支 `codex/team/integration`，基线 `8f1b7bbf98df`。

**本轮**　确认优先修复首次摆塔错误，本地按选中档计算。拖塔复用工艺并更新位置校验的分析见[需求复核](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-selected-goal-and-tower-20261120)。

**未结**　整改待实施。现场复核后 2 项实测未通过，2 项部分覆盖，另有原工程和实物验收各 1 项待补。[42 项记录](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-case-results-20261120)

**下一步**　实施阶段优先处理首次摆塔和原生错误提示，再按选中档落实调度与拖塔行为。

**计划变更**　记录本轮的优先级与选择触发规则，将拖塔行为列为分析建议。

---

# 2026-11-20 此前 · 智能切片直接导入反馈复核

**主线**　MAINLINE-BUGFIX-001，`smartslice-implementation-acceptance-20261119`。当前分支 `codex/team/integration`，基线 `8f1b7bbf98df`。

**本轮**　对照现场截图、正式配置日志、自动备份和运行身份，确认初始塔位越界后原生预校验报错。基线和质量各补试一次，用尽四次额度，三档共用质量结果。[现场复核](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-field-import-20261120)

**未结**　42 项中 36 项通过、2 项实测未通过、2 项部分覆盖、1 项待原工程、1 项待实物。[当前验收](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-case-results-20261120)

**下一步**　直接导入场景的复验覆盖首次摆塔、原生错误提示及三档试切完整性。原故障工程和实物验收沿原编号记录。

**计划变更**　SS-28、SS-37 复开，SS-34 改为部分覆盖。保留此前构建、相关回归及重建工程的原实测证据。

---

# 2026-11-20 此前 · 智能切片实施与 Windows 验收

**主线**　MAINLINE-BUGFIX-001，`smartslice-implementation-acceptance-20261119`，`codex/team/integration`／`8f1b7bbf98df`，单代理。

**本轮**　最终运行版 `20261120-022129-383` 通过 349 项定向回归。六类样本 24 次原生对照全部完成。重建肖像的旧版越界已复现，补修版切片成功。双喷嘴共同层高、原生涂色、写入失败回滚及空腔支撑已实窗复验。[逐项验收](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-case-results-20261120)。

**未结**　42 项中通过 39 项。SS-07 的失败卡同屏用例部分覆盖，SS-01 待原工程，SS-36 待实物。此前 Windows 交付、模型信息面板评审及 62/64 记录保留为返回点。

**下一步**　取得原 3MF 和打印样件后补对应项。SS-07 若需保留失败卡并列交互，按现有本地共享候选与云端独立推荐的差异核对验收边界。

**计划变更**　更新试切截止时间、保护面及双喷嘴验收和证据。新增模型生成调用 0 次。

---

# 2026-11-19 此前 · V1.0.4 智能切片实施及验收

**主线**　MAINLINE-BUGFIX-001，`smartslice-implementation-acceptance-20261119`，`codex/team/integration`／`8f1b7bbf98df`。

**本轮**　已批准并实现四阶段改动。合法塔位的六色肖像试切与正式切片均显示 32 小时 52 分钟、252.17 g。初轮定向 342/345，实窗定位到旧塔状态门槛，补修等待复验。六类样本与 SS-37～SS-42 已备齐。

**未结**　补修版增量构建、完整自动和实窗复验、同原 3MF 及实物确认。

**下一步**　用现场影像所对应的模型副本及可控塔位夹具复核，运行六类原生对照矩阵，逐项记录 [验收状态](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-implementation-acceptance-20261119)。

**计划变更**　保留 36 项原用例，新增六类实测场景和本轮证据。

---

# 2026-11-19 此前 · V1.0.4 智能切片实施方案和 36 项用例待审批

**主线**　MAINLINE-BUGFIX-001／`wipe-tower-bounds-20261119` 补充，`codex/team/integration`／`8f1b7bbf98df`，本会话单代理。

**本轮**　明确统一输入、塔位与失败事务、指标修正、按模型选层高与支撑、姿态备选的分阶段实现和 36 项验收。[评审稿](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-implementation-acceptance-20261119)。

**未结**　审批、实施及验收。同工程复验待原 3MF，先前交付与模型信息面板评审返回点保留。

**下一步**　审批后先落实试切和正式切片一致性，按阶段执行自动及 Windows 实窗验收。

**计划变更**　沿原主线补齐实施规格、验收口径和用例。状态为待审批。

---

# 2026-11-19 此前 · V1.0.4 智能切片三档复查与方案完成

**主线**　MAINLINE-BUGFIX-001／`wipe-tower-bounds-20261119` 补充，`codex/team/integration`／`8f1b7bbf98`，本会话单代理。

**本轮**　三张卡试切成功，正式质量档 0.12 mm 越界。复核发现试切与正式输入、悬垂方向、喷嘴层高读取、变层高落地、失败状态与多材料克重差异。[复查与方案](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#smartslice-followup-20261119)。

**未结**　修复和算法优化待实施。原故障工作台 3MF 待取，原交付记录、62/64 与模型信息面板评审返回点保留。

**下一步**　按已分析的方案先统一试切和正式输入，再用原生能力优化层高、支撑与朝向。建议保留当前摆放和人工设置，角度预览后应用。当前暂无需用户确认的产品取舍。

**计划变更**　沿原问题追加分析与优化建议。本轮交付为源码和既有日志分析。

---

# 2026-11-19 此前：V1.0.4 擦料塔越界提示原因分析完成

主线：MAINLINE-BUGFIX-001／`wipe-tower-bounds-20261119`；当前 `codex/team/integration`／`8f1b7bbf98`，本会话单代理。用户本轮仅授权分析安装后测试问题。

本轮：日志确认两次实际塔底 Y=285.5 mm 超过可打印 Y=270 mm，越界 15.5 mm；源码确认智能方案写入盘级 0.12 mm，而塔预览／自动摆放未叠加盘级配置。切片失败时仍可能显示估计塔。[证据、归因边界与修复建议](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#wipe-tower-bounds-20261119)。

未结：修复未实施；缺少原故障 3MF，尚未做同工程实窗复现，不把全部越界量定量归因于单个参数。此前交付记录、原62/64与模型信息面板待评审状态保留。

下一步：交付本次原因分析；后续在明确修复范围内统一有效配置及完整占地处理，再做对应复现和回归。

计划变更：挂原Bug主线追加分析记录；仅更新两份进度文档，无产品修改、构建、产品测试、GUI、生成、提交或推送。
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

# 2026-11-19 Native safe IO diagnostic child

Mainline: task-20261119-native-safe-io-diagnostics from qualified0778; NC-IO-DIAGNOSTIC-01 instrumentation, MC-NATIVE-RECOVERY-IO-01 actual device cause unknown.
This round: closed optional IO boundary/kind only; file operations, atomic publication, Core and policies unchanged. No hardlink-policy claim or fallback.
Open: exact new host/NDK package review and different QA, then separate Mobile consumer gates; no phone runtime inference.
Next: guarded final source builds, actual small helper fault/Windows tests and source/package freeze.
Plan change: none to paused Desktop work, device/production/paid/PR/push prohibited.

## Previous short-state evidence retained

# 2026-11-19 用户样本静态profile兼容修复

主线：task-20261119-model-gltf-specular-transform，qualified33db独立WT；NG-GLB-STATIC-PROFILE-01 initial旧封存runner150ms明确INVALID_GLB，原SHA不变。
本轮：首修轮1窄factor-only specular保原描述；活动单实例world TRS/matrix真实POSITION/NORMAL变换与反射corner绑定，Core算法及严格质量/预算不变。
未结：新source小CABI/用户原样本与host/NDK/新包独立review→不同QA；当前移动f4dd及旧Native不冒本样本已修。
下一步：冻结源码guarded build，先小fixtures再一次真实样本。
计划变更：仅本Native独立bugfix，不恢复桌面暂停算法优化；无设备/生产/付费/PRpush。

## 原短状态（保留，不作为本轮新结论）
# 2026-11-19 独立2M资源子流

当前修复：r1独立review退回NG-MODEL-APPEARANCE-SOURCE-FACES-01首修轮1：释放前固定源面数，normalPolicy使用既有has_normal；仅私有凭据事实修正，四面反绕序/五面重复与有无作者NORMAL实际CABI对照。原r1源包与错误receipt保留；新r2需host/NDK真实重编/新包后原review→不同QA。资源问题轮1仍独立保留，不重跑未受算法影响的2M大件，不更新Mobile锁。

主线：task-20261119-model-2m-resource-envelope，基f0cca33；r5/父包只读。
本轮：首个844.05MiB超限为NG-MODEL-2M-RESOURCE-ENVELOPE-01初次反馈保；首修轮1两真2M host499.87/518.78MiB已转正，64MiB新布局另实证。紧凑计数/uint32/逐面映射/借用源字节/精确CGAL死set释放，完整检查保留。
未结：最终待审候选caps2M实际重编、NDK旧cc重链/包及独立review→不同QA；Android/任意模型100%/strict制造安全未验。
下一步：冻结实际2M/全corner/PBR/validator和资源负例来源，新SDK保持精确旧TBB与19批准库，移动消费等门禁。
计划变更：DEC-2M-03仅私有同源完整函数clear死set；DEC-2M-04紧凑布局64MiB触发，100MiB/768MiB/120s不变。

## 基线r5记录（保留，不冒本子流已完成）

# 2026-11-19 r5 strip实际加载字节守卫首修

主线：task-20261119-model-approved-tbb-binding；原r4源18214/包保留，NG-ANDROID-STRIP-LOAD-IDENTITY-01初反馈→首修轮1。
本轮：真实复现旧guard接受section重指向+LOAD代码翻字节；补ALLOC文件/VA映射、真实PT_LOAD字节和精确三项section-only头字段例外。原反例拒绝/官方strip正例保，10项实际负例与正例全过。
未结：新r5源/包待独立review→不同QA；实际原r4包未发现非预期加载码变化，guard缺口与正式包事实分开。旧TBB/19SO及Core算法不动。
下一步：沿真实build42d仅新producer封存r5，包装commit独立记录，不重编CXX/NDK/重跑大件，不提前移动消费。
计划变更：无算法/SDK能力变更；proof更新elf64-load-identity-v2，所有旧失败与轮次保留。

## r4历史开发记录（不倒改）

# 2026-11-19 Android Model批准TBB绑定（独立子流）

主线：task-20261119-model-approved-tbb-binding；从父M2 r3 cb505独立，父现场/包冻结供bounds独立review。
本轮：显式IMPORTED既有Slicing libtbb.so cc093ffa/726384B，139同源headers逐SHA守卫，producer分列existing-slicing-runtime来源；8项真实Python/CMake/producer边界、5项真实strip-debug/篡改拒绝已过；自有host/NDK完整Model/runner build0，host4CTest全部通过。只对新Model分离调试段，原完整库单独保留。
未结：完整NDK重链及12symbols missing[]已验证；新包身份封存待独立review/QA，Android同进程/资源/实际渲染仍未测。不改变Core/GLB/PBR/质量/资源限制，旧Slicing及19runtime字节保留。
下一步：冻结runtime-bound-r4-release制品，分列build42d1与producer-only包装commit；独立review→不同QA，再由根协调移动消费。
计划变更：采用精确批准旧runtime而非新TBB同名覆盖，不尝试unsupported static或改移动锁；完整strict仍不支持，原M2所有失败/轮次保留。

## 父M2冻结记录（以下保留，不在本子流写父现场）

# 2026-11-19 移动Native修复 M2增强GLB候选

主线：task-20261117023152718-8561d6；M1真实Core接缝9b4755a已独立review/QA限定通过，原SDK04/锁保留。
本轮：M2 r2独立review发现POSITION缺bounds，NG-GLB-CARRIER-POSITION-BOUNDS-01首修轮1；从实际序列化Core float计算min/max并逐项读回核符，补原反例/负值非等轴回归，冻结r3前host/NDK与两真实件验证。
未结：独立review/QA、Android设备资源/实际渲染与父移动消费；完整AI strict/IGL仍缺CORE/LEDA，geometry偏差未跑不伪pass，compat不授制造安全。
下一步：冻结精确新SDK候选及两真实见证/计时/资源和失败记录，独立review→不同QA后才父移动消费。不得覆盖04/Slicing或恢复暂停优化。
计划变更：用户A允许必要外观重建；保原件和PBR/normal/alpha，strict与native-compatible凭证分列；首轮78资源超限已保留，重排同检查后降峰，768MiB估算/120s合作边界未提高。

## Native04历史短状态原文（已完成有限review/QA，非当前执行队列）

# 2026-11-17 移动原GLB保真安全检查SDK（独立任务）

主线：task-20261117023152718-8561d6，独立worktree基于d3764bdc；承接移动AI原GLB下载后的本地检查/安全修复/复验要求，不接管PR73、平板或其他运行现场。

本轮：native02安全子集已独立review/QA有限通过并封Model-only包。父移动真实host长scope流程发现NG-WINDOWS-LONGPATH-01；native03首修独立review发现合法285字符源的ordinary canonical遗漏，原失败证据保留；native04第2轮补安全模块canonical，及实际308字符root发现的SDK初始化/runner控制IO必要Windows表示适配。身份/私有guard不放宽，普通模型IO和Android算法保持；补真正runner长源/输出/root三矩阵。

未结：最终host/Android受测身份、独立review/QA及父移动FGS集成；895原件保留真实拓扑需处理结果，未完成自交不宣称存在或不存在自交；iOS未验。

下一步：冻结native04双平台实际构建、新真实runner三矩阵及原安全/普通ABI回归，独立review→QA（含新不可变包）后才能父移动消费；旧02包保留，不部署、付费、自动推送或替换用户程序。

计划变更：新增独立移动native支持流；通用补洞/非流形重建不在无UV映射证明时猜测修复。未恢复旧性能持续目标。


---

# 最新桌面323c记录（完整保留；不据历史记录恢复暂停工作）
# 2026-11-19 此前：V1.0.4修订已提交，Draft PR #79已创建

主线：DELIVERY/WINDOWS-INSTALLER-20261119追加交付，codex/task/ai-creation-v1.0.4-20261119，本会话单writer；用户授权的本地提交／专用分支推送／集成PR创建已完成。

本轮：8份修改提交cb9ca6b9ed；保留原8个本地提交并推送专用PR分支，创建[Draft PR #79](https://github.com/arsenaltj/OrcaSlicer/pull/79)指向codex/team/integration，覆盖103份文件。6份非进度来源与受测快照一致，集成、架构映射／README、文档同步及完整PR diff检查通过；两份进度文档同步归档。[完整范围](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-installer-v1.0.4-20261119)。

未结：对应HEAD的远端CI、非作者复核和维护人合入；实际安装／新版GUI未验，1项Windows符号链接权限跳过、原62/64及模型信息面板待评审状态保持，PR保留Draft。

下一步：按PR当前检查及复核结果续接；源码／提交列表／远端状态见.tmp/dev/evidence/pr-ai-creation-v1.0.4-20261119/git-pr.json。不直接推送集成分支，不自动替代非作者审批或新增生成。

计划变更：追加提交及PR授权已执行，取代此前本轮不提交／推送／建PR的限制；不扩大产品范围，不重标旧安装包身份，原生成预算不变。

---

# 2026-11-19 此前：远端合并与V1.0.4 Windows安装包交付完成

主线：DELIVERY/WINDOWS-INSTALLER-20261119，codex/team/integration／dc76651724，本会话单writer；已完成用户授权的远端同步merge、版本1.0.4及不含移动端SDK的内部安装包。

本轮：远端323c6c1c9c已安全合并，10份冲突闭合，两份待评审文档及恢复stash保留。第四轮EXE／ZIP构建退出0，实际负载版本1.0.4.0、移动SDK0项；内容扫描无检出／缺口。展示75项、智能切片259项、生命周期38项通过；合并回归378通过／1跳过／0失败，各组不累加。源码身份6a2ecdefd2；[完整交付与证据](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-installer-v1.0.4-20261119)。

未结：1项符号链接回归因Windows权限跳过；实际安装／新版主窗口GUI未执行。原62/64、YMV-40／AICR-24视觉未达标及AICR-17精确GUI覆盖边界保留。模型信息面板仍待评审，不实施。

下一步：产物在.tmp/dev/package-v1.0.4-20261119-r4，最终收据在.tmp/dev/evidence/windows-installer-v1.0.4-20261119/final-validation.json。按新明确反馈续接；返回creation-model-info-panel-20261119评审稿，不自动启动／安装、推送或新增生成。

计划变更：本轮同步与打包交付闭合；版本及打包修改随source-r4完整快照进入产物，未另建普通提交。构建退出后仅增量更新两份进度文档，六份非进度来源及EXE／DLL身份不变；不扩大产品范围，原3/20预算不变。

---

# 2026-11-19 此前：AI 创作四项模型信息面板，开发方案待评审

主线：UX/CREATION-MODEL-INFO-20261119，`creation-model-info-panel-20261119`；`codex/team/integration`／`90a91d1ae5`，本会话单代理。用户最新要求输出开发方案和核心用例、评审后再实施；仅四项面板，其它 UX 不动。

本轮：承接已核实的 Figma 原始参数，细化[开发方案与核心测试评审稿](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#creation-model-info-panel-20261119)：状态归属／显隐、字段契约、拟修改文件、GL与缩窗缓存顺序、7步实施及验收；保留MI-01～08并展开24个核心子例，均待执行。原始设计证据仍在`.tmp/dev/evidence/creation-model-info-panel-20261119/figma-panel-specs.json`。

未结：待用户评审；R1字体资源、R2超长值、R3中央区域锚点为明确决策项，16DIP定位仅推荐且未核实与画板坐标等价；实现／构建／产品测试／GUI均未执行。返回点：此前本地提交`90a91d1ae5`、原62/64及YMV-40／AICR-24视觉未达标、AICR-17精确GUI覆盖边界保持。

下一步：按用户评审结论修订或在明确授权范围内实施；当前不写产品代码，不新增生成、启动窗口或恢复旧平台拒绝。

计划变更：沿原编号把可行性分析扩为开发方案和24个核心子例，未新增实施授权或调用预算；本轮仅更新既有两份进度文档并做内容／引用／diff检查，无产品／Figma修改、构建、产品测试、GUI或供应商调用，不提交／推送／打包。

---

# 2026-11-19 此前：AI创作整改本地提交交付，62/64项闭合

主线：MAINLINE-BUGFIX-001／`ai-creation-source-review-20261118`联动高级四图，`codex/team/integration`，实施基线`d652b772ab`；本轮追加普通本地提交授权，单writer。

本轮：按用户要求归档56份相关代码、测试及文档；77份受测来源SHA匹配最终实窗收据，覆盖全部54份非进度变更。本轮只补主计划／短状态和Git核对；准确提交SHA、父提交及文件／blob映射见[本地提交回执](../../.tmp/dev/evidence/ai-creation-source-review-20261118/git-commit.json)，既有验证见[原实窗最终收据](../../.tmp/dev/evidence/ai-creation-source-review-20261118/windows-live-20261118/localized-live-final-verified-20261119.json)。

未结：62/64项闭合；YMV-40视觉不达标、AICR-24联合条件随40未满足。两处偏差已存在于供应商原始产物，本地与原产物四向渲染逐像素相同。AICR-17精确真实迟到完成GUI回调未投递仍为覆盖边界，不称64/64或实物打印通过；[原64项矩阵](../../.tmp/dev/evidence/ai-creation-source-review-20261118/review.md#implementation-evidence-20261118)。

下一步：交付本地提交记录，后续按明确反馈续接；质量两项须有改善后的真实产物再按原标准复验。不自动新增生成、恢复暂停目标或重试旧平台启动拒绝。

计划变更：新增本地commit交付，取代本轮此前“不提交”；两份进度文档一并归档，不推送／建PR／打包。产品范围、判定标准和计数不变；复用459项Python及最新59/59原生与匹配运行版，交叉计数不累加。本轮无产品改动、重建、新GUI或供应商调用，预算保持3/20。

---

# 2026-11-18 此前：高级 YOYOClaw 首轮方案评审（范围与预算由上节覆盖）

主线：UX/ADVANCED-MULTIVIEW-20261107／advanced-yoyoclaw-multiview-20261118补充；codex/team/integration／d652b772ab，本会话单代理，仅方案评审，用户明确确认后再实施。

本轮：完成[开发方案与40项核心用例](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#开发方案与核心测试用例评审稿2026-11-18)，明确修改文件、状态归属、7步实施、兼容边界及分层证据。只补现有UI／Gateway／客户端／高级能力接缝，保留任务格式及下游业务；控制能力概览外调阻塞，显式列出智能新任务选模同步点与建议真实预算。

未结：待用户评审确认后实施；百万面字段／透传、新版协议／限额待核实，40项产品用例均未执行。建议最多1次新YOYOClaw四图3D、零2D／Tripo尚未授权；此前高级只读10／10、本地提交及其他未验／暂停目标保持，返回点见主计划下节。

下一步：按用户评审结果修订或在明确确认的范围内实施；本轮仅源码核对及方案／引用／编号／diff检查，不启动构建、测试、GUI或供应商请求。

计划变更：沿原编号增加可评审开发方案和40项用例，原分析保留来源；不新增任务台账、实施授权或调用预算，不扩大为业务重构、单图面数修正及下游算法优化。仅增量更新原两份进度文档。

---

# 2026-11-18 此前：高级只读操作区本地提交完成，10／10项通过

主线：MAINLINE-BUGFIX-001／workbench-navigation-and-initial-view-20261117补充；codex/team/integration／d652b772ab，当前会话单writer。

本轮：按新增授权完成本地提交d652b772ab，三文件包括高级页代码、平台维护说明及验收方案，两份进度文档继续保留本地；提交范围／blob／源码摘要核对通过，索引为空。高级页共用横向双按钮及底部提示已实施；223／223相关测试及ADV-UX-01～10全部通过。追加授权的一次2D＋YOYO智能生成ready，job749597de／task1514441350593945600、1 attempt；实窗完成普通态、交接只读、真实修复禁用／候选保护、终态保锁、显式恢复及同DPI外观对照。源码／EXE／DLL与原受测版本一致，1786份来源及原任务摘要不变；新旧QA与sidecar均正常退出。[最终验收](../../Docs/plans/2026-11-17-creation-workbench-navigation-and-readonly.md#108-智能对照续验2026-11-18)。

未结：本次10项无未结；其他旧未验／暂停目标保持，不由本次验收推出完成。

下一步：可试用.tmp/dev/run/Honor Forge Studio.exe；完整证据advanced-readonly-actions-20261117/validation.json，智能续验保存在smart-validation-20261118子目录，本次提交映射见同目录git-commit.json。按新反馈继续，不自动新增生成／推送／打包。

计划变更：新增普通本地Git提交授权已执行，取代此前不提交限制；三文件内容与已验快照一致，本轮未重建、启动应用或新增供应商调用，未推送／打包。原10项产品范围不扩大；追加一次智能生成授权已使用1／1，Tripo0次，原9项与本轮第10项结算10／10，不沿用旧调用余额。

---

# 2026-11-17 此前：Tripo 下载容错及本地Git提交完成

主线：MAINLINE-BUGFIX-001／tripo-download-reliability-20261117；codex/team/integration／ad75c3bffb（实施基线55e89a776624），当前会话单writer。

本轮：按追加授权提交ad75c3bffb，标题“fix(ai): 增强 Tripo 模型下载容错与错误提示”。10份代码／测试／维护说明与已验快照一致，暂存范围及blob／diff核对通过，索引为空；两份进度文档继续排除。沿用241项Python、9项原生及24项分层验收，运行文件19656项匹配；本轮没有重建、启动应用或新增接口调用，真实请求仍为2/10、零新增生成。

未结：德国现场网络未复现；代理／故障路径为离线注入，实窗仅独立记录副本的只读提示展示，不冒充新生成失败全流程。此前工作台44项及其提交已完成；模型朝向、粒子主观视觉／性能及历史未验／暂停目标继续保留。

下一步：可试用.tmp/dev/run/Honor Forge Studio.exe；完整24项映射和限制在主计划本节，受测身份保留于.tmp/dev/evidence/tripo-download-reliability-20261117/validation.json，本次提交映射在同目录git-commit.json。按新反馈继续，不自动使用剩余调用额度或恢复旧暂停目标。

计划变更：新增普通本地Git提交授权，取代此前不提交限制，代码范围不变；不推送、打包或部署，两份进度文档仍保留本地。此前6/6生成记录保留，本轮10次请求授权仅用2次，不新增补下载、跨次恢复、URL刷新、系统DNS配置或自动付费重生成。

---

# 2026-11-17 此前：工作台往返／只读44项验收通过

主线：MAINLINE-BUGFIX-001／workbench-navigation-and-initial-view-20261117；codex/team/integration／55e89a7766（实施基线7221efa760），单writer。

本轮：按追加授权提交55e89a7766，标题“fix(ai): 修复工作台往返与创作只读恢复流程”，30文件包含代码／测试／维护文档及[44项验收稿](../../Docs/plans/2026-11-17-creation-workbench-navigation-and-readonly.md#9-实施与验收结果2026-11-17)。27份代码／测试与已验快照一致，未重复构建／产品测试。原36项逻辑／消费者与8项真实主窗口通过，386／48／74项自动检查交叉不累加；2227原件摘要不变。validation.json保留受测身份，提交映射见同目录git-commit.json；提交后仅两份排除的进度文档保留本地修改。

未结：模型首次朝向独立保留，未纳入本次实施；原粒子主观视觉／性能、历史缺口及旧暂停目标不变。当前DPI／GPU验证不外推其他环境。

下一步：用户可试用.tmp/dev/run/Honor Forge Studio.exe；QA及sidecar已结束，最终工程另存qa-native-final.3mf。后续按反馈处理，不自动扩展相机或恢复旧任务。

计划变更：本方案开发／验收及本地Git交付完成；追加提交授权取代此前不提交限制，不推送／打包，两份进度文档继续排除。此前实窗修正及失败证据保留；本次提交不新增生成，原YOYO2次成功／Tripo6/6不变。

---

# 2026-11-16 此前：高级历史套图文件夹入口核心验证完成

主线：MAINLINE-BUGFIX-001；codex/team/integration／1607014e82（实施基线d3764bdc72），advanced-history-folder-20261116单writer，沿已确认单项菜单范围本地交付。

本轮：按新授权仅提交代码／平台说明／映射三文件，提交1607014e82；主计划与本短状态保留本地未提交，未推送。已实现“在文件夹中打开”，Windows修正版五步构建／运行树核验及既有高级49/49回归通过；实窗验证目标目录、取消／改名兼容、缺失／普通文件错误、中文路径／显式根目录及服务离线。原173项素材摘要不变，故障副本恢复，测试实例正常退出；证据.tmp/dev/evidence/advanced-history-folder-20261116/validation.json。

未结：跨页、真实生成中、ACL／OS默认启动失败、菜单销毁及自动保存精确竞争子项未测，详见主计划FOLDER-01～10实际结果；原导出／删除仅备选，旧未验和暂停性能目标保留。

下一步：可使用.tmp/dev/run/Honor Forge Studio.exe试用该入口，按本需求反馈继续；不恢复此前远端操作，源码／产物完整身份见验证证据。

计划变更：新增排除两份进度文档的本地Git提交授权，取代此前不提交限制；用户确认实施的范围已完成核心验证；明确部分覆盖及原始失败修正，不扩大为全部边界通过，不新增导出／删除或生成。

---

# 2026-11-14 此前：PR #73 虚拟打印机三项补修

---

# MAINLINE-BUGFIX-001｜桌面账号接入（2026-11-20）

主线沿用 `task/mainline-bugfix` 和基线 `685449a3d2`。

本轮接入桌面 PKCE 登录、账号头像、鉴权标识和原生积分与云文件服务。

待用测试账号核对会话签发、头像换号、在线积分与云文件操作及后端审计。目标部署的云文件详情探针返回 `404`，需核对已部署的提交。

使用「Honor Forge 正式修复验证」和原 `.tmp/dev/data` 试用。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/desktop-account-20261120/validation.md)

登录界面已恢复为软件内嵌 WebView，Windows 实窗通过打开和取消登录验证。积分与云空间的界面留待 UX 设计稿。

---

# MAINLINE-BUGFIX-001｜模型卡片菜单（2026-11-19）

主线沿用 `task/mainline-bugfix` 和基线 `685449a3d2`。PR #78 保留审查状态。

本轮精简「我的模型」与「模型库」的卡片菜单。Windows 实窗核对了 OBJ 打开工作台、普通 3MF 导入切片准备及两类公共卡片打开对应版本详情。网页 20 项与原生 29 项回归通过。纯设计图由网页用例覆盖。

桌面「Honor Forge 正式修复验证」已启动新版并沿用 `.tmp/dev/data`。[验证记录](D:/TEST/artifacts/mainline-bugfix/evidence/model-card-menu-20261119/validation.md)

---

# MAINLINE-BUGFIX-001｜打印准备、侧栏与实时视频（2026-11-19）

主线沿用 `task/mainline-bugfix`／`685449a3d2`，PR #78 继续审查。

本轮完成打印准备精简、侧栏局部更新和实时视频。原版 0.2.2 回环实窗已验连续 MJPEG、截图、仅上传和异色耗材直接打印。24 fps HLS、RTSP/TCP 播放及 RTSP 断流恢复已核验。侧栏的空闲、打印变化和 RTSP 重连录像未观察到整栏白闪。Windows x64 `dep_FFMPEG` 和最终 Release Build 均通过。

桌面「Honor Forge 正式修复验证」已启动最终 Release，复用 `.tmp/dev/data`。实窗复验「去打印」、深色相机地址弹窗，以及清除临时 RTSP 地址后原版 MJPEG 的播放和截图。[联调证据](D:/TEST/artifacts/mainline-bugfix/evidence/live-camera-20261119)

待验包括快照模式实窗、设备级断线恢复、两台在线设备间的切换、慢传、传输中取消及耗材读取失败后提交。本机自动审批拒绝启动回环故障转发。TM-T1 的只读初始状态查询失败。实体机型与固件、Windows ARM64 和依赖 CI 保留验证项。

计划沿用原配置，耗材差异只提示，录像和 AI 检测按设备能力显示。

---
# MAINLINE-BUGFIX-001｜桌面上传与「去打印」（2026-11-19）

主线沿用 `task/mainline-bugfix`／`685449a3d2`，PR #78 继续审查。

本轮对齐「去打印」与预览就绪判断。Release 和 30 项定向回归通过。桌面入口「Honor Forge 正式修复验证」使用原 `.tmp/dev/data`。0.2.2 回环实窗已验同色无提醒、异色直接打印并使用原料槽、仅上传及两窗同窗结果。

未结项是耗材读取失败后提交和慢传至各终态的连续录屏。自动审批以 `blocked by policy` 拒绝限速／故障转发及录屏命令。实测已覆盖两窗提交前关闭，传输中取消与白闪待验。

下一步在可用的故障与录屏条件下补验。构建身份与各场景 [证据](D:/TEST/artifacts/mainline-bugfix/evidence/go-to-print-20261119) 已登记。

计划改为只读耗材对比，差异仅提醒换料。沿用原配置和虚拟打印机，修改范围限桌面端。

---
# MAINLINE-BUGFIX-001：全部现有成果提交与主线PR（2026-11-18）

主线：task/mainline-bugfix → codex/team/integration，最新19400ff9ad14eddf0110ec019eccc819cfb62af0已包含PR77；本轮不重复计入已合功能。

本轮：129项成果已提交为0decbba5cc，普通同步merge为6cc93a9259，无文本冲突且源码树不变；此前d22da3c0ec和0aaf63472f一并推送。已创建开放[PR #78](https://github.com/arsenaltj/OrcaSlicer/pull/78)，中文说明全部相对主线行为、验证边界并附完整文件清单；v19源文件对应与提交前快照保留。7b85570fb1的Windows构建及本地集成／架构／文档检查通过；远端守卫复现1项旧测试未跟随后台登记迁移，补修为检查实际写入入口且保留摘要绑定断言，58项定向回归通过。加入该测试文件后相对主线共130项，最终提交CI单独核对，原生实现未变。

未结：最新base/head远端检查、非作者复核及受保护合入；Team integration candidate目前被仓库手动禁用，缺失结果不能视为通过，本次不改工作流／保护规则。完整速度、跨平台/DPI和实窗矩阵继续披露。新增真实约97.5万面纹理模型报告129.8秒并成功呈现，颜色聚类67.9秒为主要热点，不代替P95或视觉验收。

下一步：最终提交态构建与检查结果更新PR #78正文和submit-all-20261118/validation.json；候选CI及非作者复核满足后，由维护者受保护合入并另记实际SHA。本轮不更新用户正在运行的验证入口，源码、运行快照及提交身份分别记录。

计划变更：允许本轮commit、同步merge、push和PR；不直接推主线、不强推，不打包、部署、生成、打印或操作用户窗口，算法优化未恢复。

---
# MAINLINE-BUGFIX-001：原生修复能力与速度不退化（2026-11-18收口）

主线：沿用 task/mainline-bugfix／0aaf63472f，官方固定93941dc34e；82项原成果、源码／依赖／运行树及样本已冻结，单writer mainline-native-compat-20261117。

本轮：原生接收、外观与颜色后备、v12／v13、大模型及匹配首帧保护已实施。v18官方20输入中19个阳性全部成功，pinched-fans双方拒绝，大模型3项120断言通过。620次CPU测量完成，305次阳性候选全部成功；16个旧成功输入中15个算法／CPU首次处理分位直接通过，低颜色样本1–2ms差异由用户明确接受，不再阻塞交付，原始数值比较保留。v19只隔离诊断接收端异常，内核100项通过，工作台797选择中796通过／1环境跳过；真实消费者16次通过，612项文件未变、零新增修复或成果，集成零错误、README_CURRENT／MAP_CURRENT及文档advisory无错误。应用114739及40项程序冻结完成，nativef1ae04440630／DLLee89a9c4c329；Run120920以NoLaunch完成五步核验并更新同一入口，未启动窗口。正常算法、检查及回调顺序不变，旧失败证据保留。

未结：完整受理／排队至可操作首帧、GUI／GPU及用户外观／编辑保存／历史／去切片实窗验收。闭合环体进程总耗时的原未通过记录保留，不把进程启动或CPU测量替代完整窗口操作。v18性能不冒称v19完整计时，参考为固定源码／同依赖逐体执行器，非独立官方应用。此前界面／DPI等未结保持。

下一步：用户手动打开同一“Honor Forge 正式修复验证”入口，核对原件检查、完整首帧、外观／分区、美颜配色／撤销／保存、历史重开及去切片；普通STL／3MF仍走原生工程入口。完整计时用WorkbenchCheckUsable，首次与凭证复用分开；实窗由用户完成，不宣称全面保证。完整版本与保护记录沿用本节证据目录的validation-v19.json及delivery-source-v19。

计划变更：用户接受本次固定低颜色样本1–2ms波动，停止为此扩展性能优化或重复620次采样；保留原始数据，不设置全局容差。不提交、推送、合并、打包、在线生成、打印或操作用户窗口。长期契约见ADR-009，证据沿用native-repair-compatibility-20261117。
---
# 2026-11-17 当前：历史拉手与切片参数绘制补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／0aaf63472f；mainline-handle-slicing-refresh-20261117单writer，全部原有未提交成果已保存差异与摘要。

本轮：两项展示修复、固定构建及定向回归完成。拉手改由GL／XYZ后独立一次通知局部补绘，切片参数按身份保留／整组提交，相同快照不整页刷新。旧XYZ调整前版本也复现拉手消失，不能归因于上轮新增。CppTest303项选择中302通过／1环境跳过，生命周期54通过，完整集成零错误；交叉不累计。Run184306已NoLaunch更新同一入口，EXE83c0b4966c3c／DLLf034cc145850匹配构建。

未结：用户已回报本轮两项界面问题“已验证没问题”，登记用户视觉／功能验收通过；不推定额外录像、轮数或量化性能已测。助手有效实窗仍为智能20轮、高级11轮，各静置至少60秒后可见并直接点击展开，5次干扰样本不计。参数120轮提交仍仅2次参数／布局更新，方案及正式统计替换已观察。首次参数125.803ms、正式统计246.717ms及恢复最高500.694ms保留，8ms与100ms目标不放宽。原生修复兼容仅有必要几何变化接收及局部回归，官方逐体／分片流程与自动整网格流程尚未完成等价对照，完整质量、发布安装和速度不退化仍未验，不承诺所有官方可修模型均能成功。此前历史同步、XYZ、局部遮罩和旧P4／DPI、IME、几何、非作者复核保留；算法优化继续暂停。

下一步：界面本轮按用户反馈收口，不续测或启动修复优化；原生修复完整兼容继续作为独立未结项。隔离窗口已交还用户，同一桌面“Honor Forge 正式修复验证”入口已更新。source617057ee51e5／native70b077d042c3；原653项模型及新增摘要缓存、8项暂停算法已核对保留，实际测试范围见history-handle-slicing-refresh-20261117/validation.json及gui-handoff.json。

计划变更：两项界面修复已获用户验收；本次仅核查原生修复保证边界，不修改算法、续测、提交、推送、合并、打包、新生成或打印。

---
# 2026-11-17 当前：历史新增同步、三视图定位与局部遮罩

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／0aaf63472f，mainline-history-navigation-preview-20261117单writer；55项既有成果及648项当前模型摘要已保护。

本轮：三项实现、增量构建和自动回归完成。提交事件增量合并历史，后台原子保存，扫描保留合并待处理；前台新生成清筛选并高亮，恢复任务不抢浏览位置。XYZ跟随实际GL视口，切片预览只遮画布交集、保留匹配首帧。276项选择中274通过／2项Windows符号链接权限跳过，生命周期59通过，网页18通过；收尾补齐登记队列拒绝的可见通知后，相关35项全部通过，交叉不累计。完整集成零错误。

未结：用户真实生成／历史库视觉、动态遮罩逐帧、窄窗／DPI、多盘／结果切换及准备中离开／失败恢复的完整实窗矩阵。实测合并历史提交0.2–32.4ms，工作台同步提交最高497.6ms；切片原生加载99／145ms及GUI提交106／223ms已定位，8ms提交目标未通过、100ms反馈P95未测。旧P4、IME、几何、原生兼容及非作者复核保留，算法提速继续暂停。

下一步：沿同一桌面“Honor Forge 正式修复验证”复核。Run173104以NoLaunch完成五步，EXE83c0b4966c3c／DLLe84d240383c1与构建匹配；source9feb67c044f2／native622751d6938a。隔离PID13108已观察空历史导入后立即出现两项、配色保存后变三项、美颜导航命中、模式返回及切片／已有G-code重开，工程另存后正常退出。GUI证据绑定通知补修前native8dbe749d18f7，未冒称新失败分支已实窗触发。完整范围见history-publication-navigation-preview-20261117/validation.json。

计划变更：本轮交付三项功能修复，性能与视觉未验保持开放；55项原成果、8项暂停算法和用户退出后649项模型逐SHA保留，不回填最初648项快照。未提交推送打包生成打印，仅操作隔离QA副本。

---
# 2026-11-17 当前：历史删除即时刷新与当前工作台一致性补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／Open PR77；0aaf63472f及37项原成果保留，mainline-history-consistency-20261117单writer。

本轮：删除受理即投影卡片／计数／分页，提交后完整卸载当前资产并按筛选顺序回退。首版实窗发现自动检查成果丢失原选择及显示／登记ID别名遗漏，失败证据保留；补修后定向216项选择中215通过／1环境跳过，生命周期52通过（交叉不累计），Run142553五步通过。隔离PID14364获准实删三张QA卡片，3→2→1→0，邻项切换、末项卸载、检查／美颜／切片门禁及刷新／模式返回均已观察；测试实例正常退出。

未结：用户实际历史库及视觉验收、真实修复副本GUI解析、端到端100ms反馈P95。三次history-removal首提交27.8／44.9／50.3ms，邻项工作台完整呈现存在147–321ms提交，未达到架构8ms目标；保留日志及调用入口，不能用功能通过替代性能通过。修复耗时优化及旧P4／DPI、IME、几何、原生兼容质量／速度及非作者复核继续暂停／保留。

下一步：沿同一“Honor Forge 正式修复验证”入口进行用户复核。追加受测source daed94cd70a4／native785e9966154b，EXE83c0b4966c3c／DLL8357b38135d7与构建一致。测试只在独立gui-data进行；另行登记的两份检查成果保留，未自行装回工作台，不将QA筛选空态说成整个模型库为空。完整身份、首版失败及最终结果见history-delete-consistency-20261117/validation.json。

计划变更：本轮仅补修两项删除一致性，原37项成果及暂停算法保护保留；基线602项与用户实例退出后的609项模型分别核对，不回填用户删除决定。不提交推送打包生成或打印，性能目标不放宽。

---
# 2026-11-17 当前：优先收口历史删除响应与全部历史项移除

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／Open PR77；0aaf63472f干净基线后由mainline-history-delete-repair-20261117单writer续接。

本轮：按用户最新决定优先解决确认框出现慢、删除卡顿和所有可见历史项可移除；修复耗时优化及速度对照本轮不执行。确认前使用内存投影，删除走现有后台事务，隐藏旧面板不再全量刷新；共享来源保留精确文件与凭证，独立删除记录防止重现。已有原生兼容改动保留，完整质量验收后续续接。

未结：用户实际历史库的删除响应及视觉复核，端到端P95和录像未采集；原生兼容完整质量／速度不退化、旧P4／DPI、IME、几何和非作者复核保留，修复耗时优化保持暂停。

下一步：沿同一“Honor Forge 正式修复验证”入口复核。最终256项选择中255通过／1环境跳过，另51项生命周期通过（不累计交叉选择）；Run111420五步通过并NoLaunch更新，EXE／DLL与构建匹配。隔离PID26156实窗取消不改6项测试文件；获准删除共享原件后3卡变2卡，共享源及元数据SHA不变，刷新和模式往返不重现。其他删除分类及末项空态为自动回归覆盖，未冒称全部实窗通过。旧运行树19771项备份及618项原模型保护保留；完整源码／运行身份、早期失败及验收边界见history-delete-native-repair-20261117/validation.json。

计划变更：不自动提交、推送、合入、打包、生成或打印；工作树原成果及618项模型文件已保存摘要，实窗只在独立模型副本操作。

---
# 2026-11-16 此前：历史模型删除修复与本地提交

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／Open PR77；打包会话已完成并释放writer，当前由mainline-history-delete-fix-20261116单writer续接。

本轮：现有文案及记录已独立提交d22da3c0ec；本条随第二批删除修复独立本地提交。删除读取兼容库内绝对路径，保持共享资源保护，确认前后重检并显示可见中文原因。最终完整构建229项选择中228通过／1符号链接权限跳过，41资产只读QA通过，623项原模型文件不变；独立配置实窗已验证拒绝、取消、实际删除和邻项加载。

未结：末项空态实窗及用户视觉待验；原生外观载体作为历史卡片出现、回退可再检查的观察已记主计划。本轮不改变该登记策略；此前窗口P4／DPI、IME、几何、非作者复核保留，算法优化继续暂停。

下一步：用户沿同一“Honor Forge 正式修复验证”入口复核；最终HEAD与匹配Run身份见history-delete-fix-20261116/validation.json。首轮Run20261116-210607-532五步通过，未保存工程已另存保护，旧运行树可恢复。

计划变更：按用户明确授权实施并分两次本地提交，不推送或合入，不新增生成、打包或打印；原运行树及原始模型保持可追溯，实窗仅操作独立测试副本。

---
# 2026-11-16 此前：当前已构建版本安装包交付

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR77；源基线df36ee3a02及原四项未提交成果保留。

本轮：按用户明确要求生成Windows x64内部安装包及便携包，交付于D:/TEST/packages/current/mainline-bugfix。固定缓存增量更新版本信息，完整集成零错误、实际载荷/哈希及Python/原生识别依赖核验通过；原用户运行入口及独立虚拟打印机交付未改。

未结：历史模型删除修复尚未实施；本包真实安装、标准用户Program Files写入、新主窗口/视觉及旧窗口P4/DPI、IME、几何和打印验收未扩大为通过，算法持续优化保持暂停。

下一步：用户可安装或解压试用本包；历史删除修复后续沿原任务承接。准确源/产物、测试范围、未验和日志见package-20261116/delivery.json，快照fea181bacf71。

计划变更：本轮新增本地打包授权；无新增业务实现、提交、推送、合入、生成或打印。新CPack中间树已在交付核验后清理，原二进制/源码差异和日志仍保留；收尾仅追加两份进度文档。

---
# 2026-11-16 当前：右侧历史模型删除不可用排查

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／Open PR #77；上轮四项未提交成果逐SHA确认保留，本轮仅更新排查记录。

本轮：已定位“删除模型能点击但无反应”：整目录依赖检查只接受相对路径，遇到原生发布的绝对路径记录会在确认框前退出；失败写入旧状态控件，当前正常工作台不展示。实际38份元数据中有12份这种原生记录，24个绝对路径均在当前库内。

未结：删除兼容及可见反馈修复尚未实施，未做真实删除／实窗复现；此前文案视觉、PR77窗口P4／DPI、IME、几何及非作者复核保留，算法优化继续暂停。

下一步：最小修复库root内合法绝对路径的依赖读取和当前页面拒绝反馈，保持原件依赖保护与凭证不变，补整目录删除前置核对回归；证据见history-delete-analysis-20261116/findings.json。现有ModelLibraryMetadata测试12／12通过，但没有覆盖该生产格式组合。

计划变更：本轮只读排查并维护既有记录；未改业务代码、重编、替换运行树、删除模型、提交推送或操作窗口。桌面入口仍为上轮文案版DLLf02818c8e3e9。

---

# 2026-11-16 此前：工作台色卡提示文案

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #77；PR已按用户要求取消Draft、进入Open待审，本轮从干净df36ee3a02继续。

本轮：按截图在工作台色卡说明中去掉“未检测到人物／人像”，保留近色回退、其他原因和用色数量，兼容旧历史说明；不改检测、配色算法及保存数据。119项工作台回归通过，完整集成零错误及映射通过，固定目录增量构建完成。

未结：本轮用户实窗视觉；此前窗口P4／DPI、IME、几何等未验及非作者复核保留，算法优化继续暂停。

下一步：用户打开同一桌面“Honor Forge 正式修复验证”确认该处文案。Run20261116-185556-128以NoLaunch完成五步，新EXE83c0b4966c3c／DLLf02818c8e3e9与构建一致，测试和Run绑定源码5d27d73c8e10；准确范围见palette-status-copy-20261116/delivery.json及validation.json。收尾仅改进度文档，未启动或操作窗口。

计划变更：本轮仅文案补修，原成果保护于palette-status-copy-20261116；不自动提交、推送、合并、打包、生成或打印。

---

# 2026-11-16 此前：清理与窗口优化成果提交、主线同步

## Historical tablet local checkpoint (superseded source baseline)

## 平板任务最新远端接续（2026-11-16）

主线：task/task-20261112-tablet-pro-project，已快进到19400ff9ad14eddf0110ec019eccc819cfb62af0；原23e差异及stash恢复点完整保留，非桌面任务接管。
本轮：11项上游提交仅与本流3份维护文档交叉，旧49项来源中48项编译/运行输入字节未变，另1项review-map维护元数据已合并上游并单独绑定；固定原Android23e O3 SDK按原来源继续作consumer输入，不能把旧producer标记成新HEAD编译。参数harness新增独立1633坐标精确恢复仓库，来源绑定原manifest/lineage/proof与本轮授权，拒绝额外缓存union及网络回退。
未结：最新现场离线build/audit/freeze及独立review/QA；全881/1374、制造、Android实机和主App集成未验，SDK14组合不换版。
下一步：在初始空本流nonce仓库验证完整依赖闭包，以有界owned Job执行参数Debug harness构建；后代或句柄未知立即停留未证，不自动重试。
计划变更：仅用户授权最新远端迁移及原参数离线批次；不推送、正式安装、执行ADB、下载依赖或重编SDK。

## 当前Android参数离线焦点（2026-11-16）

TABLET-PARAM-ANDROID：固定A/B单会话消费者、raw独立oracle、guarded controller离线实现；无ADB/SDK执行，无主App/SDK14摄入。完成离线build/audit/freeze后交原review，第三QA与fresh grant另批。M1设备优先及以下历史暂停边界保持，细节以主计划原编号和本批测试报告为准。

## 当前参数Host B批次（2026-11-16）

TABLET-PARAM-B：Host A已获独立QA有限通过；显式B8新project键/200call开发验证通过，默认A6/87回归通过。新B候选交独立review→第三QA，全部881/1374/制造/Android/App仍未完成；主M1/SDK14和下述旧暂停边界不变。详见主计划TABLET-PARAM-B及PARAMETER-CAPABILITY-HARNESS维护文档。

## 参数预飞当前修复（2026-11-16）

TABLET-PARAM-A / PROJ-PARAM-A-IDENTITY-01：initial0独立review未通过；repair1已补publication identity/restore对象闭包，开发87ABI及6checker通过，candidate02交原review再QA。源码生产者不改，M1/SDK14及原暂停边界保持；细节归主计划原编号。

## 平板专业参数并行焦点（2026-11-16）

TABLET-PARAM-A：独立Project Host预飞开发；固定Host23e，SDK14/main M1不变。六代表case/87 ABI的最终run05开发自测通过，run01长路径open失败保留。最终冻结后需独立review→QA；881/1374与Android/App/制造均未完成。详情见主计划TABLET-PARAM-A及Docs/mobile-slicing/PARAMETER-CAPABILITY-HARNESS.md。其他既有焦点和暂停边界按下文保留。

2026-11-14 latest23e Host requalification: HEAD23e9998; source51/stash9a29644f retained; upstream strict/PolygonSoup/CGAL concurrency changes merged. Task-local patched CGAL57d8ed0a, separate Host output root; actual new Host qualification pending, old4aad pass historical only. No Android/App/SDK14 change.

# 2026-11-14 Project ToolContext Host首批

主线：原Project任务/分支，f57基线；PROJ-PKG-R01第2轮离线producer已独立review/QA通过，历史问题及制品保留。

本轮：单实例STL实际source alias、精确矩阵/pivot、caller-owned candidate与独立semantic-json-numbers-v1 canonical replay，当前增量Host资格验证。

未结：Host新源码须独立review/QA；Android、App接入、全T08/M3均未完成。原112保护中的未发布Core归档缓存发生真实重编，失败历史/裁定保留，其余111发布物继续保护。

下一步：同cache/新输出根实际增量编译，完整prefix数值transport/fresh replay与旧164 ABI回归，冻结新Host输入输出再交独立review。

计划变更：本批只做Host受限前置，不改固定SDK14/App组合，不做设备操作。

# 2026-11-14 Latest f57 Project迁移与PROJ-PKG-R01第1轮

主线：task/task-20261112-tablet-pro-project，HEAD f57d0b8b57517195211169843c5c583963e15f08。stash 68a8da1/refs/backup/project-latest-f57-20261114保留，3冲突已逐项合并；原分支/问题第1轮不重置。

本轮：新Expat2.10官方固定源/DTD/GE、任务内TBB当前MSVC patch与IPO OFF、最新profiles/PrintConfig重新生成catalog后，最终host SDK+gates编译通过；164次真实ABI及最新metadata查询过（实际881项目录，不代表全部可编辑）。Cereal两实际归档SHA不同但87公开头相同，SDK variant如实记录。

未结：新basehost独立门禁、Android完整编译/新proof/新producer及App运行均待；旧e5包/proof只是历史，原69不覆盖。

下一步：新host/Android全输入冻结与新不可变候选，再原review→QA。

计划变更：按用户要求迁移最新远端及受影响验证重做，无降低标准。

# 2026-11-14 PROJ-PKG-R01第1轮

主线：Project04 Android producer，dev-project-pkg-r01-round1-20261114。

本轮：初次review失败0确认打包器未校完整proof/current输入；已补schema3全路径/首末/当前摘要与工具绑定。3组隔离负测及原review陈旧镜像拒绝通过，94560输入真实新冻结构建exit0/无变化；新不可变包正例在途。

未结：本修复待原review→第三QA；旧proof/失败包保留，设备/JNI/App及完整M3未验证。

下一步：新candidate/proof/源/包冻结回原review，保留第1轮计数。

计划变更：补原已约定来源链，无降低标准。

# 2026-11-14 Project geometry Android生产者阶段

主线：TABLET-PRO-PROJECT-001，dev-project-geometry-android-20261114。

本轮：geometry-session04 host已独立review及第三QA通过；恢复本checkout Android arm64/API24增量构建。新packager tools/package_project_geometry_producer.py仅写新sdk-project04-geometry-<sourceSnapshot>目录，旧Project03c/Model10/SDK14不覆盖。

未结：Android制品在构建/封装阶段，尚无独立review/QA或设备/JNI/App运行通过；cut/base内部取消、多实例base、完整M3不豁免。

下一步：冻结输入与新producer，离线ELF/exports/NDK consumer验证后交独立review→QA；App消费另行受控集成。

计划变更：沿DEC-P01从已验host进入新不可变producer，不改变ABI1/schema2或当前M1组合。

# 2026-11-14 Project geometry session host子批

主线：TABLET-PRO-PROJECT-001，dev-project-geometry-20261114，本task唯一writer。

本轮：已验geometry helper精准引入Project03c journal replay；生产Loader透传取消检查。新host编译成功，33次几何会话ABI及旧会话/预设/整数域/导入恢复回归通过；源码和产物冻结交独立review，未冒充QA。

未结：Android仅完成重新配置后按协调要求停止自有构建；无新Android包/JNI/App通过。cut/base内部中途取消、多实例base和完整M3仍未完成。

下一步：独立review→第三QA本host子批，通过后再产新不可变Android producer；原Project03c/SDK14组合不覆盖。

计划变更：本批仅将已批准专业几何接到既有唯一权威候选，不新增持久undo。

# 2026-11-13 PROJ-R01首轮：未知实例语义拒绝

主线：TABLET-PRO-PROJECT-001/task-20261112-tablet-pro-project，独立dev session-tablet-project-dev-20261113。

本轮：独立review首次发现complete保存静默丢失未知model_instance metadata。首轮修复按完整成员范围拒绝未知key、子结构、属性、namespace及非空文本，保留三种已知ID字段。新SDK/gate从当前e5a0b3ae源码快照真实增量构建，完整输入前后hash记录；公开22项与私有4副本回归通过，原失败复现明确拒绝。最初dev自测文本回调注册遗漏及随后测试诊断错误保留证据，不冒充独立修复轮。

未结：当前仍为dev自测，待原review首轮复检，通过后第三QA；原5项全局架构门禁失败、Android制品/持久会话/最终APP保持未完成。

下一步：固定candidate02 manifest/完整依赖输入和真实worker回归，交原review→QA；本问题首轮独立结果尚待。

计划变更：修复完整IO保留/明确拒绝标准，无降低范围，无远端/付费/线上操作。

# 2026-11-13 接续：完整工程IO宿主候选01待独立门禁

主线：TABLET-PRO-PROJECT-001/task-20261112-tablet-pro-project；当前独立dev为session-tablet-project-dev-20261113。原范围、失败历史和主任务验收保持。

本轮：原分支安全fast-forward至实际远端e5a0b3ae092f47193adeb3b5c7cef90dad7594bf（与旧072f52d5文件树相同，21项原现场修改hash不变）。旧candidate01冷构建实际已完成，exit0、冻结输入无变化，复用同源DLL/gate进行公开14项、私有4副本和worker5项真实回归，全部通过；没有冒充新的冷构建或独立验收。

未结：本批为Windows宿主完整3MF IO/多盘保存及选中盘切片，不含Android SO、持久跨请求工程会话、移动端集成、桌面GUI或实体打印。集成架构检查仍有原4个GUI预算和候选tag共5项失败，未改标准。

下一步：固定当前候选和全依赖输入哈希交独立review，通过后第三Agent QA；再按主计划本条“下一批接口”推进持久LoadedProject与Android不可变制品，手机projectCommands仍为唯一权威历史。

计划变更：本轮只接续已授权完整工程IO批次，未降低范围/验证标准；无push/远端merge/线上或付费操作。

# 2026-11-13 当前：Android平板完整工程，冻结host候选

主线：用户批准完整20项平板专业能力及高级AI；本worktree承接TABLET-PRO-PROJECT-001/task-20261112-tablet-pro-project，base072f52d5，根会话作为本流dev。完整状态见主计划同名稳定条目；其他独立流和总体门禁以D:/Codex/control/tasks/task-20261112-tablet-pro/task.json为准。

本轮：完整Model/盘/预设/根配置快照、complete导出、同object多instance成员、源别名保护与取消原子发布已实现。Windows同源host SDK/gate及桌面strict拆分单元编译通过；公开14项两盘/四实例保存重开，私有四副本（空工程拒绝、三几何1mm变换后配置/面数相同）通过。修复组件重复打包、移动析构误启GUI backup线程及导入空喷头enum在Print::apply前崩溃；真实取消、同context恢复、旧cube/选中盘100层切片通过。

未结：当前只有开发自测，完整依赖冻结及独立review/QA待完成。Android制品/消费者恢复、匹配桌面GUI、专业几何/参数作用域/材料/高级预览和最终性能保留未完成。

下一步：记录实际工具链及完整依赖输入，构建期间冻结源，候选交不同Agent review→QA；合格批次才整合移动端。用户模型原件和副本hash均未变，不上传、不复制进源码或包。

计划变更：新增已授权平板实现流，不取消下方桌面旧未结项；无远端提交/合入/生产部署/付费授权。

# 2026-11-11 历史焦点：提交现有代码与开放PR，单一工作台修复待实施


<!-- retained latest upstream record; historical scope does not start work -->

<!-- Latest upstream records retained; this tablet task does not authorize unrelated desktop execution. -->

# 2026-11-16 当前：清理与窗口优化成果提交、主线同步

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix→codex/team/integration；本轮按明确授权交付[PR #77](https://github.com/arsenaltj/OrcaSlicer/pull/77)，保持Draft，不直接合入主线。最终同步确认团队主线仍为d3764bdc72。

本轮：原186项成果完整保护后分批提交：a17eae9897清理、bd2bf95a75窗口优化；459c527835普通合入最新主线。15个交叉文件复核，3处冲突解决，主线页内3D、防闪烁、引导及重试保留。Windows Release构建通过；632项C++选择中631通过、1项原符号链接环境跳过，先行9项采集测试包含在内不重复累计；97项离线回归通过。

未结：Draft仍待合并后主窗口、窗口P4端到端P95／逐帧录像、完整跨页与资源／DPI矩阵、清理实窗及非作者复核；既有IME、目录同时间戳、几何及其他未验保留，模型修复算法优化继续暂停。Team integration candidate仍disabled_manually，不启用或冒称通过。

下一步：沿同一PR完成待验及非作者复核，依据当前base／head检查决定转为待审。459c527835的启用CI已通过；收尾提交只更新主计划和短状态，最终精确版本、检查及来源以submit-cleanup-window-20261116/validation.json和PR当前head为准。原运行树19,767项逐SHA不变，桌面入口仍绑定合并前受测版；新构建DLL93aaff6aed50未安装，不作为主窗口已验收。

计划变更：本轮Git交付已获授权，取代此前不提交／推送限制；未强推、改保护、打包、生成、打印或操作用户窗口。源码提交、构建／自动测试、远端候选及旧运行版本分别绑定，不扩大旧验收。

---

# 2026-11-16 此前：窗口动作响应与批量恢复采集

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，ea72e63a07加181项原成果；mainline-window-response-20261116单writer，未自动合并主线。

本轮：P0–P3实施、构建及完整集成零错误检查完成；原181项成果保留。逐控件采集改为一次屏幕复制／采集flush，加入裁剪、256MiB容量、RAII和宿主／尺寸／DPI保护。57项生命周期及278项页面／预览回归通过，后者另1项原环境跳过，选择重合不累加。Run五步通过，同一入口已更新并按授权启动。

未结：P4未完成；已取得25次动作及2次平移的内部段耗时，未取得逐帧录像、五场景各方向20样本及端到端P95。恢复Presenter约9–235ms，shell／高级快照仍有超过50ms的提交，保留调用链证据；GPU/DPI、长期资源稳定性和完整跨页矩阵待验。原清理验收、索引同时间戳、IME、几何及20秒目标保留，模型算法优化继续暂停。

下一步：沿桌面“Honor Forge 正式修复验证”补足录像、端到端和完整样本矩阵。当前PID31100停留高级四图，三种页面的按钮／双击／最小化恢复及模型库／账号恢复已有有限观察；不能代替用户视觉验收。准确源码、构建、运行身份与逐项限制见window-response-20261116/validation.json。

计划变更：反馈P95≤100ms、稳定恢复P95≤500ms门槛保持。智能空页采集1.36–1.39秒降至63–88ms，高级四图按钮约0.92秒降至77–79ms，已有3D按钮约0.35秒降至82–90ms；均为有限分段对照，非端到端达标。用户授权正常启停和助手往返采样；零新生成／模型修改操作，未提交、推送、合并、打包或打印。

---

# 2026-11-16 此前：自研遗留清理与退役能力收口

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，起始ea72e63a07；只复核d3764bdc72新增消费者，不合并主线。全部清理留在本地，未提交／暂存。

本轮：旧页面／49项静态画廊、11个空壳及无调用包装已清；FaRL/Torch执行、瞬态残差提案及隐藏控件、强制／延后修复关闭分支和预算例外已退役。C++净减5515行，运行时及离线Python净减2451行；不将删行当作提速。实际历史、原生MediaPipe和离线消费者保留。

未结：用户实窗／视觉、旧性能20秒/P95、IME、GPU/DPI及几何差异仍未验。历史索引原有目录同时间戳失效边界另记：首轮1例前置偶发，测试显式设置可观察目录变更后完整复跑，生产索引未改，不隐藏首轮失败。

下一步：由用户沿用桌面“Honor Forge 正式修复验证”入口验证模式切换、历史、编辑保存及去切片；匹配源码、构建和NoLaunch运行树的准确身份见cleanup-20261116/validation.json。未启动或操作用户窗口。

计划变更：772项定向通过／1原符号链接环境跳过，48项生命周期、10组真实CPU消费者通过；612项原文件不变、零新修复成果。内外部交付统一完整集成零错误，门槛不放宽。性能优化继续暂停，不提交、推送、合并、打包、生成或打印。

---

# 2026-11-14 当前：PR #73 虚拟打印机三项补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #73，起始3f74760939；fetch确认团队主线仍为f57d0b8b57，沿原PR追加，不实际合入。

本轮：严格颜色校验阻止非法配置落盘；HTTP与两个WebSocket统一校验可信Host、实际端口及Origin，保留本机中控和LAN协议；本机就绪探测绕代理、拒绝重定向并保留UUID校验。53项源码回归通过，含6项真实独立进程网络；用户已安装PID6140及配置保留，没有更新旧安装程序或操作窗口。

未结：最新提交CI及非作者复核分别记录；候选工作流仍disabled_manually。冻结新程序／干净Win10/11／跨机LAN与旧IME、GUI/GPU/DPI、性能20秒/P95等未验保留，性能持续目标保持暂停。

下一步：将本轮补修普通提交并推送同一PR，准确base／head检查与最终状态保存pr73-virtual-fixes-20261114/validation.json；既有桌面入口和安装程序保持原交付，不把源码回归冒充已安装验证。

计划变更：三项原审查问题均按复现证据修复，补充颜色持久化、可信连接和代理边界回归；不打包、部署、新增生成、实体打印或恢复性能优化。

---

# 2026-11-14 此前：当前成果提交与中文 PR 交付

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，目标codex/team/integration；fetch核实最新主线f57d0b8b57已完整包含，无冲突、无需额外同步合并。

本轮：按用户明确授权交付65项当前成果，分别提交通用检查修复提速1857fac2d2、虚拟打印机451fe132ea和高级输入补修c6f782610c，维护文档同PR提交。88项交付文件及29项设备代码／资源身份核对通过，最终源码增量重建后的89项几何／颜色回归全通过；原255项高级及设备测试按各自受测版本保留，不重复累计。CGAL补丁空白上下文等价规范化，首次／重复应用与原受测头文件字节一致。完整架构报告初轮发现虚拟模块缺少图表位置，保留失败证据后补齐布局及真实映射全部模块的不重叠回归，仅追加2项架构脚本／测试，不改变产品源码；最终报告需按新head生成。

未结：最新PR候选CI和非作者复核；Team integration candidate仍为disabled_manually，不改设置或冒称通过。完整可用20秒／常规P95、GUI／GPU、中文IME实窗、虚拟设备干净系统／跨机及其他旧未验项继续保留，性能持续优化目标保持暂停。

下一步：以中文开放PR列明三组行为、准确base／head、验证及未验范围，核对远端无冲突与启用中的CI结果。最终链接、检查及源码对应保存在current-pr-20261114证据；用户沿用同一桌面验证入口，本轮不更新、启动或操作窗口。

计划变更：本次明确授权取代前轮不提交／推送限制，仅增加Git交付；不实际合入、强推、改保护、打包、部署、生成或实体打印。

---

# 2026-11-14 此前：高级描述词输入被自动保存打断

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，基线f57d0b8b57；mainline-advanced-input-20261114单writer，全部既有成果及29项设备文件保留，性能优化目标继续暂停。

本轮：定位650ms草稿自动保存共用命令锁，快照发布禁用文本框并丢失焦点；改为同一命令状态内区分后台保存和独占命令，后台保存仍串行但不禁用输入。保存回执按提交快照合并，保留请求期间新描述／风格／上传修改，并续存最新草稿；显式生成、换组及恢复门禁保留。

未结：中文输入法、光标／选区、停顿续写及用户主窗口验收待反馈；旧性能及其他未验项不扩大为通过。

下一步：同一桌面“Honor Forge 正式修复验证”入口已更新，用户可自行复验高级描述词与自定义风格连续输入。5项输入及255项相关回归通过（不重复累计）；Run20261114-130851-124以NoLaunch完成五步，EXE83c0b4966c3c／DLL4a6abaea496a与构建一致，原生34f75a69548a。旧候选对象按保留源码重编，55项原非本轮成果不变，旧运行19673项可恢复；未启动或操作窗口。完整证据advanced-prompt-input-20261114/validation.json。

计划变更：本轮仅修复高级输入／保存交接；不恢复算法优化，不新增生成，不提交、推送、打包或打印。

---

# 2026-11-14 此前：通用修复提速／本轮收口后暂停

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，基线f57d0b8b57；mainline-repair-performance-20261113单writer，29项设备源码／资源和全部既有成果保留。

本轮：精确assignment矩阵及直接ITS两候选分别完成20次五轮交替，全部严格成功且输出一致，但无可靠总耗时净收益，均完整留证后撤下。直接ITS36项及505消费者通过，1原环境跳过；通用16类判定、15轮格式及四原件pilot不退化。已交付程序本批两复杂原件CPU算法中位35.891／28.265秒；新候选35.833／28.288秒，差异接近波动，不启用。六份公开原GLB扩展仍为取消未完成，不冒称全量通过。

未结：完整可用20秒、真实常规P95、GUI／GPU、用户实窗及旧未验矩阵仍未完成。安全拒绝不计入修复成功，不按两份现场模型身份或专属阈值分流；不将CPU计时当作完整可用时间。

下一步：本轮已收口，按用户要求暂停目标，停止新增优化。用户可使用同一桌面“Honor Forge 正式修复验证”入口，仍为已交付a2c37eb47af6；19,673运行摘要、资源、应用EXE／DLL均一致，612项模型／历史及29项设备文件不变，本轮未更新运行树或启动窗口。构建缓存含淘汰候选，后续开发需按已恢复源码正常增量重编，不能冒用缓存作新交付；完整证据见repair-performance-20261113/paused-round-final-validation.json。

计划变更：两项候选因实测不满足净收益要求未启用；按最新明确指令暂停持续目标，不标记目标完成，不提交、推送、打包、生成、打印或操作用户窗口。

---

# 2026-11-14 此前：通用修复提速／规范化网格定向复用

续接：冻结候选、五轮交替CPU验证及同一入口NoLaunch交付已完成，完整可用20秒未达到／验收。严格按通用拓扑、不可变输入及环境资格优化，不按模型名称、路径、任务ID、摘要、精确面数或样本专属阈值分流。原完整规范化、实际float检查和独立严格终检保留。

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，基线f57d0b8b57；mainline-repair-performance-20261113单writer，虚拟打印机29项源码／资源与全部未提交成果保留。

本轮：固定CGAL6.2.1中前移原拓扑判定，兼容输入只省去确定无作用的定向；前判失败／异常回原路径。82项内核通过，506项消费者选择505通过／1原环境跳过；16类判定保持12成功／4原安全拒绝，15轮格式和四份真实原件pilot输出一致。20次交替首修均严格成功且有序身份一致，CPU中位36.872→36.172／28.607→28.279秒；第二例不触发此路径，不将波动归因于定向。10项真实CPU消费者通过，612文件不变、零新增成果。

未结：完整可用20秒、真实常规模型P95、GUI／GPU与用户主窗口验收；最大取消延迟、混合worker FP、空簇动态见证、其他平台及旧矩阵保留未验。不能用成果重开时间或后测改组补P95。

下一步：继续按通用热点及严格差分证据推进，用户可自行验证同一桌面入口，本轮未启动或操作窗口。Build20261114-042654-279通过；零占用后Run20261114-042818-914以NoLaunch完成五步，EXE83c0b4966c3c／DLL863b162d8afc与构建一致，原生a2c37eb47af6。冻结测量源码28af81a817ea，交付源码仅维护文档有变化；完整身份和限制见repair-performance-20261113/soup-orientation-validation.json。旧运行树19673项摘要及5项差异可恢复。

计划变更：补充通用定向no-op与被动列复用机会计数；未启用距离列缓存，浮点证据不足的lightness剪枝拒绝准入。不提交、推送、打包、生成或打印。

---

# 2026-11-14 此前：通用修复提速／精确Lab色度复用

续接：加固版CPU验证及同一入口NoLaunch更新完成，完整20秒目标仍未达到／验收。缓存只依赖不可变颜色及当前中心，不按模型名称、路径、任务ID、精确面数或样本专属阈值分流。准确源码、依赖、构建及NoLaunch更新结果统一见repair-performance-20261113/clustering-chroma-validation.json。

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，基线f57d0b8b57；mainline-repair-performance-20261113单writer，虚拟打印机29项源码／资源与全部未提交成果保留。

本轮：范围级OR无收益已撤下，保留通用精确色度复用与fast/finite-only拒绝。内核29项通过，消费者326选择325通过／1原环境跳过；16类判定、15轮格式、两份现场原件各5轮及额外原件各1轮均与原参考一致。10项真实CPU消费者通过、612文件不变、零新增成果。加固前默认precise分支五轮交替20次严格成功，聚类中位改善4.134%／4.667%、算法改善2.029%／1.221%；加固后默认分支源码逐字一致，当前五轮现场原件算法中位36.998／28.348秒单列，不冒用为全界面可用时间。维护文档和证据明确区分测量程序与最终程序身份。

未结：完整可用20秒、真实常规模型P95、GUI／GPU与用户主窗口验收；最大取消到达时间、混合worker FP、空簇动态见证和未构建平台保留未验。匿名目录无可直接取得的合格常规彩色原件，新目录可由用户可选提供，禁止后测改组或用成果打开时间补P95。既有几何差异和旧矩阵保留。

下一步：同一桌面入口已可由用户自行验证，本轮未启动或操作窗口；Run20261114-033702-330五步通过，EXE83c0b4966c3c／DLL24e8d7b498da与构建一致，原生76bd36355514；旧运行树19673项摘要及差异备份可恢复。后续研究通用拓扑准备与确定无作用的转换，保留实际float查询、独立严格终检、原输出及取消语义。

计划变更：本轮仅通用算法与诊断、兼容测试；不特化两份模型，不降低质量门禁；不提交、推送、打包、生成或打印。

---

# 2026-11-13 此前：虚拟打印机与中控联调

主线：VIRTUAL-PRINTER-001／task/mainline-bugfix，基线 f57d0b8b57，virtual-printer-01a1d427 单 writer；此前 CI 工作与旧验收项保留。

本轮：独立后台、Moonraker协议、中文中控、动态摄像头、异常与持久化已实现；客户端补充本机声明核验／去重。34项Python、4项网络、冻结EXE同4项网络、41项客户端及2项生产代理live／43断言通过；浏览器与匹配主窗口发现、上传／打印、监控、暂停／恢复／停止和断线重连已实测。

未结：干净Win10/11标准用户、第二台实体电脑独立安装／跨机局域网、托盘菜单实点及跨版本升级；本机覆盖升级和冻结程序测试不替代这些验收。

下一步：使用 packages/current 的0.1.0安装包／便携ZIP进行环境验收。中文路径安装、升级拦截、同版本覆盖升级、卸载留数据和便携离线启动已通过；来源／SHA／截图见 artifacts/virtual-printer/evidence/validation.json，任务转review并释放writer。

计划变更：新增用户明确授权的虚拟设备任务；不扩展此前业务修复或远端CI收尾，不提交推送。完整状态见主计划 VIRTUAL-PRINTER-001。

---

# 2026-11-13 当前：PR #71 已合入，CI 补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix；用户已直接合入 PR #71，实际集成提交为 362cfbed7499628fdb2f8318996954adeef89bf8，本地已快进同步。

本轮：承接“解决问题直接合并”授权收口两项 CI 失败。Windows runner 临时目录的 8.3 短路径导致历史恢复测试误判，改为比较规范化路径；Nightly 合并遗漏 build_script_changes，恢复官方差异查询作业并覆盖本地内部打包测试输入。11 项短路径实测先红后绿，actionlint 对构建及候选工作流通过，完整集成守卫无错误；产品业务代码和运行树未改。

未结：补修提交对应远端 CI 尚待完成；Team integration candidate 远端处于 disabled_manually，本轮保留该设置，不将缺失检查写成通过。此前真实下载、GPU／动态闪屏、退出崩溃、性能／DPI、跨平台及旧矩阵保持待验。

下一步：通过独立补修 PR 收口 CI，记录准确 base／head、实际合并 SHA 和集成检查结果。证据沿用 pr71-mainline-20261113，不重复合并已关闭的 PR #71。

计划变更：用户自行完成 PR #71 合入，当前仅修复残留测试／工作流与交付记录；不编译、更新运行树、打包、部署、生成、打印或操作用户窗口。

---

# 2026-11-13 此前：已验收版本提交与开放 PR

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix；本次拉取远端最新 codex/team/integration 为 e5a0b3ae09，较原072f52d5e8新增6条历史，最终源码树相同。

本轮：用户明确回复“已验收”，承接模型库空白列表交付；按授权以38ef1de324普通合并提交收口固定Nightly及全部修复，9e14590963同步最新团队历史，无冲突或额外源码变化。源码1187项前像、470项当前模型及网站8项保护见pr-current-20261113。已普通推送task/mainline-bugfix并创建中文[开放PR #71](https://github.com/arsenaltj/OrcaSlicer/pull/71)，说明以最新主线实际差异列明官方257提交、页面／任务、工作台／切片、模型库及默认配置等变更，未重复列主线已有入口。完整提交态集成守卫已通过，原两项祖先错误消除；精确base／head架构报告生成，5图各9项布局检查通过，文档声明通过。接受版本的业务源码／资源未改，本轮仅新增Git交付记录，未更新或启动运行树。

未结：本次用户验收不扩大为真实账号下载、GPU／动态闪屏、旧12:41退出崩溃、DPI／性能／跨平台或实体打印验收；原未验矩阵继续披露。候选CI、非作者评审及受保护主线合入分别记录。

下一步：核对PR #71最新head对应候选CI、非作者评审及未验反馈。PR保持开放；本轮不执行受保护主线合入。最终源码／比较／远端身份和检查结果见pr-current-20261113/validation.json。

计划变更：本轮明确授权取代此前“不自动提交／推送”的阶段限制，仅增加Git交付，不新增业务修改、生成、付费、打包、部署或打印。

---

# 2026-11-13 此前：模型库空白列表续修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，HEAD072f52d5e8／未提交Nightly93941dc34e；卡死与此前五项成果保留。

本轮：分类已显示但卡片和空态缺失。真实Edge复现裸requestAnimationFrame被当作FrameUpdates方法调用，抛Illegal invocation后pending永久保留；分类独立更新因而仍显示。改为Window闭包调用，投递失败恢复pending并保留脏状态。先红回归后18项网页与58项集成契约通过；独立浏览器5项通过，匿名API200返回12模型并能绘制，本地列表及返回恢复正常。Build130802及Run130910以NoLaunch完成五步校验，19793项安装文件核验，原生c49be5b4b27d，原入口已更新且未启动窗口。源码、资源、原日志和保护摘要见library-empty-20261113/validation.json。

未结：新版客户端主窗口复验、真实账号下载、GPU、动态闪屏及既有未验项继续保留；浏览器结果不能替代主窗口验收。旧12:41实例关闭后另有ACCESS_VIOLATION崩溃日志，已保护并待查，修正此前“正常退出”的判断。未提交merge两项祖先门禁仍未通过。

下一步：用户手动打开同一桌面“Honor Forge 正式修复验证”入口，复验公共模型库、我的模型及切出／返回。更新前已检查原PID29084及sidecar均退出、运行目录零占用；用户继续承接主窗口与视觉验收。

计划变更：按空白截图追加网页帧调度修复；不改布局、业务或原生非阻塞脚本发送，零生成，不提交推送、打包部署、打印或操作用户窗口。

---

# 2026-11-13 此前：模型库切页卡死补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，HEAD072f52d5e8／未提交Nightly93941dc34e；全部五项成果保留。

本轮：用户点击模型库卡死；三次现场主线程采样和wx源码定位到Show／Freeze回调中同步RunScript循环wxYield，初始化存在同类风险。两处切至既有非阻塞适配器，保留nonce／文档／账号身份及发送拒绝后的重试。先红回归后58项集成契约通过；Build124233及Run124432以NoLaunch完成五步校验，19793安装文件核验、EXE／DLL与构建一致，原生b79304774fcd。458项模型及元数据不变；同一入口已更新，未启动窗口。完整前像及现场证据library-hang-20261113/validation.json。

未结：补修版点击模型库及切出／返回仍待用户实窗复验。真实WebView／下载、GPU首帧、动态闪屏、首次算法提速及其他既有未验项继续保留，两项未提交merge祖先门禁未通过；静态无等待回归不代替实窗验收。

下一步：用户手动打开同一桌面“Honor Forge 正式修复验证”入口，优先复验模型库切页及返回。原PID43352已于12:41退出，更新前无运行树占用；后续发现同一时段崩溃日志，正常退出结论撤回，日志保留待查。用户继续承接实窗验收。

计划变更：按用户现场反馈追加模型库原生脚本等待修复，不改其他UX、账号、下载或模型业务；零生成，不提交推送、打包部署或打印。

---

# 2026-11-13 此前：生成绘制、模型库与检查交接五项补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix；HEAD072f52d5e8，固定Nightly93941dc34e仍保持未提交merge，全部原成果保留。

本轮：五项补修及取消后CPU输入归还已实现；438项定向437通过／1环境跳过，进度页最终布局补修后的117项、历史27项、模型库24项及网页16项通过（选择重合不累加）。两份当前现场成果的异步CPU交接／普通与共享顶点复用、六组历史／改色和此前两份失败模型通过；原成果不重修。最终Build120359及Run120837以NoLaunch完成，五步校验通过、19793项安装文件核验，EXE／DLL与构建一致，原生身份82a6c51e2d22；原桌面入口已更新，未启动窗口。

未结：真实WebView与账号下载、GUI安装／GPU首帧、动态闪屏及用户视觉。只读账号探针确认access已过期，未自动刷新登录。首次算法88.430／175.062秒与成果CPU恢复约8–9秒分别记录，不宣称算法已提速。旧几何、DPI／性能、非Windows及其他未验项保留；未提交merge的两项祖先门禁不能冒称通过。

下一步：用户手动打开同一桌面“Honor Forge 正式修复验证”入口，核对模型库、登录后下载、检查成果完整呈现、四图刷新及动态闪屏；主窗口继续由用户验收。旧运行树19816文件及25项元数据已逐SHA备份；基线、458项模型完整副本、网站8项与源码／产物身份见five-regressions-20261113/validation.json，完整状态见主计划。

计划变更：按已批准五项修复计划先修可靠性，再根据实测确定算法提速目标；零新增生成，不提交推送、打包部署、打印或操作用户窗口。

---

# 2026-11-13 此前：固定 Nightly 兼容合并

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix，HEAD及团队主线072f52d5e8；PR #65已合并，后续使用新PR。

本轮：固定93941dc34e8a534ce3966a5979fe1edac002cb68已合入工作树并解决35项冲突，保留产品1.0.3及137项原成果。P1职责整改后旧Beta与新Nightly四项预算按原阈值通过；独立新版依赖、v5固定提交凭证、CI来源及更新抑制已接入。兼容补修与自动回归完成；用户正常关闭旧实例后，完整备份旧运行树，Run20261113-073730-344以NoLaunch完成五步校验，同一桌面入口已更新。

未结：升级后主窗口、GPU、P95、DPI／20轮、真实账号／设备、非WindowsCI和非作者审核。完整守卫仅两项未提交merge造成的Git祖先失败，不能标记可合入。旧几何差异及未验项保留；高级拖动的用户验收属于升级前基线。

下一步：用户手动打开同一桌面“Honor Forge 正式修复验证”入口进行升级后验收，不自动启动或操作。704项格式、643项切片、1275项消费者／1环境跳过及48项生命周期通过，选择交集不累加；插件NumPy已补验，共3项符号链接场景待验。EXE／DLL与构建一致，22份翻译更新后运行原生身份58d28ecc5b06，旧版19680文件及匹配元数据已备份，20项旧安装残留按原SHA移入备份。373原资产及网站修改不变，源码／运行身份和明确未验范围见upstream-nightly-20261113/validation.json。

计划变更：按已批准计划实施；不自动提交、推送、创建PR、合入团队主线、打包部署、生成或打印。完整状态沿用主计划，证据upstream-nightly-20261113。

---

# 2026-11-12 此前：同步主线、去切片与安装默认账号配置

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #65，已快进最新集成072f52d5e8，32项冲突已解决；125项原修改及stash完整保护。

本轮：保留唯一工作台／共用3D页，融合主线高级任务观察、YOYO模型目录、队列和多回执；修复去切片的旧忙碌快照阻断，内置https://api.cutelion.top，显式配置优先、不复制凭据。最终CppTest915通过／1环境跳过；UiLifecycle46／46（重合不累加）、高级离线92、YOYO34、HTML14及六组历史／两份失败模型交接通过。Build231839与NoLaunch运行更新232047完成，五步通过，同一入口EXE／DLL与构建一致，原生0a691e6f0231。

未结：去切片实窗、实际GUI安装／GPU首帧、高级拖动P95、20轮／录像／DPI及旧验收仍待用户核对；不以CPU回放或自动测试替代。既有四预算、几何差异及网站接口缺口保留；本轮未打包安装。

下一步：原PID26680及sidecar已退出；同一桌面“Honor Forge 正式修复验证”入口已更新，交由用户手动打开验收，不自动启动或操作。373项原资产本轮无变化／无新增，前轮4项元数据差异保留；任务review／user_validation，完整身份、失败及待验范围见sync-mainline-20261112/validation.json。

计划变更：用户追加主线同步、去切片及安装默认账号配置；新增代码仍本地未提交，零生成、不推送打包部署打印。证据sync-mainline-20261112，完整状态见主计划最新MAINLINE-BUGFIX-001。

---

此前交付记录：

# 2026-11-12 当前：工作台打开与高级页移动回归补修

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #65，HEAD b7094b67f1，121项此前修改已完整快照保护。

本轮：最终预览对象交接、纯平移与恢复分离、高级页合并刷新及后台图片准备已实施，不改其他UX或生成业务。最终CppTest200953为607通过／1环境跳过；独立UiLifecycle26项344断言通过，不重复累加。两份失败模型副本CPU→GUI数据交接、六组真实历史凭证恢复通过；154项副本无变化／无新增成果。Build201513及NoLaunch运行更新201750完成，五步校验通过，EXE／DLL与构建一致，原生身份9c6a4b698c7a。373项原件SHA不变，同一桌面入口已更新，未自动启动或操作窗口。

未结：两份副本实际GUI安装／GPU上传／有效首帧与揭示、高级页拖动耗时归因／P95／录像、20轮和其他实窗由用户验收；不能用数据交接和离屏测试代替。原四项预算、几何差异、网站接口及旧未验项保留。

下一步：用户手动打开原桌面“Honor Forge 正式修复验证”入口，核对工作台打开及高级页拖动；任务保持review／user_validation。125项修改保留本地，完整源／产物及明确未验范围见workbench-drag-regression-20261112/validation.json。

计划变更：作为页面架构迁移的回归补修；生成预算零，不提交、推送、打包、部署或打印。

---

此前架构迁移交付记录：

# 2026-11-12 当前：页面生命周期、后台任务与刷新架构实施

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #65，HEAD b7094b67f1；50项原未提交成果保留。

本轮：P0基线、P1/P2生命周期／挂载／统一刷新及P3/P4后台准备已接消费者，P5源码／文档收口。工作台及共用3D页唯一，严格凭证与原子事务保留。最终CppTest173759为1091通过／1环境跳过／零失败；UiLifecycle24项311断言、HTML14项及六组真实历史副本通过，副本无修改或新增成果。用户正常关闭后Run175034以NoLaunch完成五步校验，同一桌面入口已更新，EXE／DLL与构建一致，原生身份312cc3d969af。map、README、文档及diff检查通过，门禁仍仅原四项预算；旧失败完整保留。

未结：新版实窗、退出矩阵、资源稳定及实机P95／逐帧／DPI；原生配色最终几何校验和非Windows保守回退的耗时单列待验，P0–P5整体验收未完成。既有四项架构预算、几何差异、网站未部署接口及旧未验项保留。

下一步：用户手动启动同一桌面入口并验收，不自动操作窗口；任务保持review／user_validation。372项保护资产无模型二进制变化、3项元数据差异保留。源码／产物／回归及明确未验项见ui-lifecycle-refresh-20261112/validation.json。

计划变更：实施已批准架构计划；不改UX，不新增生成，不自动提交、推送、打包、部署或启动用户窗口。基线、失败与复验保留于ui-lifecycle-refresh-20261112。

---

此前即时交付记录：

# 2026-11-12 当前：高级3D受理跳转与中文进度实施

主线：MAINLINE-BUGFIX-001／task/mainline-bugfix／PR #65，从 b7094b67f1 开始，原工作台行为基线 221d078972。原功能提交和网站独立修改保留。

本轮：高级3D受理跳转、中文进度及此前拉手修复已实现，保留40项原未提交成果。受理Job先验证并登记Session，再通知唯一Shell进入同一个3D进度／结果页；缓存不阻塞，高级3D同组核对保留草稿及选择，过期通知不抢页。工作台和进度／结果页都只允许一个，未改其他UX布局。最终297／297回归与Run20261112-104931-427五步通过，同一入口已更新，44项代码／测试及EXE／DLL身份一致。

未结：用户视觉、窄窗横向滚动、原生DPI／跨屏及部分异常实窗矩阵仍待验。首次过滤错误零测试、既有四项架构预算、几何差异、网站未部署接口和旧录像矩阵继续保留，不放宽门禁。自动测试、真实主窗口与用户视觉结论分开记录。

下一步：用户手动启动PID41304后，已有高级套图／模型进入工作台并恢复检查通过；用户随后明确自行验证，已停止自动窗口操作并保留实例。首次受理进入共用结果页、该页中文、20轮模式切换及拉手矩阵仍待实窗验收，不能用历史直达工作台或自动测试代替。本轮新增生成预算为零。160项原模型图片在GUI前摘要不变，源码／产物及4组GUI证据在 advanced-model-route-20261112，原拉手及贯通证据保留。

计划变更：追加唯一3D进度／结果页及中文提示硬性约束，当前源码／构建交付完成，实窗由用户承接。拉手成果保留，不提交、推送、合入、打包、部署、生成或打印，保护模型、成果与其他分支。

---

此前交付记录：


主线：MAINLINE-BUGFIX-001／codex-mainline-bugfix-20261109／task/mainline-bugfix，远端集成仍为40680c85f71ef5bdb0fc577b2765dc9d30dad56a，原PR #63已合入。当前55文件功能提交21b0644445已推送，中文[PR #65](https://github.com/arsenaltj/OrcaSlicer/pull/65)已开放草稿；两仓库原快照、stash与网站8项改动保留。

本轮：已提交本地HTML模型库／我的模型／详情、共享账号、下载与本地资产接入，以及固定视口背景、本人作品完整分页和日志导出。业务代码未变，本轮只补状态记录。PR正文分别说明相对主线的实际改动与已确认但尚未修复的工作台问题，创建时head／base和正文回读一致，文档声明通过。

未结：高级独立工作台造成导入直达打印准备、AI创作Tab仍显示工作台及双页面挂载，原因已静态核实、尚未修复。完整暂存检查新增发现viewer.bundle.js第三方着色器字符串21处空白格式问题，保留原资源并列入PR，不宣称diff检查通过。主窗口／用户视觉、真实账号作品／授权下载、原生DPI及旧录像矩阵待验；网站新增活动／文件SHA接口未部署，既有四项预算和几何差异保留。

下一步：核对追加交付记录后的PR最终head与远端检查；原生构建、初轮573／578及补修24／24、Python83／83、JS12／12与Run五步证据沿用mainline-library-log-20261111，提交前确认源码一致。后续获实施指令后，将两种独立创作会话交付到合入前的唯一工作台，先拆开生成恢复与资产加载，再统一Shell路由和原切片导入，回归两种生成及凭证。实际提交／PR回读见remote-pr-20261111，分析见workbench-routing-analysis-20261111。

计划变更：本轮新授权仅增加当前代码远端提交及开放PR；用户要求单一工作台的设计已取代旧双宿主取舍，实施另行承接。保护模型、历史、账号、用户进程和其他分支；不合入、重构、启动窗口、打包、部署、付费生成或打印。
# 2026-11-27 当前 · 1.0.2 原生来源按最新远端集成

**主线**　`V102-NATIVE-PR-INTEGRATION-20261127`，[本轮范围与返回点](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#v102-native-pr-integration-20261127)。

**本轮**　在远端 `7c7298edc8` 独立工作树合入 SDK `0a86364f`、工具 `7b03dbf3` 和虚拟打印机 `819e4e60` 最终净差；工具旧分支不覆盖新版共享源码。Python/架构/文档检查另行记录。

**未结**　该合流版本未新构建 SDK/APK、未重新运行真机矩阵；独立 review、第三 QA 和远端正式 PR 待协调者推进。GLB/AI held、16KiB 动态资格、实体打印与其他未完成路线保持未结。

**下一步**　冻结单一可审查提交，交不同 review 与 QA，之后由协调者推送特性分支和正式 PR。无服务、设备或原生构建安排。

**计划变更**　用户授权本任务关联本地修改按最新远端提交 PR；三来源固定，原源码、制品与失败记录不回写、不冒充新合流验收。下方各桌面专项继续保留原返回点。

# 2026-11-27 CI shared color guardrail fix1

**主线**　`V102-NATIVE-PR-INTEGRATION-20261127` / `NATIVE-PR-SHARED-GUARD-PATH-01`，PR90 / run46022779649 / job140586381831 原1355项中1失败保留。

**本轮**　只适配测试的GUI转发入口与canonical共享实现联动，保留原physical-channel/兼容性断言；新增缺失/空实现及错误转发负例，完整guardrails59项通过。生产算法/SDK原件未改。

**未结**　fix1独立review/第三QA及更新后的CI待执行，不以本地59项替代全1355或新源码动态资格。

**下一步**　冻结本地测试修复提交并释放writer，交独立复检后由Root普通push更新PR90；不运行Windows/native/服务/设备。

**计划变更**　原CI首失败作为initial0保留，当前fix1尚待独立验证；不删断言、不恢复held流程。

## Historical tablet validation (not latest SDK approval)


### 参数设备UID门禁修复1（2026-11-16，待独立检视）

PROJ-PARAM-ANDROID-UID-01 initial0/repair1：严格ASCII LF/CRLF解析；target/test独立唯一且不同UID，各自--uid仅精确一包。每case在Loader/SDK之前写固定run/suite/ordinal/nonce/UID/PID/startTicks ready，外部在instrument client活态读取同PID的stat/status四UID，再写固定nonce释放；summary回连同一episode，不能用退出后的陈旧PID证明。

DEC-P11-H1预算80普通/96总：A62+11=73/B78+11=89；990=900+90与case45原起点不变，ready8/proc3/release2、Java等候15，无额外探测/重试。未知join保占用；客户端退出不单独证明native停。新Java必须新target/test包及审计/冻结；旧候选/问题初次失败和原历史保留。当前仅离线开发，无ADB/SDK执行或主App摄入，实际运行仍须独立review/QA和root fresh grant。

## 2026-12-12 平板专业任务接续

当前基线为57ee8082；上游Windows恢复绘制、AI配色和外部3MF记录完整保留。PROJ-LATEST-R01 repair1及历史本地差异延续；本轮重新验证与冻结，未生成SDK或完成M1/M3验收。
