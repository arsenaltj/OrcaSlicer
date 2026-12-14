package com.honor.forge.mobile.producerqa23e;

import java.io.*;
import java.util.*;

public final class Loader {
    private Loader() {}
    public static Object load(android.content.Context context) throws Exception {
        FilesUtil.require(context.getPackageName().equals(Pins.PACKAGE),"WRONG_TARGET_PACKAGE");
        File dir=new File(context.getApplicationInfo().nativeLibraryDir).getCanonicalFile();
        File sdk=new File(dir,"liborca_mobile_slicing_sdk_c.so"),shim=new File(dir,"libproducerqa23e.so");
        FilesUtil.require(sdk.getCanonicalFile().getParentFile().equals(dir)&&shim.getCanonicalFile().getParentFile().equals(dir),"LOADER_PATH_ESCAPE");
        FilesUtil.expected(sdk,Pins.SDK);
        Object binding;try(InputStream in=context.getAssets().open("consumer-binding.json")){binding=Json.parse(FilesUtil.text(FilesUtil.read(in,65536)));}
        FilesUtil.require(Json.get(binding,"sdkSha256").equals(Pins.SDK)&&Json.get(binding,"producerManifestSha256").equals(Pins.MANIFEST),"BINDING_IDENTITY");
        FilesUtil.expected(shim,Json.str(Json.get(binding,"shimSha256")));
        FilesUtil.require(!sdk.canWrite()&&!shim.canWrite(),"LIBRARY_WRITABLE");
        System.load(shim.getAbsolutePath());
        Object nativeEvidence=Json.parse(FilesUtil.text(NativeApi.load(FilesUtil.utf8(sdk.getAbsolutePath()))));
        String version=FilesUtil.text(NativeApi.info(0)),capsText=FilesUtil.text(NativeApi.info(1)),maps=FilesUtil.text(NativeApi.info(2));
        Object caps=Json.parse(capsText);
        FilesUtil.require(version.equals("orca-mobile-slicing-sdk/1.2.0")&&Json.get(caps,"sourceCommit").equals(Pins.SOURCE)&&Json.get(caps,"abiVersion").equals("1.0")&&Json.integer(Json.get(caps,"schemaVersion"))==2,"SDK_CAPABILITIES_IDENTITY");
        FilesUtil.require(Json.integer(Json.get(caps,"instanceToolContractVersion"))==1&&Json.integer(Json.get(caps,"instanceToolMaxSourceTriangles"))==200000&&Boolean.TRUE.equals(Json.get(caps,"instanceToolContextV1"))&&Boolean.TRUE.equals(Json.get(caps,"worldInstanceMatrixCandidateV1")),"TOOL_CAPABILITIES");
        FilesUtil.require(!maps.contains("libc++_shared.so"),"SHARED_CPP_LOADED");
        Set<String>sdkPaths=new HashSet<>();for(String line:maps.split("\n"))if(line.contains("liborca_mobile_slicing_sdk_c.so")){int start=line.indexOf('/');FilesUtil.require(start>=0,"MAP_PATH_MISSING");sdkPaths.add(new File(line.substring(start).trim()).getCanonicalPath());}
        FilesUtil.require(sdkPaths.equals(Collections.singleton(sdk.getCanonicalPath())),"SDK_MAP_IDENTITY");
        for(String line:maps.split("\n"))if(line.contains("orca")&&line.contains(".so")&&!line.contains(sdk.getCanonicalPath()))throw new IllegalStateException("OTHER_ORCA_LIBRARY");
        FilesUtil.expected(sdk,Pins.SDK);FilesUtil.expected(shim,Json.str(Json.get(binding,"shimSha256")));
        return Json.obj("sdkPath",sdk.getCanonicalPath(),"sdkSha256",Pins.SDK,"shimSha256",Json.get(binding,"shimSha256"),"nativeEvidence",nativeEvidence,"version",version,"capabilities",caps,"maps",maps,"phdr",FilesUtil.text(NativeApi.info(3)),"binding",binding,"abi",Arrays.asList(android.os.Build.SUPPORTED_ABIS),"api",android.os.Build.VERSION.SDK_INT,"fingerprint",android.os.Build.FINGERPRINT);
    }
}
