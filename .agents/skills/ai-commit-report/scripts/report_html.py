"""Render a self-contained, offline report from validated evidence."""

from html import escape
from pathlib import Path
from string import Template
from tempfile import NamedTemporaryFile

from evidence import CHANGE_TYPES, FINDINGS, ITEM_STATES


FILE_TYPES = {
    "A": "新增", "D": "删除", "M": "修改", "R": "重命名", "C": "复制", "T": "类型变化",
}
MATERIAL_GAPS = {"partial", "missing", "different"}


def file_name(file):
    if file.old_path != file.new_path:
        return f"{file.old_path} → {file.new_path}"
    return file.new_path


def line_range(span):
    start, count = span
    if count == 0:
        return "∅"
    return str(start) if count == 1 else f"{start}–{start + count - 1}"


def link(anchor, text):
    return f'<a href="#{escape(anchor)}">{escape(text)}</a>'


def links(label, anchors, labels, prefix=""):
    if not anchors:
        return ""
    refs = "".join(link(prefix + key, labels[key]) for key in anchors)
    return f'<p class="references"><span>{label}</span>{refs}</p>'


def badge(status, labels):
    return f'<span class="badge {status}">{labels[status]}</span>'


def quote_label(quote):
    role = "用户原话" if quote["role"] == "user" else "Codex 原话"
    excerpt = " ".join(quote["text"].split())
    preview = excerpt[:28] + ("…" if len(excerpt) > 28 else "")
    return f"{role} · {preview}"


def overview(chat, review, notice):
    if chat is None:
        return ('<div class="pending"><strong>待关联聊天</strong>'
                '<p>已提取本次提交的代码差异。关联本机聊天记录后即可补核对。</p></div>')
    if review is None:
        detail = notice or "已关联聊天记录，待根据这笔实际提交逐项核对。"
        return f'<div class="pending"><strong>待核对</strong><p>{escape(detail)}</p></div>'

    gaps = [(index, item) for index, item in enumerate(review["requirements"], 1)
            if item["status"] in MATERIAL_GAPS]
    extras = [(index, group) for index, group in enumerate(review["changes"], 1)
              if group["status"] == "extra"]
    uncertain = sum(item["status"] == "unknown" for item in review["requirements"])
    uncertain += sum(group["status"] == "unknown" for group in review["changes"])
    stats = "".join(
        f'<div class="stat {kind}"><dt>{label}</dt><dd>{count}</dd></div>'
        for kind, label, count in (("gap", "要求落实有差距", len(gaps)),
                                   ("extra", "超出讨论", len(extras)),
                                   ("unknown", "待核实", uncertain))
    )
    notes = []
    for index, row in gaps:
        notes.append(f'<li>{badge(row["status"], FINDINGS)} '
                     f'{link(f"requirement-{index}", row["finding"])}</li>')
    for index, row in extras:
        notes.append(f'<li>{badge(row["status"], CHANGE_TYPES)} '
                     f'{link(f"change-{index}", row["what"])}'
                     f'<span class="reason">{escape(row["reason"])}</span></li>')
    return f'<dl class="stats">{stats}</dl>' + (f'<ul class="gap-list">{"".join(notes)}</ul>' if notes else "")


def review_sections(chat, review, changes):
    if review is None:
        return ""
    items = {item["id"]: item for item in chat["items"]}
    labels = {file.id: file_name(file) for file in changes}
    for file in changes:
        for hunk in file.hunks:
            labels[hunk.id] = (f"{file_name(file)} · 前 {line_range(hunk.before)}"
                               f" / 后 {line_range(hunk.after)}")
    quote_labels = {quote["id"]: quote_label(quote)
                    for event in chat["events"] for quote in event["quotes"]}
    requirement_labels = {}
    findings = []
    for index, verdict in enumerate(review["requirements"], 1):
        item = items[verdict["id"]]
        requirement_labels[item["id"]] = (f"requirement-{index}", item["text"])
        sources = list(dict.fromkeys(item["quotes"] + verdict["quotes"]))
        findings.append(f"""
        <article id="requirement-{index}" class="review-card">
          <h3>{escape(item["text"])}</h3>
          {badge(verdict["status"], FINDINGS)}
          <p>{escape(verdict["finding"])}</p>
          {links("聊天证据", sources, quote_labels, "quote-")}
          {links("代码证据", verdict["evidence"], labels)}
        </article>""")
    groups = []
    for index, group in enumerate(review["changes"], 1):
        related = "".join(
            link(*requirement_labels[key]) if key in requirement_labels
            else link(f'quote-{items[key]["quotes"][-1]}',
                      f'{ITEM_STATES[items[key]["state"]]} · {items[key]["text"]}')
            for key in group["items"]
        )
        related = f'<p class="references"><span>对应事项</span>{related}</p>' if related else ""
        groups.append(f"""
        <article id="change-{index}" class="review-card">
          <h3>{escape(group["what"])}</h3>
          {badge(group["status"], CHANGE_TYPES)}
          <dl class="comparison">
            <div><dt>修改前</dt><dd>{escape(group["before"])}</dd></div>
            <div><dt>修改后</dt><dd>{escape(group["after"])}</dd></div>
          </dl>
          <p>{escape(group["reason"])}</p>
          {related}
          {links("代码证据", group["evidence"], labels)}
        </article>""")
    batch = f'<p class="batch">本笔范围　{escape(review["batch"])}</p>' if review["batch"] else ""
    return f"""
      <section id="requirements"><h2>需求逐项核对</h2>{batch}
        {''.join(findings) or '<p class="empty">当前记录没有已约定的事项。</p>'}
      </section>
      <section id="changes"><h2>实际改动反查</h2>
        {''.join(groups) or '<p class="empty">本次提交没有文件差异。</p>'}
      </section>"""


def chat_section(chat):
    if chat is None:
        return ""
    timeline = []
    for event in chat["events"]:
        excerpt = []
        for quote in event["quotes"]:
            role = "用户原话" if quote["role"] == "user" else "Codex 原话"
            source = " · ".join(value for value in (event["session"], event["turn"], quote.get("message")) if value)
            excerpt.append(f"""
            <article id="quote-{quote["id"]}" class="quote">
              <h3>{role}</h3>
              <blockquote>{escape(quote["text"])}</blockquote>
              {f'<p class="source">{escape(source)}</p>' if source else ''}
            </article>""")
        decisions = "".join(f'<li>{badge(item["state"], ITEM_STATES)} {escape(item["text"])}</li>'
                            for item in event["items"])
        if decisions:
            excerpt.append(f'<ul class="decisions">{decisions}</ul>')
        timeline.append(f'<div class="event">{"".join(excerpt)}</div>')
    return f"""
      <section id="chat"><h2>聊天摘录与决定</h2>
        <details><summary>{escape(chat["title"])} <span>记录版本 {chat["revision"]}</span></summary>
          <div class="timeline">
            <p class="source">本机记录 <code>{escape(chat["record"])}</code></p>
            {"".join(timeline)}
          </div>
        </details>
      </section>"""


def cell(row):
    if row is None:
        return '<div class="code-row blank" aria-hidden="true"></div>'
    number, content, status, *no_newline = row
    end = '<span class="no-newline" title="行末无换行">∅</span>' if no_newline else ""
    return (f'<div class="code-row {status}"><span class="line">{number}</span>'
            f'<code>{escape(content.replace(chr(13), "␍"))}{end}</code></div>')


def file_section(file):
    title = FILE_TYPES.get(file.status[0], file.status)
    if file.binary:
        title += " · 二进制"
    if "160000" in (file.old_mode, file.new_mode):
        title += " · 子模块"
    modes = ""
    if file.old_mode != file.new_mode:
        modes = f'<p class="technical">文件模式 <code>{file.old_mode} → {file.new_mode}</code></p>'
    objects = ""
    if file.binary:
        objects = (f'<p class="technical">Git 对象 <code>{file.old_object}</code>'
                   f' → <code>{file.new_object}</code></p>')
    hunks = []
    for hunk in file.hunks:
        left = "".join(cell(before) for before, _ in hunk.rows)
        right = "".join(cell(after) for _, after in hunk.rows)
        hunks.append(f"""
        <div id="{hunk.id}" class="hunk">
          <div class="hunk-label">前 {line_range(hunk.before)} / 后 {line_range(hunk.after)}</div>
          <div class="code-sides">
            <div class="code-side"><h3>修改前</h3>{left}</div>
            <div class="code-side"><h3>修改后</h3>{right}</div>
          </div>
        </div>""")
    return f"""
      <details id="{file.id}" class="file-change">
        <summary><span class="filename">{escape(file_name(file))}</span><span>{escape(title)}</span></summary>
        {modes}{objects}{''.join(hunks)}
      </details>"""


def diff_section(changes):
    if not changes:
        return '<section id="diff"><h2>代码前后对比</h2><p class="empty">本次提交没有文件差异。</p></section>'
    files = "".join(file_section(file) for file in changes)
    directory = "".join(f'<li>{link(file.id, file_name(file))}</li>' for file in changes)
    return f"""
      <section id="diff">
        <h2>代码前后对比 <span class="file-count">{len(changes)} 个文件</span></h2>
        <details class="file-index"><summary>文件目录</summary><ul>{directory}</ul></details>
        {files}
      </section>"""


def write_report(folder, snapshot, changes, chat, review, notice):
    template_path = Path(__file__).resolve().parent.parent / "assets" / "report.html"
    template = Template(template_path.read_text(encoding="utf-8"))
    navigation = []
    if review:
        navigation.extend((("requirements", "需求核对"), ("changes", "改动反查")))
    if chat:
        navigation.append(("chat", "聊天摘录"))
    navigation.append(("diff", "代码对比"))
    page = template.substitute(
        subject=escape(snapshot.subject or "无提交主题"), commit=escape(snapshot.commit),
        date=escape(snapshot.date.replace("T", " ")), base=escape(snapshot.base or "空树"),
        nav="".join(link(anchor, label) for anchor, label in navigation),
        overview=overview(chat, review, notice), review=review_sections(chat, review, changes),
        chat=chat_section(chat), diff=diff_section(changes),
    )
    folder.mkdir(parents=True, exist_ok=True)
    report = folder / f"{snapshot.commit}.html"
    with NamedTemporaryFile(mode="w", encoding="utf-8", dir=folder, delete=False) as output:
        temporary = Path(output.name)
    try:
        temporary.write_text(page, encoding="utf-8")
        temporary.replace(report)
    finally:
        temporary.unlink(missing_ok=True)
    return report
