# Windows 实窗回归试点

## 用例与团队评审

每条 `cases/<业务>/<ID>.json` 保存需求来源、样本、操作和逐步预期。团队成员可以先给 `$windows-gui-regression` 提供中文场景，字段以 [case.schema.json](case.schema.json) 为准。共用动作和断言在 [operations.json](operations.json)，固定样本要求在 [fixtures.json](fixtures.json)。[用例表](CASE_INDEX.md) 由 JSON 生成。

- 修复时补上对应场景和可观测的断言。有旧候选时保留旧版复现及修复版证据。
- 控件定位或内部重构时沿用用例 ID 和预期，核对受影响的动作与相邻流程。
- 预期随产品需求变更时，在同一个 PR 说明依据和前后差异。删除场景时说明承接用例或覆盖变化。已有 ID 保留给原场景。
- 初试样本在本机忽略目录管理。涉及历史或多色项目时，准备脱敏的原资产副本和配套配置，注明来源、摘要和样本预期。资产版本变化时更新样本 ID。

## 飞书用例源

每个模块使用一个 Sheet，第一行使用以下 10 个表头。用例编号在整份表格内唯一。优先级使用 P0、P1、P2，状态使用「启用」或「停用」，运行类型使用「本地离线」或「真实 AI 生成」。

| 用例编号 | 优先级 | 用例名称 | 前置条件 | 操作步骤 | 预期结果 | 负责人 | 用例状态 | 运行类型 | 样本ID |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |

操作和预期逐步从 1 编号，单元格内用换行或 ` ｜ ` 分隔。同一步的多个预期用 ` / ` 分隔。离线运行器按 [动作和断言登记](operations.json) 校验对应关系。改动步骤或预期后，尚未匹配的用例会显示阻塞。真实生成走单独的预算和验收流程。

### 使用飞书分享链接

在 Windows 本机打开 OrcaSlicer 的 Codex 项目，准备[构建环境与固定样本](#一键实窗和夜跑)，并在浏览器登录有查看权限的飞书账号。选择 `$windows-gui-regression`，把下例的占位文本替换为团队共享链接。

```text
$windows-gui-regression
通过登录的浏览器只读访问「团队分享链接」，读取「AI创作-智能模式」和「AI创作-高级模式」。
保存本轮快照，先预览两张表中已启用的 P0 用例，再用本机固定样本增量构建并运行，输出 HTML 报告。
```

从浏览器读取指定 Sheet 的表头及用例行，原样保留操作、预期和单元格换行。把 JSON 保存到本机 `.tmp/dev/`，每张表使用实际 Sheet ID 和标题。快照包含 `schema_version: 1`、`source`（`kind: "feishu-browser"`、`captured_at` 为 ISO 8601 时间）和 `sheets` 数组。每张表包含 `id`、`name`、`rows`，其中 `rows` 的第一行是上面的十列表头，后续每行按原列顺序保存文本或空单元格。若浏览器访问受限，请使用获授权的读回数据或团队已有快照。

```powershell
$qaSnapshot = '.tmp/dev/gui-sheet-snapshot.json'
$qaFixtures = '.tmp/dev/gui-fixtures-v1/manifest.json'
$qaScope = @('--module', 'AI创作-智能模式', '--module', 'AI创作-高级模式', '--priority', 'P0')
$qaRun = '.tmp/dev/evidence/windows-gui-feishu-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
python -B tests/gui/qa.py select --sheet-snapshot $qaSnapshot @qaScope
python -B tests/gui/qa.py run $qaRun --fixtures $qaFixtures --sheet-snapshot $qaSnapshot @qaScope --build
```

### 使用飞书 API

在每台机器的 `.tmp/dev/gui-feishu.json` 一次配置 `{"schema_version": 1, "spreadsheet_token": "表格标识", "sheet_ids": ["工作表ID"]}`。表格标识来自链接中 `/sheets/` 后的部分，Sheet ID 来自 `sheet=`。令牌输入使用本机环境变量 `ORCA_QA_FEISHU_ACCESS_TOKEN`。使用获授权的自建应用时，也可配置 `ORCA_QA_FEISHU_APP_ID` 和 `ORCA_QA_FEISHU_APP_SECRET`。表格与已配置工作表均须可由该身份读取。应用凭据保存在授权环境中。

运行前预览本次筛选，或直接从已配置表格执行。

```powershell
python -B tests/gui/qa.py select --feishu --module 'AI创作-高级模式' --priority P0
$qaFixtures = '.tmp/dev/gui-fixtures-v1/manifest.json'
$qaRun = '.tmp/dev/evidence/windows-gui-feishu-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
python -B tests/gui/qa.py run $qaRun --fixtures $qaFixtures --feishu --priority P0 --build
```

可以重复传入 `--module`、`--priority` 或 `--case`。省略对应筛选项会包含该维度的全部已启用用例。`--feishu` 可以带一个配置文件路径。浏览器读取路线用 `--sheet-snapshot <路径>` 复用已读回的快照。运行报告记录筛选范围、快照摘要和每条用例的 Sheet 行号。读取或校验出错时，本轮生成阻塞说明和 HTML。

## 校验与导表

从仓库根目录执行，使用 Python 3.11 或更高版本。

```powershell
python -m pip install -r tests/gui/requirements.txt
python tests/gui/qa.py validate
python tests/gui/qa.py export
python tests/gui/qa.py export --check
```

## 一键实窗和夜跑

在 Windows 交互桌面准备 PowerShell 7、Python 环境和经确认的样本包。先运行本页的依赖安装命令。原始样本保存在本机忽略目录，三个固定样本使用各自的 `profile/`，运行器把输入复制到本轮证据目录。首次准备时以 `python tests/gui/qa.py fixture-digest <样本根目录>` 取得文件清单的 SHA-256，写入 `manifest.json`。

| 样本 ID | 清单字段（共有 `directory`、`sha256`） |
| --- | --- |
| `clean-creation-profile-v1` | 独立的、完成首次引导的中文空闲创作配置。 |
| `advanced-history-single-glb-v1` | `task_id`、`group_id`、`model_sha256`；配置包含同一套图、任务、计划和已下载 GLB。 |
| `multicolor-3mf-native-v1` | `project`、`plates`、`objects`、`slots`、`layers`；项目相对于样本目录，当前试点为 1 盘、1 个对象、槽位 1/3、140 层。 |

清单顶层使用 `{"schema_version": 1, "fixtures": {"<样本 ID>": {"directory": "<相对目录>", "sha256": "<摘要>"}}}`，再填写上表中的样本字段。用例输入包含需预先取得的本地资产。复制确认过的样本目录和清单即可在另一台测试机绑定同一套输入。

```powershell
$qaFixtures = '.tmp/dev/gui-fixtures-v1/manifest.json'
$qaRun = '.tmp/dev/evidence/windows-gui-qa-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
python -B tests/gui/qa.py run $qaRun --fixtures $qaFixtures --build
```

使用 `--case <ID>` 选择单例或子集。省略 `--build` 会校验并复用当前运行树。`--baseline <旧证据目录>` 比对同样本和用例定义的结果。构建和实窗执行使用既有构建租约，测试用例在所属进程组内串行启动，并在退出前关闭测试应用。端口冲突、桌面锁定、样本缺失或无法继续的弹窗均留下阻塞信息。当一条用例失败，其他独立用例仍可继续。退出码 0 表示全部通过，1 表示有失败，2 表示存在阻塞或未执行。每轮保留脚本结果、运行身份、逐步耗时、截图与产物。

团队成员可在空闲的 Windows 电脑用任务计划程序配置 `pwsh.exe -NoProfile -File <绝对路径>/tests/gui/nightly.ps1 -PythonPath <测试环境的python.exe> -Fixtures <清单绝对路径>`，选择「仅在用户登录时运行」，保持交互桌面和显示器可用。选定 checkout 的本地提交作为当次构建输入，各电脑复用所属 checkout 的工具链、构建目录及独立样本副本。定时入口按时间创建证据目录，在脚本完成时输出 HTML 路径。一次运行较长时可设置任务计划程序的运行时间上限。使用 `-ReuseRuntime` 可从同一版运行树重复试跑。`nightly.ps1` 使用仓库用例；通过飞书快照运行时，使用上面的 `qa.py run --sheet-snapshot` 命令。

## 实窗证据与报告

试点采用逐步实窗执行及证据登记。准备 Windows 本 checkout 的运行树和已隔离的测试配置，选择要测的用例。执行前确认本机桌面可交互、目标进程和配置归属、sidecar 端口以及样本预期。使用本轮运行树目录的 EXE，从 Orca 主窗口操作。若遇到环境阻塞，记录实际状态和可取得的证据，再继续独立用例。

```powershell
./dev.ps1 Run -NoLaunch
$qaRun = '.tmp/dev/evidence/windows-gui-qa-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
python tests/gui/qa.py prepare $qaRun --verify-runtime
python tests/gui/qa.py report $qaRun
```

`prepare` 冻结本轮用例、动作、断言与样本定义，对照构建收据验证 EXE、DLL、资源及 sidecar 文件。可重复使用 `--case <用例 ID>` 选择范围。前置检查失败时仍生成本轮 HTML 和未执行状态。构建失败时，可用新目录执行 `prepare <目录> --note <构建失败及日志路径>`。

执行后将截图、退出状态、脱敏日志等存入本轮证据目录，按步骤顺序登记到 `results.json`，再执行 `report` 刷新 `index.html`。通过或失败必须有匹配的运行树身份、实际样本 SHA-256 和本步骤附件。完整用例须满足每一步的全部预期。失败或阻塞后，后续步骤显示未执行。报告样本 SHA-256 取实际模型/项目字节，配置类样本取复制前已确认的种子配置或文件清单摘要。比较前一轮时可追加 `--baseline <旧证据目录>`。

下例演示缺少样本时的登记格式。运行实窗时，每步可选填 `elapsed_ms`。可以在失败或阻塞用例下加入 `finding`，填写 `confidence`（`confirmed`、`suspected`、`unknown`）、`cause`、`recommendation`、`fix`、`retest`。

```json
{
  "WB-HISTORY-HANDOFF": {
    "steps": [
      { "status": "blocked", "actual": "测试环境尚未准备带有样本历史记录的独立配置。" }
    ]
  }
}
```

切片页左下角「导出文件」提供「另存工程（3MF）…」和「导出当前盘 G-code…」。切片前即可按现有规则另存整份多盘工程，当前盘的正式预览就绪后可用同一菜单导出 G-code。打印确认也提供「导出到电脑」。用例索引中的「监督实窗」通过 `prepare --case <用例 ID>` 冻结并按本节登记证据，自动回归会记录监督执行提示。退出测试实例时，按实际提示关闭测试副本并保留退出状态。多色试点样本的项目参数与导出 G-code 一致，关闭时可能依次出现项目和预设保存提示。

卡顿阈值、白屏与闪屏的持续采样，以及专用机器的长时间稳定性需单独验收。真实生成使用另行明确的输入和预算，并从原确认入口提交。
