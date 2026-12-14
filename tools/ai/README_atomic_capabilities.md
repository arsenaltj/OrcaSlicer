# 原子能力与界面组合

这次以 PR24 的集成版本为基线，将模型生成后端实现从 `orca_ai_sidecar.py` 拆到独立文件。既有 HTTP 接口实际调用新应用层；旧函数名保留兼容转发。这里的“独立”指模块可通过显式输入和端口调用、测试，不依赖 HTTP Handler 或旧面板，不代表每个能力都需要独立进程。

## 实际边界

| 能力 | 实现入口 | 输入 → 输出 | 当前状态 |
|---|---|---|---|
| 类型、结构与打印规则 | `image_preprocessing_policy.py` | 描述/风格/打印参数 → 策略 | 独立函数 |
| 人像及各类别提示词 | `image_preprocessing_prompts.py`、`openai_preprocessor.py::build_geometry_reference_prompt_layers` | 策略 → 精确规则层 | 独立调优；详见 [前处理说明](README_image_preprocessing.md) |
| 图像/文字设计生成 | `design_workflow.py::DesignWorkflow` | Job/输入 → 等待确认的设计 | 独立应用能力；图像服务通过端口注入 |
| 高级多视角设计 | `advanced_multiview_application.py`、`advanced_multiview_design_workflow.py`、`advanced_multiview_image_gateway.py` | 1～4具名上传生成对应方向；纯文字保持四图；每目标一次生图 | 复用原核心提示和参数；删除／替换原图清空对应current、保留不可变版本；中间草稿可保存，生成另行验证。operation冻结供应商、模型和实际目标，下载恢复不重复提交；智能仍沿原Job流程 |
| 高级所选图建模 | `advanced_multiview_models.py`、`advanced_multiview_model_workflow.py` | 主图必选的1～4个冻结设计版本 → 一个Job-v2 | 仅主图使用Tripo／YOYOClaw单图能力，2～4张使用具名多图；只上传所选图。嵌套快照v2兼容严格四图v1；每次有效操作新plan／job，当前操作内幂等，禁止隐式补图或降级 |
| 3D 生成/保留几何贴图 | `model_generation_workflow.py::ModelGenerationWorkflow` | 确认的 Job/授权 → 3D Job | 独立应用能力；供应商/下载/执行通过端口注入 |
| 请求与选项校验 | `model_request.py` | 字段/图片 → 合法值或 RequestError | 无 HTTP、队列或生成调用 |
| 已有模型/参考质量 | `model_quality_workflow.py::ModelQualityWorkflow`、`nonportrait_reference.py` | 已注册模型/参考 → 报告 | 独立检查；可选付费视觉复核单独注入 |
| 下载/转换/产物准备 | `model_artifact_workflow.py::ModelArtifactWorkflow` | 任务/文件 → 归一化产物 | 独立编排；供应商和历史记录通过端口注入 |
| 模型安全读写与格式校验 | `model_obj_io.py`、`glb_artifact.py` | 显式文件 → 模型/校验结果 | 独立本地能力 |
| 色彩距离/贴图烘焙/区域整理 | `model_color_space.py`、`model_texture_baking.py`、`model_color_regions.py` | 文件/色板 → 顶点色/整理报告 | 算法与文件处理独立；写入只针对调用方给定文件 |
| 局部网格修复 | `model_mesh_repair.py` | OBJ/报告路径 → 修复结果 | 独立；不自动创建 3D 或修复历史模型 |
| 旧人像几何、材质与多视图 | `portrait_geometry_reference.py`、`portrait_model_materials.py`、`portrait_multiview_workflow.py` | 显式参考/文件/Job → 参考/产物 | 从主入口移出；旧历史和显式开关保留 |
| 任务 DTO、创建、取消与状态 | `model_contracts.py`、`model_job_lifecycle.py` | 请求/目录/任务 → Job/状态 | 智能／高级停止后和重启后不恢复生成；已完成资产保留，当前操作内查询不新建 |
| 历史落盘与相对路径 | `model_job_repository.py` | Job ↔ 有界 job.json | 独立；存储回调可替换 |
| 用户命令与确认 | `model_job_application.py::ModelJobApplication` | 命令/字段/Job ID → ApplicationResult | HTTP 和新界面共用的应用入口 |
| 配置建议 | `config_proposal.py` | 允许项/建议 JSON → 受约束提案 | 提示词与白名单验证独立；调用服务仍由 host 组装 |
| 原生模型导入 | `AI/Contracts/IModelArtifactConsumer.hpp`、`GUI/AI/Orca/OrcaWorkspaceAdapter.*` | ModelImportRequest → ModelImportResult | 既有中立接口；实际应用仍需原生工作区/线程/撤销事务 |
| 尺寸与底座 | `GUI/AI/Orca/OrcaModelPreparation.*` | source/options → proposal；source/proposal → apply | 既有计算与应用两步；提案不改变原件，应用需原生快照 |
| 智能切片 | `AI/SmartSlicing/Application`、`Domain`、`Ports` | 工作区快照 → 风险/候选/比较/应用 | 既有独立 CMake 核心；GUI 通过工作区和试切片接口连接 |
| 美颜工作台 | `GUI/AI/Model`、`BeautyWorkbenchSession.hpp` | 原模型/色板/操作 → 配色和编辑状态 | 算法、候选及撤销会话已独立；复杂美颜布局继续作为兼容视图 |
| 资源图库与重设计外壳 | `ModelLibraryApplication`、`ModelWorkspaceFeatureHost`、`GUI/Redesign` | 用户动作/状态 → 视图 | 图库与配色有独立组合入口；现有生成外壳通过适配器接入 |

## 依赖方向

```mermaid
flowchart TD
    UI[现有界面 / 后续极简界面] --> Transport[本地认证 HTTP / 原生接口适配]
    Transport --> Application[ModelJobApplication 用户命令]
    Application --> Design[DesignWorkflow]
    Application --> Generation[ModelGenerationWorkflow]
    Application --> History[ModelJobLifecycle]
    Application --> Quality[ModelQualityWorkflow]
    Design --> Image[图像服务端口 + 提示词规则]
    Generation --> Provider[供应商端口]
    Generation --> Artifact[ModelArtifactWorkflow]
    Artifact --> Local[格式 / 颜色 / 修复本地能力]
    History --> Repository[Job 存储端口]
    UI --> Native[导入 / 准备 / 智能切片原生接口]
```

应用能力通过各自 `*Ports` 数据类声明依赖。`orca_ai_sidecar.py` 负责组装存储、任务注册表、锁、提供商和执行器，并负责认证、进程寿命和 HTTP。原子模块不导入它，不复制 host 的全局命名空间。工作流之间通过端口组合，本地算法使用显式参数，算法的阈值和旧历史兼容行为保持。

## 极简界面如何组合

高级多视角使用独立 `AdvancedCreationSession`／`AdvancedCreationFeatureHost`／`AdvancedCreationWorkspace`。侧车由 `advanced_multiview_runtime.py` 组装应用、仓库及供应商端口，认证入口是 `/v1/orcaslicer/advanced-multiview`，不经旧单图创建设计接口：

- `GET /capabilities` 查询具名多参考、当前图编辑及`model_providers.*.supported_image_counts`；旧`named_four_view_model`保留四图语义，不推定其它张数。
- <a id="yoyoclaw-desktop-auth"></a> Windows Sidecar 在后台解析设备身份。优先使用显式 `YOYOCLAW_SERIAL_NUMBER`。自动路径读取当前 Windows 用户的 `%LOCALAPPDATA%/HonorForgeStudio/YOYOClaw/device-identity.json`。首次使用有效整机 SN，硬件查询失败则生成 16 位大写字母与数字的随机 SN。首次结果经进程锁与原子写入后才使用，后续启动复用已保存值。记录损坏或存储不可用会报设备配置错误，可用显式 SN 恢复服务。原登录请求的 `sn_ciphertext` 继续携带加密后的 SN。
- 文本、智能切片、图片和 3D 在 Sidecar 内按服务及有效身份共享 Token。共享刷新失败时清空该身份的两种令牌，下一批业务请求合并一次登录，已受理的 3D 任务沿用供应商任务 ID。健康检查可在准备设备身份时返回。`yoyoclaw.device_identity.unavailable` 和 `yoyoclaw.authentication.succeeded` 提供脱敏诊断。
- YOYOClaw图像目录来自实时白名单。桌面仅在选择YOYOClaw时显示模型下拉框，保存完整canonical ID而只在界面移除`-PC-YOYO`；新草稿仅在精确`image-model-library/Qwen-Image-3.0-PC-YOYO`存在时默认选择它，不回落到其它模型。目录未配置、空或失败时不回落GPT并禁止2D生成。
- `POST /groups` 接受JSON纯文字或multipart具名 `front_image/left_image/back_image/right_image`；`front_image`是兼容字段名，语义为必填主参考相机0°，其它字段分别指主体左侧／背面／主体右侧，各槽一张，受原20MiB及解码校验约束。
- `POST /groups/<id>/plans` 准备2D范围及最大调用数；显式确认后用 `/operations` 执行。首次图片输入仅取已上传方向，纯文字取正左后右；操作冻结`design_targets`、主参考0°及各相机方向和当前图／只读上下文。每个目标最多一次图像创建调用；失败后只有显式新操作才产生新调用。
- 每次新生成计划使用当前选择的完整供应商和模型ID，同组单张／多张／全部重生均可换模型；已发出的请求内容不变。统一入口按目标分别编辑可见旧图或补生成缺图，必要主视角依赖列入确认范围和最大次数；新UI显式发送`design_request.version=1`及`scope=all_inputs`／`single_view`，全范围不消费旧2D选择；局部目标严格唯一、不并pending或补主图依赖。明确失败可新建意图，ambiguous／result_pending／result_saved先恢复原请求，不自动重发。YOYOClaw的Doubao、Hy、Qwen继续按各自官方请求携带0～3张有序参考，尺寸最大边1024；GPT全部参数不变，编辑保持`size=auto`、`input_fidelity=high`。
- 高级2D复用单图几何提示词分层和文字提示词，保留主体隔离、原场景背景替换为统一不透明纯色棚拍背景、无纹理／渐变／阴影／光晕、完整轮廓与四周留白、几何、身份、风格、光照、支撑、裁切和单主体规则；`background=opaque`是原传输契约，不代表保留来源背景，也不输出透明alpha。
- 首次有对应方向上传图时只用该图生成对应设计，保持其形状、姿势、相机、构图和裁切。缺少对应方向时最多使用主参考上传图与已生成主设计图。相机约定 `advanced-relative-camera-v4` 给每个生成方向单独指定机位。主图正对主体时，左侧逆时针90°、右侧顺时针90°，前端分别朝画面左右。正面和后视图按各自的画面投影解释主体左右。各图保留同一侧的非对称部件，按目标视角的可见性表现。衍生图的相机指令来自该次槽位，原描述中的起始机位用于主图。纯文字四视角使用一次主图、三次补图，原任务和原输入重试读取各自已冻结的约定。局部编辑以当前目标设计图为第一参考，对应上传图仅作第二参考。
- 高级2D不执行自动视觉复核、best-of、质量纠偏或第二次生图。完整校验保存的新结果才按目标发布；失败保留未失效旧图／空槽并显示“生成失败”；左栏全范围仍原确认，失败方向或可编辑图从两种2D预览左下星芒直接提交严格单图，无第二次确认。局部文字可空、独立2000 UTF-8字节且冲突时优先，不回写全局；受理和孤立回执恢复均保留原全局提交基线。卡片不再提供恢复／重试控件。下载恢复只复用已取得响应，不创建新图；已保存结果的恢复复用正常发布事务，仅清除成功目标的pending及原图变更标记，保留其它方向和全局提交基线。
- YOYOClaw响应先保存受限响应信封再下载，下载失败恢复时不重复购买生成。失败记录和脱敏日志保存HTTP状态、供应商错误码、限长message、requestId、operation／attempt／view／provider／model、耗时及retryable／ambiguous；不保存Token、Prompt、Data URL或原始响应体。
- `PUT /groups/<id>/draft` 保存正文／参数并返回完整运行快照；`GET /groups/<id>` 暴露可选`execution_state`（queued／running等），保留全局串行，排队显示等待原因。单个桌面资产失败不吞掉整组终态：Session保留已验证可见版本，计划`base_versions`固定该基图，`publication_bases`固定服务端current进行发布比较，3D仍拒绝未展示的错图。
- “新建创作”立即重置本地工作区／epoch，不等待草稿、轮询或配置；历史／原件／文件／日志保留。桌面回执保存为`advanced-cache/pending-submissions/<operation-id>.json`并兼容读取旧`pending-submission.json`，仅核对／归档对应操作。停止意图可先于受理写入`stopped-submissions/<operation-id>.json`，后到POST不得发旧任务后续请求；旧回调不修改新会话或释放其忙碌。已提交请求可仍计费，其晚到候选只归旧组。保留内部旧retry/recover合同，但统一新生成入口不沿旧模型重试或复用候选。
- `/model-plans` 的 `advanced-multiview-model-plan-v3` 请求接收 `selected_views`、`visible_versions`（方向、版本 ID 和 SHA-256）及 3D 选项。主图必选，共 1～4 张，2D 草稿只用于下次出图。`/model-jobs` 核对计划指纹、所选图和任务状态，复制确认过的图片到 Job-v2。已结束、未选中的辅助图待恢复时可以生成 3D，恢复与生成仍按同组互斥。旧请求沿 v2 兼容入口，`approved-multiview-input-v2` 与旧的四图 v1 都可读取。当前操作未决时沿原`reconcile/stop`保护；旧单图路由拒绝重生高级来源Job，即使该高级快照只含一张。
- `/groups/<id>/inputs`允许保存缺主图／空草稿；删除或替换原图原子清空对应current，`replaced_views`具名JSON数组可明确同内容重选。点击／拖入及持久侧均要求先主图；缺主图中间态仅允许辅助原样保留／删除或补主图，禁止辅助新增／替换。历史文件保留，失败不回填。桌面即时失效、本地`advanced-cache/drafts/<group-id>.json`检查点及保存捕获修订共同防止刷新、重开和旧回调恢复失效图。
- Session维护全局草稿、3D偏好和临时候选，3D默认全选首次可用方向、主图必选；同方向更新不重置。2D不再业务选图；首次建模前复用3D现有卡片，已有内容后从“重新生成”同一确认窗的方案A候选改选，取消不保存，最终确认才持久化偏好并提交精确匹配的计划。候选入口检查公共资格，不以单图能力拦截仅支持四图的模型，最终候选仍检查明确张数能力。普通Tab往返不复制选择。首次和新建后的受理目标全部成功可用后引导一次，主动从3D返回即关闭本创作引导，跳转不提交模型。

组文件位于用户模型目录 `advanced-multiview/<group-id>`；原件、设计版本与操作收据分别持久化。桌面3D选择由Session持有，2D四格／单图模式及预览方向仅在Workspace内存，不进入LocalDraft或Job；同创作切Tab／更新保留，新建／另开组／重启回四格，空白到首次group仍同一创作。3D只消费主图必选的当前合法所选设计图。保留 Job-v1 读取及旧已完成资产，不再构造高级旧单图专用宿主。两种模式共享Shell内的一套等待／结果／编辑工作台，创作Session仍各自独立。高级只通过 AdvancedModelTaskMonitor 观察明确 Job 并复用 ModelArtifactAcquisition；显式产物打开和3D历史通过 WorkbenchOpenRequest 交接，编辑模型由唯一工作台持有，不覆盖创作输入。导入沿原确认／进度／原生保护接回切片及预览。高级 image 与 geometry 能力探测相互独立。YOYOClaw 两模式沿同一实际目录的数字最新版规则，新任务用供应商默认面数（Job/plan的`face_limit=0`），不传未知面数字段；旧历史目标如实读取。单图发送`image_base64`；2～4图按原代理协议附`multi_view_images`，从left/right/back中过滤所选方向，每项含`view_type`及`view_image_base64`。不预判供应商图片／包络限额；本地缺失／空文件拒绝，供应商错误沿原结构化错误链呈现且不自动重发创建。目录投影`single_image`／`named_four_view`，确认及执行继续复核冻结模型。旧pending配置清空及安装版调试CLI已精简，后者工程源码／测试仍保留。实际类型／路由与兼容依据见[统一实施](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#ai-creation-unified-design-20261118)。

生成生命周期：智能每次有效操作新flow／request／job，重新准备2D再提交3D；高级每次基于当前确认的1～4张设计图新plan／job。停止先失效后续派发和安装意图，完成本地收尾后提示成功，不提供旧3D恢复。重启只读取资产／诊断并终止旧未完成生成；旧收据核对仅用于终止收尾。当前会话未停止任务的GET查询、短时断线与切页连续性仍沿原job，受理响应丢失的同次重传保持幂等。侧车单独重启后原桌面nonce可能失效，不能将重启应用描述为自动重连。GPT和Tripo既有真实证据保留；YOYOClaw三种白名单图像模型的协议验证不保证所有输入均能通过审核或生成成功。

Tripo结果下载：URL和每次重定向只校验HTTPS、无内嵌凭据及精确官方域名，域名解析交给既有network_policy选定的实际连接，不先用本机DNS阻断代理。一次下载最多3次尝试，失败后分别等待1秒、3秒；仅DNS／连接／超时／不完整传输及HTTP 408、425、429、500、502、503、504重试，永久HTTP、TLS校验、非法地址及本地文件错误立即结束。保留本次Range续传和原子发布，停止事件可唤醒退避，并在连接／读取／发布边界检查；系统阻塞中的连接或读取仍受既有120秒socket超时约束，不承诺整体120秒截止。完整签名仅用于请求，日志去除查询参数并保留原异常链、errno、状态、尝试次数与脱敏路由。耗尽后沿既有failed结束，不触发上层重试、新付费任务或URL刷新；两模式分别呈现DNS、超时和其他下载失败中文提示，下次显式操作创建新生成。

内容质量报告（含18%边界、配色和前景结果）仅作建议，不作为建模资格。实际文件格式／字节／像素、所选图确认／摘要和供应商能力仍严格校验；质量诊断异常或粒子失败不授权重画、重买或恢复任务。YOYO失败保持公共终态`provider_task_failed`，可选`provider_code/provider_message`经脱敏和限长后贯穿attempt、public job及GUI；只有明确额度错误才提示积分不足，缺详情保持未知。

`capability_catalog.py` 给出稳定能力 ID、源码入口、输入/输出、作用范围及确认点。离线查看：

```text
python tools/ai/capability_catalog.py --json
```

运行服务提供 `GET /v1/orcaslicer/capabilities`。它沿用会话证明及原生客户端认证，只发现能力，不执行清单中的入口。供应商可用性取本地配置；原生工作区可用性为 `null`，必须由原生 host 确认。目录中的文件和类名用于开发，不应直接成为产品交互文案。

现有 HTTP 创建设计、生成、停止、复用、选项、检查等接口继续有效。Job 命令统一交给 `ModelJobApplication.execute_job(command, job_id, request)`，只接受明确的命令白名单。新界面可通过既有 AISidecarClient/AIModelGenerationClient 复用认证和协议，也可在同进程注入自己的端口直接使用应用类。

```python
# application 已由当前宿主组装；这里不依赖 Handler 或 wxWindow。
draft = application.create_text_job({"request_id": request_id, "prompt": text, "style": "realistic"})
job_id = draft.payload["job"]["id"]
# 等待该 Job 进入 awaiting_confirmation，展示设计并取得用户确认后：
result = application.execute_job("generate", job_id, {"prepared_prompt": reviewed_prompt})
```

这段分阶段组合保留Job校验、付费授权、同次重复提交保护和取消逻辑。智能／高级的新用户操作始终新建；旧task只作为资产／诊断，不能使用`resume_existing`复活停止或重启前的生成。其它兼容消费者的接口不因此删除。界面简化后仍保留高级选图确认和原生候选应用的必要决策。

目录提供四种组合清单：图片到模型、文字到模型、已有模型到切片候选、本地资产到配色。清单不是自动执行器：客户端按阶段状态组织交互，通过原生接口完成导入/准备/切片；Sidecar 不宣称原生能力可以经 HTTP 执行。

## 原生配色、图库与极简 GUI

| 能力 / 分工文件 | 自己持有的状态 | 外部依赖与消费者 |
|---|---|---|
| `ColorMatchingSession.hpp` | 草稿、确认结果、撤销/重做、工作线程/取消/操作版本、目标身份值 | 不持有 Plater 或窗口；现有 LocalPrintColorPanel 使用同一会话，结果按源/几何/操作版本发布，确认按当前材料/工艺校验 |
| `ColorMatchingComputation.hpp/.cpp` | 单次冻结请求与计算结果 | 显式源文件、拓扑、色板、识别配置/临时目录、取消；可同步或在调用方线程运行，不发 GUI 回调 |
| `BeautyWorkbenchSession.hpp` / `BeautyCandidateSnapshot.hpp` | 原始/候选快照、候选及已接受文件、事务历史、会话和人像草稿基点 | 快照校验、预览恢复、候选文件移除由显式 Ports 提供；旧美颜窗口已接回同一会话 |
| `ModelLibraryEntry.hpp` / `ModelLibraryRepository.hpp/.cpp` | 资产列表投影、读取器的摘要缓存 | 输入根目录和取消；可维护根目录内的摘要缓存，不读 GUI 配置、不创建面板。投影不代替完整历史/草稿文档 |
| `ModelLibraryLoader.hpp` / `ModelLibraryLoaderFactory.*` | 一个扫描/缩略图工作线程、排队/取消、带版本结果 | 读取和缩略图解码 Ports；只传普通像素，UI 主动取结果，坏缩略图不移除资产 |
| `ModelLibraryApplication.hpp` | 当前列表、过滤、操作版本/资产 ID | 替换许可和命令 Ports，过期令牌/未完成编辑不调用动作；打开图/模型、导入、换贴图、删除由接入方提供 |
| `ModelLibraryPanel.*` | 搜索、分类、选择、按钮和布局 | 只接应用/加载器；导出沿用独立 ModelLibraryExport，原件保持 |
| `ColorMatchingFeatureHost.*` | 配色窗口生命周期、共享会话 | 原生 Plater 适配器与导航回调；可单独创建，关闭视图保留草稿，再次进入同源保留编辑 |
| `ModelWorkspaceCapabilities.hpp` / `ModelWorkspaceFeatureHost.*` | 组合生命周期 | 前者组合库应用和配色会话，后者装配可替换原生视图；不导入/创建 ModelGenerationPanel |

现有 `ModelGenerationFeatureHost` 的资产挂载与本地配色入口实际调用上述独立组合宿主。旧生成/复杂美颜布局仍是兼容视图适配器；新界面浏览资产、打开本地配色不需要构造它。新的设计确认/付费生成仍使用前述客户端/API，完整美颜交互可使用 `BeautyWorkbenchSession` 配合自己的预览恢复端口。原生预览、工程导入与撤销必须在当前工作区/UI 线程通过 Orca 适配器完成。

资产动作的写入、收费确认与删除确认由接入方的动作端口负责；应用层的有效令牌只证明当前选择仍有效。宿主卸载或动作策略替换会使旧令牌失效，许可回调返回后也会重新检查列表身份。

```cpp
// container 是新界面自己的 wxWindow，需已设置 sizer。
// workspace 是当前 Orca 工程；无需创建旧生成面板。
ModelWorkspaceFeatureHost features(model_root, workspace, navigate_to_prepare);
features.mount_assets(container);
// 默认“打开模型”直接打开独立配色视图。
// 需要设计图、美颜、导入等动作时，注入 ModelLibraryApplication::Ports。
```

核心能力不创建 wxWindow。资产/预览投影的显示字符串沿用 wxString，与旧历史文案兼容；这不是完全去除 wx 基础库的 SDK。新组合构造、取消/过期结果、材料/工艺变化、撤销失败和已接受文件保护见 `tests/slic3rutils/test_atomic_model_capabilities.cpp`。实现状态、匹配构建和真实主窗口证据维护在主计划/短状态，示例本身不等同 GUI 验收。

独立组合用例见 `test_atomic_capabilities.py`：无 HTTP/旧面板导入，真实本地设计文件生成，等待确认，确认后仅排队一个模型任务，授权未消费，再次提交被拒。提供商被隔离，不代表新的真实 3D 或 GUI 验收。

## 分工与守卫

| 现有开发线 | 可独立修改的文件范围 | 需要协商的边界 |
|---|---|---|
| 模型生成 | 前处理规则、design/model 工作流、Provider Gateway、本地模型/颜色/修复能力、Job 生命周期/仓储 | 公共 DTO、API 字段、安装组件清单 |
| 智能切片 | SmartSlicing Domain/Application/Ports 与自己的 GUI 适配器 | 工作区快照、导入结果、原生应用/撤销接口 |
| 维护与集成 | Sidecar/桌面组合、GUI 外壳、运行时、CMake、集成/架构检查 | 三方共享契约和图谱 |

同模块可继续按表中的文件分给不同开发者：调提示词的人无需修改 HTTP，修网格的人无需修改 Job/界面，写新交互的人通过应用/API 和原生端口组装。该表是文件边界说明，不代替团队负责人协调，也没有自动给同事派任务。

`model_runtime_files.cmake` 明确列出新的生产模块，主 CMake 和快捷刷新均使用该组件。集成校验检查入口存在、打包成员一致、循环依赖、host/UI 反向依赖及动态命名空间注入；单个能力文件上限 1500 行，Sidecar 上限由 9450 降为 2000 行。现有 upstream/shared/native 门禁保留。架构映射支持从多个文件提取同一 Job 状态，移动文件不再误报状态删除。

`ModelWorkspaceSources.cmake` 显式列出原生能力与兼容视图成员，共享 CMake 预算不放宽。原生核心文件禁止导入旧面板/宿主及窗口/工程状态，视图适配器也禁止导入旧生成面板；每个新增能力文件上限 500 行。相关检查：`scripts/verify_ai_integration.py --json`、`test_atomic_capabilities.py`、`test_packaged_sidecar.py`、`scripts/test_atomic_capabilities_architecture.py`、`scripts/test_architecture_review.py` 与原生 AtomicModelCapabilities/配色/图库/美颜回归。完整部署和集成 CI 状态另行记录于主计划和短状态。


## 已退役能力与保留消费者

FaRL/Torch 本地研究 worker、请求执行、残差提案客户端及权重/raster装配已退役；不得从旧配置、历史请求或 CMake 缓存重新启用。当前识别继续由原生 MediaPipe 接口承接，旧一键任务仍返回 workflow_removed。LocalSemanticEvidence、ShapeLock、历史外观和成果凭证的读取校验继续有效。

离线工具实际引用的 glb_artifact、local_semantic_geometry/render/projection、面部边界与父级证据模块继续保留；它们不在安装清单中。保留的样例分区／锁 JSON 被离线候选工具和历史兼容回归使用，不能作为当前自动推理成果或默认部署资源。颜色匹配只执行当前冻结拓扑、配方与严格源文件核验，不再启动无界面的旧细节识别分支。
