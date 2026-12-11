"""64-bit Windows JobList launcher. Import is inert; real APIs are lazy.

No breakaway, limits, kill-on-close, termination, notifications or fallback.
Ownership is resource-domain evidence, never fabricated child path/argv.
"""
import ctypes as C
from pathlib import Path
import subprocess
from build_resources import rank, identity

U32=C.c_uint32; U64=C.c_uint64; H=C.c_void_p; SZ=C.c_size_t

class STARTUPINFO(C.Structure):
    _fields_=[('cb',U32),('reserved',H),('desktop',H),('title',H),
              *[(n,U32) for n in ['x','y','xs','ys','xc','yc','fill','flags']],
              ('show',C.c_uint16),('reserved2Size',C.c_uint16),('reserved2',H),
              ('stdin',H),('stdout',H),('stderr',H)]
class STARTUPINFOEX(C.Structure): _fields_=[('si',STARTUPINFO),('attributes',H)]
class PROCESSINFO(C.Structure): _fields_=[('process',H),('thread',H),('pid',U32),('tid',U32)]
class BASICLIMIT(C.Structure):
    _fields_=[('processTime',U64),('jobTime',U64),('flags',U32),('minWS',SZ),('maxWS',SZ),('activeLimit',U32),('affinity',SZ),('priority',U32),('scheduling',U32)]
class EXTENDEDLIMIT(C.Structure):
    _fields_=[('basic',BASICLIMIT),('io',U64*6),('processMemory',SZ),('jobMemory',SZ),('peakProcess',SZ),('peakJob',SZ)]
class ACCOUNTING(C.Structure):
    _fields_=[('user',U64),('kernel',U64),('periodUser',U64),('periodKernel',U64),('faults',U32),('total',U32),('active',U32),('terminated',U32)]

class Win64API:
    def __init__(self):
        assert C.sizeof(H)==8 and C.sizeof(STARTUPINFO)==104 and C.sizeof(STARTUPINFOEX)==112 and C.sizeof(EXTENDEDLIMIT)==144 and C.sizeof(ACCOUNTING)==48
        self.k=C.WinDLL('kernel32',use_last_error=True)
        def bind(n,args,rest):
            f=getattr(self.k,n); f.argtypes=args; f.restype=rest; return f
        self.createJob=bind('CreateJobObjectW',[H,C.c_wchar_p],H)
        self.query=bind('QueryInformationJobObject',[H,C.c_int,H,U32,H],C.c_int)
        self.init=bind('InitializeProcThreadAttributeList',[H,U32,U32,C.POINTER(SZ)],C.c_int)
        self.update=bind('UpdateProcThreadAttribute',[H,U32,SZ,H,SZ,H,H],C.c_int)
        self.delete=bind('DeleteProcThreadAttributeList',[H],None)
        self.create=bind('CreateProcessW',[C.c_wchar_p,C.c_wchar_p,H,H,C.c_int,U32,H,C.c_wchar_p,C.POINTER(STARTUPINFOEX),C.POINTER(PROCESSINFO)],C.c_int)
        self._close=bind('CloseHandle',[H],C.c_int); self.launchCleanupErrors=[]
        self.current=bind('GetCurrentProcess',[],H)
        self.stdInput=bind('GetStdHandle',[U32],H)
        self.duplicate=bind('DuplicateHandle',[H,H,H,C.POINTER(H),U32,C.c_int,U32],C.c_int)
        self.openProcess=bind('OpenProcess',[U32,C.c_int,U32],H)
        self.isMember=bind('IsProcessInJob',[H,H,C.POINTER(C.c_int)],C.c_int)
        self.pidOf=bind('GetProcessId',[H],U32)
        self.times=bind('GetProcessTimes',[H,C.POINTER(U64),C.POINTER(U64),C.POINTER(U64),C.POINTER(U64)],C.c_int)
        self.waitOne=bind('WaitForSingleObject',[H,U32],U32)
        self.exit=bind('GetExitCodeProcess',[H,C.POINTER(U32)],C.c_int)
    def ok(self,value):
        if not value: raise C.WinError(C.get_last_error())
        return value
    def close(self,h): self.ok(self._close(h))
    def job(self):
        h=self.ok(self.createJob(None,None))
        try:
            limits=EXTENDEDLIMIT(); self.ok(self.query(h,9,C.byref(limits),C.sizeof(limits),None))
            assert limits.basic.flags==0, 'fresh job must have no limits/breakaway/kill-on-close'
        except BaseException: self.close(h); raise
        return h
    def launch(self,job,argv,cwd,env,out,err):
        import msvcrt
        duplicates=[]; attrs=None; initialized=False
        # Domain publishes this receipt and its RootProcess BEFORE entering CreateProcess.
        pi=getattr(self,'launchReceipt',None)
        if pi is None: pi=PROCESSINFO(); self.launchReceipt=pi
        try:
            for f in [out,err]:
                h=H(); self.ok(self.duplicate(self.current(),msvcrt.get_osfhandle(f.fileno()),self.current(),C.byref(h),0,True,2)); duplicates.append(h.value)
            stdin=self.stdInput(0xFFFFFFF6)
            if stdin not in [None,0,(1<<64)-1]:
                h=H(); self.ok(self.duplicate(self.current(),stdin,self.current(),C.byref(h),0,True,2)); duplicates.append(h.value)
            handles=(H*len(duplicates))(*duplicates); jobs=(H*1)(job); size=SZ()
            self.init(None,2,0,C.byref(size))
            assert size.value>0 and C.get_last_error()==122, 'attribute sizing failed'
            attrs=C.create_string_buffer(size.value)
            self.ok(self.init(attrs,2,0,C.byref(size))); initialized=True
            self.ok(self.update(attrs,0,0x2000D,jobs,C.sizeof(jobs),None,None)) # JOB_LIST, before execution
            self.ok(self.update(attrs,0,0x20002,handles,C.sizeof(handles),None,None)) # only stdout/stderr inherit
            si=STARTUPINFOEX(); si.si.cb=C.sizeof(si); si.si.flags=0x100
            si.si.stdin=duplicates[2] if len(duplicates)==3 else None
            si.si.stdout=duplicates[0]; si.si.stderr=duplicates[1]; si.attributes=C.cast(attrs,H)
            cmd=C.create_unicode_buffer(subprocess.list2cmdline(argv))
            block=C.create_unicode_buffer('\0'.join(k+'='+v for k,v in sorted(env.items(),key=lambda kv:kv[0].upper()))+'\0\0')
            # EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT only.
            self.ok(self.create(argv[0],cmd,None,None,True,0x80400,block,str(cwd),C.byref(si),C.byref(pi)))
            return pi.process,int(pi.pid)
        finally:
            # The shared native output is authoritative even if interruption occurs
            # after the kernel filled it but before Python receives a success value.
            def clean(label,action):
                try: action()
                except BaseException as e:
                    self.launchCleanupErrors.append(dict(stage=label,error=repr(e),processHandlePresent=bool(pi.process)))
            if pi.thread: clean('thread_close',lambda:self.close(pi.thread))
            if initialized: clean('attribute_delete',lambda:self.delete(attrs))
            for h in duplicates: clean('duplicate_close',lambda h=h:self.close(h))
    def opened(self,pid):
        h=self.openProcess(0x100000|0x1000,False,pid) # SYNCHRONIZE | QUERY_LIMITED_INFORMATION
        if h: return h
        if C.get_last_error()==87: return None # PID absent; needs separate bounded inheritance proof
        raise C.WinError(C.get_last_error())
    def info(self,h):
        values=[U64() for _ in range(4)]; self.ok(self.times(h,*[C.byref(x) for x in values]))
        pid=int(self.pidOf(h)); self.ok(pid)
        def ms(t): return (t-116444736000000000)//10000
        return pid,ms(values[0].value),ms(values[1].value) if values[1].value else None
    def member(self,h,job):
        b=C.c_int(); self.ok(self.isMember(h,job,C.byref(b))); return bool(b.value)
    def signaled(self,h,timeout=0):
        result=self.waitOne(h,int(timeout))
        if result not in [0,258]: raise C.WinError(C.get_last_error())
        return result==0
    def code(self,h):
        value=U32(); self.ok(self.exit(h,C.byref(value))); return int(value.value)
    def active(self,job):
        data=ACCOUNTING(); self.ok(self.query(job,1,C.byref(data),C.sizeof(data),None)); return int(data.active)

class RootProcess:
    def __init__(self,api,receipt): self.api,self.receipt=api,receipt; self.errors=[]
    @property
    def h(self): return self.receipt.process
    @property
    def pid(self): return int(self.receipt.pid)
    def poll(self): return self.api.code(self.h) if self.api.signaled(self.h) else None
    def wait(self,timeout):
        if not self.api.signaled(self.h,max(1,int(timeout*1000))): raise subprocess.TimeoutExpired('owned root',timeout)
        try: return self.api.code(self.h)
        except BaseException as e:
            self.errors.append(dict(stage='root_exit_code',error=repr(e))); return -1

def key(p):
    assert type(p.get('ProcessId')) is int and p['ProcessId']>0, 'unknown PID'
    assert isinstance(p.get('CreationDate'),str) and p['CreationDate'], 'unknown creation'
    r=rank(p); assert r is not None, 'unknown creation'
    return p['ProcessId'],round(r*1000)

class KernelDomain:
    def __init__(self,api=None):
        self.api=api if api is not None else Win64API()
        self.job=self.api.job(); self.root=None; self.handles={}; self.certified=set()
        self.events=[]; self.waits={}; self.zero=0; self.closed=False
    def launch(self,argv,cwd,env,out,err):
        self.receipt=PROCESSINFO()
        self.root=RootProcess(self.api,self.receipt)
        self.api.launchReceipt=self.receipt
        self.api.launch(argv=argv,job=self.job,cwd=cwd,env=env,out=out,err=err)
        assert self.receipt.process, 'native launch returned without a process receipt'
        return self.root
    def recover_root(self):
        return self.root if self.root is not None and self.root.h else None
    def prove_root(self):
        pid,birth,_=self.api.info(self.root.h)
        self.handles[(pid,birth)]=self.root.h # retain before any later proof failure
        if not self.root.pid: self.receipt.pid=pid
        assert pid==self.root.pid and self.api.member(self.root.h,self.job), 'root membership/identity unproved'
        self.certified.add((pid,birth)); self.events.append(dict(kind='root_atomic_joblist_member',pid=pid,birthMs=birth))
        assert not getattr(self.api,'launchCleanupErrors',[]), 'atomic launch cleanup error'
    def parent(self,p,rows):
        parentpid=p['ParentProcessId']
        candidates=[k for k in self.certified if k[0]==parentpid]
        if not candidates: return None # unrelated parents have no ownership role
        childbirth=key(p)[1]
        current=[key(x) for x in rows if x['ProcessId']==parentpid]
        for k in candidates:
            if k[0]!=parentpid or k[1]>childbirth or (current and k not in current): continue
            if k in self.handles:
                pid,birth,exit=self.api.info(self.handles[k])
                if (pid,birth)==k and (exit is None or childbirth<=exit): return k
            elif k in current: return k # continuous same-snapshot certified inherited chain
        return None
    def observe(self,rows,heavy):
        for _ in range(len(rows)+1):
            before=len(self.certified)
            for p in rows:
                knownpids={k[0] for k in self.certified}
                relevant_parent=p.get('ParentProcessId') in knownpids
                if not (heavy(p) or p.get('ProcessId') in knownpids or relevant_parent): continue
                k=key(p) # relevant/heavy identity remains strict, including missing birth
                parent=self.parent(p,rows) if relevant_parent else None
                if k in self.handles:
                    assert self.api.info(self.handles[k])[:2]==k, 'retained identity conflict'
                    continue
                if k in self.certified: continue
                h=self.api.opened(k[0])
                if h is None:
                    if parent:
                        self.certified.add(k); self.events.append(dict(kind='bounded_inherited_short_no_handle',pid=k[0],birthMs=k[1],parent=list(parent),raw=identity(p),individualWait='NOT_OBSERVED'))
                    continue
                retained=False
                try:
                    actual=self.api.info(h); member=self.api.member(h,self.job)
                    if member:
                        actualkey=actual[:2]
                        if actualkey not in self.handles: self.handles[actualkey]=h; retained=True
                        assert actualkey==k and not any(x[0]==k[0] and x!=k for x in self.certified), 'PID/creation conflict'
                        self.certified.add(k); self.events.append(dict(kind='same_handle_member',pid=k[0],birthMs=k[1],raw=identity(p)))
                finally:
                    if not retained: self.api.close(h) # never wait/own a foreign process
            if len(self.certified)==before: break
        knownpids={k[0] for k in self.certified}
        return {identity(p) for p in rows if p.get('ProcessId') in knownpids and key(p) in self.certified}
    def settled(self):
        try:
            ready=True
            for k,h in self.handles.items():
                signal=self.api.signaled(h); ready=ready and signal
                if signal: self.waits[str(k)]=dict(pid=k[0],birthMs=k[1],wait='WAIT_OBJECT_0')
            # A root handle not yet identified must still naturally signal.
            if self.recover_root() and self.root.h not in self.handles.values():
                signal=self.api.signaled(self.root.h); ready=ready and signal
                if signal: self.waits['root_native_receipt']=dict(pid=self.root.pid,birthMs=None,wait='WAIT_OBJECT_0',identityAudit='UNVERIFIED_STICKY_FAILURE')
            active=self.api.active(self.job)
            self.events.append(dict(kind='job_active_query',active=active,retainedAllSignaled=ready))
            self.zero=self.zero+1 if active==0 and ready else 0
            return self.zero>=2
        except BaseException:
            self.zero=0; raise
    def snapshot(self): return dict(category='bounded_kernel_resource_ownership',events=list(self.events),individualWaits=dict(self.waits),consistentZeroChecks=self.zero,rootErrors=list(self.root.errors) if self.root else [],launchCleanupErrors=list(getattr(self.api,'launchCleanupErrors',[])))
    def close(self):
        assert self.zero>=2, 'own closure not proved'
        for h in set(self.handles.values())|({self.root.h} if self.recover_root() else set()): self.api.close(h)
        self.api.close(self.job); self.closed=True
