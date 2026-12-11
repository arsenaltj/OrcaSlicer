"""V13 retained generations and snapshot-local bounded short-process receipts."""
import ctypes
import json
import time
from v13_profile import canonical, digest, need


_clock_reader = None


def clock_point():
    global _clock_reader
    if _clock_reader is None:
        info = time.get_clock_info('perf_counter')
        need(info.monotonic and not info.adjustable and info.resolution <= 0.000001,
             'High-resolution monotonic ownership clock required')
        library = ctypes.WinDLL('kernel32', use_last_error=True)
        _clock_reader = library.GetSystemTimePreciseAsFileTime
        _clock_reader.argtypes = [ctypes.POINTER(ctypes.c_uint64)]
        _clock_reader.restype = None
    before = time.perf_counter_ns()
    value = ctypes.c_uint64()
    _clock_reader(ctypes.byref(value))
    after = time.perf_counter_ns()
    return dict(utcNs=(value.value-116444736000000000)*100,
                monotonicBeforeNs=before, monotonicAfterNs=after)


def clock_window(before, after):
    for point in (before, after):
        need(set(point) == {'utcNs', 'monotonicBeforeNs', 'monotonicAfterNs'} and
             all(type(value) is int and value >= 0 for value in point.values()) and
             point['monotonicBeforeNs'] <= point['monotonicAfterNs'], 'Invalid ownership clock')
    wall = after['utcNs'] - before['utcNs']
    lower = after['monotonicBeforeNs'] - before['monotonicAfterNs']
    upper = after['monotonicAfterNs'] - before['monotonicBeforeNs']
    # Bracket each native UTC read with monotonic reads. Scheduling delays are
    # measured uncertainty, rather than an arbitrary allowance for clock jumps.
    need(wall >= 0 and lower >= 0 and lower-1_000_000 <= wall <= upper+1_000_000,
         f'Ambiguous ownership clock window: wall={wall}, lower={lower}, upper={upper}')


def domain_type(kernel):
    class BuildDomain(kernel.KernelDomain):
        def __init__(self, api=None, *, persist, clock=clock_point, last_error=ctypes.get_last_error):
            need(callable(persist) and callable(clock) and callable(last_error), 'Ownership receipts require persistence')
            super().__init__(api)
            self.persist, self.clock, self.last_error = persist, clock, last_error
            self.shorts = {}
            self.short_seals = {}
            self.snapshots = set()
            self.snapshot_input = None
            self.context = {}

        def retained(self, generation):
            self.context = dict(stage='retained-generation', generation=list(generation), snapshot=self.snapshot_id)
            handle = self.handles[generation]
            actual = self.api.info(handle)
            need(actual[:2] == generation and self.api.member(handle, self.job), 'Retained generation/membership differs')
            return actual

        @property
        def snapshot_id(self):
            return self.snapshot_input['sha256'] if self.snapshot_input else None

        def emit(self, kind, value):
            self.persist(kind, json.loads(canonical(value)))

        def short_receipt(self, generation):
            receipt = self.shorts.get(generation)
            need(receipt is not None and self.short_seals.get(generation) == digest(canonical(receipt)) and
                 receipt['snapshot'] in self.snapshots, 'Missing or changed short receipt/snapshot')
            return receipt

        def parent(self, row, rows):
            parent_pid = row.get('ParentProcessId')
            candidates = [key for key in self.certified if key[0] == parent_pid]
            if not candidates:
                return None
            # A historical short PID by itself cannot authorize child parsing.
            active = [key for key in candidates if key in self.handles or
                      self.short_receipt(key)['snapshot'] == self.snapshot_id]
            if not active:
                return None
            live = False
            facts = {}
            for key in active:
                if key in self.handles:
                    facts[key] = self.retained(key)
                    live = live or facts[key][2] is None
                else:
                    live = True  # bounded chain is valid in this exact snapshot only
            if not live:
                # Preserve the legacy exclusion of malformed rows after a parent
                # has exited. No identity parsing/open is authorized by PID alone.
                try:
                    birth = kernel.key(row)[1]
                except (AssertionError, ValueError, TypeError, OverflowError, OSError):
                    return None
            else:
                birth = kernel.key(row)[1]
            current = {kernel.key(item) for item in rows if isinstance(item, dict) and
                       item.get('ProcessId') == parent_pid}
            for key in sorted(active):
                if key[1] > birth or (current and key not in current):
                    continue
                if key in facts:
                    if facts[key][2] is None or birth <= facts[key][2]:
                        return key
                elif key in current and birth <= self.short_receipt(key)['upperBoundMs']:
                    return key
            return None

        def prior_generations(self, generation):
            proofs = []
            for old in sorted(key for key in self.certified if key[0] == generation[0] and key != generation):
                self.context = dict(stage='generation-transition', generation=list(generation),
                                    previous=list(old), snapshot=self.snapshot_id)
                if old in self.handles:
                    actual = self.retained(old)
                    need(actual[2] is not None and self.api.signaled(self.handles[old]) and generation[1] > actual[2],
                         'Previous retained generation is live or overlaps')
                    proofs.append(dict(generation=list(old), retainedExitMs=actual[2], wait='WAIT_OBJECT_0'))
                else:
                    receipt = self.short_receipt(old)
                    need(receipt['winError'] == 87 and
                         generation[1] > receipt['upperBoundMs'], 'Short generation transition lacks a strict absence boundary')
                    now = self.snapshot_input['value']['window']['before']
                    need(now['monotonicBeforeNs'] >= receipt['after']['monotonicAfterNs'] and
                         now['utcNs'] >= receipt['after']['utcNs'], 'Generation transition clock moved backwards')
                    proofs.append(dict(generation=list(old), absenceSnapshot=receipt['snapshot'],
                                       absenceUpperBoundMs=receipt['upperBoundMs'], individualWait='NOT_OBSERVED'))
            return proofs

        def candidate(self, row, parent):
            generation = kernel.key(row)
            self.context = dict(stage='open-candidate', generation=list(generation),
                                parent=list(parent), snapshot=self.snapshot_id)
            sample_end = self.snapshot_input['value']['window']['after']['utcNs']
            need(generation[1] <= (sample_end+999_999)//1_000_000+1,
                 'Candidate birth is after its snapshot window')
            previous = self.prior_generations(generation)
            before = self.clock()
            handle = self.api.opened(generation[0])
            if handle is None:
                error = self.last_error()  # capture immediately, before another native API
                after = self.clock()
                clock_window(before, after)
                need(error == 87, 'Missing handle without native error 87')
                need(before['monotonicBeforeNs'] >= self.snapshot_input['value']['window']['after']['monotonicAfterNs'] and
                     before['utcNs'] >= self.snapshot_input['value']['window']['after']['utcNs'],
                     'Absence call precedes the bound snapshot')
                # Existing PID/birth keys have millisecond precision; use a
                # ceiling plus one millisecond, never a fabricated exact exit.
                upper = (after['utcNs'] + 999_999)//1_000_000 + 1
                need(generation[1] <= upper, 'Short generation is born after its absence window')
                receipt = dict(generation=list(generation), parent=list(parent), snapshot=self.snapshot_id,
                               before=before, after=after, winError=87, upperBoundMs=upper,
                               individualWait='NOT_OBSERVED', previous=previous)
                self.emit('ownership-absence', receipt)
                need(generation not in self.shorts, 'Short generation receipt cannot be overwritten')
                self.shorts[generation] = receipt
                self.short_seals[generation] = digest(canonical(receipt))
                self.certified.add(generation)
                self.events.append(dict(kind='bounded_inherited_short_no_handle', pid=generation[0],
                                        birthMs=generation[1], parent=list(parent), snapshot=self.snapshot_id,
                                        individualWait='NOT_OBSERVED', absenceUpperBoundMs=upper))
                return
            retained = False
            try:
                self.context = dict(stage='candidate-kernel-identity', generation=list(generation), snapshot=self.snapshot_id)
                actual = self.api.info(handle)
                member = self.api.member(handle, self.job)
                if member and actual[:2] not in self.handles:
                    self.handles[actual[:2]] = handle  # retain an actual Job handle before any later rejection
                    retained = True
                need(member, 'Candidate parent claim contradicts actual Job membership')
                need(actual[:2] == generation, 'Candidate native PID/birth differs')
                self.emit('ownership-generation', dict(generation=list(generation), parent=list(parent),
                             snapshot=self.snapshot_id, actual=list(actual), member=True, previous=previous))
                self.certified.add(generation)
                self.events.append(dict(kind='same_handle_member', pid=generation[0], birthMs=generation[1],
                                        parent=list(parent), snapshot=self.snapshot_id))
            finally:
                if not retained:
                    self.api.close(handle)

        def observe_snapshot(self, raw, before, after):
            clock_window(before, after)
            need(type(raw['processes']) is list, 'Ownership process snapshot required')
            # These are all fields consumed by this adapter. Command lines are
            # not classification authority; exact build argv is journaled apart.
            rows = [{name: item.get(name) for name in ('ProcessId', 'ParentProcessId', 'CreationDate', 'Name')}
                    if isinstance(item, dict) else item for item in raw['processes']]
            value = dict(window=dict(before=dict(before), after=dict(after)), sampledUtc=raw['utc'],
                         freeKiB=raw['freeKiB'], processes=rows)
            snapshot = dict(sha256=digest(canonical(value)), value=value)
            self.emit('ownership-input', snapshot)  # durable before classification or any new open
            self.snapshot_input = snapshot
            self.snapshots.add(self.snapshot_id)
            self.context = dict(stage='classify', snapshot=self.snapshot_id)
            selected = {}
            unclaimed = set()
            for _ in range(len(rows)+1):
                count = len(self.certified)
                for row in rows:
                    if not isinstance(row, dict):
                        continue
                    pid = row.get('ProcessId')
                    retained_pids = {key[0] for key in self.handles}
                    historical = [key for key in self.certified if key[0] == pid]
                    generation = None
                    if pid in retained_pids:
                        generation = kernel.key(row)  # unknown current own identity remains strict
                        if generation in self.handles:
                            self.retained(generation)
                            selected[generation] = row
                            continue
                        self.prior_generations(generation)
                    elif historical:
                        try:
                            generation = kernel.key(row)
                        except (AssertionError, ValueError, TypeError, OverflowError, OSError):
                            pass
                    if generation in self.shorts:
                        if self.short_receipt(generation)['snapshot'] == self.snapshot_id:
                            selected[generation] = row
                        # An old absence cannot be refreshed into a new parent.
                        continue
                    parent = self.parent(row, rows)
                    if parent is not None:
                        generation = kernel.key(row)
                        self.candidate(row, parent)
                        selected[generation] = row
                    elif historical and id(row) not in unclaimed:
                        self.emit('ownership-unclaimed', dict(snapshot=self.snapshot_id, row=row,
                                     historical=[list(key) for key in sorted(historical)], opened=False))
                        unclaimed.add(id(row))
                if len(self.certified) == count:
                    break
            need(all(key in self.certified for key in selected), 'Uncertified selected generation')
            return list(selected.values())

        def snapshot(self):
            result = super().snapshot()
            result.update(generationProtocol='v13-snapshot-retained-generations-v1',
                          shortReceiptCount=len(self.shorts), identitySnapshotCount=len(self.snapshots))
            return result

    return BuildDomain
