"""Read staged and committed Git objects for the local change report."""

from dataclasses import dataclass, field
from hashlib import sha256
from itertools import zip_longest
from pathlib import Path
import os
import re
import subprocess


def decode(raw):
    return raw.decode("utf-8", errors="backslashreplace")


def git(*args, cwd=None, check=True, data=None, env=None):
    result = subprocess.run(
        ("git", *args), cwd=cwd, env=env, input=data, capture_output=True, check=False
    )
    if check and result.returncode:
        raise ValueError(decode(result.stderr).strip() or f"Git failed: {args[0]}")
    return result


def root(cwd=None):
    return Path(decode(git("rev-parse", "--show-toplevel", cwd=cwd).stdout).rstrip("\r\n"))


@dataclass(frozen=True)
class Snapshot:
    base: str | None
    tree: str
    commit: str | None = None
    date: str = ""
    subject: str = ""
    trailers: dict = field(default_factory=dict)


def committed(repository, revision):
    oid = git("rev-parse", "--verify", "--end-of-options", f"{revision}^{{commit}}",
              cwd=repository).stdout.strip().decode("ascii")
    fields = git(
        "show", "-s", "--no-show-signature", "--encoding=UTF-8",
        "--format=format:%P%x00%T%x00%cI%x00%s%x00"
        "%(trailers:only,unfold,key=AI-Assisted,key=AI-Report-Record)",
        oid, "--", cwd=repository,
    ).stdout.split(b"\0", 4)
    parents, tree, date, subject, footer = map(decode, fields)
    trailers = {}
    for line in footer.splitlines():
        name, _, value = line.partition(":")
        trailers.setdefault(name.casefold(), set()).add(value.strip())
    return Snapshot(parents.partition(" ")[0] or None, tree, oid, date, subject, trailers)


def staged(repository, amend=False):
    if amend:
        base = committed(repository, "HEAD").base
    else:
        head = git("rev-parse", "--verify", "-q", "HEAD", check=False, cwd=repository)
        if head.returncode not in (0, 1):
            raise ValueError(decode(head.stderr).strip())
        base = head.stdout.strip().decode("ascii") or None
    tree = git("write-tree", cwd=repository).stdout.strip().decode("ascii")
    return Snapshot(base, tree)


HUNK = re.compile(rb"^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@")


@dataclass
class Hunk:
    id: str
    before: tuple[int, int]
    after: tuple[int, int]
    rows: list


@dataclass
class FileChange:
    id: str
    status: str
    old_path: str
    new_path: str
    old_mode: str
    new_mode: str
    old_object: str
    new_object: str
    binary: bool = False
    hunks: list[Hunk] = field(default_factory=list)

    def anchors(self):
        anchors = [hunk.id for hunk in self.hunks]
        if not self.hunks or self.status[0] in "RC" or self.old_mode != self.new_mode:
            anchors.insert(0, self.id)
        return anchors


def read_hunks(lines, change):
    # Collect adjacent removals and additions so their rows stay aligned in the report.
    hunk = None
    removed, added = [], []
    old_number = new_number = 0
    for line in lines:
        header = HUNK.match(line)
        if header:
            if hunk:
                hunk.rows.extend(zip_longest(removed, added))
            removed, added = [], []
            old, old_count, new, new_count = header.groups()
            old_number, new_number = int(old), int(new)
            hunk = Hunk(f"{change.id}-h{len(change.hunks) + 1}",
                        (old_number, int(old_count or 1)), (new_number, int(new_count or 1)), [])
            change.hunks.append(hunk)
        elif hunk is None:
            change.binary |= line.startswith((b"Binary files ", b"GIT binary patch"))
        elif line[:1] == b"-":
            removed.append((old_number, decode(line[1:]), "removed"))
            old_number += 1
        elif line[:1] == b"+":
            added.append((new_number, decode(line[1:]), "added"))
            new_number += 1
        elif line[:1] == b" ":
            hunk.rows.extend(zip_longest(removed, added))
            removed, added = [], []
            content = decode(line[1:])
            hunk.rows.append(((old_number, content, "context"), (new_number, content, "context")))
            old_number += 1
            new_number += 1
        elif line.startswith(b"\\ "):
            # Git emits this annotation immediately after the affected line.
            target = added if added else removed
            if target:
                number, content, status = target[-1]
                target[-1] = (number, content, status, True)
            elif hunk.rows:
                left, right = hunk.rows[-1]
                hunk.rows[-1] = ((*left, True), (*right, True))
    if hunk:
        hunk.rows.extend(zip_longest(removed, added))


def differences(repository, snapshot):
    base = snapshot.base
    if not base:
        base = git("mktree", cwd=repository, data=b"").stdout.strip().decode("ascii")
    # Use attributes from the target tree and suppress diff drivers that execute programs.
    environment = {**os.environ, "GIT_ATTR_SOURCE": snapshot.tree, "LC_ALL": "C"}
    patch = git(
        "-c", "diff.suppressBlankEmpty=false", "-c", "core.quotePath=true",
        "diff", "--patch-with-raw", "-z", "--no-abbrev", "--full-index", "--no-color",
        "--no-ext-diff", "--no-textconv", "--no-relative", "--find-renames=50%",
        "--diff-algorithm=myers", "--no-indent-heuristic", "-O/dev/null",
        "--unified=3", "--inter-hunk-context=0", "--src-prefix=a/", "--dst-prefix=b/",
        "--output-indicator-new=+", "--output-indicator-old=-", "--output-indicator-context= ",
        "--submodule=short", "--ignore-submodules=none", base, snapshot.tree, "--",
        cwd=repository, env=environment,
    ).stdout
    digest = sha256(patch).hexdigest()
    if not patch:
        return digest, []

    raw, separator, sections = patch.partition(b"\0\0")
    if not separator:
        raise ValueError("Git 字节差异缺少文件头")
    headers = iter(raw.split(b"\0"))
    patches = iter(re.split(rb"(?m)^diff --git ", sections)[1:])
    changes = []
    for header in headers:
        old_mode, new_mode, old_object, new_object, status = decode(header[1:]).split()
        old_path = decode(next(headers))
        new_path = decode(next(headers)) if status[0] in "RC" else old_path
        change = FileChange(f"f{len(changes) + 1}", status, old_path, new_path,
                            old_mode, new_mode, old_object, new_object)
        # Git emits a deletion and an addition for a file-type change.
        for _ in range(2 if status == "T" else 1):
            section = next(patches, None)
            if section is None:
                raise ValueError("Git 差异文件与补丁段数量不一致")
            read_hunks(section.split(b"\n")[1:], change)
        changes.append(change)
    if next(patches, None) is not None:
        raise ValueError("Git 差异包含无法关联到文件的补丁段")
    return digest, changes


def describe(snapshot, digest, changes):
    return {
        "base": snapshot.base, "tree": snapshot.tree, "digest": digest,
        "files": [
            {
                "id": file.id, "status": file.status, "old_path": file.old_path,
                "new_path": file.new_path, "binary": file.binary, "anchors": file.anchors(),
                "hunks": [
                    {"id": hunk.id, "before": hunk.before, "after": hunk.after}
                    for hunk in file.hunks
                ],
            }
            for file in changes
        ],
    }
