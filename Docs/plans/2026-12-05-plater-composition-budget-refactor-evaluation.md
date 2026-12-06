# Plater 组合入口差异预算整改可行性评估（2026-12-05）

状态：方案评估，待实施授权。承接 `FILE-ASSOC-01` 的完整安装包准入阻塞。用户要求将 `Plater.cpp` 和 `Plater.hpp` 的相关修改抽取至现有或新增模块，使差异预算合规，保障既有功能正常。

## 1. 实际差异与可行性

基线为集成检查固定的 Orca 官方提交 `93941dc34e8a534ce3966a5979fe1edac002cb68`，当前 `codex/team/integration` 为 `b8b34447e8d4f0fa8b7433887c5204d4c5f62aeb`。两文件对 HEAD 无工作区差异。

| 文件 | 当前新增/删除/净新增 | 允许新增/净新增 | 模拟抽取后 | 新增余量 |
| --- | --- | --- | --- | --- |
| `Plater.cpp` | +632/-3396/-2764 | 300/280 | +254/-5262/-5008 | 46 |
| `Plater.hpp` | +60/-8/+52 | 55/50 | +48/-8/+40 | 7 |

已有 `PlaterFileImport.ipp`、`PlaterNativeWorkspace.ipp`、`PlaterTextureImport.ipp`、`PlaterUndoRedo.ipp` 等同一编译单元的模块拆分。原大段函数迁移后，Git 默认差异匹配也会把一些相邻原有代码识别为新增。例如当前约 8943 行导入实现已经在 `PlaterFileImport.ipp`，差异仍将后续导出路径函数的大量行归入移除的原导入函数附近。使用 histogram 算法只作诊断时 `Plater.cpp` 为 +409/-3173，正式检查仍使用当前默认算法及固定预算。

使用临时副本和同一默认 Git 差异算法复现现有 +632 和 +60，再模拟按完整功能组抽取，得到表中候选结果。模拟涉及 cpp 2252 行完整定义/私有声明，hpp 13 行声明，包括已修改的函数及其必要的同一职责原有实现。各区段不重叠，cpp 区段内部预处理分支闭合。候选具备预算可行性，尚未编译。具体源行范围和 SHA-256 见 [模拟证据](../../.tmp/dev/evidence/plater-budget-assessment-20261205/sizing.json)。

## 2. 模块方案

保持 Plater/Model/PartPlateList/PresetBundle 持有原生工程、盘归属、参数与撤销真值，后台切片进程管理切片任务，现有 AI host 管会话协调，打印传输对话框及相关服务管理当前传输生命周期。GUI 组合入口依赖下面的模块，原生后端保持依赖方向。优先延用同一编译单元的 `.ipp` 组织方式，保留 `Plater::priv` 的私有访问、类型定义、成员顺序、初始化、事件和回调。该阶段提供职责清晰的源码组织，后续独立编译或 Ports 重构可另行评估。

| 模块 | 候选落点（相对 `src/slic3r/GUI/`） | 现有代码的主要职责 |
| --- | --- | --- |
| Plater 私有状态与内部接缝 | `PlaterPrivate.ipp` | `struct Plater::priv` 完整定义 7132–7799，包括私有成员、函数声明及 inline 方法。在原处 include，保持生命周期、布局及访问级别。 |
| 工程生命周期及项目导出 | `PlaterProjectLifecycle.ipp`、`PlaterProjectExport.ipp` | `new_project`、`load_project`、`save_project`、`export_3mf`。保留加载确认、备份恢复、异常、颜色等待、导出预设等逻辑，生命周期和导出分开。 |
| 桌面文件打开 | `PlaterDesktopFileOpen.ipp` | `load_files` 公共重载、拖放、3MF 类型判定、批量文件打开及 `add_file`；继续交由 `PlaterFileImport.ipp` 做解析、事务发布、模型加入。包含位于 ProjectDropDialog 定义后的入口区，以保有既有依赖。 |
| 切片生命周期 | `PlaterSliceCompletion.ipp`、`PlaterSliceActions.ipp` | `on_process_completed`、`on_action_slice_all`、`reslice`。分别承接完成事件和显式切片动作，保持 `PlaterNativeWorkspace.ipp` 负责现有调度与后台过程。 |
| 打印机传输 GUI 适配 | `PlaterPrinterTransfer.ipp` | 选择机器、打印前数据刷新、打印传输发起及关闭、完成通知、传输 façade。复用原 `PrinterTransferPresentationContext` 和对话框。 |
| 3MF 待映射颜色及耗材映射操作 | `PlaterFilamentMapping.ipp` | `has_pending_external_3mf_colors`、`resolve_external_3mf_colors`、`open_filament_map_setting_dialog`；保留颜色/plate 配置所有者，复用现有 `PlaterFileImport.ipp` 的解析和提交逻辑。 |

公共头文件使用已存在的 `AI/SidebarWorkflowDeclarations.ipp` 容纳同一 Sidebar 的 AI 工作流接口，并新增 `PlaterFeatureHostDeclarations.ipp` 容纳 `PlaterAIFeatureHosts.ipp` 当前实现对应的 host 入口。保持公共 API 签名、访问性及默认参数。CMake 沿用 Plater.cpp 的现有编译入口，按仓库惯例更新模块导航和架构 review-map 路径/针脚。

## 3. 风险及实施顺序

- 同一编译单元抽取可保持现有 include、命名空间及静态 helper 可见性。聚合分散函数时逐项核对使用位置、匿名命名空间、前置声明与静态初始化，先保留原定义位置需要的 include，再在同职责内聚合。以源码逐函数内容/签名核对、Windows Release 构建确认实际有效。`__LINE__` 日志定位可能变化。
- 工程、切片完成与打印传输涉及高价值共享状态。提交/撤销、前后台回调、错误/取消、关闭过程与生命周期是不变式。每批抽取后按范围做编译和定向测试；发现行为差异及时明确原因和恢复点。
- 第一批抽取 PImpl 和公共 host 声明，第二批工程生命周期、导入与 3MF 颜色映射，第三批切片完成/动作及打印传输。每批在实际源树使用正式 `scripts/verify_ai_integration.py --json` 测量预算，在最终版本同步 `Docs/architecture/review-map.json`、`Docs/architecture/PLATFORM_ARCHITECTURE.md` 及现有维护文档，并运行 `scripts/architecture_review.py --readme update`。检查采用原固定基线、预算及算法。
- 不扩大 `Plater` 状态或跨模块代理持有权。尽量原样搬移完整函数体，先核对确有需要的 include/helper 依赖；如需新增业务规则或改变 API、事务、线程、持久化行为，按专项明确范围。

## 4. 验收用例与通过条件

| 范围 | 关键测试 |
| --- | --- |
| 编译与架构 | Windows Release 增量编译、源码体内容/签名复核、原整仓检查零错误，`Plater.cpp` 新增 ≤300 且净新增 ≤280，`Plater.hpp` 新增 ≤55 且净新增 ≤50。 |
| 文件与工程 | 原先已验 3MF 兼容（保存/恢复、外部工程、未知格式确认/取消、坏包保留工程、导入/追加及撤销）、OBJ/GLB/STL 导入、ZIP/拖放/命令行、单盘和 3MF 多盘。 |
| 颜色与预设 | 多色模型待颜色映射、材料槽映射与确认/取消、耗材预设切换、跨盘及项目保存重开。复用 `test_3mf.cpp`、`test_geometry_import.cpp`、`test_model_color_import.cpp` 与项目配置/事务相关测试。 |
| 切片与预览 | 三盘默认专注模式，逐盘与整盘切片入口和结果归属，原生/智能正式切片、自动试切、快速切盘、取消/错误/重新切片、非空盘缩略图、原有擦拭塔/越界检查行为。复验 [WorkbenchPlate]、智能切片和 3MF 定向用例。 |
| 打印传输与关闭 | 切片后到去打印、导出 G-code、现有设备选择/耗材映射、取消弹窗、发送结束、异常及应用关闭。匹配当前可用的本地验证环境，单独记录真实设备结果。 |
| 文件关联恢复 | 包装层原 8 项专项回归；正式包准入恢复后构建安装 EXE，安装到隔离 Windows 环境，以已复制的中文空格路径 OBJ、GLB、STL、三盘 3MF 完成右键打开验收并核对 EXE 和模型结果。 |

真实窗口使用独立配置和原始模型副本。分层记录实际新候选的构建、测试、实窗和安装包身份。预算通过是打包前置条件，产品行为验收需另有对应证据。

## 5. 本轮结论

现有结构能够承接整改。可行候选预算模拟为 cpp +254、hpp +48，分别保留 46 和 7 行新增余量。该候选采取同一编译单元的完整职责抽取，预计业务规则风险较低，构建和运行证据仍待实施后取得。完成评审后，先整改并核对行为，再回到 `FILE-ASSOC-01` 的安装包与四格式右键验收。
