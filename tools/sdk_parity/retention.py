"""Keep the actual unresolved creator alive, independently of diagnostics.

Adapted from the reviewed suspended_root.hold_creator: the Event is constructed
before any Native launch, so even allocation failure cannot interrupt a hold.
No process API, cleanup retry, transfer, timeout or permission change occurs.
"""
from contextlib import contextmanager
import sys
import threading

_creator_event = threading.Event()


def hold_creator(record):
    notified = False
    while True:
        try:
            if not notified:
                notified = True
                sys.stderr.write('CLEANUP_BLOCKED: actual creator and unresolved Job handles retained; root decision required\n')
                sys.stderr.flush()
            _creator_event.wait()
        except BaseException:
            continue  # A failed diagnostic or Ctrl-C cannot discard handles.


@contextmanager
def retain_creator_on_exit(owner):
    try:
        yield
    finally:
        # This finally also runs when the caller's exception reporting fails.
        if owner.RETAINED_RECOVERY:
            hold_creator({'state':'OWNED_CLEANUP_UNRESOLVED'})
