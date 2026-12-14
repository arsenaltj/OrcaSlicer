"""Windows local control-file protocol, not product/Binder authorization.
CreateFileW shareMode=0 guards the SAME handle through comparison, inplace
write, FlushFileBuffers and readback. Never unlock then os.replace a grant.
No retry, sleeps, ADB or SQL under the handle. Unproved close is retained.
"""
import ctypes,json,os,time,uuid
from ctypes import wintypes
from pathlib import Path

MAX_BYTES=1024*1024
UNKNOWN_HANDLES=[]
def canonical(value):return json.dumps(value,sort_keys=True,separators=(',',':'),allow_nan=False)
def encoded(value):
    data=json.dumps(value,indent=2,allow_nan=False).encode('utf-8')
    if not 0<len(data)<=MAX_BYTES:raise LeaseInvalid('LEASE_SIZE_INVALID')
    return data
class LeaseError(RuntimeError):
    def __init__(self,code):super().__init__(code)
class LeaseBusy(LeaseError):pass
class LeaseConflict(LeaseError):pass
class LeaseInvalid(LeaseError):pass
class LeaseUnknown(LeaseError):
    def __init__(self,code,final_value=None):super().__init__(code);self.final_value=final_value

SUPPORTED=os.name=='nt'
def marker_path(path):return Path(str(path)+'.guarded-io')
def blocked(path):return marker_path(path).exists()
def mark_unknown(path):
    p=marker_path(path)
    try:
        with p.open('xb') as f:f.write(b'{"state":"unknown_native_io"}\n');f.flush();os.fsync(f.fileno())
    except FileExistsError:pass
if SUPPORTED:
    K=ctypes.WinDLL('kernel32',use_last_error=True)
    K.CreateFileW.argtypes=[wintypes.LPCWSTR,wintypes.DWORD,wintypes.DWORD,wintypes.LPVOID,wintypes.DWORD,wintypes.DWORD,wintypes.HANDLE];K.CreateFileW.restype=wintypes.HANDLE
    K.ReadFile.argtypes=[wintypes.HANDLE,wintypes.LPVOID,wintypes.DWORD,ctypes.POINTER(wintypes.DWORD),wintypes.LPVOID];K.ReadFile.restype=wintypes.BOOL
    K.WriteFile.argtypes=K.ReadFile.argtypes;K.WriteFile.restype=wintypes.BOOL
    K.GetFileSizeEx.argtypes=[wintypes.HANDLE,ctypes.POINTER(ctypes.c_longlong)];K.GetFileSizeEx.restype=wintypes.BOOL
    K.SetFilePointerEx.argtypes=[wintypes.HANDLE,ctypes.c_longlong,ctypes.POINTER(ctypes.c_longlong),wintypes.DWORD];K.SetFilePointerEx.restype=wintypes.BOOL
    K.SetEndOfFile.argtypes=[wintypes.HANDLE];K.SetEndOfFile.restype=wintypes.BOOL
    K.FlushFileBuffers.argtypes=[wintypes.HANDLE];K.FlushFileBuffers.restype=wintypes.BOOL
    K.CloseHandle.argtypes=[wintypes.HANDLE];K.CloseHandle.restype=wintypes.BOOL

class ExclusiveLease:
    def __init__(self,path,marker_token=None):self.path=Path(path);self.handle=None;self.marker_token=marker_token
    def __enter__(self):
        if not SUPPORTED:raise LeaseInvalid('LEASE_PLATFORM_UNSUPPORTED')
        # GENERIC_READ|GENERIC_WRITE, no sharing, OPEN_EXISTING, synchronous.
        handle=K.CreateFileW(str(self.path),0xC0000000,0,None,3,0x80,None)
        if handle in (None,ctypes.c_void_p(-1).value):
            code=ctypes.get_last_error()
            if code in (32,33):raise LeaseBusy('LEASE_BUSY_NOT_ACCEPTED')
            raise LeaseUnknown('LEASE_OPEN_UNPROVED')
        self.handle=handle
        try:
            if blocked(self.path) and (self.marker_token is None or marker_path(self.path).read_bytes()!=self.marker_token):raise LeaseUnknown('LEASE_IO_MARKER_BLOCKED')
        except BaseException:
            self.__exit__(None,None,None);raise
        return self
    def __exit__(self,kind,error,traceback):
        handle=self.handle;self.handle=None
        if handle is not None and not K.CloseHandle(handle):
            UNKNOWN_HANDLES.append(handle)
            mark_unknown(self.path)
            raise LeaseUnknown('LEASE_CLOSE_UNPROVED')
    def seek(self):
        if not K.SetFilePointerEx(self.handle,0,None,0):raise LeaseUnknown('LEASE_SEEK_UNPROVED')
    def read_bytes(self):
        size=ctypes.c_longlong()
        if not K.GetFileSizeEx(self.handle,ctypes.byref(size)):raise LeaseUnknown('LEASE_SIZE_UNPROVED')
        if not 0<size.value<=MAX_BYTES:raise LeaseInvalid('LEASE_SIZE_INVALID')
        self.seek();result=bytearray()
        while len(result)<size.value:
            n=min(65536,size.value-len(result));buffer=ctypes.create_string_buffer(n);count=wintypes.DWORD()
            if not K.ReadFile(self.handle,buffer,n,ctypes.byref(count),None) or count.value==0:raise LeaseUnknown('LEASE_READ_UNPROVED')
            result.extend(buffer.raw[:count.value])
        return bytes(result)
    def read(self):
        try:
            value=json.loads(self.read_bytes().decode('utf-8-sig'));canonical(value)
            if not isinstance(value,dict):raise ValueError()
            return value
        except LeaseError:raise
        except (ValueError,UnicodeError,TypeError):raise LeaseInvalid('LEASE_JSON_INVALID') from None
    def write_bytes(self,data):
        self.seek();offset=0
        while offset<len(data):
            chunk=data[offset:offset+65536];buffer=ctypes.create_string_buffer(chunk);count=wintypes.DWORD()
            if not K.WriteFile(self.handle,buffer,len(chunk),ctypes.byref(count),None) or count.value==0:raise LeaseUnknown('LEASE_WRITE_UNPROVED')
            offset+=count.value
        if not K.SetEndOfFile(self.handle):raise LeaseUnknown('LEASE_TRUNCATE_UNPROVED')
        if not K.FlushFileBuffers(self.handle):raise LeaseUnknown('LEASE_FLUSH_UNPROVED')
        if self.read_bytes()!=data:raise LeaseUnknown('LEASE_READBACK_UNPROVED')

def snapshot(path):
    with ExclusiveLease(path) as grant:
        value=grant.read()
        if blocked(path):raise LeaseUnknown('LEASE_IO_MARKER_BLOCKED')
    if blocked(path):raise LeaseUnknown('LEASE_IO_MARKER_BLOCKED')
    return value

def compare_exchange(path,expected,next_value,check=lambda:None,fallback=None):
    """Only bounded control JSON while locked. Clock callback performs NO IO.
    fallback is an owner's already-authorized blocking state, never a grant read
    from a different operation. It is applied under this SAME guard on late write.
    """
    expected_text=canonical(expected);payload=encoded(next_value)
    fallback_payload=encoded(fallback) if fallback is not None else None
    check();marker=marker_path(path);token=encoded(dict(schemaVersion=1,operationId=str(uuid.uuid4()),state='io_unproved'))
    failure=None;final=next_value
    with ExclusiveLease(path) as grant:
        if canonical(grant.read())!=expected_text:raise LeaseConflict('LEASE_COMPARE_CONFLICT')
        check()
        # A marker is admission state, not a lock/death timeout. It survives
        # partial IO/process loss; nobody infers safety from a JSON status alone.
        try:
            with marker.open('xb') as f:f.write(token);f.flush();os.fsync(f.fileno())
        except BaseException:raise LeaseUnknown('LEASE_MARKER_CREATE_UNPROVED') from None
        try:grant.write_bytes(payload)
        except LeaseError as error:raise LeaseUnknown(str(error)) from None
        try:check()
        except BaseException:
            if fallback_payload is not None:
                try:grant.write_bytes(fallback_payload);final=fallback
                except LeaseError:raise LeaseUnknown('LEASE_FALLBACK_UNPROVED') from None
            failure=LeaseUnknown('LEASE_POSTWRITE_UNPROVED',final_value=final)
    # The first native handle is now confirmed closed. Keep admission blocked
    # until the post-close clock check; an exact blocking compensation uses a
    # second equally guarded transaction and cannot overwrite changed authority.
    if failure is None:
        try:check()
        except BaseException:
            if fallback_payload is None:raise LeaseUnknown('LEASE_POSTCLOSE_UNPROVED',final_value=final) from None
            with ExclusiveLease(path,token) as grant:
                if canonical(grant.read())!=canonical(next_value):raise LeaseConflict('LEASE_COMPARE_CONFLICT')
                grant.write_bytes(fallback_payload);final=fallback
            failure=LeaseUnknown('LEASE_POSTCLOSE_UNPROVED',final_value=final)
    if marker.read_bytes()!=token:raise LeaseUnknown('LEASE_MARKER_CHANGED',final_value=final)
    try:marker.unlink()
    except BaseException:raise LeaseUnknown('LEASE_MARKER_CLEAR_UNPROVED',final_value=final) from None
    if failure is not None:raise failure
    return next_value
