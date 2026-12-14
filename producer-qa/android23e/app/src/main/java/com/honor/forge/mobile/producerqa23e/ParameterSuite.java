package com.honor.forge.mobile.producerqa23e;
import java.io.*;
import java.nio.*;
import java.util.*;

/** One fixed case per instrumentation process; no second active native context. */
public final class ParameterSuite {
 private final android.content.Context app;private final File root;private long handle;private int creates,destroys;private boolean unknown;
 public ParameterSuite(android.content.Context app,File root){this.app=app;this.root=root;}
 private void create() throws Exception {FilesUtil.require(handle==0&&!unknown,"ONE_CONTEXT_REQUIRED");unknown=true;handle=NativeApi.create(FilesUtil.utf8(FilesUtil.child(root,"workspace").getCanonicalPath()));FilesUtil.require(handle!=0,"CREATE_FAILED");creates++;unknown=false;}
 private void destroy() throws Exception {if(handle!=0){long owned=handle;handle=0;unknown=true;NativeApi.destroy(owned);destroys++;unknown=false;}}
 public Object run(String suite,int ordinal,String nonce) throws Exception {
  FilesUtil.require(nonce.matches("[a-f0-9]{64}"),"IDENTITY_NONCE");
  String stat=FilesUtil.text(FilesUtil.read(new FileInputStream("/proc/self/stat"),65536));
  String[] fields=stat.substring(stat.lastIndexOf(") ")+2).trim().split(" +");long startTicks=Long.parseLong(fields[19]);
  FilesUtil.atomic(FilesUtil.child(root,"identity-ready.json"),FilesUtil.utf8(Json.write(Json.obj("runId",root.getName(),"suite",suite,"ordinal",ordinal,"nonce",nonce,"pid",android.os.Process.myPid(),"uid",android.os.Process.myUid(),"startTicks",startTicks))));
  long caseDeadline=android.os.SystemClock.elapsedRealtime()+44000;long handshakeDeadline=android.os.SystemClock.elapsedRealtime()+15000;File release=FilesUtil.child(root,"identity-release.txt");
  while(!release.isFile()&&android.os.SystemClock.elapsedRealtime()<handshakeDeadline)Thread.sleep(20);
  FilesUtil.require(release.isFile()&&FilesUtil.text(FilesUtil.read(new FileInputStream(release),128)).equals(nonce),"LIVE_IDENTITY_RELEASE_REQUIRED");
  Object plan;try(InputStream in=app.getAssets().open("parameter-"+suite+".json")){plan=Json.parse(FilesUtil.text(FilesUtil.read(in,1024*1024)));}
  Object c=ParameterProtocol.select(plan,suite,ordinal);File input=FilesUtil.child(root,"cube.obj");try(InputStream in=app.getAssets().open("parameter-cube.obj")){FilesUtil.atomic(input,FilesUtil.read(in,4096));}FilesUtil.expected(input,ParameterProtocol.CUBE);
  FilesUtil.atomic(FilesUtil.child(root,"loader.json"),FilesUtil.utf8(Json.write(Loader.load(app))));List<Object> replies=Json.arr(),requests=Json.arr(),metas=Json.arr();List<Object> script=Json.list(Json.get(c,"requests"));Object indices=Json.get(c,"indices");long deadline=caseDeadline;
  FilesUtil.atomic(FilesUtil.child(root,"plan.json"),FilesUtil.utf8(Json.write(plan)));FilesUtil.atomic(FilesUtil.child(root,"case.json"),FilesUtil.utf8(Json.write(c)));
  try {create();for(int i=0;i<script.size();i++){
    FilesUtil.require(android.os.SystemClock.elapsedRealtime()<deadline,"PARAM_CASE_DEADLINE");String label=null;for(Map.Entry<String,Object> e:Json.map(indices).entrySet())if(Json.integer(e.getValue())==i)label=e.getKey();FilesUtil.require(label!=null,"PARAM_LABEL");
    if(label.equals("coldReopen")){destroy();create();}
    Object item=script.get(i),request=ParameterProtocol.resolve(Json.get(item,"request"),replies);
    // Only planned opening/restore objects have tokens; native normalized requests already contain device identities.
    if(Json.map(request).containsValue("$INPUT")||Json.map(request).containsKey("restoreRequest"))request=ParameterProtocol.materialize(request,input.getCanonicalPath(),root.getName()+"-"+suite+ordinal);
    byte[] raw=FilesUtil.utf8(Json.write(request));String prefix=String.format(Locale.ROOT,"calls/%03d",i);FilesUtil.atomic(FilesUtil.child(root,prefix+".request.json"),raw);byte[][] result=NativeApi.execute(handle,raw);FilesUtil.require(result!=null&&result.length==2&&result[0].length==4,"PARAM_NATIVE_SHAPE");int code=ByteBuffer.wrap(result[0]).order(ByteOrder.LITTLE_ENDIAN).getInt();FilesUtil.atomic(FilesUtil.child(root,prefix+".response.json"),result[1]);Object reply=Json.parse(FilesUtil.text(result[1]));Object meta=Json.obj("ordinal",i,"label",label,"episode",creates,"code",code,"requestSha256",FilesUtil.sha(raw),"responseSha256",FilesUtil.sha(result[1]));FilesUtil.atomic(FilesUtil.child(root,prefix+".meta.json"),FilesUtil.utf8(Json.write(meta)));metas.add(meta);requests.add(request);replies.add(reply);ParameterProtocol.response(item,code,reply);
   }ParameterProtocol.validate(c,requests,replies);
  }finally{destroy();FilesUtil.atomic(FilesUtil.child(root,"lifecycle.json"),FilesUtil.utf8(Json.write(Json.obj("creates",creates,"destroys",destroys,"unknown",unknown,"active",handle!=0))));}
  FilesUtil.require(!unknown&&handle==0&&creates==destroys&&creates==Json.integer(Json.get(Json.get(c,"topology"),"episodes")),"PARAM_LIFECYCLE");return Json.obj("passed",true,"suite",suite,"caseId",Json.get(c,"caseId"),"ordinal",ordinal,"executeCalls",replies.size(),"creates",creates,"destroys",destroys,"runId",root.getName(),"identityNonce",nonce,"startTicks",startTicks,"pid",android.os.Process.myPid(),"uid",android.os.Process.myUid(),"deviceRoot",root.getCanonicalPath(),"rawEvidence",true,"scope","producer_parameter_only_no_App_CAS");
 }
}
