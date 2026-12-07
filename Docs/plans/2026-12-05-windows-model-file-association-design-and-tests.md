# Windows 模型文件打开方式注册 — 开发方案与验收用例

日期 2026-12-05　｜　状态 已批准，完整安装包已生成，Explorer 实窗待验　｜　主线 DELIVERY/WINDOWS-INSTALLER-20261126 补项 FILE-ASSOC-01

## 一、需求及交互

用户原话 “如何设置让当前软件关联windows系统的obj glb stl 3mf格式的模型文件，就是右键菜单-打开方式中直接能找到我们的软件直接打开？” 随后确认 “采用方案2，输出下具体的修改方案让我先评审”。

采用方案2，由 Windows x64 Honor Forge Studio 安装程序在安装完成时自动注册四种模型格式。

| 场景 | 预期行为 |
| --- | --- |
| 首次安装 | Windows 资源管理器的“打开方式”/“选择其他应用”提供 Honor Forge Studio，名称与当前品牌一致。 |
| 打开文件 | 用户选中 Honor Forge Studio，系统传入所选文件的完整路径，程序沿已有导入/工程打开流程加载。 |
| 选择默认应用 | Windows 原有默认应用继续生效，用户通过系统“始终使用”自行选择。 |
| 升级/换目录重装 | 注册信息更新为最终安装目录的 EXE。原有其他应用的打开方式及默认选择保留。 |
| 卸载 | 清理当前安装实例持有的产品注册，保留其他软件、用户模型与配置。Windows 可能保留历史条目或在原默认应用被卸载后要求用户重新选择。 |
| 便携 ZIP | 保持按需运行、由用户手动选择打开方式的现有语义。 |

Windows 11 的精简右键菜单可能需展开“打开方式”或“选择其他应用”。验收以系统可用应用清单中可选、实际打开正确为准，推荐项排序由 Windows 决定。

## 二、现有实现定位与修改范围

- `CMakeLists.txt` 1534–1609 行已集中配置产品显示名、安装目录、EXE 图标、升级前卸载和 CPack NSIS 打包。`config/product.json` 与 `cmake/ProductIdentity.cmake` 提供 `HONOR_PRODUCT_NAME`、`HONOR_PRODUCT_EXE`。实际生成的 `.tmp/dev/build/CPackConfig.cmake` 使用 NSIS、`$PROGRAMFILES64` 与内部安装标识 `OrcaSlicerAI`。
- 本机 CMake 4.3 的 `NSIS.template.in` 已核实需要管理员权限，安装完成钩子 `CPACK_NSIS_EXTRA_INSTALL_COMMANDS` 在文件和快捷方式安装之后执行，`CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS` 在删除文件之前执行。已有升级机制在新包安装前调用旧包卸载程序。
- `src/slic3r/GUI/GUI_App.cpp` 的 `associate_files` 属于 Orca 原有用户级默认关联路径，使用共享 `Orca.Slicer.1` 类标识。`Preferences.cpp` 提供 3MF、STL 和 STEP 的默认关联设置。`src/libslic3r/Model.cpp` 及既有 GUI 文件加载入口已支持本需求四种格式。
- 状态所有者是 Windows Shell 的文件关联注册表，安装层负责产品注册和生命周期维护。Shell 消费安装目录和启动命令，主程序消费传入的文件路径。复用已有 Orca 模型解析、工程加载、摆盘和切片行为。

| 拟改文件 | 改动 |
| --- | --- |
| `CMakeLists.txt` | 在现有 Windows NSIS 打包配置处生成注册脚本，并接入安装完成和卸载开始两个钩子。沿用产品身份变量、签名钩子和现有安装标识。 |
| `cmake/WindowsModelFileAssociations.nsh.in`（拟新增） | 集中四种扩展名、固定产品 ProgID、机器级注册、校验及卸载清理。CMake 配置期生成 `.nsh`，使用已验证的路径和引号转义。 |
| `release/README.md` | 补充安装后的打开方式行为、注册范围及验证命令。 |

产品功能改动限定在上述打包层。原生 `src/`、新 UX、智能切片与模型导入代码沿用当前实现。若真实文件打开暴露现有启动加载缺陷，独立定位并报告影响，再确定该缺陷范围。

## 三、注册设计（待评审）

当前内部 NSIS 安装为管理员安装并写入 Program Files，采用全用户机器级 `HKLM\Software\Classes`。利用 NSIS 安装器的实际 `$INSTDIR`，执行前验证最终 EXE 存在。按 Windows x64 Shell 可见的注册表视图写入并读回校验，必要时在专项宏内保存和恢复 NSIS 原注册表视图，避免影响原卸载标识读取。当前包不扩展到其他安装模式。

### 3.1 稳定产品身份

| 扩展名 | 产品专属 ProgID | 文件类型说明 |
| --- | --- | --- |
| `.obj` | `HonorForgeStudio.OBJ` | OBJ 3D Model |
| `.glb` | `HonorForgeStudio.GLB` | GLB 3D Model |
| `.stl` | `HonorForgeStudio.STL` | STL 3D Model |
| `.3mf` | `HonorForgeStudio.3MF` | 3MF 3D Model |

类标识跨产品版本稳定，格式数据本身继续由 Orca 处理。

### 3.2 注册表内容

下列路径均相对于 `HKLM\Software\Classes`。`<Exe>` 为最终 `$INSTDIR\${HONOR_PRODUCT_EXE}`；`<ProgID>` 为上表对应值。

| 键 | 值名 | 值 |
| --- | --- | --- |
| `Applications\Honor Forge Studio.exe` | `FriendlyAppName` | `Honor Forge Studio` |
| `Applications\Honor Forge Studio.exe\SupportedTypes` | `.obj`、`.glb`、`.stl`、`.3mf` | 各为空字符串（REG_SZ） |
| `Applications\Honor Forge Studio.exe\shell\open\command` | 默认值 | `"<Exe>" "%1"` |
| `<ProgID>` | 默认值 | 相应文件类型说明 |
| `<ProgID>` | `FriendlyTypeName` | 相应文件类型说明 |
| `<ProgID>\DefaultIcon` | 默认值 | `"<Exe>",0` |
| `<ProgID>\shell\open\command` | 默认值 | `"<Exe>" "%1"` |
| `.<ext>\OpenWithProgids` | 对应 `<ProgID>` | 空 REG_NONE 或空 REG_SZ（实现统一一种 Shell 支持形式） |

例如默认安装的 3MF 打开命令为 `"C:\Program Files\Honor Forge Studio\Honor Forge Studio.exe" "%1"`。自定义目录自动采用其真实路径。双引号确保含空格、中文的 EXE/模型路径仍作为完整参数传递。产品可用应用注册按需求限定四种格式，当前提案无需额外扩展到 Windows 默认应用的完整产品 Capabilities 清单。

保留 `.<ext>` 默认值、`UserChoice` 及 Explorer `OpenWithList` 由 Windows 和用户原有选择维护。安装包通过 `OpenWithProgids`、`SupportedTypes` 增加候选，并通过 `SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, ...)` 通知 Shell 更新缓存。

### 3.3 生命周期与异常

1. 安装完成后检查 EXE 存在和注册上下文。记录原有同名产品条目，写入产品类、应用注册及四个扩展名的候选值，并核对所有打开命令指向当前安装路径。全部成功后通知 Shell。若有写入/读回失败，撤回此次实际写入的关联项或恢复修改前的值，记录失败项并提示文件关联未完成。保留已完成的软件安装及原有默认应用。
2. 升级沿用 CPack 已有的旧包卸载、新包安装流程。稳定 ProgID 用于重建候选，避免版本号造成重复项。旧包可能还没有本次注册的卸载逻辑，新包仍应正确写入当前路径。若旧卸载逻辑在升级时短暂撤下关联，复验新版安装后候选恢复及用户默认选择的 Windows 行为。
3. 卸载在删除 EXE 之前读回本产品的打开命令，检查路径属于当前 `$INSTDIR`。只清理由当前安装拥有且仍与预期值匹配的注册。先移除各扩展名 `OpenWithProgids` 下属于该 ProgID 的值，再按拥有关系清理产品 ProgID、`Applications` 旗下本次注册值与空子键。其他注册应用与扩展名键保留，其他路径持有的同产品项保留。若检测到写入失败，输出警告与具体键，避免静默声称清理完成。最后通知 Shell 更新缓存。
4. 旧本机实测已有 `HKCU\Software\Classes\Applications\Honor Forge Studio.exe\shell\open\command` 指向存在的开发版 `.tmp/dev/run/Honor Forge Studio.exe`，其用户名下的 OpenWithList 也存在历史记录。HKCU 同名项可能优先于 HKLM 应用项。第一版通过产品专属 ProgID 提供安装版候选，保留现存用户级注册。必须验证 Explorer 最终启动安装版的绝对路径。若 Windows 合并同名应用导致错误启动，视为此用例未通过，单独报告冲突键及路径，评审是否需要对已确认属于本产品的过期用户级注册作定点迁移。尤其保留仍存在的开发版和其他用户显式选择。

## 四、风险与防护

| 风险 | 预防与验收 |
| --- | --- |
| 默认应用被意外改变 | 注册表增量操作审查；安装前后比较四格式默认应用及其他候选。 |
| 安装路径、空格或中文路径导致启动失败 | 复用产品身份和最终 `$INSTDIR`，EXE 和 `%1` 分别加引号。实窗用中文和空格路径逐个打开。 |
| 升级、卸载误清理旧/其他版本 | 稳定专属 ProgID、当前命令路径所有权核验、保留其他应用和注册表视图。 |
| 旧 HKCU 用户项覆盖新安装版 | 使用独立产品 ProgID 并对比 Explorer 启动进程实际路径。若仍有冲突，单列迁移评审。 |
| 包生成或签名失败 | 延用原 CPack 安装流程、独立钩子及现有签名配置。检查实际生成 NSIS 脚本和包内容，验证标准用户运行。 |
| 原有导入、摆盘、切片回归 | 继续调用现有 EXE 启动路径及模型加载流程，实窗测试四种格式、三盘工程和当前盘切片。 |

风险主要集中在 Windows Shell 注册、安装路径和生命周期，切片算法及模型数据没有新的业务规则。预计原生代码风险低，安装升级及历史注册兼容为重点。

## 五、验收用例

以下 15 项均待实施和验证。以 Windows x64 实际安装包、隔离测试环境、真实资源管理器及真实主窗口为准，使用模型副本。记录 EXE/DLL/安装包版本与哈希、注册表前后快照、Explorer 操作及进程路径。先确认已有默认应用和历史注册基线，回归后恢复测试环境。

| 编号 | 优先级 | 操作 | 通过条件 |
| --- | --- | --- | --- |
| FA-01 | P0 | 干净 Windows 安装，管理员完成标准 Program Files 安装，普通用户打开资源管理器 | 四格式打开方式均可选产品，显示名称正确，命令指向安装版。 |
| FA-02 | P0 | OBJ 右键打开，软件未运行 | 正确加载 OBJ，真实模型可见。 |
| FA-03 | P0 | GLB 同上 | 正确加载 GLB，模型及格式所支持的原有材质/颜色流程正常。 |
| FA-04 | P0 | STL 同上 | 模型可见，尺寸及摆盘符合原导入行为。 |
| FA-05 | P0 | 打开项目型 3MF 与三盘样本 | 原工程打开/兼容提示正常，各盘切换可见；显式开始当前盘切片时沿既有行为。 |
| FA-06 | P0 | 预置另一应用为四格式默认应用，执行安装 | 原默认应用、其他打开方式、UserChoice 保持原状。 |
| FA-07 | P0 | 自定义含中文及空格的安装目录和四格式模型路径 | 所选文件完整传入，启动的是该目录的 EXE。 |
| FA-08 | P0 | 从前一未注册版升级，再从含注册版同目录升级及换目录重装 | 单一稳定产品注册，所有命令指向最终路径，其他默认应用保持，旧路径注册清理。 |
| FA-09 | P0 | 卸载含注册的产品，随后重装 | 自有候选及命令清理，其他应用和文件类型注册保留；重装恢复四格式候选。 |
| FA-10 | P0 | 与原版 Orca、其他模型查看器并存 | 均可选打开，安装和卸载 Honor 不修改其他产品的注册。 |
| FA-11 | P0 | 预置当前本机同名 HKCU 开发版注册及 OpenWith 历史再安装 | 记录 Shell 候选及实际进程路径，确认安装版候选可正确打开，已有有效开发版记录受保护；若冲突则保留未通过结论。 |
| FA-12 | P1 | 软件已打开且有待保存工程，再从 Explorer 打开模型 | 遵循现有多实例/工程打开与保存确认规则，既有工程及数据安全。 |
| FA-13 | P1 | 用户通过系统界面主动将其中一种格式设为本软件默认，升级、卸载 | 记录升级时默认选择是否保留，卸载后 Windows 提供重新选择；安装器不直接操纵用户级默认项。 |
| FA-14 | P1 | 模拟受控注册写入失败或 EXE 缺失、重复安装和卸载路径所有权冲突 | 安装报告真实结果，无残留半套候选，其他安装路径及应用条目保留。 |
| FA-15 | P1 | 解压便携 ZIP，启动并正常手动导入；复核内部包内容和已有签名配置 | ZIP 单独启动正常，安装专用注册不触发；原打包、快捷方式和签名配置流程可用。 |

优先执行 11 项 P0。Windows 11 实窗为当前本机验收，Windows 10 若无独立环境则登记待验证，不能代写为通过。先检查实际生成的 NSIS 脚本、四格式键、路径及卸载顺序，再使用 `release/build_internal.ps1` 产出新包，并在允许的隔离 Windows 环境执行真实安装、升级和卸载。注册核对与实窗文件导入分别记录。

## 六、审批范围

本稿建议把四种扩展名注册为全用户级可选应用、保留 Windows 默认应用选择机制、维持便携包行为，并将已有 HKCU 同名项冲突作为必须实测的兼容问题。当前工作为方案评审，具体产品代码与安装包、系统注册表验证待用户审批后实施。
<a id="file-association-implementation"></a>

## 七、2026-12-05 实施进度

用户明确指令“开始实施”。保留现有多盘任务工作区差异，当前任务在 `codex/team/integration` 基线 `b8b34447e8` 继续。

实际文件为 `CMakeLists.txt`、`cmake/WindowsModelFileAssociations.cmake`、`cmake/WindowsModelFileAssociations.nsh.in`、`release/README.md` 与 `release/test_windows_model_file_associations.py`。CMakeLists 仅引入一行打包模块，安装完成及卸载开始时调用 NSIS 宏。注册仅使用独立产品 ProgID、`Applications` 和四个 `OpenWithProgids` 候选值。用实际安装目录构造打开命令，逐项读回；遇到冲突或失败回滚本次新增值，既有不同值保留。卸载按命令路径校验归属并清理匹配值。可选关联异常提示安装/卸载详情，静默调用返回 10 以报告关联警告。原生模型及切片源码范围沿用审批稿。

**定向验证**　NSIS 3.13、Windows 当前用户的隔离注册表命名空间、CMake 4.3 CPack 真实最小安装包编译，共 8 项自动回归通过。验证四格式 26 个注册值、实际含中文和空格的安装路径、重复注册、换路径的先卸载后注册、缺失 EXE、最后一项冲突后的回滚、非字符串值保护、其他安装路径及改动值保护。最小 CPack 包使用正式钩子编译，未执行机器级安装。完整安装包须通过现有全仓集成准入，最终检查仍有 `Plater.cpp`、`Plater.hpp` 两项历史 diff budget 错误。参见 [定向日志](../../.tmp/dev/evidence/windows-file-association-20261205/targeted-tests.log) 与 [集成检查](../../.tmp/dev/evidence/windows-file-association-20261205/integration-check-final.json)。

| 验收用例 | 当前证据 |
| --- | --- |
| FA-01 | 部分，四格式注册值及生产钩子编译通过；标准用户安装版 Explorer 待验 |
| FA-02～05 | 待验，四格式右键打开、三盘及切片实窗 |
| FA-06 | 部分，隔离注册表其他默认值及其他候选保护通过；Windows UserChoice 实窗待验 |
| FA-07 | 部分，NSIS 中文空格安装目录注册通过；模型文件实窗待验 |
| FA-08～10 | 部分，注册宏换路径、重复和卸载以及其他候选保护通过；完整安装器升级/卸载及 Orca 并存待验 |
| FA-11～13 | 待验，用户级开发版冲突、当前工程及系统默认选择 |
| FA-14 | 部分，缺失文件、晚期冲突、不同类型、不同路径保护与回滚通过；实际注册权限故障及完整安装器待验 |
| FA-15 | 部分，实际 CPack 钩子编译通过；完整产品便携包及签名流程待验 |

本轮早期手动验证生成了固定私有测试键 `HKCU\Software\HonorForgeFileAssociationTest-20261205`。其递归清理命令被平台策略拒绝，该测试键保留，位于 Software 的独立命名空间。正式文件关联键未纳入该测试操作。八项自动回归使用各自 UUID 命名空间。

待完成：现有集成检查错误对应的独立任务恢复后，通过正式打包入口构建完整安装包，在可隔离 Windows 环境执行审批稿中剩余实窗及升级卸载用例。保留全部待验结论。
<a id="file-association-package-blocked-20261205"></a>

## 八、2026-12-05 安装包及四格式实窗续验

用户指令“构建安装包，验证四种模型的实际右键打开行为”。本次固定 `codex/team/integration` HEAD `b8b34447e8d4f0fa8b7433887c5204d4c5f62aeb` 和完整未提交源码快照 `d7c5e03caa1339e0c791f5a565ec7fa316e9e7cf7c089be726fa2b096c8519ff`。正式打包准入 `scripts/package_integration_check.py --channel internal` 退出 1，返回 `BLOCKED`、`package_allowed=false`，仅两项架构差异预算错误：`Plater.cpp` +632/-3396，预算 +300；`Plater.hpp` +60/-8（净 +52），预算 +55/净 +50。两文件对 HEAD 的工作区 diff 为空。现行内部包规则要求完整集成检查零错误，故构建安装包与 FA-01～05 实窗未执行。

已复制并核对四个测试文件哈希：OBJ 20mm 方块、GLB 双色纹理、STL 20mm 方块及用户此前提供的三盘转盘 3MF。全部副本文件名含中文和空格。原测试用例保持待验。恢复点是独立处理 Plater 预算问题并通过正式准入后，构建当前完整安装包，再用这些副本实际右键选择 Honor Forge Studio，记录启动路径、主窗口模型和 3MF 盘位。

[正式准入结果](../../.tmp/dev/evidence/windows-file-association-package-20261205-215452/package-integration-check.json) · [快照清单](../../.tmp/dev/evidence/windows-file-association-package-20261205-215452/source-snapshot/manifest.json) · [四格式测试样本](../../.tmp/dev/evidence/windows-file-association-package-20261205-215452/samples/manifest.json)

## 九、2026-12-06 架构准入及安装包恢复

Plater 架构抽取后正式全仓集成检查通过，内包版本 1.0.0.6 已构建并完成内容及完整性检查。8项文件关联自动回归再次通过。使用包内已核验 EXE/DLL 及独立配置分别以命令行打开中文空格路径的 OBJ、GLB（确认配色）、STL、3MF，均实际显示模型并正常退出。当前 Windows 登录环境已有用户配置、仅中等权限，且 Windows Sandbox 不可用，真实安装后的 Explorer 候选、启动路径、升级卸载及历史 HKCU 冲突须在独立测试 Windows 环境执行。FA-01～15 尚未全部通过。 [安装包](../../.tmp/dev/package-plater-refactor-20261205/Honor_Forge_Studio_Internal_1.0.0.6_plater-refactor-20261205_x64.exe) · [四格式命令行验收结果](../../.tmp/dev/evidence/plater-refactor-20261205/package-commandline-final/results.json) · [GLB 完整确认结果](../../.tmp/dev/evidence/plater-refactor-20261205/package-commandline-glb-confirm/results.json)。
