"""Execute catalog cases against the real Windows app and retain evidence."""
from __future__ import annotations

import contextlib
import hashlib
import os
from pathlib import Path, PurePosixPath
import re
import socket
import stat
import subprocess
import sys

import qa


class Blocked(Exception):
    """The test could not reach or observe the expected preconditions."""


class Failed(Exception):
    """The application violated a user-visible expectation."""


EXIT_FAILED = 1
EXIT_INCOMPLETE = 2
CASE_LIMIT = {"CRE-MODE-SWITCH-EXIT": 180, "WB-HISTORY-HANDOFF": 720, "SLICE-MULTICOLOR-3MF": 300}


def fixture_files(directory: Path) -> dict[str, str]:
    """Hash the input set, including names, without following filesystem links."""
    files = {}
    for root, dirs, names in os.walk(directory, followlinks=False):
        root = Path(root)
        for name in (*dirs, *names):
            path = root / name
            if getattr(path.lstat(), "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT or path.is_symlink():
                raise ValueError(f"Fixture contains a link: {path.relative_to(directory)}")
        for name in sorted(names):
            path = root / name
            if not path.is_file():
                raise ValueError(f"Fixture contains a non-file: {path.relative_to(directory)}")
            with path.open("rb") as stream:
                files[path.relative_to(directory).as_posix()] = hashlib.file_digest(stream, "sha256").hexdigest()
    if not files:
        raise ValueError("Fixture directory contains no files")
    return files


def bind_fixture(manifest: Path, fixture_id: str, sample_dir: Path) -> tuple[dict, str]:
    from shutil import copytree

    mapping = qa.load_json(manifest)
    if not isinstance(mapping, dict) or mapping.get("schema_version") != 1 or not isinstance(mapping.get("fixtures"), dict):
        raise Blocked("样本清单格式无效")
    fixture = mapping["fixtures"].get(fixture_id)
    if not isinstance(fixture, dict):
        raise Blocked(f"样本未绑定 · {fixture_id}")
    rel = fixture.get("directory")
    if not isinstance(rel, str) or not re.fullmatch(r"[A-Za-z0-9_/-]+", rel, flags=re.ASCII):
        raise Blocked(f"样本相对目录无效 · {fixture_id}")
    parts = PurePosixPath(rel)
    if parts.is_absolute() or not parts.parts:
        raise Blocked(f"样本相对目录无效 · {fixture_id}")
    root = manifest.resolve().parent
    source = root.joinpath(*parts.parts)
    if not source.is_dir() or source.resolve() != source:
        raise Blocked(f"样本目录缺失或指向链接 · {fixture_id}")
    expected = fixture.get("sha256")
    actual = qa.content_id(fixture_files(source))
    if expected != actual:
        raise Blocked(f"样本 SHA-256 不匹配 · {fixture_id} · 实际 {actual}")
    copytree(source, sample_dir)
    if qa.content_id(fixture_files(sample_dir)) != actual:
        raise Blocked(f"复制后的样本 SHA-256 不匹配 · {fixture_id}")
    return fixture, actual


def require_local_port() -> None:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.settimeout(1)
        if sock.connect_ex(("127.0.0.1", 18764)) == 0:
            raise Blocked("本地 AI 服务端口 18764 已占用")


def dev_path(path: Path, category: str) -> Path:
    directory = path.resolve()
    expected = (qa.ROOT / ".tmp/dev" / category).resolve()
    if directory == expected or not directory.is_relative_to(expected):
        raise ValueError(f"Expected a directory below {expected}")
    return directory


@contextlib.contextmanager
def file_lease(path: Path):
    # This is the same share-deny mode used by dev.ps1 for build.lock.
    import pywintypes
    import win32con
    import win32file
    try:
        handle = win32file.CreateFile(str(path), win32con.GENERIC_READ | win32con.GENERIC_WRITE, 0,
                                      None, win32con.OPEN_ALWAYS, win32con.FILE_ATTRIBUTE_NORMAL, None)
    except pywintypes.error as error:
        if error.winerror in (32, 33):
            raise Blocked(f"测试环境忙 · {path.name}") from error
        raise
    try:
        yield
    finally:
        handle.Close()


def blocked(message: str, evidence: list[str] | None = None) -> dict:
    return {"steps": [{"status": "blocked", "actual": message, "evidence": evidence or []}],
            "finding": {"confidence": "confirmed", "cause": message,
                        "recommendation": "检查测试前置条件", "fix": "恢复本轮的样本、桌面或运行文件",
                        "retest": "使用同一案例与样本重新执行"}}


def local_process_env():
    return {key: value for key, value in os.environ.items() if not key.upper().startswith("ORCA_QA_FEISHU_")}


def supervised_case(directory: Path, case_id: str, manifest: Path) -> dict:
    result = directory / "cases" / case_id
    result.mkdir(parents=True)
    log = result / "runner.log"
    command = [sys.executable, "-B", str(Path(__file__).resolve()), str(directory), case_id, str(manifest.resolve())]
    try:
        with log.open("wb") as capture:
            completed = subprocess.run(command, cwd=qa.ROOT, stdout=capture, stderr=subprocess.STDOUT,
                                       timeout=CASE_LIMIT.get(case_id, 600), env=local_process_env(),
                                       creationflags=subprocess.CREATE_NO_WINDOW)
    except subprocess.TimeoutExpired:
        receipt = result / "result.json"
        previous = qa.load_json(receipt) if receipt.is_file() else {"steps": []}
        previous["cleanup"] = "用例进程达到总时限，当前实例的进程组已结束"
        if previous["steps"] and previous["steps"][-1]["status"] != "passed":
            return previous
        next_step = len(previous["steps"])
        case = qa.load_json(directory / "run.json")["cases"][case_id]
        if next_step < len(case["steps"]):
            previous["steps"].append(blocked("用例达到总时限，驱动未返回", [log.relative_to(directory).as_posix()])["steps"][0])
        else:
            # Cleanup is required to qualify repeatable execution.
            previous["steps"][-1]["status"] = "blocked"
            previous["steps"][-1]["actual"] += " · 清理超过总时限"
        return previous
    receipt = result / "result.json"
    if completed.returncode or not receipt.is_file():
        failure = blocked(f"用例驱动提前结束 · 退出码 {completed.returncode}", [log.relative_to(directory).as_posix()])
        if receipt.is_file():
            previous = qa.load_json(receipt)
            if previous["steps"] and previous["steps"][-1]["status"] != "passed":
                previous["cleanup"] = "驱动提前结束，测试进程组已清理"
                return previous
            count = len(qa.load_json(directory / "run.json")["cases"][case_id]["steps"])
            if len(previous["steps"]) < count:
                failure["steps"] = previous["steps"] + failure["steps"]
            else:
                failure["steps"] = previous["steps"][:-1] + failure["steps"]
            for key in ("fixture_sha256", "fixture_binding_sha256"):
                if key in previous:
                    failure[key] = previous[key]
        return failure
    return qa.load_json(receipt)


def run_case(directory: Path, case_id: str, manifest: Path) -> None:
    """Private worker for one launched instance. The public entry point verifies its runtime."""
    from time import monotonic

    import pilot_actions
    from windows_driver import WindowsApp, require_desktop

    run = qa.load_json(directory / "run.json")
    case = run["cases"][case_id]
    evidence = directory / "cases" / case_id
    result_path = evidence / "result.json"
    result = {"steps": [], "cleanup": "尚未启动应用"}
    app = None
    try:
        require_desktop()
        require_local_port()
        fixture, digest = bind_fixture(manifest, case["fixture"], evidence / "sample")
        pilot_actions.verify_binding(case, evidence / "sample", fixture)
        result["fixture_sha256"] = digest
        result["fixture_binding_sha256"] = qa.content_id({key: value for key, value in fixture.items() if key != "directory"})
        qa.write_json(result_path, result)
        runtime = qa.ROOT / ".tmp/dev/run"
        sample = evidence / "sample"
        app = WindowsApp(runtime / run["runtime"]["executable"], sample / "profile", evidence)
        with app:
            context = pilot_actions.Pilot(app, fixture, sample)
            app.start()
            result["cleanup"] = "测试实例正在运行"
            for number, step in enumerate(case["steps"], 1):
                started = monotonic()
                status = "passed"
                try:
                    detail = context.step(step["action"], step["expect"])
                except Failed as error:
                    detail, status = str(error), "failed"
                except Blocked as error:
                    detail, status = str(error), "blocked"
                elapsed = round((monotonic() - started) * 1000)
                attachments = app.evidence(number, status, detail, directory)
                row = {"status": status, "actual": detail, "evidence": attachments, "elapsed_ms": elapsed}
                result["steps"].append(row)
                if status != "passed":
                    result["finding"] = {"confidence": "unknown" if status == "failed" else "suspected",
                                         "cause": detail, "recommendation": "先核对窗口截图和本轮日志",
                                         "fix": "确认失败步骤的状态后定位对应控件或原业务模块",
                                         "retest": case_id}
                qa.write_json(result_path, result)
                if status != "passed":
                    break
            result["cleanup"] = app.clean_close()
            if result["cleanup"] != "测试实例已正常退出" and result["steps"][-1]["status"] == "passed":
                last = result["steps"][-1]
                last["status"] = "blocked"
                last["actual"] += f" · {result['cleanup']}"
                last["evidence"] += app.evidence(len(result["steps"]), "cleanup", result["cleanup"], directory)
    except (Blocked, OSError, ValueError, KeyError) as error:
        if not result["steps"]:
            details = app.evidence(1, "blocked", str(error), directory) if app else []
            result.update(blocked(str(error), details))
        else:
            raise
    qa.write_json(result_path, result)


def run(directory: Path, cases: dict, manifest: Path, *, build: bool, baseline: Path | None,
        snapshot: dict | None = None, selection: dict | None = None) -> int:
    from pilot_actions import supports

    directory = dev_path(directory, "evidence")
    qa.prepare(directory, cases, None, "Windows 实窗自动回归", snapshot=snapshot, selection=selection)
    receipt_path = directory / "run.json"
    receipt = qa.load_json(receipt_path)
    runtimes = qa.ROOT / ".tmp/dev"
    results_path = directory / "results.json"
    results = {}
    try:
        if sys.platform != "win32":
            raise Blocked("实窗运行需要 Windows 交互桌面")
        from windows_driver import require_desktop

        for case_id, case in cases.items():
            if reason := case.get("automation_blocked"):
                results[case_id] = blocked(reason)
            elif case.get("execution") == "supervised":
                results[case_id] = blocked("本用例通过 prepare 和 report 登记监督实窗证据")
            elif not supports(case):
                results[case_id] = blocked("本用例或断言尚未接入实窗驱动")
        with file_lease(runtimes / "gui-qa.lock"):
            if build:
                with (directory / "build.log").open("wb") as log:
                    command = ["pwsh.exe", "-NoLogo", "-NoProfile", "-NonInteractive", "-File",
                               str(qa.ROOT / "dev.ps1"), "Run", "-NoLaunch"]
                    completed = subprocess.run(command, cwd=qa.ROOT, stdout=log, stderr=subprocess.STDOUT,
                                               env=local_process_env(), creationflags=subprocess.CREATE_NO_WINDOW)
                if completed.returncode:
                    raise Blocked(f"Windows 构建未完成 · 退出码 {completed.returncode} · build.log")
            with file_lease(runtimes / "build.lock"):
                receipt["runtime"] = qa.verify_runtime()
                receipt["build_log"] = "build.log" if build else ""
                qa.write_json(receipt_path, receipt)
                require_desktop()
                for case_id in cases:
                    if case_id not in results:
                        print(f"[GUI QA] {case_id}", flush=True)
                        results[case_id] = supervised_case(directory, case_id, manifest)
                        qa.write_json(results_path, results)
                        qa.report(directory, baseline)
    except (Blocked, OSError, ValueError, subprocess.SubprocessError, ImportError) as error:
        receipt["note"] += f" · {error}"
        for case_id in cases:
            results.setdefault(case_id, blocked(str(error), ["build.log"] if build and (directory / "build.log").is_file() else []))
        qa.write_json(receipt_path, receipt)
    qa.write_json(results_path, results)
    counts = qa.report(directory, baseline)
    print(directory / "index.html")
    if counts["failed"]:
        return EXIT_FAILED
    return EXIT_INCOMPLETE if counts["blocked"] or counts["not_run"] else 0


if __name__ == "__main__":
    sys.modules["runner"] = sys.modules[__name__]
    run_case(Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3]))
