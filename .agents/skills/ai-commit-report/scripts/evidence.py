"""Store local chat excerpts and reviews associated with Git snapshots."""

from contextlib import contextmanager, closing
import json
import re
import sqlite3
from uuid import uuid4


ITEM_STATES = {
    "agreed": "已约定", "proposed": "待确认", "declined": "未采纳",
    "deferred": "已延期", "cancelled": "已取消", "superseded": "已替代",
}
FINDINGS = {
    "met": "已实现", "partial": "部分实现", "missing": "未实现", "different": "与要求有偏差",
    "unknown": "证据不足", "later": "其他约定批次",
}
CHANGE_TYPES = {
    "agreed": "对应约定", "support": "必要配套", "extra": "超出讨论",
    "preexisting": "已有改动", "unknown": "范围待核实",
}
IDENTITY_FIELDS = ("base", "tree", "digest")
SCHEMA = """
CREATE TABLE IF NOT EXISTS records (id TEXT PRIMARY KEY, title TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS events (
    revision INTEGER PRIMARY KEY, record TEXT NOT NULL, session TEXT NOT NULL, event TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS events_by_record ON events (record, revision);
CREATE INDEX IF NOT EXISTS events_by_session ON events (session, record);
CREATE TABLE IF NOT EXISTS drafts (record TEXT PRIMARY KEY, review TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS commits (
    sha TEXT PRIMARY KEY, record TEXT NOT NULL, revision INTEGER NOT NULL, review TEXT,
    notice TEXT
);
"""


def db_path(folder):
    return folder / "evidence.sqlite3"


@contextmanager
def store(folder, write=False):
    if write:
        folder.mkdir(parents=True, exist_ok=True)
    path = db_path(folder)
    if not write and not path.is_file():
        yield None
        return
    mode = "rwc" if write else "ro"
    with closing(sqlite3.connect(f"{path.as_uri()}?mode={mode}", uri=True)) as db:
        if write:
            db.executescript(SCHEMA)
            db.execute("BEGIN IMMEDIATE")
        with db:
            yield db


def checked_text(value, label):
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"{label} 需要非空文本")
    return value


def identifier(value, label):
    if not isinstance(value, str) or not re.fullmatch(r"[A-Za-z0-9_-]{1,80}", value):
        raise ValueError(f"{label} 需要由字母、数字、下划线或连字符组成")
    return value


def entries(value, label):
    if not isinstance(value, list) or not all(isinstance(entry, dict) for entry in value):
        raise ValueError(f"{label} 需要 JSON 对象数组")
    return value


def refs(value, allowed, label):
    if not isinstance(value, list) or not all(isinstance(ref, str) and ref in allowed for ref in value):
        raise ValueError(f"{label} 包含不存在的引用")
    return list(dict.fromkeys(value))


def records(db, session):
    if db is None:
        return []
    if not session:
        rows = db.execute("SELECT id, title FROM records ORDER BY rowid DESC")
    else:
        rows = db.execute(
            "SELECT id, title FROM records WHERE id IN "
            "(SELECT record FROM events WHERE session=?) ORDER BY rowid DESC", (session,),
        )
    return [{"record": key, "title": title} for key, title in rows]


def history(db, record, revision=None):
    if db is None or not record:
        return None
    title = db.execute("SELECT title FROM records WHERE id=?", (record,)).fetchone()
    if title is None:
        return None
    sql = "SELECT revision, session, event FROM events WHERE record=?"
    rows = (db.execute(f"{sql} ORDER BY revision", (record,)) if revision is None else
            db.execute(f"{sql} AND revision<=? ORDER BY revision", (record, revision)))
    events, effective_items = [], {}
    for number, session, payload in rows:
        event = {"revision": number, "session": session, **json.loads(payload)}
        events.append(event)
        effective_items.update((item["id"], item) for item in event["items"])
    return {
        "record": record, "title": title[0], "revision": events[-1]["revision"] if events else 0,
        "events": events, "items": list(effective_items.values()),
    }


def quotes_in(chat):
    return {quote["id"] for event in chat["events"] for quote in event["quotes"]}


def append(db, record, session, turn, payload):
    chat = history(db, record)
    if record and chat is None:
        raise ValueError(f"找不到本地记录 {record}")
    known_quotes = quotes_in(chat) if chat else set()
    quotes, items = [], []
    for quote in entries(payload.get("quotes", []), "quotes"):
        key = identifier(quote.get("id"), "摘录 ID")
        role = quote.get("role")
        if key in known_quotes or role not in ("user", "codex"):
            raise ValueError(f"摘录 {key} 重复或角色无效")
        known_quotes.add(key)
        cleaned = {"id": key, "role": role, "text": checked_text(quote.get("text"), f"摘录 {key}")}
        if quote.get("message"):
            cleaned["message"] = identifier(quote["message"], "消息 ID")
        quotes.append(cleaned)
    item_keys = set()
    for item in entries(payload.get("items", []), "items"):
        key = identifier(item.get("id"), "约定 ID")
        state = item.get("state")
        sources = refs(item.get("quotes"), known_quotes, f"{key} 的原话")
        if key in item_keys or not isinstance(state, str) or state not in ITEM_STATES or not sources:
            raise ValueError(f"约定 {key} 需要唯一 ID、有效状态和原话")
        item_keys.add(key)
        items.append({"id": key, "state": state, "quotes": sources,
                      "text": checked_text(item.get("text"), f"约定 {key}")})
    if not quotes and not items:
        raise ValueError("请提供新的摘录或约定变更")
    if not record:
        record = str(uuid4())
        db.execute("INSERT INTO records VALUES (?,?)",
                   (record, checked_text(payload.get("title"), "聊天记录标题")))
    event = {"turn": turn, "quotes": quotes, "items": items}
    cursor = db.execute("INSERT INTO events (record, session, event) VALUES (?,?,?)",
                        (record, session, json.dumps(event, ensure_ascii=False)))
    return {"record": record, "revision": cursor.lastrowid}


def identity(review):
    return tuple(review.get(key) for key in IDENTITY_FIELDS)


def verify_review(payload, chat, description, changes):
    if identity(payload) != identity(description):
        raise ValueError("暂存或提交的父提交、文件树或差异已变化，请重新查看 inspect")
    if payload.get("revision") != chat["revision"]:
        raise ValueError("聊天记录已追加，请按最新原话重新核对")
    batch = payload.get("batch", "")
    if not isinstance(batch, str):
        raise ValueError("batch 需要使用文本")
    items = {item["id"]: item for item in chat["items"]}
    agreed = {key for key, item in items.items() if item["state"] == "agreed"}
    required = {anchor for file in changes for anchor in file.anchors()}
    allowed = required | {file.id for file in changes}
    quotes = quotes_in(chat)
    findings, groups = [], []
    unreviewed = set(agreed)
    for finding in entries(payload.get("requirements"), "requirements"):
        key = identifier(finding.get("id"), "核对事项 ID")
        status = finding.get("status")
        links = refs(finding.get("evidence", []), allowed, f"{key} 的差异证据")
        sources = refs(finding.get("quotes", []), quotes, f"{key} 的额外原话")
        if key not in unreviewed or not isinstance(status, str) or status not in FINDINGS:
            raise ValueError(f"{key} 必须是尚未核对的已约定事项，且结论有效")
        if status in ("met", "partial", "different") and not links:
            raise ValueError(f"{key} 需要差异证据")
        if status == "later" and not sources:
            raise ValueError(f"{key} 需要分批约定的原话")
        unreviewed.remove(key)
        findings.append({"id": key, "status": status, "evidence": links, "quotes": sources,
                         "finding": checked_text(finding.get("finding"), f"{key} 的结论")})
    if unreviewed:
        raise ValueError("还需核对已约定事项 " + "、".join(sorted(unreviewed)))
    ungrouped = set(required)
    for group in entries(payload.get("changes"), "changes"):
        status = group.get("status")
        links = refs(group.get("evidence"), allowed, "实际改动的差异证据")
        linked_items = refs(group.get("items", []), items, "实际改动对应的事项")
        if not isinstance(status, str) or status not in CHANGE_TYPES or not links:
            raise ValueError("每组实际改动需要有效分类和差异证据")
        if status in ("agreed", "support") and not agreed.intersection(linked_items):
            raise ValueError("对应约定和必要配套的改动需要关联已约定事项")
        ungrouped.difference_update(links)
        groups.append({"status": status, "evidence": links, "items": linked_items, **{
            key: checked_text(group.get(key), f"实际改动的 {key}")
            for key in ("what", "before", "after", "reason")
        }})
    if ungrouped:
        raise ValueError("尚未反查的 Git 差异 " + "、".join(sorted(ungrouped)))
    return {**{key: description[key] for key in IDENTITY_FIELDS}, "revision": chat["revision"],
            "batch": batch, "requirements": findings, "changes": groups}


def save_review(db, record, review, sha=None):
    data = json.dumps(review, ensure_ascii=False)
    if sha:
        db.execute("INSERT OR REPLACE INTO commits VALUES (?,?,?,?,NULL)",
                   (sha, record, review["revision"], data))
    else:
        db.execute("INSERT OR REPLACE INTO drafts VALUES (?,?)", (record, data))


def bind_commit(db, sha, record, description, explicit=False):
    saved = db.execute("SELECT record, revision, review, notice FROM commits WHERE sha=?",
                       (sha,)).fetchone()
    if saved and (not explicit or saved[0] == record):
        record, revision, review, notice = saved
        assessment = json.loads(review) if review else None
        return history(db, record, revision), assessment, notice

    chat = history(db, record)
    if chat is None:
        return None, None, ""
    draft = db.execute("SELECT review FROM drafts WHERE record=?", (record,)).fetchone()
    assessment = json.loads(draft[0]) if draft else None
    notice = None
    if assessment and (identity(assessment) != identity(description) or
                       assessment["revision"] != chat["revision"]):
        assessment = None
        notice = "实际提交、父提交或聊天版本与暂存时的核对有差异。"
    db.execute("INSERT OR REPLACE INTO commits VALUES (?,?,?,?,?)",
               (sha, record, chat["revision"], json.dumps(assessment) if assessment else None, notice))
    return chat, assessment, notice
