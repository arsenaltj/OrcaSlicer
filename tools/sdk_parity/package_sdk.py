"""New-source static Android bundle; never executes an SDK or device command."""
from pathlib import Path, PurePosixPath
import hashlib
import json
import os
import re
import zipfile
from policy import need
from elf_identity import runtime_identity, public_functions, source_marker

SYSTEM = {'liblog.so','libm.so','libdl.so','libc.so','libandroid.so','libz.so','libEGL.so','libGLESv2.so'}


def safe(name):
    need(type(name) is str and name and '\\' not in name and ':' not in name and '\0' not in name,
         'Unsafe archive name')
    path=PurePosixPath(name)
    need(not path.is_absolute() and all(part not in ('','.','..') for part in name.split('/')), 'Unsafe archive path')
    return name


def copy_exact(record, target, pulse):
    sha=hashlib.sha256();count=0
    target=Path(target);target.parent.mkdir(parents=True,exist_ok=True)
    with Path(record['path']).open('rb') as source,target.open('xb') as output:
        for block in iter(lambda:source.read(1024*1024),b''):
            pulse();sha.update(block);count+=len(block);output.write(block)
    need(count == record['bytes'] and sha.hexdigest() == record['sha256'],'Copied payload pin differs')


def zip_exact(target, rows, pulse):
    """The ZIP payload hashes, not a later path resampling, prove copied bytes."""
    names=set()
    with zipfile.ZipFile(target,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=6,allowZip64=True) as archive:
        for name,record in rows:
            safe(name);need(name.casefold() not in names,'Duplicate/case-colliding ZIP name');names.add(name.casefold())
            path=Path(record['path']);need(path.is_file() and not path.is_symlink(),'Missing regular ZIP source')
            sha=hashlib.sha256();count=0
            info=zipfile.ZipInfo(name);info.compress_type=zipfile.ZIP_DEFLATED
            info.external_attr=(0o100644 << 16);info.create_system=3
            with path.open('rb') as source,archive.open(info,'w',force_zip64=True) as output:
                before=os.fstat(source.fileno())
                for block in iter(lambda:source.read(1024*1024),b''):
                    pulse();sha.update(block);count+=len(block);output.write(block)
                after=os.fstat(source.fileno())
            need(count == record['bytes'] and sha.hexdigest() == record['sha256'],'ZIP payload source pin differs')
            need((before.st_dev,before.st_ino,before.st_size,before.st_mtime_ns) ==
                 (after.st_dev,after.st_ino,after.st_size,after.st_mtime_ns),'ZIP source changed during copy')
    # Read back every member, including CRC and complete SHA, independently of source paths.
    with zipfile.ZipFile(target) as archive:
        need(len(archive.namelist()) == len(rows) and set(archive.namelist()) == {name for name,_ in rows},'ZIP closure differs')
        for name,record in rows:
            sha=hashlib.sha256();count=0
            with archive.open(name) as stream:
                for block in iter(lambda:stream.read(1024*1024),b''):
                    pulse();sha.update(block);count+=len(block)
            need(count == record['bytes'] and sha.hexdigest() == record['sha256'],'ZIP readback differs')


def exported(text):
    result=set()
    for line in text.splitlines():
        values=line.split()
        if len(values) >= 8 and values[0].rstrip(':').isdigit() and values[6] != 'UND':
            result.add(tuple(values[3:6])+tuple(values[7:8]))
    return result


def assemble(plan, original, source_files, runner, pulse, pin, source_verify, controls):
    output=Path(plan['outputRoot']);root=Path(plan['source']['path'])
    stage=output/'bundle.partial';need(not stage.exists(),'Bundle staging already exists');stage.mkdir()
    shipping=stage/'android/arm64-v8a';shipping.mkdir(parents=True)
    evidence=output/'execution-evidence'
    readelf=plan['tools']['readelf']['path']
    strip=next(row['path'] for row in plan['images'] if Path(row['path']).name == 'llvm-strip.exe')
    libraries={}
    candidates={}
    for build in (output/'model-android',output/'slicing-android'):
        for path in build.rglob('*.so'):
            if path.name in candidates:
                # Only the same approved TBB may appear in both build directories.
                need(path.name == 'libtbb.so' and pin(path,pulse)['sha256'] == plan['tbbRuntime']['sha256']
                     and pin(candidates[path.name],pulse)['sha256'] == plan['tbbRuntime']['sha256'],
                     'Ambiguous independently built runtime: '+path.name)
            else:candidates[path.name]=path
    candidates['libtbb.so']=Path(plan['tbbRuntime']['path'])
    initial=['liborca_model_sdk_c.so','liborca_mobile_slicing_sdk_c.so']
    pending=list(initial)
    required={
        initial[0]:set(re.findall(r'ORCA_MODEL_API\s+[^;]+?\b(orca_model_[a-z_]+)\s*\(',
            (root/'src/orca_model_sdk/include/orca/model/model_sdk_c.h').read_text())),
        initial[1]:set(re.findall(r'ORCA_MOBILE_SLICING_API\s+[^;]+?\b(orca_mobile_slicing_[a-z_]+)\s*\(',
            (root/'src/orca_mobile_slicing_sdk/include/orca/mobile/slicing_sdk_c.h').read_text()))}
    need(all(required.values()),'No public ABI declarations')
    while pending:
        name=pending.pop(0)
        if name in libraries:continue
        need(name in candidates,'Unresolved linked runtime: '+name)
        raw=candidates[name];destination=shipping/name
        identity,debug=runtime_identity(raw,pulse)
        dynamic=runner.run([readelf,'-d',str(raw)],str(root),'elf-dynamic-'+name,timeout=300)
        needed=re.findall(r'Shared library: \[([^\]]+)\]',dynamic.read_text(errors='replace'))
        symbols=runner.run([readelf,'--dyn-syms','--wide',str(raw)],str(root),'elf-symbols-raw-'+name,timeout=300)
        if name in initial:
            need(source_marker(raw,plan['source']['commit'],pulse),'SDK source marker absent')
            public_functions(raw,required[name],pulse)
        raw_pin=pin(raw,pulse)
        if name == 'libtbb.so':
            need(raw_pin == plan['tbbRuntime'],'Approved TBB identity differs');copy_exact(raw_pin,destination,pulse)
        else:
            runner.run([strip,'--strip-unneeded',str(raw),'-o',str(destination)],str(root),'strip-'+name,timeout=600)
        stripped,remaining_debug=runtime_identity(destination,pulse)
        need(stripped == identity,'Stripping changed loaded ELF runtime bytes/headers')
        if name != 'libtbb.so':need(not remaining_debug,'Shipping ELF retains debug sections')
        after_symbols=runner.run([readelf,'--dyn-syms','--wide',str(destination)],str(root),'elf-symbols-ship-'+name,timeout=300)
        need(exported(symbols.read_text(errors='replace')) == exported(after_symbols.read_text(errors='replace')),
             'Shipping dynamic ABI changed')
        if name in initial:
            need(source_marker(destination,plan['source']['commit'],pulse),'Shipping SDK source marker absent')
            public_functions(destination,required[name],pulse)
        shipping_pin=pin(destination,pulse);shipping_pin['path']='android/arm64-v8a/'+name
        libraries[name]=dict(raw=raw_pin,shipping=shipping_pin,needed=needed,
            runtimeIdentity=identity,rawDebugSections=debug,requiredPublicFunctions=sorted(required.get(name,set())),
            runtimeExecuted=False)
        for dependency in needed:
            need('/' not in dependency and '\\' not in dependency and dependency.endswith('.so'),'Unsafe DT_NEEDED')
            if dependency not in SYSTEM and dependency not in libraries:pending.append(dependency)
    need(all(set(row['needed']) <= set(libraries)|SYSTEM for row in libraries.values()),'Runtime closure incomplete')
    # Source, dependency and resources are shipped as complete byte-bound archives.
    source=stage/'source';source.mkdir()
    (source/'source-inventory.json').write_text(json.dumps(source_files,indent=2))
    zip_exact(source/'orca-source.zip',[(row['relative'],row['file']) for row in source_files],pulse)
    for key,dependency in original['dependencies'].items():
        (source/('dependency-'+key+'.json')).write_text(json.dumps(dependency,indent=2))
    zip_exact(source/'dependencies.zip',[(key+'/'+row['relative'],row['file'])
        for key,dependency in original['dependencies'].items() for row in dependency['files']],pulse)
    include=stage/'include';include.mkdir()
    for relative in ('src/orca_model_sdk/include/orca/model/model_sdk_c.h',
                     'src/orca_mobile_slicing_sdk/include/orca/mobile/slicing_sdk_c.h'):
        path=root/relative;target=include/relative.split('/include/',1)[1];target.parent.mkdir(parents=True,exist_ok=True)
        expected=next(row['file'] for row in source_files if row['relative'] == relative)
        copy_exact(expected,target,pulse)
    licenses=stage/'licenses';licenses.mkdir()
    license_rows=[]
    for row in source_files:
        if Path(row['relative']).name.lower().startswith(('license','copying','notice')):
            license_rows.append((row['relative'],row['file']))
    for key,dependency in original['dependencies'].items():
        for row in dependency['files']:
            if Path(row['relative']).name.lower().startswith(('license','copying','notice')):
                license_rows.append(('dependencies/'+key+'/'+row['relative'],row['file']))
    need(license_rows,'Missing source/dependency licenses');zip_exact(licenses/'all-licenses.zip',license_rows,pulse)
    source_verify('after-packaging')
    # Evidence is a source/command record, never an execution qualification.
    provenance=stage/'provenance';provenance.mkdir()
    need(len(runner.records) >= len(plan['commands']) and
         [row['argv'] for row in runner.records[:len(plan['commands'])]] == [row['argv'] for row in plan['commands']],
         'Actual initial command sequence differs')
    need(all(row.get('state') == 'returned' and row.get('exitCode') == 0 and row.get('naturalReturn') is True
         and row.get('kernelEvidence',{}).get('consistentZeroChecks',0) >= 2
         and row.get('kernelEvidence',{}).get('individualWaits') for row in runner.records),
         'Missing natural zero exit/retained waits/zero2 command closure')
    command_record=evidence/'owned-commands.json';command_record.write_text(json.dumps(runner.records,indent=2))
    for path in sorted(evidence.iterdir()):
        if path.is_file() and path.name not in ('terminal.partial','terminal.json'):
            expected=controls.get(path.name) or pin(path,pulse)
            # Evidence copies use the known source payload identity; their new
            # destinations never rebase the original control authority.
            copy_exact(dict(expected,path=str(path)),provenance/path.name,pulse)
    (provenance/'build-receipt.json').write_text(json.dumps(dict(
        schema='sdk-parity-static-build-receipt-v1',source=plan['source'],state='PAYLOAD_SEALED',
        runtimeQualification='NOT_RUN',commandsNaturalExitZero=all(row.get('state') == 'returned' and
            row.get('exitCode') == 0 and row.get('naturalReturn') is True for row in runner.records),
        inputVerificationRounds=['before','after','after-packaging'],
        fullDesktopParity='INCOMPLETE',controllerGates='controller-review.json and controller-qa.json qualify the controller/plan only'),indent=2))
    copy_exact(plan['sharedReference'],provenance/'shared-dependency-source-reference-v1.json',pulse)
    manifest=dict(schema='sdk-parity-android-source-artifact-v1',task=plan['task'],source=plan['source'],
        platforms=['android-arm64-v8a'],abiVersion='1.0',executeSchemaVersion=2,
        qualification='STATIC_CANDIDATE_REQUIRES_INDEPENDENT_ARTIFACT_REVIEW_AND_QA',runtimeQualification='NOT_RUN',
        desktopParity='INCOMPLETE',libraries=libraries,
        compiledContracts=dict(parameterCommandVersion=1,nativePrintValidationVersion=1,resourceLimitsVersion=1,geometryCandidateContractVersion=1),
        sourceInventory='source/source-inventory.json',resources='Complete tracked resources are inside source/orca-source.zip',
        inputAuthority=plan['sharedReference'],planSha256=controls['plan.json']['sha256'],
        limitations=['No Native/API runtime test executed','No device/Windows SDK DLL executed',
            'Android/iOS integration and complete desktop feature matrix remain open',
            'Full strict desktop boolean repair numeric dependency profile remains blocked'],files=[])
    for path in sorted(stage.rglob('*')):
        if path.is_file():
            record=pin(path,pulse);manifest['files'].append(dict(path=path.relative_to(stage).as_posix(),bytes=record['bytes'],sha256=record['sha256']))
    manifest_path=stage/'manifest.json';manifest_path.write_text(json.dumps(manifest,indent=2))
    final=output/('sdk-android-'+plan['source']['commit'][:12]+'-parity-r1')
    archive=output/(final.name+'.zip');partial=archive.with_suffix('.partial.zip')
    need(not final.exists() and not archive.exists(),'Immutable bundle destination exists')
    zip_exact(partial,[(path.relative_to(stage).as_posix(),pin(path,pulse)) for path in sorted(stage.rglob('*')) if path.is_file()],pulse)
    stage.rename(final);partial.rename(archive)
    return dict(directory=str(final),manifest=pin(final/'manifest.json',pulse),archive=pin(archive,pulse),
                qualification='STATIC_CANDIDATE_PENDING_INDEPENDENT_ARTIFACT_GATES',runtimeQualification='NOT_RUN')
