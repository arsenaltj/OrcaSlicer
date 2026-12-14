"""Host tools inspect APK/ELF/certificates and fixed source lineage. Does not execute Android code."""
import argparse,json,pathlib,re,subprocess,zipfile,struct,time
import build
PARAMETER_EVIDENCE=None
HELPER_ORDINAL=0

def output(command):
    if PARAMETER_EVIDENCE is not None:
        global HELPER_ORDINAL
        HELPER_ORDINAL+=1;log=PARAMETER_EVIDENCE/('helper-'+str(HELPER_ORDINAL)+'.log')
        build.run(command,log);return log.read_text(encoding='utf8',errors='strict')
    q=subprocess.run([str(x) for x in command],cwd=build.ROOT,capture_output=True);build.require(q.returncode==0,'AUDIT_COMMAND:'+q.stderr.decode(errors='replace'));return q.stdout.decode('utf-8',errors='strict')

def dex_classes(data):
    build.require(data[:4]==b'dex\n' and len(data)>=112,'DEX_HEADER')
    strings,so=struct.unpack_from('<II',data,56);types,to=struct.unpack_from('<II',data,64);classes,co=struct.unpack_from('<II',data,96)
    build.require(so+strings*4<=len(data) and to+types*4<=len(data) and co+classes*32<=len(data),'DEX_TABLES')
    found=set()
    for index in range(classes):
        type_index=struct.unpack_from('<I',data,co+index*32)[0];build.require(type_index<types,'DEX_TYPE_INDEX');string_index=struct.unpack_from('<I',data,to+type_index*4)[0];build.require(string_index<strings,'DEX_STRING_INDEX');offset=struct.unpack_from('<I',data,so+string_index*4)[0]
        for _ in range(5):
            build.require(offset<len(data),'DEX_ULEB');value=data[offset];offset+=1
            if value<128:break
        else:raise RuntimeError('DEX_ULEB_OVERFLOW')
        end=data.find(b'\0',offset);build.require(end>=offset,'DEX_STRING_END');found.add(data[offset:end].decode('utf8'))
    return found

def manifest_bool(xml,key,expected):
    values=re.findall(r'\b'+re.escape(key)+r'\(0x[a-f0-9]+\)=(true|false|0xffffffff|0x0)\b',xml)
    build.require(len(values)==1 and (values[0] in ('true','0xffffffff'))==expected,'MANIFEST_BOOL_'+key)

def main():
    p=argparse.ArgumentParser();p.add_argument('--parameters',action='store_true');p.add_argument('--evidence',type=pathlib.Path,required=True);a=p.parse_args();build.require(not a.parameters or not a.evidence.exists(),'FRESH_PARAMETER_AUDIT_EVIDENCE');a.evidence.mkdir(parents=True,exist_ok=True)
    global PARAMETER_EVIDENCE
    if a.parameters:PARAMETER_EVIDENCE=a.evidence;build.PARAMETER_MODE=True;build.BUILD_T0=time.monotonic()
    source=build.source_map() if a.parameters else None
    sdk=pathlib.Path.home()/'AppData/Local/Android/Sdk';bt=sdk/'build-tools/35.0.0';elf=sdk/'ndk/28.2.13676358/toolchains/llvm/prebuilt/windows-x86_64/bin/llvm-readelf.exe';env_jdk=pathlib.Path('C:/Program Files/Microsoft/jdk-21.0.12.101-hotspot/bin/java.exe')
    apk=build.ROOT/'app/build/outputs/apk/debug/app-debug.apk';test=build.ROOT/'app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk';staged=build.OUT/'staged';binding=json.loads((staged/'assets/consumer-binding.json').read_text());results={};certs=[]
    for key,f in [('target',apk),('instrumentation',test)]:
        badging=output([bt/'aapt2.exe','dump','badging',f]);xml=output([bt/'aapt2.exe','dump','xmltree',f,'--file','AndroidManifest.xml']);cert=output([env_jdk,'-jar',bt/'lib/apksigner.jar','verify','--verbose','--print-certs',f]);alignment=output([bt/'zipalign.exe','-c','-P','16','4',f]);
        (a.evidence/(key+'-badging.txt')).write_text(badging);(a.evidence/(key+'-manifest.txt')).write_text(xml);(a.evidence/(key+'-certificate.txt')).write_text(cert);(a.evidence/(key+'-zipalign.txt')).write_text(alignment)
        package='com.honor.forge.mobile.producerqa23e'+('' if key=='target' else '.test');build.require("package: name='"+package+"'" in badging,'APK_APPLICATION_ID');build.require('E: uses-permission' not in xml,'UNEXPECTED_PERMISSION')
        digests=re.findall(r'Signer #1 certificate SHA-256 digest: ([a-f0-9]+)',cert);build.require(len(digests)==1,'SINGLE_CERT');certs.append(digests[0]);
        with zipfile.ZipFile(f) as z:
            build.require(len(z.namelist())==len(set(z.namelist())),'DUPLICATE_APK_ENTRY');build.require(z.testzip() is None,'APK_CRC');libs={n for n in z.namelist() if n.startswith('lib/') and not n.endswith('/')}
            expected={'lib/arm64-v8a/liborca_mobile_slicing_sdk_c.so','lib/arm64-v8a/libproducerqa23e.so'} if key=='target' else set();build.require(libs==expected,'APK_LIBRARY_CLOSURE')
            if a.parameters:
                definitions=set().union(*(dex_classes(z.read(name)) for name in z.namelist() if re.fullmatch(r'classes[0-9]*\.dex',name)))
                required={'ParameterProtocol','ParameterSuite','Loader','NativeApi','SmokeSuite'} if key=='target' else {'SmokeInstrumentation'}
                build.require({'Lcom/honor/forge/mobile/producerqa23e/'+name+';' for name in required}<=definitions,'DEX_CLASS_DEFINITIONS')
            if key=='target':
                manifest_bool(xml,'extractNativeLibs',True);manifest_bool(xml,'debuggable',True);manifest_bool(xml,'allowBackup',False);manifest_bool(xml,'exported',False)
                build.require(build.hashlib.sha256(z.read('lib/arm64-v8a/liborca_mobile_slicing_sdk_c.so')).hexdigest()==build.SDK_SHA,'APK_SDK_EXPECTED')
                build.require(build.hashlib.sha256(z.read('lib/arm64-v8a/libproducerqa23e.so')).hexdigest()==binding['shimSha256'],'APK_SHIM_EXPECTED')
                build.require(z.read('assets/consumer-binding.json')==(staged/'assets/consumer-binding.json').read_bytes(),'APK_BINDING_EXPECTED')
                if a.parameters:
                    for name in ['parameter-a.json','parameter-b.json']:
                        plan=build.ROOT/'app/src/main/assets/parameters'/name
                        build.require(z.read('assets/'+name)==plan.read_bytes(),'APK_PARAMETER_PLAN_EXPECTED')
                for row in json.loads((build.ROOT/'fixtures.json').read_text())['fixtures']:build.require(build.hashlib.sha256(z.read('assets/'+row['name'])).hexdigest()==row['sha256'],'APK_FIXTURE_EXPECTED')
            else:
                build.require('com.honor.forge.mobile.producerqa23e.SmokeInstrumentation' in xml and re.search(r'targetPackage[^\n]*="com.honor.forge.mobile.producerqa23e"',xml),'INSTRUMENTATION_TARGET_RUNNER')
        results[key]={'path':str(f),'sha256':build.sha(f),'applicationId':package,'certificateSha256':digests[0],'libraries':sorted(libs)}
    build.require(certs[0]==certs[1],'TARGET_TEST_CERT_PAIR')
    elfs={}
    for name,expected in [('liborca_mobile_slicing_sdk_c.so',{'liblog.so','libm.so','libz.so','libdl.so','libc.so'}),('libproducerqa23e.so',{'libdl.so','libc.so'})]:
        f=staged/'jniLibs/arm64-v8a'/name;raw=output([elf,'-h','-l','-d','--dyn-syms','--wide',f]);(a.evidence/(name+'.elf.txt')).write_text(raw)
        build.require('AArch64' in raw,'ELF_ARCH');needed=set(re.findall(r'\(NEEDED\).*\[([^\]]+)\]',raw));build.require(needed==expected,'DT_NEEDED_'+name+':'+str(needed));aligns=[int(x.split()[-1],16) for x in raw.splitlines() if x.strip().startswith('LOAD ')];build.require(aligns and min(aligns)>=16384,'ELF_16KB')
        if name.startswith('liborca'):
            for suffix in ['version','capabilities','create','execute','cancel','destroy','free_string']:
                symbol='orca_mobile_slicing_'+suffix;lines=[l for l in raw.splitlines() if re.search(r'\b'+symbol+r'$',l)];build.require(len(lines)==1 and 'GLOBAL' in lines[0] and 'FUNC' in lines[0] and 'UND' not in lines[0],'C_ABI_EXPORT_'+symbol)
        else:
            build.require(not re.search(r'\bUND\b.*\borca_mobile_slicing_',raw),'SHIM_LINKED_SDK_BEFORE_LOAD')
            for symbol in ['load','info','create','execute','cancel','destroy']:build.require('Java_com_honor_forge_mobile_producerqa23e_NativeApi_'+symbol in raw,'JNI_EXPORT')
        elfs[name]={'sha256':build.sha(f),'needed':sorted(needed),'loadAlignments':aligns}
    if a.parameters:build.require(build.source_map()==source,'AUDIT_SOURCE_CHANGED')
    build.dump(a.evidence/'apk-audit.json',{'passed':True,'parameterMode':a.parameters,'source':source,'apks':results,'elfs':elfs,'tools':{str(f):build.sha(f) for f in [elf,bt/'aapt2.exe',bt/'zipalign.exe',bt/'lib/apksigner.jar',env_jdk]},'scope':'host static only; no Android/JNI execution'})
    print(json.dumps({'passed':True,'apks':results,'elfs':elfs}))

if __name__=='__main__':main()
