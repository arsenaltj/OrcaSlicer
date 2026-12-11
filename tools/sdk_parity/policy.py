"""Pure admission policy. Importing this file never starts a process."""
from datetime import datetime, timezone
from pathlib import Path
import re

TASK = 'task-20261203-sdk-desktop-slicing-parity'
THREAD = '01a237a2-e771-7670-8501-268978d0a0d5'
TMP = Path('D:/Codex/tmp') / TASK
WINDOW_END = datetime(2026, 12, 3, 0, 33, 36, tzinfo=timezone.utc)
START_FREE_KIB = 8912896
RUN_FREE_KIB = 3145728
START_DISK = 15 * 2**30
RUN_DISK = 8 * 2**30


def need(value, message):
    if not value:
        raise ValueError(message)


def lease_admission(lease, now, deadline):
    need(type(lease) is dict and lease.get('schema') == 'sdk-heavy-build-lease-v1', 'Unknown lease')
    need(lease.get('state') in ('held', 'granted') and lease.get('ownerThreadId') == THREAD
         and lease.get('ownerTask') == TASK and type(lease.get('grantedTasks')) is list
         and TASK in lease['grantedTasks'], 'Heavy build lease does not belong to this task/thread')
    need(now.tzinfo is not None and deadline.tzinfo is not None and now < deadline < WINDOW_END,
         'Build deadline outside authorized window')


def resources(free_kib, free_disk, *, starting):
    need(type(free_kib) is int and type(free_disk) is int, 'Missing integer resource sample')
    if starting:
        need(free_kib >= START_FREE_KIB and free_disk >= START_DISK, 'Entry below 8.5GiB memory/15GiB disk')
    else:
        need(free_kib > RUN_FREE_KIB and free_disk > RUN_DISK, 'Runtime at/below3GiB memory or at/below8GiB disk')


def output_boundary(output):
    path = Path(output)
    need(path.is_absolute() and path.resolve() == path and path.parent == TMP.resolve()
         and re.fullmatch(r'native-[0-9a-f]{12}-r[1-9][0-9]*', path.name), 'Unsafe task output root')
    return path
