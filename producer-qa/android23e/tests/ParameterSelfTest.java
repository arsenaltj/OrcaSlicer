package com.honor.forge.mobile.producerqa23e;
import java.io.*;
import java.util.*;
/** Pure protocol tests. Does not load or execute NativeApi. */
public final class ParameterSelfTest {
 private static int checks;
 private static void good(boolean x,String why){FilesUtil.require(x,why);checks++;}
 private static void bad(Runnable f){try{f.run();}catch(RuntimeException e){checks++;return;}throw new IllegalStateException("BAD_INPUT_ACCEPTED");}
 public static void main(String[] args) throws Exception {
  File assets=new File(args[0]);
  for(String suite:new String[]{"a","b"}){Object plan=Json.parse(FilesUtil.text(FilesUtil.read(new File(assets,"parameter-"+suite+".json"),1024*1024)));int count=suite.equals("a")?6:8;
   for(int i=0;i<count;i++){Object c=ParameterProtocol.select(plan,suite,i);List<Object> script=Json.list(Json.get(c,"requests"));Map<String,Object> idx=Json.map(Json.get(c,"indices"));good(script.size()==(suite.equals("b")?25:i<4?19:i==4?7:4),"CASE_COUNTS");
    if(idx.containsKey("coldReopen"))good(Json.integer(idx.get("close"))+1==Json.integer(idx.get("coldReopen"))&&Json.integer(idx.get("closeCold"))==Json.integer(idx.get("coldReopen"))+1,"CLOSE_BEFORE_NEW_CONTEXT");
    Object opened=ParameterProtocol.materialize(Json.get(script.get(0),"request"),"/data/user/0/com.honor.forge.mobile.producerqa23e/no_backup/run-20261116T000000-00000000/cube.obj","own");good(Json.get(opened,"inputPath").equals("/data/user/0/com.honor.forge.mobile.producerqa23e/no_backup/run-20261116T000000-00000000/cube.obj"),"OWN_INPUT");
   }
   Object contextWrong=Json.copy(plan);Object first=Json.list(Json.get(contextWrong,"cases")).get(0);Map<String,Object> order=Json.map(Json.get(first,"indices"));Object close=order.get("close");order.put("close",order.get("coldReopen"));order.put("coldReopen",close);bad(()->ParameterProtocol.select(contextWrong,suite,0));
   bad(()->ParameterProtocol.select(plan,suite,-1));bad(()->ParameterProtocol.select(plan,"foreign",0));Object wrong=Json.copy(plan);Json.map(wrong).put("executeCalls",new Json.Num("9223372036854775808"));bad(()->ParameterProtocol.select(wrong,suite,0));Object source=Json.copy(plan);Json.map(source).put("fixtureSha256","wrong");bad(()->ParameterProtocol.select(source,suite,0));
  }
  bad(()->ParameterProtocol.resolve(Json.obj("$ref","0/result"),Json.arr()));bad(()->ParameterProtocol.resolve(Json.obj("$ref","99999999999999999999/result"),Json.arr()));
  good(Json.write(Json.get(ParameterProtocol.resolve(Json.obj("$ref","0/result"),Json.arr(Json.obj("result",Json.obj("exact",new Json.Num("9007199254740993"))))),"exact")).equals("9007199254740993"),"EXACT_INTEGER_REF");
  bad(()->Json.integer(Json.parse("9223372036854775808")));bad(()->Json.integer(Json.parse("1.5")));
  good(FilesUtil.text(FilesUtil.utf8(";PARAMETER_印")).equals(";PARAMETER_印"),"UNICODE_BYTES");try{FilesUtil.text(new byte[]{(byte)0xff});throw new IllegalStateException("UTF8_ACCEPTED");}catch(java.nio.charset.CharacterCodingException e){checks++;}
  Object item=Json.obj("expectError","PARAMETER_RANGE_INVALID:key","expectedCode","SLICING_FAILED");Object reply=Json.obj("sourceCommit",Pins.SOURCE,"ok",false,"error",Json.obj("code","SLICING_FAILED","message","PARAMETER_RANGE_INVALID:key"));ParameterProtocol.response(item,8,reply);checks++;
  bad(()->ParameterProtocol.response(item,0,reply));Object changed=Json.copy(reply);Json.map(Json.get(changed,"error")).put("message","unrelated");bad(()->ParameterProtocol.response(item,8,changed));
  if(args.length==2){List<Object> frames=Json.list(Json.parse(FilesUtil.text(FilesUtil.read(new File(args[1]),32*1024*1024))));for(Object frame:frames){Object c=Json.get(frame,"case");List<Object> calls=Json.list(Json.get(frame,"calls")),requests=Json.arr(),replies=Json.arr();for(int i=0;i<calls.size();i++){Object call=calls.get(i);requests.add(Json.get(call,"request"));replies.add(Json.get(call,"response"));ParameterProtocol.response(Json.list(Json.get(c,"requests")).get(i),(int)Json.integer(Json.get(call,"code")),Json.get(call,"response"));}ParameterProtocol.validate(c,requests,replies);checks++;
   if(Json.map(Json.get(c,"indices")).containsKey("afterAdopt")){int index=(int)Json.integer(Json.get(Json.get(c,"indices"),"afterAdopt"));List<Object> wrong=Json.list(Json.copy(replies));Json.map(Json.get(Json.get(wrong.get(index),"result"),"authority")).put("projectId","foreign");bad(()->ParameterProtocol.validate(c,requests,wrong));int restored=(int)Json.integer(Json.get(Json.get(c,"indices"),"afterRestore"));List<Object> empty=Json.list(Json.copy(replies));Json.map(Json.get(Json.get(empty.get(restored),"result"),"project")).put("objects",Json.arr());bad(()->ParameterProtocol.validate(c,requests,empty));}
  }}
  System.out.println(Json.write(Json.obj("passed",true,"checks",checks,"scope","pureJava protocol only; no SDK or device")));
 }
}
