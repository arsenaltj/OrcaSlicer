---
name: independent-pr-review
description: Independently review an OrcaSlicer design or high-risk PR for architecture, consumer regressions, and requested security concerns. Use in a separate read-only review session when the team requests a second agent review.
---

# OrcaSlicer 独立 PR 审查

在独立会话中只读核对候选和既有证据，将逐条发现交给创建、更新或审查 PR 的主会话。[审查试点](../../../Docs/coordination/architecture-review.md#独立-pr-审查试点)

1. **确认范围与版本。** 取得需求、预期行为、评审阶段和可用证据。已提交候选解析完整 base/head SHA，用 `git diff BASE...HEAD` 获取 PR 变更并用该版本源码取行号。历史审查以指定 Git 对象为准。方案或工作区预审写清依据、范围及未提交状态。版本或产物证据缺失时标明未验证的范围。
2. **定位所有者与消费者。** 按[工程导航](../../../Docs/AI_ENGINEERING.md)查现行规则和源码，读取涉及目录的规则。先从方案或实际 diff 形成独立判断，再用匹配版本的架构报告、作者说明和验证记录核对。查直接调用之外的事件、文件、协议、缓存和异步回调，关注未修改的消费者。新增读写或数据来源变化时，沿具体资源找到另一侧的所有者，核对共享文件读写、原子替换和回调是否可能同时发生，以及失败如何影响主流程。
3. **对照需求审查。** 核实改动是否沿既有 Application、Session、Ports 和 Adapter，状态是否由原所有者提交并按正确身份消费。按实际变更检查旧数据、失败、取消、迟到结果、撤销或恢复。专项安全范围核对权限、身份、数据和文件边界。只引用必要的源码和脱敏证据。优先指出能验证主要风险的现有用例或可新增的定向回归。
4. **交付意见。** 写明 base/head 或方案依据、审查范围和证据缺口。每条意见给出严重度、`文件:行`、触发条件、原因、用户或下游影响、最小修改建议和验证方法。注明证据是匹配版本的实测、源码可确认，还是待验证，并写明是否建议阻塞及理由。按严重度排列。若范围内未发现具体问题，列出已检查的路径和仍未验证的场景。

主会话先在开发者当前的 Codex 会话逐条编号汇报发现，再按现有授权将同一版本和编号同步到原 PR。已有 GitHub 意见回读后在会话汇报，附原意见链接。暂不能同步时，在会话提供可转贴的意见。开发者逐条选择本次修、先验证、延期或反证关闭，主会话将决定关联到原意见。Codex 收到明确的条目和操作后才代修或做本机验证。是否阻塞由非作者评审人按既有标准确认。候选的 base 或 head 变化后，按新版本复核相关意见及其处置。
