---
name: independent-pr-review
description: Independently review an OrcaSlicer design or high-risk PR for architecture, consumer regressions, and requested security concerns. Use in a separate read-only review session when the team requests a second agent review.
---

# OrcaSlicer 独立 PR 审查

在只读会话中分析候选和既有证据，交付意见即完成审查。把具体修改和验证建议交给创建或更新 PR 的主会话，由主会话交给开发者决定。开发者明确指定条目和操作后，再按委托修改或做本机验证。[审查试点](../../../Docs/coordination/architecture-review.md#独立-pr-审查试点)

1. **确认范围与版本。** 取得需求、预期行为、评审阶段和可用证据。已提交候选解析完整 base/head SHA，用 `git diff BASE...HEAD` 获取 PR 变更并用该版本源码取行号。历史审查以指定 Git 对象为准。方案或工作区预审写清依据、范围及未提交状态。版本或产物证据缺失时标明未验证的范围。
2. **定位所有者与消费者。** 按[工程导航](../../../Docs/AI_ENGINEERING.md)查现行规则和源码，读取涉及目录的规则。先从方案或实际 diff 形成独立判断，再用匹配版本的架构报告、作者说明和验证记录核对。查直接调用之外的事件、文件、协议、缓存和异步回调，关注未修改的消费者。新增读写或数据来源变化时，沿具体资源找到另一侧的所有者，核对共享文件读写、原子替换和回调是否可能同时发生，以及失败如何影响主流程。
3. **对照需求审查。** 核实改动是否沿既有 Application、Session、Ports 和 Adapter，状态是否由原所有者提交并按正确身份消费。按实际变更检查旧数据、失败、取消、迟到结果、撤销或恢复。专项安全范围核对权限、身份、数据和文件边界。只引用必要的源码和脱敏证据。优先指出能验证主要风险的现有用例或可新增的定向回归。
4. **交付意见。** 写明 base/head 或方案依据、审查范围和证据缺口。每条意见给出严重度、`文件:行`、触发条件、原因、用户或下游影响、最小修改建议和验证方法。注明证据是匹配版本的实测、源码可确认，还是待验证，并写明是否建议阻塞及理由。按严重度排列。若范围内未发现具体问题，列出已检查的路径和仍未验证的场景。

主会话将发现逐条呈现在原 PR，发布授权待定时交付可转贴的意见。开发者在原意见记录本次修、先验证、延期或反证关闭的决定。是否阻塞由非作者评审人按既有标准确认。候选的 base 或 head 变化后，按新版本复核相关意见及其处置。
