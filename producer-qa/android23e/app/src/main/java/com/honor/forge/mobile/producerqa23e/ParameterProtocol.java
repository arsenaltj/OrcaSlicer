package com.honor.forge.mobile.producerqa23e;
import java.io.File;
import java.util.*;

/** Fixed plans only; no SDK/Android dependency. Raw evidence is checked again on host. */
public final class ParameterProtocol {
 private ParameterProtocol() {}
 public static final String CUBE="eb07cc088b42a704b63a38105f26fd5f806c2d391d3693f1587f4a136d20c763";
 private static final String[][] KEYS={{"layer_height","seam_position","machine_start_gcode","filament_type","post_process","start_end_points"},{"enable_support","sparse_infill_density","wall_loops","nozzle_temperature","retraction_length","line_width","bridge_speed","bed_mesh_probe_distance"}};
 public static Object select(Object plan,String suite,int ordinal) {
  FilesUtil.require(suite.equals("a")||suite.equals("b"),"FIXED_SUITE");int s=suite.equals("a")?0:1;
  List<Object> cases=Json.list(Json.get(plan,"cases"));FilesUtil.require(Json.get(plan,"suite").equals(suite)&&Json.get(plan,"fixtureSha256").equals(CUBE)&&cases.size()==KEYS[s].length,"PLAN_IDENTITY");
  FilesUtil.require(ordinal>=0&&ordinal<cases.size(),"CASE_ORDINAL");long count=0;
  for(int i=0;i<cases.size();i++){Object c=cases.get(i);FilesUtil.require(Json.get(c,"key").equals(KEYS[s][i])&&Json.get(c,"scope").equals("project")&&Json.get(c,"caseId").equals(suite+"-"+i+"-"+KEYS[s][i]),"FIXED_CASE");List<Object> requests=Json.list(Json.get(c,"requests"));count+=requests.size();FilesUtil.require(requests.size()==(s==1?25:(i<4?19:i==4?7:4)),"CASE_COUNT");Map<String,Object> indices=Json.map(Json.get(c,"indices"));Set<Long> seen=new HashSet<>();for(Object index:indices.values())FilesUtil.require(seen.add(Json.integer(index))&&Json.integer(index)>=0&&Json.integer(index)<requests.size(),"LABEL_INDEX");FilesUtil.require(seen.size()==requests.size(),"LABEL_COVERAGE");}
  for(Object c:cases){Object idx=Json.get(c,"indices");Map<String,Object> m=Json.map(idx);boolean cold=m.containsKey("coldReopen");FilesUtil.require(Json.integer(Json.get(Json.get(c,"topology"),"episodes"))==(cold?2:1),"SINGLE_CONTEXT_EPISODES");if(cold)FilesUtil.require(Json.integer(Json.get(idx,"close"))+1==Json.integer(Json.get(idx,"coldReopen"))&&Json.integer(Json.get(idx,"closeCold"))==Json.integer(Json.get(idx,"coldReopen"))+1,"SINGLE_CONTEXT_ORDER");}
  FilesUtil.require(count==(s==0?87:200)&&Json.integer(Json.get(plan,"executeCalls"))==count,"PLAN_COUNT");return cases.get(ordinal);
 }
 public static Object resolve(Object value,List<Object> replies) {
  if(value instanceof Map){Map<String,Object> m=Json.map(value);if(m.size()==1&&m.containsKey("$ref")){String[] parts=Json.str(m.get("$ref")).split("/",-1);int index=Integer.parseInt(parts[0]);FilesUtil.require(index>=0&&index<replies.size(),"REF_NOT_PRIOR");Object x=replies.get(index);for(int i=1;i<parts.length;i++){String p=parts[i].replace("~1","/").replace("~0","~");x=x instanceof List?Json.list(x).get(Integer.parseInt(p)):Json.get(x,p);}return Json.copy(x);}Map<String,Object> out=Json.obj();for(String k:m.keySet())out.put(k,resolve(m.get(k),replies));return out;}
  if(value instanceof List){List<Object> out=Json.arr();for(Object x:Json.list(value))out.add(resolve(x,replies));return out;}return value;
 }
 public static Object materialize(Object request,String input,String identity) {
  Map<String,Object> r=Json.map(Json.copy(request));if("openProjectSession".equals(r.get("operation"))){boolean tokens="$INPUT".equals(r.get("inputPath"))&&"$WORKSPACE".equals(r.get("workspaceId"))&&"$PROJECT".equals(r.get("projectId"));boolean nativeBound=input.equals(r.get("inputPath"))&&identity.equals(r.get("workspaceId"))&&identity.equals(r.get("projectId"));FilesUtil.require(tokens||nativeBound,"DECLARED_PATH_TOKENS");r.put("inputPath",input);r.put("workspaceId",identity);r.put("projectId",identity);}
  if(r.containsKey("restoreRequest"))r.put("restoreRequest",materialize(r.get("restoreRequest"),input,identity));return r;
 }
 public static void response(Object item,int code,Object reply) {
  FilesUtil.require(Pins.SOURCE.equals(Json.get(reply,"sourceCommit")),"PARAM_SOURCE");Map<String,Object> m=Json.map(item);
  if(m.containsKey("expectError")){Object error=Json.get(reply,"error");FilesUtil.require(code!=0&&Boolean.FALSE.equals(Json.get(reply,"ok"))&&Json.str(Json.get(error,"message")).contains(Json.str(m.get("expectError"))),"PARAM_WRONG_ERROR");if(m.containsKey("expectedCode"))FilesUtil.require(Json.get(error,"code").equals(m.get("expectedCode")),"PARAM_WRONG_ERROR_CODE");}
  else FilesUtil.require(code==0&&Boolean.TRUE.equals(Json.get(reply,"ok")),"PARAM_UNEXPECTED_ERROR");
 }
 private static Object at(Object c,List<Object> replies,String label){return Json.get(replies.get((int)Json.integer(Json.get(Json.get(c,"indices"),label))),"result");}
 public static void validate(Object c,List<Object> requests,List<Object> replies) {
  FilesUtil.require(replies.size()==Json.list(Json.get(c,"requests")).size()&&requests.size()==replies.size(),"PARAM_COMPLETE_CALLS");Object baseline=at(c,replies,"baseline"),bp=Json.get(baseline,"project"),ba=Json.get(baseline,"authority"),open=requests.get(0);String key=Json.str(Json.get(c,"key"));Map<String,Object> indices=Json.map(Json.get(c,"indices"));
  if(Json.map(c).containsKey("baselineExpected"))FilesUtil.require(Json.get(Json.get(bp,"config"),key).equals(Json.get(c,"baselineExpected"))&&Json.get(Json.get(bp,"config"),"nozzle_diameter").equals("0.4"),"PARAM_B0_CONTEXT");
  for(String label:indices.keySet()) {int index=(int)Json.integer(indices.get(label));Object reply=replies.get(index);if(!Boolean.TRUE.equals(Json.get(reply,"ok")))continue;Object result=Json.get(reply,"result");Map<String,Object> r=Json.map(result);Object authority=r.get("authority");
   if(authority!=null){for(String field:new String[]{"workspaceId","projectId","inputSha256","activationGeneration"})FilesUtil.require(Json.same(Json.get(authority,field),Json.get(open,field)),"PARAM_AUTHORITY_"+label);if(!label.equals("coldReopen"))FilesUtil.require(Json.get(authority,"sessionId").equals(Json.get(ba,"sessionId")),"PARAM_SESSION");else FilesUtil.require(!Json.get(authority,"sessionId").equals(Json.get(ba,"sessionId")),"PARAM_COLD_SESSION");
    int revision=1,geometry=1;if(Arrays.asList("candidate","sameBody","committing","adopt","afterAdopt","clearNoop").contains(label))revision=2;else if(Arrays.asList("restore","adoptRestore","afterRestore").contains(label)){revision=3;geometry=2;}else if(Arrays.asList("redo","adoptRedo","afterRedo","coldReopen").contains(label)){revision=4;geometry=3;}FilesUtil.require(Json.integer(Json.get(authority,"revision"))==revision&&Json.integer(Json.get(authority,"geometryRevision"))==geometry,"PARAM_AUTHORITY_VERSION");}
   if(r.containsKey("project")){Object p=r.get("project");FilesUtil.require(Json.get(p,"inputSha256").equals(CUBE)&&Json.get(p,"inputPath").equals(Json.get(open,"inputPath"))&&Json.get(p,"projectId").equals(Json.get(open,"projectId"))&&Json.same(Json.get(p,"sessionAuthority"),authority),"PARAM_PROJECT_IDENTITY");FilesUtil.require(Json.same(Json.get(p,"objects"),Json.get(bp,"objects")),"PARAM_OBJECT_CLOSURE");
    if(label.startsWith("afterBad")||label.equals("afterRejected")||label.equals("beforeDiscard")||label.equals("afterDiscard"))FilesUtil.require(Json.same(p,bp)&&Json.same(authority,ba),"PARAM_FAILURE_CHANGED_STATE");
    if(Arrays.asList("candidate","sameBody","committing","adopt","afterAdopt","redo","adoptRedo","afterRedo","coldReopen").contains(label)){FilesUtil.require(Json.get(Json.get(p,"config"),key).equals(Json.get(c,"expectedSerialized")),"PARAM_EFFECTIVE_VALUE");Map<String,Object> a=Json.map(Json.copy(Json.get(p,"config"))),b=Json.map(Json.copy(Json.get(bp,"config")));a.remove(key);b.remove(key);FilesUtil.require(Json.same(a,b),"PARAM_NON_TARGET_CONFIG");}
    if(label.equals("restore")||label.equals("adoptRestore")||label.equals("afterRestore"))FilesUtil.require(Json.same(Json.get(p,"config"),Json.get(bp,"config")),"PARAM_RESTORE_CONFIG");
    FilesUtil.require(Json.same(Json.get(p,"projectRevision"),Json.get(authority,"revision"))&&Json.same(Json.get(p,"geometryRevision"),Json.get(authority,"geometryRevision"))&&FilesUtil.sha(FilesUtil.utf8(Json.write(Json.get(p,"projectCommands")))).equals(Json.get(authority,"commandPrefixHash")),"PARAM_PROJECT_HISTORY");
   }
   Object request=requests.get(index);
   if(r.containsKey("normalizedRequest")){Object normalized=r.get("normalizedRequest");for(String field:new String[]{"workspaceId","projectId","inputSha256","activationGeneration","inputPath"})FilesUtil.require(Json.same(Json.get(normalized,field),Json.get(open,field)),"PARAM_NORMALIZED_IDENTITY");Object source=Json.map(request).containsKey("restoreRequest")?Json.get(request,"restoreRequest"):open;List<Object> commands=Json.list(Json.copy(Json.get(source,"projectCommands")));if(Json.map(request).containsKey("config"))commands.add(Json.obj("type","setParameters","scope","project","values",Json.get(request,"config")));FilesUtil.require(Json.same(Json.get(normalized,"projectCommands"),commands)&&Json.same(Json.get(result,"normalizedCommands"),commands)&&Json.same(Json.get(Json.get(result,"project"),"projectCommands"),commands),"PARAM_NORMALIZED_HISTORY");FilesUtil.require(Json.same(Json.get(normalized,"config"),Json.get(source,"config"))&&Json.same(Json.get(normalized,"dependencyRefs"),Json.get(source,"dependencyRefs")),"PARAM_NORMALIZED_BASELINE");FilesUtil.require(Json.get(result,"requestId").equals(Json.get(request,"requestId"))&&Json.get(result,"requestHash").equals(FilesUtil.sha(FilesUtil.utf8(Json.write(request)))),"PARAM_NATIVE_BODY_HASH");}
   if(Json.get(request,"operation").equals("adoptProjectRevision"))FilesUtil.require(Json.same(authority,Json.get(request,"committedAuthority")),"PARAM_ADOPT_JOIN");
   if(Json.get(request,"operation").equals("closeProjectSession"))FilesUtil.require(Json.get(result,"sessionId").equals(Json.get(request,"sessionId")),"PARAM_CLOSE_JOIN");
  }
 }
}
