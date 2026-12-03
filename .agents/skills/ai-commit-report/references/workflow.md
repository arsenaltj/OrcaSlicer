# 记录与提交命令

在当前工作树根目录使用 Git 和 Python 3.10 或更新版本。下面的命令适用于 PowerShell，其他 Shell 使用相同脚本路径和参数。

```powershell
$report = '.agents/skills/ai-commit-report/scripts/commit_report.py'
python $report install-hook
```

每个本地 Git 仓库安装一次 `post-commit`。安装命令遇到自定义钩子时会提供接入命令，保留原钩子。

## 在本机启用 Codex 会话钩子

从包含本技能的工作树根目录运行以下命令，将[配置模板](../assets/codex-hooks.example.json)安装到 Git 主检出的本机忽略目录。`git worktree list` 的首项是主检出。

```powershell
$primary = @(git worktree list --porcelain)[0] -replace '^worktree ', ''
$template = (Resolve-Path -LiteralPath '.agents/skills/ai-commit-report/assets/codex-hooks.example.json').Path
$codexDirectory = Join-Path $primary '.codex'
$destination = Join-Path $codexDirectory 'hooks.json'
if (Test-Path -LiteralPath $destination) {
    Write-Output "检查现有配置并按需合入两个钩子。文件位于 $destination"
} else {
    New-Item -ItemType Directory -Path $codexDirectory -Force | Out-Null
    [System.IO.File]::Copy($template, $destination, $false)
}
```

在 Codex 将 Git 主检出设为受信任项目，新开或恢复该项目的聊天，再通过 Hooks 界面或 CLI 的 `/hooks` 查看并信任两项钩子。钩子根据聊天所在的工作树查找脚本与记录，仅提供会话、轮次和相关记录号。暂未安装钩子时，可手动传入可用的会话与轮次信息。

<a id="record"></a>

## 每轮记录聊天

从本轮聊天选取和代码修改相关的片段，写入忽略目录中的 UTF-8 JSON，或通过标准输入传入。首次使用 `record --file <文件>`，追加时带 `--record <返回的记录号>`。默认使用当前 `CODEX_THREAD_ID`，项目钩子提供 ID 时用 `--session <会话>` 和 `--turn <轮次>` 显式传入。消息 ID 可选。按会话恢复使用 `records --session <会话>` 和 `show --record <记录号>`。

```json
{
  "title": "导入行为调整",
  "quotes": [
    {"id": "q1", "role": "user", "text": "导入后留在工作台。"},
    {"id": "q2", "role": "codex", "text": "我建议另外加一个导入设置。"}
  ],
  "items": [
    {"id": "R1", "state": "agreed", "text": "导入后留在工作台", "quotes": ["q1"]},
    {"id": "R2", "state": "proposed", "text": "增加导入设置", "quotes": ["q2"]}
  ]
}
```

摘录 ID 在记录内唯一。允许只追加摘录。修改事项时追加原话，并重用事项 ID，状态选 `agreed`、`proposed`、`declined`、`deferred`、`cancelled` 或 `superseded`。新状态可引用本轮或此前的摘录。台账保留历次表达，最后一次决定是当前状态。遇到来源缺失时按已知聊天补记。

<a id="commit"></a>

## 每笔提交的双向核对

1. 确认授权和本笔范围后按仓库惯例暂存，运行 `python $report inspect`。计划修改上笔提交时用 `inspect --amend`，核对已存在的提交时用 `inspect --commit <SHA>`。用输出中的 `base`、`tree` 查看不可变 Git 差异，普通比较使用 `git diff <base> <tree>`。首笔提交的 `base` 为 `null`，对比空树。合并提交以第一父提交为基线。
2. 在一份 UTF-8 JSON 中写入 `inspect` 返回的 `base`、`tree`、`digest` 和 `show` 返回的 `revision`。加上下面所示的本笔范围、逐项结论和实际改动，运行 `python $report review --record <记录号> --file <文件>`。核对 amend 时追加 `--amend`。每个已约定事项和 `inspect` 的每个 `anchors` 引用均需核对。

```json
{
  "batch": "本笔完成工作台导入行为",
  "requirements": [
    {"id": "R1", "status": "met", "finding": "导入成功后留在工作台。", "evidence": ["f1-h1"]}
  ],
  "changes": [
    {
      "status": "agreed",
      "what": "调整导入成功后的导航",
      "before": "成功后自动前往切片。",
      "after": "成功后留在当前工作台。",
      "reason": "对应用户对导入后位置的要求。",
      "items": ["R1"],
      "evidence": ["f1-h1"]
    }
  ]
}
```

- 逐项结论用 `met`、`partial`、`missing`、`different`、`unknown` 或 `later`。选 `later` 时用该结论的 `quotes` 指向已约定的分批原话。缺少实现证据时在结论中写清核对范围和缺项。
- 实际改动用 `agreed`、`support`、`extra`、`preexisting` 或 `unknown`。配套改动和对应约定的改动关联相应事项。超范围改动可关联未采纳的方案作为证据。来源已确认的已有改动在 `reason` 写清证据。

获授权的提交使用如下标记，提交正文保留清楚的修改前后行为。

```powershell
git commit --trailer 'AI-Assisted: yes' --trailer "AI-Report-Record: $recordId"
```

`$recordId` 是本机记录号，人工提交可以用同一标记。人工提交时缺少聊天记录号可先带 AI 标记。补关联用 `python $report render --commit <SHA> --record <记录号>`。实际提交或聊天版本变化后，使用 `inspect --commit <SHA>` 和 `review --commit <SHA> --record <记录号> --file <文件>` 补齐或修正核对。补核对时选用提交当时适用的聊天版本。普通重新渲染用 `python $report render --commit <SHA>`。

报告落在当前工作树的 `.tmp/ai-commit-reports/<完整SHA>.html`。支持 Git `post-commit` 的客户端会自动生成。需要自动报告本地合并时，先准备合并结果，再用带标记的 `git commit` 结束合并。已由其他 Git 操作生成的提交可按 SHA 补生成。
