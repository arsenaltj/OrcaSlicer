#!/usr/bin/env python3
"""Record chat evidence and report on a local Git commit."""

import argparse
import json
import os
from pathlib import Path
import sqlite3
import sys

import evidence
import git_changes


SKILL = Path(__file__).resolve().parent.parent
LOCAL = Path(".tmp", "ai-commit-reports")
SCRIPT = ".agents/skills/ai-commit-report/scripts/commit_report.py"


def read_json(filename="-"):
    data = sys.stdin.buffer.read() if filename == "-" else Path(filename).read_bytes()
    payload = json.loads(data.decode("utf-8-sig"))
    if not isinstance(payload, dict):
        raise ValueError("输入需要一个 JSON 对象")
    return payload


def print_json(data):
    print(json.dumps(data, ensure_ascii=False, indent=2))


def install_hook(repository):
    integration = f'python "{SCRIPT}" post-commit'
    location = git_changes.git("config", "--get", "core.hooksPath", cwd=repository, check=False)
    if location.returncode != 1:
        raise ValueError(f"保留自定义 Git hooksPath。可在现有 post-commit 末尾接入 {integration}")
    path = Path(git_changes.decode(git_changes.git(
        "rev-parse", "--path-format=absolute", "--git-path", "hooks/post-commit", cwd=repository,
    ).stdout).rstrip("\r\n"))
    payload = (SKILL / "assets" / "post-commit.sh").read_bytes()
    path.parent.mkdir(parents=True, exist_ok=True)
    try:
        with path.open("xb") as hook:
            hook.write(payload)
    except FileExistsError:
        if path.is_symlink() or not path.is_file() or path.read_bytes() != payload:
            raise ValueError(f"保留已有钩子 {path}。可在末尾接入 {integration}") from None
    path.chmod(path.stat().st_mode | 0o111)
    print(path)


def codex_context():
    event = read_json()
    name = event.get("hook_event_name")
    session = event.get("session_id")
    if name not in ("UserPromptSubmit", "SessionStart") or not session:
        return
    repository = git_changes.root(event.get("cwd"))
    with evidence.store(repository / LOCAL) as db:
        current = evidence.records(db, session)
    lines = [f"OrcaSlicer 聊天核对。会话 {session}。"]
    if event.get("turn_id"):
        lines.append(f"本轮 {event['turn_id']}。")
    if current:
        # Pass only local record IDs here. The skill reads the relevant excerpts when needed.
        lines.append("本工作树的记录 " + "、".join(record["record"] for record in current) + "。")
    if event.get("permission_mode") == "plan":
        lines.append("仅规划时保留本轮相关原话，进入执行后补录。")
    lines.append("涉及代码修改的讨论按 ai-commit-report 技能留痕。")
    # The Windows PowerShell wrapper can transcode native stdout.
    print(json.dumps({"hookSpecificOutput": {"hookEventName": name, "additionalContext": "\n".join(lines)}}))


def snapshot_for(repository, options):
    if options.commit:
        return git_changes.committed(repository, options.commit)
    return git_changes.staged(repository, options.amend)


def unique_trailer(snapshot, key):
    values = snapshot.trailers.get(key, ())
    return next(iter(values)) if len(values) == 1 else None


def render(repository, snapshot, record=None, explicit=False, prepared=None):
    from report_html import write_report

    folder = repository / LOCAL
    digest, changes = prepared or git_changes.differences(repository, snapshot)
    description = git_changes.describe(snapshot, digest, changes)
    requested = record or unique_trailer(snapshot, "ai-report-record")
    with evidence.store(folder, write=True) as db:
        if explicit and evidence.history(db, requested) is None:
            raise ValueError(f"找不到本地记录 {requested}")
        chat, review, notice = evidence.bind_commit(db, snapshot.commit, requested, description, explicit)
        if review and evidence.identity(review) != evidence.identity(description):
            review = None
            notice = "当前 Git 差异与已保存的核对证据有差异。"
        report = write_report(folder, snapshot, changes, chat, review, notice)
    print(report)


def parser():
    cli = argparse.ArgumentParser(description=__doc__)
    sub = cli.add_subparsers(dest="command", required=True)
    record = sub.add_parser("record", help="追加聊天摘录或约定")
    record.add_argument("--record")
    record.add_argument("--session", default=os.environ.get("CODEX_THREAD_ID", ""))
    record.add_argument("--turn", default="")
    record.add_argument("--file", default="-")
    sub.add_parser("records", help="列出本地的聊天记录").add_argument(
        "--session", default=os.environ.get("CODEX_THREAD_ID", ""),
    )
    sub.add_parser("show", help="读取原话和约定历史").add_argument("--record", required=True)
    for command, help_text in (("inspect", "获取真实 Git 差异的证据 ID"),
                               ("review", "核对聊天约定和实际改动")):
        step = sub.add_parser(command, help=help_text)
        revision = step.add_mutually_exclusive_group()
        revision.add_argument("--commit")
        revision.add_argument("--amend", action="store_true")
        if command == "review":
            step.add_argument("--record", required=True)
            step.add_argument("--file", default="-")
    for command, help_text in (("render", "按 SHA 生成或关联报告"),
                               ("post-commit", "Git 钩子使用的报告入口")):
        step = sub.add_parser(command, help=help_text)
        step.add_argument("--commit", default="HEAD")
        if command == "render":
            step.add_argument("--record")
    sub.add_parser("install-hook", help="安装本仓库的 Git post-commit")
    sub.add_parser("codex-hook", help="给 Codex 提供本机聊天记录的标识")
    return cli


def run(options):
    command = options.command
    if command == "codex-hook":
        codex_context()
        return

    repository = git_changes.root()
    folder = repository / LOCAL
    if command == "install-hook":
        install_hook(repository)
    elif command == "record":
        payload = read_json(options.file)
        with evidence.store(folder, write=True) as db:
            result = evidence.append(db, options.record, options.session, options.turn, payload)
        print_json(result)
    elif command in ("show", "records"):
        with evidence.store(folder) as db:
            if command == "records":
                print_json(evidence.records(db, options.session))
            else:
                chat = evidence.history(db, options.record)
                if chat is None:
                    raise ValueError(f"找不到本地记录 {options.record}")
                print_json(chat)
    elif command in ("render", "post-commit"):
        snapshot = git_changes.committed(repository, options.commit)
        marked = any(value.casefold() == "yes" for value in snapshot.trailers.get("ai-assisted", ()))
        if command == "render" or marked:
            record = getattr(options, "record", None)
            render(repository, snapshot, record, explicit=record is not None)
    else:
        snapshot = snapshot_for(repository, options)
        digest, changes = git_changes.differences(repository, snapshot)
        description = git_changes.describe(snapshot, digest, changes)
        if command == "inspect":
            print_json(description)
            return
        payload = read_json(options.file)
        revision = payload.get("revision")
        if type(revision) is not int or revision <= 0:
            raise ValueError("revision 需要使用 show 输出的正整数版本")
        with evidence.store(folder, write=True) as db:
            chat = evidence.history(db, options.record, revision if snapshot.commit else None)
            if chat is None:
                raise ValueError(f"找不到本地记录 {options.record}")
            review = evidence.verify_review(payload, chat, description, changes)
            evidence.save_review(db, options.record, review, snapshot.commit)
        if snapshot.commit:
            render(repository, snapshot, options.record, explicit=True, prepared=(digest, changes))
        else:
            print_json({"record": options.record, **{key: review[key] for key in evidence.IDENTITY_FIELDS}})


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
    options = parser().parse_args()
    try:
        run(options)
    except (OSError, ValueError, sqlite3.Error) as error:
        print(f"AI 提交报告 | {error}", file=sys.stderr)
        if options.command == "post-commit":
            print(f"可运行 {SCRIPT} render --commit {options.commit} 补生成。", file=sys.stderr)
            return 0
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
