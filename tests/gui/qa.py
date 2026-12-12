#!/usr/bin/env python3
"""Validate Windows GUI cases, export the case table, and render a local run."""

from __future__ import annotations

import argparse
from collections import Counter
from datetime import datetime, timezone
from hashlib import file_digest, sha256
from html import escape
import json
from pathlib import Path, PurePosixPath
import posixpath
import re
import subprocess
import sys
from tempfile import NamedTemporaryFile
from urllib.parse import quote

from jsonschema import Draft202012Validator
from jsonschema.exceptions import SchemaError


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
INDEX = HERE / "CASE_INDEX.md"
STATUS = {"passed": "通过", "failed": "失败", "blocked": "阻塞", "not_run": "未执行"}
CONFIDENCE = {"confirmed": "已证实", "suspected": "疑似", "unknown": "待补证据"}
SHA256 = re.compile(r"[0-9a-f]{64}")


def load_json(path: Path):
    def unique_keys(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"{path}: duplicate JSON key {key!r}")
            result[key] = value
        return result

    def invalid_constant(value):
        raise ValueError(f"{path}: invalid JSON constant {value}")

    return json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique_keys,
                      parse_constant=invalid_constant)


def write_text(path: Path, text: str) -> None:
    # A report reader sees a complete old or new revision during regeneration.
    with NamedTemporaryFile(dir=path.parent, delete=False) as temporary:
        pending = Path(temporary.name)
        try:
            temporary.write(text.encode("utf-8"))
            temporary.close()
            pending.replace(path)
        finally:
            pending.unlink(missing_ok=True)


def write_json(path: Path, value) -> None:
    write_text(path, json.dumps(value, ensure_ascii=False, indent=2) + "\n")


def content_id(value) -> str:
    return sha256(json.dumps(value, ensure_ascii=False, sort_keys=True,
                             separators=(",", ":")).encode("utf-8")).hexdigest()


def contained_file(base: Path, name: str) -> Path:
    parts = PurePosixPath(name)
    if not parts.parts or parts.is_absolute() or ".." in parts.parts or any(c in name for c in ("\\", ":", "\0")):
        raise ValueError(f"Expected a relative file path: {name!r}")
    path = (base / parts).resolve()
    if not path.is_relative_to(base.resolve()) or not path.is_file():
        raise ValueError(f"Missing file inside {base}: {name!r}")
    return path


def has_text(value) -> bool:
    return isinstance(value, str) and bool(value.strip())


def load_catalog(directory: Path = HERE, root: Path = ROOT) -> dict:
    schema = load_json(directory / "case.schema.json")
    Draft202012Validator.check_schema(schema)
    validator = Draft202012Validator(schema)
    operations = load_json(directory / "operations.json")
    if not isinstance(operations, dict) or set(operations) != {"actions", "assertions"}:
        raise ValueError("operations.json must contain actions and assertions")
    for kind, entries in operations.items():
        if not isinstance(entries, dict) or not entries or not all(map(has_text, entries.values())):
            raise ValueError(f"Empty or invalid {kind} registry")
    fixtures = load_json(directory / "fixtures.json")
    if not isinstance(fixtures, dict) or not fixtures:
        raise ValueError("fixtures.json must contain versioned fixture definitions")
    for key, item in fixtures.items():
        if (not isinstance(item, dict) or set(item) != {"kind", "description"}
                or item["kind"] not in ("profile", "local-history", "local-project")
                or not has_text(item["description"])):
            raise ValueError(f"Invalid fixture definition: {key}")

    catalog = {}
    for path in sorted((directory / "cases").rglob("*.json")):
        case = load_json(path)
        error = next(validator.iter_errors(case), None)
        if error:
            raise ValueError(f"{path}: {error.json_path}: {error.message}")
        case_id = case["id"]
        if case_id in catalog:
            raise ValueError(f"Duplicate case ID: {case_id}")
        if path.stem != case_id:
            raise ValueError(f"{path.name}: file name must be {case_id}.json")
        source, _, anchor = case["source"]["path"].partition("#")
        document = contained_file(root, source)
        if anchor and f'id="{anchor}"' not in document.read_text(encoding="utf-8"):
            raise ValueError(f"{case_id}: missing source anchor {anchor!r}")
        fixture = fixtures.get(case["fixture"])
        if not fixture:
            raise ValueError(f"{case_id}: unknown fixture {case['fixture']!r}")
        steps = []
        for index, step in enumerate(case["steps"], 1):
            try:
                steps.append({"action": step["action"], "action_text": operations["actions"][step["action"]],
                              "expect": {key: operations["assertions"][key] for key in step["expect"]}})
            except KeyError as error:
                raise ValueError(f"{case_id} step {index}: unknown action or assertion {error}") from error
        definition = {**case, "steps": steps, "fixture_definition": fixture}
        catalog[case_id] = {**definition, "definition_sha256": content_id(definition)}
    if not catalog:
        raise ValueError("No GUI cases were found")
    return catalog


def export_index(catalog: dict, directory: Path = HERE, root: Path = ROOT) -> str:
    def cell(text: str) -> str:
        return escape(" ".join(text.split()), quote=False).replace("|", r"\|")

    rows = ["# Windows 实窗回归用例", "", "由 `python tests/gui/qa.py export` 从 JSON 生成。", "",
            "| 编号 | 场景 | 来源 | 样本 | 操作 | 预期 | 运行方式 |",
            "| --- | --- | --- | --- | --- | --- | --- |"]
    for case_id, case in catalog.items():
        source, _, anchor = case["source"]["path"].partition("#")
        link = quote(posixpath.relpath((root / source).as_posix(), directory.as_posix()))
        if anchor:
            link += "#" + quote(anchor)
        actions, checks = [], []
        for number, step in enumerate(case["steps"], 1):
            actions.append(f"{number}. {cell(step['action_text'])}")
            checks.append(f"{number}. " + " / ".join(cell(v) for v in step["expect"].values()))
        values = [f"`{case_id}`", cell(case["title"]), f"[{cell(case['source']['label'])}]({link})",
                  f"`{case['fixture']}`", "<br>".join(actions), "<br>".join(checks),
                  "监督实窗" if case.get("execution") == "supervised" else "离线实窗"]
        rows.append("| " + " | ".join(values) + " |")
    return "\n".join(rows) + "\n"


def verify_runtime(root: Path = ROOT) -> dict:
    dev = root / ".tmp/dev"
    state = load_json(dev / "runtime-state.json")
    if state["schema_version"] != 2:
        raise ValueError("Unsupported dev runtime receipt")
    source = state["source"]
    check = subprocess.run([sys.executable, "-I", str(root / "scripts/dev_runtime.py"), "identity",
                            "--root", str(root), "--build", state["build"]], check=True,
                           capture_output=True, text=True, encoding="utf-8", timeout=90)
    if json.loads(check.stdout)["source_identity"] != source["source_identity"]:
        raise ValueError("运行树与本 checkout 源码不匹配。运行 dev.ps1 Run -NoLaunch 准备本轮运行树。")
    product = load_json(root / "config/product.json")
    executable = product["display_name"] + ".exe"
    files = state["installed_files"]
    hashes = state["hashes"]
    if executable not in files or len(files) != len(hashes) or set(files) != set(hashes):
        raise ValueError("The runtime receipt must describe a complete installation")
    for name, expected in hashes.items():
        with contained_file(dev / "run", name).open("rb") as installed:
            if file_digest(installed, "sha256").hexdigest() != expected:
                raise ValueError(f"Runtime SHA-256 mismatch: {name}")
    return {"source_commit": source["source_commit"], "source_identity": source["source_identity"],
            "version": product["version"], "executable": executable, "exe_sha256": hashes[executable],
            "runtime_files": len(hashes), "runtime_sha256": content_id(hashes)}


def prepare(directory: Path, cases: dict, runtime: dict | None, note: str = "", *,
            snapshot: dict | None = None, selection: dict | None = None) -> None:
    directory.mkdir(parents=True, exist_ok=False)
    record = {"schema_version": 1, "started_at": datetime.now(timezone.utc).isoformat(),
              "runtime": runtime, "note": note, "cases": cases}
    if selection is not None:
        record["selection"] = selection
    if snapshot is not None:
        write_json(directory / "sheet-snapshot.json", snapshot)
        record["case_source"] = {"kind": snapshot["source"]["kind"],
                                 "captured_at": snapshot["source"]["captured_at"],
                                 "sha256": content_id(snapshot)}
        if type(snapshot["source"].get("revision")) is int:
            record["case_source"]["revision"] = snapshot["source"]["revision"]
    write_json(directory / "run.json", record)
    write_json(directory / "results.json", {})
    report(directory)


def load_results(directory: Path, run: dict) -> dict:
    results = load_json(directory / "results.json")
    if not isinstance(results, dict):
        raise ValueError("results.json must be keyed by case ID")
    for case_id, result in results.items():
        if case_id not in run["cases"] or not isinstance(result, dict):
            raise ValueError(f"Unexpected result for {case_id}")
        if result.keys() - {"fixture_sha256", "fixture_binding_sha256", "steps", "finding", "cleanup"} or not isinstance(result.get("steps"), list):
            raise ValueError(f"{case_id}: invalid result fields")
        if "cleanup" in result and not has_text(result["cleanup"]):
            raise ValueError(f"{case_id}: invalid cleanup result")
        steps = result["steps"]
        if len(steps) > len(run["cases"][case_id]["steps"]):
            raise ValueError(f"{case_id}: too many step results")
        sample = result.get("fixture_sha256", "")
        if not isinstance(sample, str) or (sample and not SHA256.fullmatch(sample)):
            raise ValueError(f"{case_id}: invalid fixture_sha256")
        binding = result.get("fixture_binding_sha256")
        if binding is not None and (not isinstance(binding, str) or not SHA256.fullmatch(binding)):
            raise ValueError(f"{case_id}: invalid fixture_binding_sha256")
        for number, step in enumerate(steps, 1):
            if (not isinstance(step, dict) or step.keys() - {"status", "actual", "evidence", "elapsed_ms"}
                    or step.get("status") not in ("passed", "failed", "blocked") or not has_text(step.get("actual"))):
                raise ValueError(f"{case_id} step {number}: invalid step result")
            state = step["status"]
            evidence = step.get("evidence", [])
            if not isinstance(evidence, list) or any(not isinstance(name, str) for name in evidence):
                raise ValueError(f"{case_id} step {number}: invalid evidence list")
            if state in ("passed", "failed") and (not run["runtime"] or not sample or not evidence):
                raise ValueError(f"{case_id} step {number}: observed outcomes need runtime, sample hash and evidence")
            if state != "passed" and number != len(steps):
                raise ValueError(f"{case_id} step {number}: stop at the first failed or blocked step")
            if "elapsed_ms" in step and (type(step["elapsed_ms"]) is not int or step["elapsed_ms"] < 0):
                raise ValueError(f"{case_id} step {number}: invalid elapsed_ms")
            for name in evidence:
                path = contained_file(directory, name)
                if path in {directory / "run.json", directory / "results.json", directory / "index.html"}:
                    raise ValueError(f"{case_id} step {number}: metadata cannot be step evidence")
        if "finding" in result:
            finding = result["finding"]
            if (not steps or steps[-1]["status"] == "passed" or not isinstance(finding, dict)
                    or set(finding) != {"confidence", "cause", "recommendation", "fix", "retest"}
                    or not all(map(has_text, finding.values())) or finding["confidence"] not in CONFIDENCE):
                raise ValueError(f"{case_id}: invalid finding")
    return results


def outcome(case: dict, result: dict) -> str:
    steps = result.get("steps", [])
    if steps and steps[-1]["status"] != "passed":
        return steps[-1]["status"]
    return "passed" if len(steps) == len(case["steps"]) else "not_run"


def render_steps(case: dict, observed: list) -> str:
    rows = []
    for index, step in enumerate(case["steps"]):
        result = observed[index] if index < len(observed) else dict(status="not_run", actual="未执行")
        attachments = []
        for name in result.get("evidence", []):
            url = quote(name, safe="/")
            attachments.append(f'<a href="{url}">{escape(PurePosixPath(name).name)}</a>')
            if PurePosixPath(name).suffix.lower() in (".png", ".jpg", ".jpeg", ".webp"):
                attachments.append(f'<a href="{url}"><img loading="lazy" src="{url}" alt="步骤截图"></a>')
        checks = "<br>".join(map(escape, step["expect"].values()))
        timing = f' · {result["elapsed_ms"]} ms' if "elapsed_ms" in result else ""
        state = result["status"]
        rows.append(f'<li><strong>{escape(step["action_text"])}</strong><p>预期　{checks}</p>'
                    f'<p class="{state}">{STATUS[state]}{timing}　{escape(result["actual"])}</p>'
                    f'{" ".join(attachments)}</li>')
    return "<ol>" + "".join(rows) + "</ol>"


def change_label(case: dict, result: dict, prior_case: dict | None, prior: dict) -> str:
    if not prior_case:
        return "新增用例"
    if prior_case["definition_sha256"] != case["definition_sha256"]:
        return "用例定义变更"
    if result.get("fixture_sha256") and prior.get("fixture_sha256"):
        if result["fixture_sha256"] != prior["fixture_sha256"]:
            return "样本变更"
        binding = result.get("fixture_binding_sha256")
        prior_binding = prior.get("fixture_binding_sha256")
        if binding and prior_binding and binding != prior_binding:
            return "样本预期变更"
        if outcome(case, result) == "failed" and outcome(prior_case, prior) == "passed":
            return "相对基线新增失败"
    return ""


def report(directory: Path, baseline: Path | None = None) -> Counter:
    directory = directory.resolve()
    run = load_json(directory / "run.json")
    if run["schema_version"] != 1:
        raise ValueError("Unsupported GUI run receipt")
    results = load_results(directory, run)
    prior_run = load_json(baseline / "run.json") if baseline else None
    prior_results = load_results(baseline.resolve(), prior_run) if prior_run else {}
    totals, details, issues = Counter(), [], []
    for case_id, case in run["cases"].items():
        result = results.get(case_id, {})
        steps = result.get("steps", [])
        state = outcome(case, result)
        totals[state] += 1
        label = escape(case_id)
        detail = ""
        if prior_run:
            diff = change_label(case, result, prior_run["cases"].get(case_id), prior_results.get(case_id, {}))
            detail = f" · {diff}" if diff else ""
        finding_html = ""
        if state in ("failed", "blocked"):
            issues.append(f'<li><a href="#{label}">{label}</a> · {STATUS[state]} · {escape(steps[-1]["actual"])}</li>')
            if finding := result.get("finding"):
                fields = [(f'原因（{CONFIDENCE[finding["confidence"]]}）', "cause"), ("处理建议", "recommendation"),
                          ("修改方案", "fix"), ("复验", "retest")]
                finding_html = "".join(f'<p>{name}　{escape(finding[key])}</p>' for name, key in fields)
            else:
                finding_html = '<p>原因和处理建议待分析</p>'
        sheet_html = ""
        if sheet := case.get("worksheet"):
            sheet_html = (f'<p>{escape(sheet["name"])} · 第 {sheet["row"]} 行 · {escape(sheet["priority"])}</p>'
                          f'<p>前置条件　{escape(sheet["precondition"])}</p>')
        sample = escape(result.get("fixture_sha256") or "待绑定")
        cleanup = f'<p>{escape(result["cleanup"])}</p>' if "cleanup" in result else ""
        details.append(f'<section id="{label}"><h2>{escape(case["title"])}</h2>'
                       f'<p class="{state}">{label} · {STATUS[state]}{detail}</p>'
                       f'{sheet_html}<p>样本　{escape(case["fixture"])} · {sample}</p>'
                       f'{render_steps(case, steps)}{finding_html}{cleanup}</section>')
    runtime = run["runtime"]
    identity = "运行树待核对"
    if runtime:
        labels = {"version": "版本", "source_commit": "源码", "source_identity": "快照", "exe_sha256": "EXE",
                  "runtime_sha256": "运行树"}
        identity = "<br>".join(f'{label}　{escape(runtime[key])}' for key, label in labels.items())
    summary = " · ".join(f"{label} {totals[key]}" for key, label in STATUS.items())
    issue_list = '<ul>' + ''.join(issues) + '</ul>' if issues else '<p>当前没有已记录的失败或阻塞步骤</p>'
    changes = ""
    if prior_run:
        not_selected = sorted(prior_run["cases"].keys() - run["cases"].keys())
        if not_selected:
            changes = f'<p>本次未选择的基线用例　{escape(", ".join(not_selected))}</p>'
    source_html = ""
    if source := run.get("case_source"):
        method = {"feishu-browser": "飞书浏览器读回", "feishu-api": "飞书 API"}.get(source["kind"], source["kind"])
        revision = f' · 版本 {source["revision"]}' if "revision" in source else ""
        source_html = (f'<p>{escape(method)} · {escape(source["captured_at"])}{revision}<br>'
                       f'<a href="sheet-snapshot.json">用例快照</a> · SHA-256 {escape(source["sha256"])}</p>')
    if scope := run.get("selection"):
        modules = "、".join(scope["module"]) or "全部模块"
        priorities = "、".join(scope["priority"]) or "全部优先级"
        case_ids = "、".join(scope["case"])
        source_html += f'<p>测试范围　{escape(modules)} · {escape(priorities)}'
        if case_ids:
            source_html += f' · {escape(case_ids)}'
        source_html += '</p>'
    text = f"""<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Orca Windows 实窗回归</title>
<style>
body{{font:16px/1.55 system-ui,sans-serif;max-width:1000px;margin:32px auto;padding:0 24px;background:#f4f6fa;color:#232935}}
section{{margin:16px 0;padding:12px 20px;background:#fff;border:1px solid #d3d9e4;border-radius:8px;overflow-wrap:anywhere}}
li{{margin:12px 0}} li p{{margin:5px 0}} a{{color:#174689}} img{{display:block;max-width:min(480px,100%);height:auto;margin:8px 0}}
.passed{{color:#14643b}} .failed{{color:#a32424}} .blocked{{color:#815400}} .not_run{{color:#535d6f}}
</style></head><body>
<h1>Orca Windows 实窗回归</h1><section><h2>{summary}</h2><p>{escape(run['started_at'])}</p>
<p>{identity}</p><p>{escape(run['note'])}</p>{source_html}{changes}
<p><a href="run.json">用例与运行身份</a> · <a href="results.json">原始结果</a></p></section>
<section><h2>问题列表</h2>{issue_list}</section>{''.join(details)}</body></html>
"""
    write_text(directory / "index.html", text)
    return totals


def run_from_sheet(args, parser) -> int:
    from runner import EXIT_INCOMPLETE, dev_path, run
    from sheet_source import select

    scope = {"module": args.module, "priority": args.priority, "case": args.case}
    try:
        if args.sheet_snapshot is not None:
            snapshot = load_json(args.sheet_snapshot)
        else:
            from feishu_source import read_api
            snapshot = read_api(args.feishu)
        cases = select(snapshot, modules=args.module, priorities=args.priority, case_ids=args.case)
    except (OSError, ValueError, KeyError, TypeError) as error:
        if args.command == "select":
            parser.exit(EXIT_INCOMPLETE, f"GUI QA: {error}\n")
        directory = dev_path(args.run_dir, "evidence")
        prepare(directory, {}, None, f"飞书读取或用例校验失败 · {error}", selection=scope)
        print(directory / "index.html")
        return EXIT_INCOMPLETE
    if args.command == "select":
        rows = [{"id": case["id"], "module": case["worksheet"]["name"], "priority": case["worksheet"]["priority"],
                 "ready": not case["automation_blocked"], "reason": case["automation_blocked"]}
                for case in cases.values()]
        print(json.dumps(rows, ensure_ascii=False, indent=2))
        return 0
    if not cases:
        directory = dev_path(args.run_dir, "evidence")
        prepare(directory, {}, None, "当前范围没有选中已启用的用例", snapshot=snapshot, selection=scope)
        print(directory / "index.html")
        return EXIT_INCOMPLETE
    return run(args.run_dir, cases, args.fixtures, build=args.build, baseline=args.baseline,
               snapshot=snapshot, selection=scope)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("validate", help="Validate the case definitions and references")
    export = commands.add_parser("export", help="Regenerate CASE_INDEX.md")
    export.add_argument("--check", action="store_true", help="Detect a stale index")
    setup = commands.add_parser("prepare", help="Start a local evidence directory")
    setup.add_argument("run_dir", type=Path)
    setup.add_argument("--case", action="append", default=[], help="Select a case ID (repeatable)")
    setup.add_argument("--verify-runtime", action="store_true", help="Verify the current dev runtime and its source")
    setup.add_argument("--note", default="", help="Build or environment note")
    render = commands.add_parser("report", help="Validate results.json and update index.html")
    render.add_argument("run_dir", type=Path)
    render.add_argument("--baseline", type=Path, help="An earlier evidence directory to compare")
    execute = commands.add_parser("run", help="Execute selected cases on an interactive Windows desktop")
    execute.add_argument("run_dir", type=Path)
    execute.add_argument("--fixtures", required=True, type=Path, help="Local, pinned fixture manifest")
    preview = commands.add_parser("select", help="Preview the cases selected from a Feishu source")
    for command in (execute, preview):
        command.add_argument("--case", action="append", default=[], help="Select a case ID (repeatable)")
        command.add_argument("--module", action="append", default=[], help="Select a sheet title (repeatable)")
        command.add_argument("--priority", choices=("P0", "P1", "P2"), action="append", default=[])
        source = command.add_mutually_exclusive_group()
        source.add_argument("--sheet-snapshot", type=Path, help="Read a frozen Feishu sheet snapshot")
        source.add_argument("--feishu", nargs="?", const=ROOT / ".tmp/dev/gui-feishu.json", type=Path,
                            help="Read the shared workbook with its local configuration")
    execute.add_argument("--build", action="store_true", help="Prepare the runtime with dev.ps1 first")
    execute.add_argument("--baseline", type=Path, help="An earlier evidence directory to compare")
    digest = commands.add_parser("fixture-digest", help="Print the SHA-256 of a fixture input directory")
    digest.add_argument("directory", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "report":
            totals = report(args.run_dir, args.baseline)
            print(json.dumps(dict(totals)), args.run_dir.resolve() / "index.html")
            return 0
        if args.command == "fixture-digest":
            from runner import fixture_files
            print(content_id(fixture_files(args.directory)))
            return 0
        if args.command in ("run", "select"):
            if args.sheet_snapshot is not None or args.feishu is not None:
                return run_from_sheet(args, parser)
            if args.command == "select" or args.module or args.priority:
                parser.error("Use --sheet-snapshot or --feishu to select spreadsheet modules or priorities")
            from runner import run
            catalog = load_catalog()
            selected = {case_id: catalog[case_id] for case_id in args.case} if args.case else catalog
            return run(args.run_dir, selected, args.fixtures, build=args.build, baseline=args.baseline)
        catalog = load_catalog()
        if args.command == "validate":
            print(f"Validated {len(catalog)} GUI cases")
        elif args.command == "export":
            text = export_index(catalog)
            if args.check:
                if INDEX.read_text(encoding="utf-8") != text:
                    raise ValueError("CASE_INDEX.md is stale. Run python tests/gui/qa.py export.")
            else:
                write_text(INDEX, text)
            print(INDEX)
        else:
            selection = {case_id: catalog[case_id] for case_id in args.case} if args.case else catalog
            runtime, note = None, args.note
            if args.verify_runtime:
                try:
                    runtime = verify_runtime()
                except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
                    note = "\n".join(text for text in (note, f"运行树检查失败：{error}") if text)
            prepare(args.run_dir, selection, runtime, note)
            print(args.run_dir.resolve() / "index.html")
            return int(args.verify_runtime and runtime is None)
    except (OSError, ValueError, KeyError, SchemaError, subprocess.SubprocessError) as error:
        parser.exit(1, f"GUI QA: {error}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
