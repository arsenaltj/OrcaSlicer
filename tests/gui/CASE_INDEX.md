# Windows 实窗回归用例

由 `python tests/gui/qa.py export` 从 JSON 生成。

| 编号 | 场景 | 来源 | 样本 | 操作 | 预期 | 运行方式 |
| --- | --- | --- | --- | --- | --- | --- |
| `CRE-MODE-SWITCH-EXIT` | 智能与高级创作来回切换后正常退出 | [高级模式退出崩溃回归 · 空闲场景](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#advanced-creation-exit-model-gate-plan-20261125) | `clean-creation-profile-v1` | 1. 从主窗口进入 AI 创作，切到智能模式。<br>2. 在创作页切到高级模式。<br>3. 切回智能模式，确认页面就绪后再切到高级模式。<br>4. 点击主窗口关闭按钮，记录测试进程的退出状态及相关日志。 | 1. 智能模式为当前页，描述输入和模式切换可用。<br>2. 高级模式为当前页，对应描述或图片输入区可用。<br>3. 两次切换均到达对应模式且输入区可用。<br>4. 主窗口关闭，测试 EXE 以退出码 0 结束。 | 离线实窗 |
| `SLICE-MULTICOLOR-3MF` | 多色 3MF 可原生切片、预览并导出 G-code | [V1.0.5 Windows 验收 · 切片续验](../../Docs/plans/2026-09-25-product-convergence-and-lightweight-plan.md#windows-installer-v1.0.5-20261126) | `multicolor-3mf-native-v1` | 1. 从文件菜单打开多色 3MF 的测试副本。<br>2. 保留样本配置，显式切到「Orca 原生切片」，点击「开始切片」。<br>3. 切片完成后依次点击「去打印」「开始打印」，在打印确认中选择「导出到电脑」，将 G-code 保存到本轮证据目录。 | 1. 打开的对象数、活动盘和槽位与样本预期一致。<br>2. 原生层预览可操作，已用颜色和挤出顺序满足样本预期。<br>3. 写出非空的 G-code，层和换色相关命令满足样本预期。 | 离线实窗 |
| `WB-HISTORY-HANDOFF` | 从高级创作历史恢复同一模型到工作台并完成检查 | [高级模式 2D 描述与预览 · 核心-04](../../Docs/plans/ui-redesign/2026-11-24-advanced-2d-description-preview-test-cases.md#a2d-selected-design-model-core-tests-20261126) | `advanced-history-single-glb-v1` | 1. 在高级创作历史中打开样本记录，进入该记录的 3D 工作区，等待模型首帧显示。<br>2. 点击该记录详情的「进入工作台」，等待工作台加载。<br>3. 等待进入工作台后的自动检查完成。如工作台显示「通过」，点击该检查控件复检；其余状态点击「检查」，等待结果。 | 1. 历史详情加载该样本的 3D 模型，预览可旋转。用历史 ID 与实际产物标识核对。<br>2. 工作台显示与历史详情对应的同一模型。核对同轮历史与工作台的资产标识。<br>3. 检查报告达到样本预期，当前选中的模型仍为该样本。 / 本轮日志或历史显示新增生成任务数为 0。 | 离线实窗 |
