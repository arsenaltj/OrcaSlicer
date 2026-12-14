package com.honor.forge.mobile.producerqa23e;

import android.app.Instrumentation;
import android.os.Bundle;
import java.io.*;
import java.util.*;

/** Never sends native payloads through Binder. All evidence remains in the target's private run. */
public final class SmokeInstrumentation extends Instrumentation {
    private Bundle args;
    @Override public void onCreate(Bundle b){super.onCreate(b);args=b==null?new Bundle():new Bundle(b);start();}
    @Override public void onStart(){
        Bundle result=new Bundle();File root=null;int resultCode=0;
        try{
            String run=args.getString("runId","");FilesUtil.require(run.matches("run-[0-9]{8}T[0-9]{6}-[a-f0-9]{8}"),"RUN_ID_REQUIRED");
            FilesUtil.require("fresh-device-grant-reviewed".equals(args.getString("authorization")),"RUNNER_GRANT_REQUIRED");
            root=FilesUtil.child(getTargetContext().getNoBackupFilesDir(),run);
            if("cleanup".equals(args.getString("mode"))){
                FilesUtil.expected(new File(root,"summary.json"),args.getString("summarySha256",""));FilesUtil.expected(new File(root,"files.json"),args.getString("filesSha256",""));
                remove(root,root,new HashSet<>(),0);result.putBoolean("cleaned",!root.exists());finish(-1,result);return;
            }
            FilesUtil.require(!args.containsKey("mode"),"UNKNOWN_MODE");FilesUtil.require(root.mkdir(),"RUN_ALREADY_EXISTS");
            Object summary;
            try{if(args.containsKey("parameterSuite")){String suite=args.getString("parameterSuite","");String ordinal=args.getString("caseOrdinal","");FilesUtil.require((suite.equals("a")||suite.equals("b"))&&ordinal.matches("[0-7]"),"PARAMETER_ALLOWLIST");summary=new ParameterSuite(getTargetContext(),root).run(suite,Integer.parseInt(ordinal),args.getString("identityNonce",""));}else{FilesUtil.require(!args.containsKey("caseOrdinal"),"UNEXPECTED_CASE_ORDINAL");summary=new SmokeSuite(getTargetContext(),root,android.os.SystemClock.elapsedRealtime()+1380000L).run();}resultCode=-1;}
            catch(Throwable error){StringWriter w=new StringWriter();error.printStackTrace(new PrintWriter(w));FilesUtil.atomic(FilesUtil.child(root,"failure.txt"),FilesUtil.utf8(w.toString()));summary=Json.obj("passed",false,"failure",error.toString(),"scope","producer-only C ABI; device result may be partial");}
            FilesUtil.atomic(FilesUtil.child(root,"summary.json"),FilesUtil.utf8(Json.write(summary)));
            List<Object> inventory=Json.arr();scan(root,root,inventory,new long[]{0});FilesUtil.atomic(FilesUtil.child(root,"files.json"),FilesUtil.utf8(Json.write(inventory)));
            result.putString("runId",run);result.putString("summarySha256",FilesUtil.sha(new File(root,"summary.json")));result.putString("filesSha256",FilesUtil.sha(new File(root,"files.json")));result.putInt("fileCount",inventory.size());result.putBoolean("passed",resultCode==-1);result.putString("scope","producer_only_no_MainApp_CAS_or_performance");
        }catch(Throwable e){result.putString("error",e.toString().substring(0,Math.min(1024,e.toString().length())));resultCode=0;}
        // Fixed small scalar-only Bundle, comfortably below64KiB. Full requests/results/scene/map are files.
        finish(resultCode,result);
    }
    private static void scan(File root,File dir,List<Object> inventory,long[]total) throws Exception {
        File[]files=dir.listFiles();if(files==null)throw new IOException("INVENTORY_LIST");Arrays.sort(files,Comparator.comparing(File::getName));
        for(File f:files){FilesUtil.require(f.getCanonicalPath().startsWith(root.getCanonicalPath()+File.separator),"INVENTORY_ESCAPE");if(f.isDirectory())scan(root,f,inventory,total);else{total[0]+=f.length();FilesUtil.require(total[0]<=512L*1024*1024&&inventory.size()<5000,"INVENTORY_LIMIT");inventory.add(Json.obj("path",f.getCanonicalPath().substring(root.getCanonicalPath().length()+1),"bytes",f.length(),"sha256",FilesUtil.sha(f)));}}
    }
    private static void remove(File root,File file,Set<String> visited,int depth) throws Exception {
        FilesUtil.require(depth<64&&visited.size()<6000&&visited.add(file.getCanonicalPath()),"CLEANUP_TRAVERSAL_LIMIT");
        FilesUtil.require((android.system.Os.lstat(file.getPath()).st_mode&android.system.OsConstants.S_IFMT)!=android.system.OsConstants.S_IFLNK,"CLEANUP_SYMLINK");
        FilesUtil.require(file.getCanonicalFile().equals(root.getCanonicalFile())||file.getCanonicalPath().startsWith(root.getCanonicalPath()+File.separator),"CLEANUP_ESCAPE");
        if(file.isDirectory()){File[]children=file.listFiles();if(children==null)throw new IOException("CLEANUP_LIST");for(File child:children)remove(root,child,visited,depth+1);}
        FilesUtil.require(file.delete(),"CLEANUP_DELETE");
    }
}
