"""Turn an identified worksheet snapshot into the existing GUI test run format."""
from __future__ import annotations

import re

import qa
from pilot_actions import ACTION_EXPECT


HEADERS = ("用例编号", "优先级", "用例名称", "前置条件", "操作步骤", "预期结果", "负责人", "用例状态", "运行类型", "样本ID")
PRIORITIES = ("P0", "P1", "P2")
CASE_ID = re.compile(r"[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)+", re.ASCII)
SHEET_ID = re.compile(r"[A-Za-z0-9_-]+", re.ASCII)


def cells(row):
    if not isinstance(row, list) or any(value is not None and not isinstance(value, str) for value in row):
        raise ValueError("用例单元格需要纯文本")
    return [(value or "").strip() for value in row]


def numbered(text: str, location: str, column: str) -> list[str]:
    lines = [line for line in re.split(r"[｜|\n]", text) if line.strip()]
    parts = []
    for index, line in enumerate(lines, 1):
        match = re.fullmatch(r"\s*(\d+)[.、．]\s*(\S.*)", line)
        if not match or int(match[1]) != index:
            raise ValueError(f"{location} · {column}需要从 1 开始连续编号")
        parts.append(match[2].strip())
    if not parts:
        raise ValueError(f"{location} · {column}为空")
    return parts


def wording(text: str) -> str:
    return " ".join(text.replace("；", "，").split())


def compile_steps(steps, expected, operations):
    for index, (action_text, expectation) in enumerate(zip(steps, expected, strict=True), 1):
        matches = []
        for action, caption in operations["actions"].items():
            if action not in ACTION_EXPECT or wording(caption) != wording(action_text):
                continue
            checks = {key: caption for key, caption in operations["assertions"].items()
                      if key in ACTION_EXPECT[action]}
            clauses = [wording(item) for item in expectation.split(" / ")]
            if len(clauses) == len(checks) and set(clauses) == {wording(item) for item in checks.values()}:
                matches.append((action, checks))
        if len(matches) == 1:
            action, checks = matches[0]
            yield {"action": action, "action_text": action_text, "expect": checks}, None
        else:
            yield {"action": "sheet.unmapped", "action_text": action_text,
                   "expect": {"sheet.unmapped": expectation}}, index


def select(snapshot: dict, *, modules=(), priorities=(), case_ids=(), directory=qa.HERE) -> dict:
    if (not isinstance(snapshot, dict) or snapshot.get("schema_version") != 1
            or not isinstance(snapshot.get("source"), dict) or not isinstance(snapshot.get("sheets"), list)):
        raise ValueError("无效的飞书用例快照")
    source = snapshot["source"]
    if source.get("kind") not in ("feishu-browser", "feishu-api") or not qa.has_text(source.get("captured_at")):
        raise ValueError("快照缺少飞书来源和读取时间")
    if invalid := set(priorities) - set(PRIORITIES):
        raise ValueError("未知优先级 " + "、".join(sorted(invalid)))
    operations = qa.load_json(directory / "operations.json")
    fixtures = qa.load_json(directory / "fixtures.json")
    selected, known_cases, known_modules, sheet_ids = {}, set(), set(), set()
    for sheet in snapshot["sheets"]:
        if not isinstance(sheet, dict) or not isinstance(sheet.get("id"), str) or not SHEET_ID.fullmatch(sheet["id"]):
            raise ValueError("快照缺少有效的工作表 ID")
        name, sheet_id, rows = sheet.get("name"), sheet["id"], sheet.get("rows")
        if not qa.has_text(name) or name in known_modules or sheet_id in sheet_ids or not isinstance(rows, list):
            raise ValueError("工作表名称或 ID 重复，或工作表内容格式无效")
        known_modules.add(name)
        sheet_ids.add(sheet_id)
        if not rows:
            continue
        header = cells(rows[0])
        if len(header) != len(HEADERS) or set(header) != set(HEADERS):
            raise ValueError(f"{name} · 第 1 行表头与用例模板不一致")
        for row_index, row in enumerate(rows[1:], 2):
            values = cells(row)
            if not any(values):
                continue
            location = f"{name} · 第 {row_index} 行"
            if len(values) > len(header):
                raise ValueError(f"{location} · 超出用例列数")
            data = dict(zip(header, values + [""] * (len(header) - len(values)), strict=True))
            case_id, priority, status = data["用例编号"], data["优先级"], data["用例状态"]
            if not CASE_ID.fullmatch(case_id) or case_id in known_cases:
                raise ValueError(f"{location} · 用例编号无效或重复 · {case_id}")
            known_cases.add(case_id)
            if status not in ("启用", "停用") or priority not in PRIORITIES:
                raise ValueError(f"{location} · 用例状态或优先级无效")
            if (status == "停用" or (modules and name not in modules) or (priorities and priority not in priorities)
                    or (case_ids and case_id not in case_ids)):
                continue
            selected[case_id] = compile_case(data, name, sheet_id, row_index, location, operations, fixtures)
    if unknown := set(modules) - known_modules:
        raise ValueError("未找到模块 " + "、".join(sorted(unknown)))
    if unknown := set(case_ids) - known_cases:
        raise ValueError("未找到用例 " + "、".join(sorted(unknown)))
    return selected


def compile_case(data, name, sheet_id, row_index, location, operations, fixtures):
    mode, sample, title = data["运行类型"], data["样本ID"], data["用例名称"]
    if not title or mode not in ("本地离线", "真实 AI 生成"):
        raise ValueError(f"{location} · 缺少用例名称或运行类型无效")
    actions = numbered(data["操作步骤"], location, "操作步骤")
    assertions = numbered(data["预期结果"], location, "预期结果")
    if len(actions) != len(assertions):
        raise ValueError(f"{location} · 操作步骤和预期结果数量不一致")
    steps, unmatched = zip(*compile_steps(actions, assertions, operations), strict=True)
    issue = ""
    if mode == "真实 AI 生成":
        issue = "本地离线运行入口需要单独的真实生成验收"
    elif sample not in fixtures:
        issue = f"样本 ID 尚未登记 · {sample or '空白'}"
    elif missing := [str(index) for index in unmatched if index is not None]:
        issue = f"第 {'、'.join(missing)} 步的操作或断言尚未匹配已验证的运行能力"
    definition = {"schema_version": 1, "id": data["用例编号"], "title": title,
                  "source": {"path": f"{sheet_id}!A{row_index}:J{row_index}", "label": location},
                  "profile": "offline" if mode == "本地离线" else "online", "fixture": sample,
                  "fixture_definition": fixtures.get(sample, {}), "steps": list(steps),
                  "worksheet": {"name": name, "id": sheet_id, "row": row_index, "priority": data["优先级"],
                                "owner": data["负责人"], "precondition": data["前置条件"], "mode": mode}}
    # Moving a row or reassigning ownership does not change the test's behavior.
    digest_fields = ("id", "title", "profile", "fixture", "fixture_definition", "steps")
    digest = qa.content_id({**{key: definition[key] for key in digest_fields}, "precondition": data["前置条件"]})
    return {**definition, "definition_sha256": digest, "automation_blocked": issue}
