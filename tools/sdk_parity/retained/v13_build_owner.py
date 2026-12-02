"""Exact-argv Windows build execution using the existing retained KernelDomain."""
from pathlib import Path
import ctypes
import hashlib
import importlib
import os
import sys
import time
import traceback
import artifact_owner
from api_context import Journal
from v13_profile import checked, need, file_pin
from v13_build_domain import domain_type, clock_point

RETAINED_RECOVERY = []


def native_image(api, kernel, handle):
    """The native image remains queryable on the retained exited process."""
    image = ctypes.create_unicode_buffer(32768)
    length = kernel.U32(len(image))
    query = api.k.QueryFullProcessImageNameW
    query.argtypes = [kernel.H, kernel.U32, ctypes.c_wchar_p, ctypes.POINTER(kernel.U32)]
    query.restype = ctypes.c_int
    api.ok(query(handle, 1, image, ctypes.byref(length)))  # PROCESS_NAME_NATIVE
    need(0 < length.value < len(image) and image.value.startswith('\\Device\\'),
         'Invalid native owned image')
    return image.value


def native_image_pins(api, kernel, pins):
    """Bind native names to the same open files whose complete bytes are pinned."""
    import msvcrt
    query = api.k.GetFinalPathNameByHandleW
    query.argtypes = [kernel.H, ctypes.c_wchar_p, kernel.U32, kernel.U32]
    query.restype = kernel.U32
    result = {}
    for pin in pins:
        path = checked(pin)
        with path.open('rb') as stream:
            before = os.fstat(stream.fileno())
            image = ctypes.create_unicode_buffer(32768)
            length = api.ok(query(msvcrt.get_osfhandle(stream.fileno()), image, len(image), 2))  # VOLUME_NAME_NT
            need(length < len(image) and image.value.startswith('\\Device\\'), 'Invalid native pinned image')
            sha = hashlib.file_digest(stream, 'sha256').hexdigest()
            after = os.fstat(stream.fileno())
        need(before.st_size == after.st_size == pin['bytes'] and sha == pin['sha256'] and
             (before.st_dev, before.st_ino, before.st_mtime_ns) ==
             (after.st_dev, after.st_ino, after.st_mtime_ns), 'Native image pin changed')
        key = image.value.casefold()
        need(key not in result or result[key] == pin, 'Conflicting native image pins')
        result[key] = dict(pin)
    return result


def verify_owned_image(domain, kernel, generation, handle, images):
    need(domain.api.info(handle)[:2] == generation and domain.api.member(handle, domain.job),
         'Owned generation/membership differs')
    image = native_image(domain.api, kernel, handle)
    need(image.casefold() in images, 'Unexpected owned image')
    return image


def load_runtime(directory):
    root = Path(directory).resolve()
    for name, sha in artifact_owner.SUPPORT.items():
        need(file_pin(root/name)['sha256'] == sha, 'Unapproved retained-owner support module')
    sys.path.insert(0, str(root))
    try:
        kernel = importlib.import_module('kernel_job')
        resources = importlib.import_module('build_resources')
        need(Path(kernel.__file__).resolve() == root/'kernel_job.py' and
             Path(resources.__file__).resolve() == root/'build_resources.py', 'Foreign loaded owner module')
        return kernel, resources
    finally:
        sys.path.pop(0)


class OwnedRunner:
    def __init__(self, support, images, cancel_file, evidence, deadline):
        need(os.name == 'nt', 'Windows retained Job runner required')
        self.kernel, self.resources = load_runtime(support)
        self.images = {str(checked(pin)).lower() for pin in images}
        self.image_pins = images
        self.cancel = Path(cancel_file)
        self.evidence = Path(evidence)
        self.deadline = time.monotonic() + deadline
        self.records = []
        self.environment = dict(os.environ)
        for name in ('CC','CXX','CFLAGS','CXXFLAGS','CPPFLAGS','LDFLAGS','CMAKE_GENERATOR',
                     'CMAKE_TOOLCHAIN_FILE','CL','_CL_','LINK','_LINK_','CCACHE_PREFIX','RUSTC_WRAPPER'):
            self.environment.pop(name,None)

    def admit(self):
        rows = []
        for _ in range(2):
            row = self.resources.sample()
            rows.append(dict(utc=row['utc'], freeKiB=row['freeKiB']))
            need(type(row['freeKiB']) is int and row['freeKiB'] >= 8912896, 'Entry memory below 8.5 GiB')
            need(not self.cancel.exists(), 'Canceled before admission')
            time.sleep(1)
        return rows

    def checkpoint(self):
        need(not self.cancel.exists(), 'Canceled')
        need(time.monotonic() < self.deadline, 'Execution deadline')
        row = self.resources.sample()
        need(type(row['freeKiB']) is int and row['freeKiB'] > 3145728, 'Runtime memory at/below 3 GiB')
        return row

    def run(self, argv, cwd, label, timeout=7200):
        need(type(argv) is list and argv and all(type(x) is str for x in argv), 'No-shell argv required')
        need(str(Path(argv[0]).resolve()).lower() in self.images, 'Unapproved root image')
        self.checkpoint()
        for pin in self.image_pins: checked(pin)
        domain = None
        log_path = self.evidence/(label+'.log')
        log = log_path.open('xb')
        try:
            journal = Journal(self.evidence/(label+'.journal.jsonl'))
        except BaseException:
            log.close()
            raise
        record = dict(argv=argv, cwd=str(cwd), state='started', samples=[], startedUtc=self.resources.now())
        self.records.append(record)
        failure = None
        child = None
        started = time.monotonic()
        stopped = False
        stop_at = None
        try:
            journal.append('started', dict(argv=argv, cwd=str(cwd)))
            domain = domain_type(self.kernel)(persist=journal.append)
            native_images = native_image_pins(domain.api, self.kernel, self.image_pins)
            record['nativeImagePins'] = [dict(nativePath=name, file=pin) for name, pin in sorted(native_images.items())]
            child = domain.launch(argv, str(cwd), self.environment, log, log)
            domain.prove_root()
            record['rootGeneration'] = list(domain.api.info(child.h)[:2])
            record['rootNativeImage'] = verify_owned_image(domain, self.kernel,
                                         tuple(record['rootGeneration']), child.h, native_images)
        except BaseException as error:
            failure = repr(error)
            record['launchFailure'] = dict(error=repr(error), traceback=traceback.format_exc())
            child = domain.recover_root() if domain is not None else None
        try:
            if child is None:
                if domain is not None:
                    domain.api.close(domain.job);domain.closed=True
                log.close()
                record.update(state='failed',error=failure,naturalReturn=False)
                journal.append('terminal',record);record['journal']=journal.finish({})
                raise ValueError('No process launch receipt: '+str(failure))
            while child is not None:
                try:
                    sample_before = clock_point()
                    raw = self.checkpoint()
                    sample_after = clock_point()
                    if time.monotonic()-started >= timeout:
                        raise TimeoutError('Command deadline')
                    owned = domain.observe_snapshot(raw, sample_before, sample_after)
                    for row in owned:
                        key = self.kernel.key(row)
                        handle = domain.handles.get(key)
                        if handle is None:
                            continue
                        record['imageQueryGeneration'] = list(key)
                        verify_owned_image(domain, self.kernel, key, handle, native_images)
                    record.pop('imageQueryGeneration', None)
                    record['samples'].append(dict(utc=raw['utc'], freeKiB=raw['freeKiB'],
                        ownedGenerations=[list(x) for x in sorted(domain.certified)]))
                except BaseException as error:
                    failure = failure or repr(error)
                    diagnostic = dict(context=getattr(domain, 'context', {}),
                                      imageQueryGeneration=record.get('imageQueryGeneration'),
                                      error=repr(error), traceback=traceback.format_exc())
                    record.setdefault('monitorFailure', diagnostic)
                    record.setdefault('monitorErrors', []).append(diagnostic)
                    try:
                        journal.append('ownership-monitor-failure', diagnostic)
                    except BaseException as persistence_error:
                        record['diagnosticFailure'] = repr(persistence_error)
                if failure and not stopped:
                    terminate = domain.api.k.TerminateJobObject
                    terminate.argtypes = [self.kernel.H, self.kernel.U32]
                    terminate.restype = ctypes.c_int
                    domain.api.ok(terminate(domain.job, 1))
                    stopped, stop_at = True, time.monotonic()
                if domain.settled():
                    break
                if stopped and time.monotonic()-stop_at > 30:
                    RETAINED_RECOVERY.append((domain, log, journal))
                    raise RuntimeError('OWNED_CLEANUP_UNRESOLVED: handles retained; no next command')
                time.sleep(0.25)
            need(child is not None, 'No process launch receipt')
            record.update(exitCode=child.poll(), forcedTermination=stopped, kernelEvidence=domain.snapshot())
            domain.close()
            log.flush()
            os.fsync(log.fileno())
            log.close()
            record.update(log=file_pin(log_path), naturalReturn=not stopped,
                          state='failed' if failure or record['exitCode'] != 0 else 'returned', error=failure,
                          endedUtc=self.resources.now(), elapsedSeconds=time.monotonic()-started)
            journal.append('terminal', record)
            record['journal'] = journal.finish({})
            need(record['state'] == 'returned', 'Owned command failed: '+str(failure))
            return log_path
        except BaseException:
            if domain is None or domain.closed:
                if not log.closed:
                    log.close()
                if not journal.stream.closed:
                    journal.stream.close()
            elif not any(x[0] is domain for x in RETAINED_RECOVERY):
                RETAINED_RECOVERY.append((domain, log, journal))
            raise
