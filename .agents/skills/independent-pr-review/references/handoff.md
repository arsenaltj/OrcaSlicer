# 当前会话 PR 交付操作

脚本为标准库 Python；所有输出在忽略的 `.tmp/dev/pr-review/`。PR 和评论 JSON 通过当前可用的 GitHub connector、`gh api` 或既有鉴权 API 获取，保存为 UTF-8，禁止记录 token。使用 REST 的完整 PR 对象（`html_url`、`number`、`state`、`base.sha`、`base.repo.full_name`、`head.sha`），不要用合并提交冒充 head。

## 主会话顺序

下列 `PACKET` 等表示实际路径，命令在仓库根目录执行；不同工作区显式传 `--root`。

```text
python scripts/pr_review_handoff.py prepare --pr-json PR_JSON --session CURRENT_CONVERSATION_REFERENCE
python scripts/pr_review_handoff.py start --packet PACKET --agent-id ACTUAL_AGENT_ID
python scripts/pr_review_handoff.py collect --packet PACKET --result EXPERT_RESULT_JSON
```

`prepare` 回传包路径及版本。它核对本地 Git 对象，记录实际 diff、架构能力定位线索、规则摘要和工作树指纹；不会执行候选源码。需求、既有测试／实窗证据路径和原发现处置随委托交给专家。通过当前环境的子 Agent 创建与等待工具执行；无工具时报告失败，不能用作者自审填专家 ID。Agent ID 来自创建工具；结果中的身份 envelope 可由父会话根据实际工具回执补入。专家按包内版本读源码；不要向它预先灌输期望的发现结论。

`collect` 在包同目录生成 `pr_check_report.html` 和 `report.md`。用 `collect` 返回的 `report_html` 绝对路径在**当前开发者会话**发送可点击的 HTML 文件链接，正文写简短交付状态即可。发送后执行以下命令。

```text
python scripts/pr_review_handoff.py session-reported --packet PACKET --session CURRENT_CONVERSATION_REFERENCE --report-sha REPORT_SHA --html-sha HTML_SHA
```

`REPORT_SHA` 和 `HTML_SHA` 分别使用 `collect` 返回的 `report_sha` 和 `html_sha`。主会话用该步骤确认链接已经发送。脚本核对会话身份与两份文件的 SHA-256。

查原 PR 的 issue comments（需要时分页），用 `report.md` 首行 marker 查找并核对本执行身份。相同候选、规则及内容只复用自己的现有评论；若有不同内容，只更新自己的这一条，不覆盖他人的评论或开发者处置记录。以 `report.md` 原始 UTF-8 内容发布（`gh` 用 `--body-file`／API 用结构化 `body`，避免 shell 转义）。重新 GET 该评论及 PR 后保存真实回读 JSON：

```text
python scripts/pr_review_handoff.py pr-recorded --packet PACKET --pr-json FRESH_PR_JSON --receipt COMMENT_READBACK_JSON
python scripts/pr_review_handoff.py check --packet PACKET --pr-json FRESH_PR_JSON --receipt COMMENT_READBACK_JSON
```

评论 JSON 必须含 GitHub 实际 `id`、`html_url`、`issue_url`、`body`；脚本核对目标 PR 和整份报告字节摘要，不能以写请求正文或本地伪造回执冒充远端回读。完成后在当前会话附评论链接和同步结果。`check` 不新增 CI 或合入门槛。

专家／发布失败：`fail --packet PACKET --reason REASON`，向当前会话明确失败阶段及保留结果。失败不能称为零发现。base/head／规则变化或工作树意外改变时原包过期，重新 `prepare`；不回滚或隐藏他人的变更。复用同候选同规则的结果时，向当前会话发送 HTML 链接并登记回执。报告完整性、两次交付和候选保护是校验对象，不能从脚本成功推断不存在业务缺陷。

历史 PR 回放必须传 `prepare --mode replay`，报告醒目标注历史回放；不能补记为创建当时的审核。只做方案／未提交工作区预审时直接交付明确范围的意见，不伪造在线 PR 元数据，不登记为 live 流程通过。

## 专家结果 JSON

结果只交回父会话，父会话保存后执行 `collect`。必填字段如下；六个模块均须出现，不受影响也说明理由，`checks/evidence/gaps` 都是字符串数组。直接／间接受影响的 `checks` 至少一条，涵盖原业务、变化及潜在回归。对照 [modules.md](modules.md)。

```json
{
  "agent_id": "真实子 Agent ID，由父会话按工具回执补入",
  "base": "包内完整 base SHA",
  "head": "包内完整 head SHA",
  "rules": "包内 rules 摘要",
  "outcome": "completed",
  "summary": "审查结论及横向工程范围",
  "modules": [
    {"id": "library", "impact": "unaffected", "reason": "实际依赖判断依据", "checks": [], "evidence": [], "gaps": []},
    {"id": "smart_creation", "impact": "indirect", "reason": "共享能力消费者", "checks": ["原行为—变化—回归核对"], "evidence": ["版本匹配的源码位置"], "gaps": ["未取得实窗证据"]},
    {"id": "advanced_creation", "impact": "indirect", "reason": "单独核查同一共享能力", "checks": ["按高级草稿归属核对"], "evidence": [], "gaps": ["待验证"]},
    {"id": "workbench", "impact": "unaffected", "reason": "判断依据", "checks": [], "evidence": [], "gaps": []},
    {"id": "slicing", "impact": "unaffected", "reason": "判断依据", "checks": [], "evidence": [], "gaps": []},
    {"id": "printing", "impact": "unaffected", "reason": "判断依据", "checks": [], "evidence": [], "gaps": []}
  ],
  "findings": [],
  "gaps": ["源码审查不代替真实 GUI／设备验收"]
}
```

每个 finding 的字段：

| 字段 | 内容 |
| --- | --- |
| `id`, `severity`, `title` | 稳定编号 `PR95-001` 等；P0～P3；具体问题 |
| `modules` | 模块 ID 数组；横向规则／脚本可使用 `engineering` |
| `path`, `line`, `side` | 仓库相对路径；已核实一基行号；`base` 或 `head`。行号须存在于对应 Git 对象，不用当前工作树行号替代 |
| `trigger`, `cause`, `impact` | 触发条件；原因及本次引入依据／已有问题区别；用户或下游影响 |
| `evidence` | 非空数组，每项 `{ "kind": "source", "detail": "版本与位置／证据" }`；kind 可为 `source/matched_test/gui/device/hypothesis` |
| `minimal_change`, `validation` | 最小修改建议；验证建议，不自动执行 |
| `blocking_recommendation`, `blocking_reason` | 布尔阻塞建议及理由，不自动修改合入条件 |
| `disposition` | 新发现为 `待开发者决定`；已有决定可为 `本次修/先验证/延期/反证关闭`，同时带 `decision_evidence` 指向真实开发者决定，保留原编号 |

模块负责人修改模块规则经仓库 PR 共享后，`prepare` 会记录新规则摘要。不要在全局个人 skill 另存一套团队规则；新规则候选需复核。规则／候选版本、脚本检查、专家实际执行及远端回传分别记录，不能互相替代。
