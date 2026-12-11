# 模块业务与 UX 检查

先按当前候选的 diff 和依赖识别模块，再查 `Docs/AI_ENGINEERING.md`、`Docs/architecture/review-map.json` 的 `landscape.capabilities`、涉及目录规则及现行领域契约。下面是业务检查维度，不复制状态或源码映射。六个稳定模块 ID 用于审查结果；不受影响须给原因，不能直接省略。

| 模块 ID／业务 | 对照原有行为检查 | 定位入口与已有验证线索 |
| --- | --- | --- |
| `library` 模型库 | 登录／退出及账号隔离，浏览筛选与分页，下载版本和摘要、原子登记及失败重试，上传草稿／文件／发布回执，历史删除与原件保留；载入／导出须显式，OBJ／GLB 与原生格式分别走正确入口 | `assets_ui`、`library_app`、`account_ui`；工程导航中的 LibraryWorkspaceService、LibraryPublishSession、Repository／Loader；PlatformLibrary、ModelLibrary、ModelHistoryOpen 及网页回归 |
| `smart_creation` AI 创作智能模式 | 输入词／图片和草稿归属，润色成功回填及恢复原文，输入变化、取消或晚到结果不得误覆盖；确认才创建任务，失败保留可恢复输入；历史恢复、页内预览、工作台交接和导航不被后台刷新抢占 | `creation_ui`、`model_jobs`；SmartCreation Panel、AITextFeatureHost 及现行智能创作契约／测试 |
| `advanced_creation` AI 创作高级模式（专家模式） | 独立草稿、设计图／多视图／模型 Job 身份及阶段；文本操作对照当前批准的公共体验，检查草稿持久化、过期保护、失败／取消／恢复；历史及预览绑定正确来源，显式进入工作台 | `creation_ui`、`model_jobs`；AdvancedCreationSession、AdvancedCreationWorkspace、AdvancedModelTask；AdvancedCreation 相关定向用例 |
| `workbench` 工作台 | 原件、候选与正式成果分离；修复／配色／接受／放弃、保存失败及重试、撤销／重做和历史恢复；预览首帧及模型／布局／DPI代次，离页及销毁回调；导入沿工程事务并保留来源与颜色 | `beauty_ui`、页面生命周期相关能力；BeautyWorkbenchSession、ModelPreview、OrcaWorkspaceAdapter；Beauty、PostGeneration、ModelPreview、UiLifecycle 相关用例 |
| `slicing` 切片 | AI 建议显式应用、可比较／撤销；导入不隐式切片或更改预设；工程／配置／盘及版本身份、取消和过期结果，3MF／耗材／颜色契约与 G-code 兼容；AI 关闭／离线仍保留普通 Orca 流程 | `smart_slicing`、`native_slice`；SmartSlicingCoordinator、Plater、Print／PrintConfig／GCode 及相关原生测试 |
| `printing` 打印 | 上传与启动打印不同操作；目标设备／任务身份、盘与 G-code 来源、当前耗材快照、连接错误／取消／重试、状态反馈；不猜测料槽映射，不把源码推断或桌面构建当作实机通过 | `printer_ui` 及设备／打印能力；SendToPrinter、SelectMachine、SendJob／PrintJob；PrinterTransferFilaments、设备适配回归及匹配版本真机记录 |

对受影响模块至少写“原行为／不变量—本次变化—潜在回归—已核对证据—证据缺口”。横向核查输入保留和回填、确认与取消、按钮／忙碌状态、导航／历史、错误提示、焦点、布局／缩放／混合 DPI、窗口生命周期。只展开本次影响的维度，保留已批准的模式差异。

共享文本变更分别查两种创作模式；共享资产／历史查模型库、两种创作和工作台；预览／页面生命周期查所有实际消费者；切片结果／设备接口查切片与打印交接。不能只检查修改文件，也不能仅凭关联名单认定下游存在缺陷。

## 团队增加规则

模块负责人在本文件对应模块补充规则，具体业务契约继续维护于原文档并在此引用。每条增加稳定规则编号（例如 `ADV-001`）、适用模块、触发条件、不变量、例外及验证入口；规则按仓库 PR 共享，合入并同步后生效，不依赖个人机器全局 skill。规则变动纳入报告的规则摘要，旧候选需重新审查；不得把个人偏好自动升级为阻塞标准。
