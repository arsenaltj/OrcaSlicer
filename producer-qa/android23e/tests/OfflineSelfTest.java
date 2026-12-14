package com.honor.forge.mobile.producerqa23e;

import java.io.*;
import java.nio.*;
import java.util.*;

/** Runs on the host JDK only. Synthetic oracle/parser tests are never described as SDK execution. */
public final class OfflineSelfTest {
    private static int checks;
    private static void good(boolean x,String why){FilesUtil.require(x,why);checks++;}
    private static void bad(Runnable f,String why){try{f.run();}catch(RuntimeException e){checks++;return;}throw new IllegalStateException("ACCEPTED_BAD_"+why);}
    private static byte[] scene(){ByteBuffer b=ByteBuffer.allocate(32+36+12+2+4).order(ByteOrder.LITTLE_ENDIAN);b.put("ORCASC01".getBytes(java.nio.charset.StandardCharsets.US_ASCII));b.putInt(3).putInt(1).putInt(1).putInt(1).putLong(0);for(float x:new float[]{2,4,6,10,4,6,2,16,6})b.putFloat(x);b.putInt(0).putInt(1).putInt(2).putShort((short)0).putInt(-1);return b.array();}
    private static byte[] change(byte[]b,int offset,int n){byte[]r=b.clone();ByteBuffer.wrap(r).order(ByteOrder.LITTLE_ENDIAN).putInt(offset,n);return r;}
    private static int[][] faces(int[][]a){int[][]b=new int[a.length][];for(int i=0;i<a.length;i++)b[i]=a[i].clone();return b;}
    private static GeometryOracle.Scene captured(Object value){List<Object>v=Json.list(Json.get(value,"vertices")),f=Json.list(Json.get(value,"faces"));double[][]vs=new double[v.size()][];int[][]fs=new int[f.size()][3];for(int i=0;i<v.size();i++)vs[i]=GeometryOracle.vector(v.get(i));for(int i=0;i<f.size();i++)for(int k=0;k<3;k++)fs[i][k]=(int)Json.integer(Json.list(f.get(i)).get(k));return new GeometryOracle.Scene(vs,fs);}
    private static void mirrorRegression(File actual) throws Exception {
        Object captured=Json.parse(FilesUtil.text(FilesUtil.read(actual,1000000)));GeometryOracle.Scene before=captured(Json.get(captured,"before")),after=captured(Json.get(captured,"after"));double[]delta=GeometryOracle.matrix(Json.get(Json.list(Json.get(Json.get(captured,"request"),"commands")).get(0),"deltaMatrix16"));
        good(before.vertices.length==8&&before.faces.length==12&&GeometryOracle.determinant(delta)==-3,"ACTUAL_QA_MIRROR_INPUT");GeometryOracle.transformed(before,after,delta);checks++;GeometryOracle.near(new double[]{GeometryOracle.signedVolume(before),GeometryOracle.signedVolume(after)},new double[]{960,2880},5e-6,"ACTUAL_QA_VOLUMES");checks++;
        GeometryOracle.transformed(before,before,GeometryOracle.identity());checks++;
        double[]positive={2,0,0,0,0,3,0,0,0,0,.5,0,4,-3,5,1};double[][]pv=new double[before.vertices.length][];for(int i=0;i<pv.length;i++)pv[i]=GeometryOracle.point(positive,before.vertices[i]);GeometryOracle.transformed(before,new GeometryOracle.Scene(pv,faces(before.faces)),positive);checks++;
        bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,faces(before.faces)),delta),"NEGATIVE_DET_UNFLIPPED");
        bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(pv,faces(after.faces)),positive),"POSITIVE_DET_FLIPPED");
        int[][]mixed=faces(after.faces);mixed[0]=before.faces[0].clone();bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,mixed),delta),"MIXED_FLIP");
        bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,Arrays.copyOf(after.faces,11)),delta),"DROPPED_FACE");int[][]duplicate=faces(after.faces);duplicate[1]=duplicate[0].clone();bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,duplicate),delta),"DUPLICATE_FACE");
        int[][]wrong=faces(after.faces);wrong[0][0]=(wrong[0][0]+4)%8;bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,wrong),delta),"WRONG_INDEX");int[][]cycle=faces(after.faces);int first=cycle[0][0];cycle[0][0]=cycle[0][1];cycle[0][1]=cycle[0][2];cycle[0][2]=first;bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(after.vertices,cycle),delta),"UNSUPPORTED_CYCLIC");
        double[][]wrongWorld=new double[after.vertices.length][];for(int i=0;i<wrongWorld.length;i++)wrongWorld[i]=after.vertices[i].clone();wrongWorld[0][0]+=.001;bad(()->GeometryOracle.transformed(before,new GeometryOracle.Scene(wrongWorld,after.faces),delta),"WRONG_WORLD");
        Object identity=Json.obj("entityAliasTableV1",Json.obj("instanceId","stable","sourceOccurrenceDigest","occurrence","inputSha256",Pins.ASYMMETRIC,"targetTopologyFingerprint","topology"),"canonicalFaceMapping",Json.obj("sha256","map","entryCount",12,"format","ORCAFM01","complete",true));GeometryOracle.publicationIdentity(identity,Json.copy(identity));checks++;
        for(String field:new String[]{"instanceId","sourceOccurrenceDigest","inputSha256","targetTopologyFingerprint"}){Object changed=Json.copy(identity);Json.map(Json.get(changed,"entityAliasTableV1")).put(field,"wrong");bad(()->GeometryOracle.publicationIdentity(identity,changed),"WRONG_IDENTITY_"+field);}
        Object mapChanged=Json.copy(identity);Json.map(Json.get(mapChanged,"canonicalFaceMapping")).put("sha256","wrong");bad(()->GeometryOracle.publicationIdentity(identity,mapChanged),"WRONG_CANONICAL_MAP");
    }
    public static void main(String[]args) throws Exception {
        Object wire=Json.parse("{\"config\":{\"count\":2},\"plate\":{\"slot\":0},\"canonical\":[1,0.5,-0.0],\"alias\":{\"index\":0},\"bool\":true,\"string\":\"2\"}");String raw=Json.write(Json.floatTransport(wire));
        good(raw.contains("\"count\":2.0")&&raw.contains("\"slot\":0.0")&&raw.contains("\"index\":0.0")&&raw.contains("true")&&raw.contains("\"2\"")&&raw.contains("0.5"),"WHOLE_WIRE_TRANSPORT");
        good(Json.write(Json.parse("[-0.0,1.0,0,1e2]")).equals("[-0.0,1.0,0,1e2]"),"LEXEME_PRESERVATION");
        good(!Json.same(Json.parse("[0]"),Json.parse("[0.0]")),"RAW_NUMBER_TYPE_DISTINCTION");
        good(Json.same(Json.integralCanonicalTestPayload(Json.parse("[2,0,-0.0,true,\"2\"]")),Json.integralCanonicalTestPayload(Json.parse("[2.0,0.0,0,true,\"2\"]"))),"INTEGRAL_TAMPER_FIXTURE_SEMANTICS");bad(()->Json.integralCanonicalTestPayload(Json.parse("[9007199254740992]")),"TOOL_NUMBER_RANGE");bad(()->Json.integralCanonicalTestPayload(Json.parse("[0.5]")),"FRACTIONAL_HASH_NOT_IMPROVISED");
        bad(()->Json.parse("{\"a\":1,\"a\":2}"),"DUPLICATE");bad(()->Json.parse("[NaN]"),"NAN_JSON");bad(()->Json.parse("[Infinity]"),"INFINITY_JSON");bad(()->Json.parse("01"),"LEADING_ZERO");bad(()->Json.write(Double.NaN),"NAN_WRITE");bad(()->Json.parse("[1,]"),"TRAILING_COMMA");bad(()->Json.number("1"),"STRING_NUMBER");bad(()->Json.number(true),"BOOL_NUMBER");
        good(FilesUtil.text(FilesUtil.utf8("测试😀")).equals("测试😀"),"UTF8_BYTES");try{FilesUtil.text(new byte[]{(byte)0xff});throw new IllegalStateException("INVALID_UTF8_ACCEPTED");}catch(java.nio.charset.CharacterCodingException expected){checks++;}
        byte[]s=scene();GeometryOracle.Scene parsed=GeometryOracle.scene(s);good(parsed.faces.length==1&&parsed.vertices.length==3,"SCENE_POSITIVE");
        bad(()->GeometryOracle.scene(Arrays.copyOf(s,s.length-1)),"TRUNCATED");bad(()->GeometryOracle.scene(Arrays.copyOf(s,s.length+1)),"TRAILING");bad(()->GeometryOracle.scene(change(s,8,-1)),"OVERFLOW_COUNT");bad(()->GeometryOracle.scene(change(s,32+36,3)),"INDEX");bad(()->GeometryOracle.scene(change(s,20,2)),"FLAGS");bad(()->GeometryOracle.scene(change(s,24,1)),"RESERVED");bad(()->GeometryOracle.scene(change(s,32,0x7fc00000)),"NONFINITE_VERTEX");byte[]palette=s.clone();palette[80]=1;bad(()->GeometryOracle.scene(palette),"PALETTE");
        double[]a=GeometryOracle.identity();a[12]=-6;a[13]=-10;a[14]=5;double[]d={-2,0,0,0,0,3,0,0,0,0,.5,0,4,-3,5,1};double[]m=GeometryOracle.multiply(d,a);
        GeometryOracle.near(m,new double[]{-2,0,0,0,0,3,0,0,0,0,.5,0,16,-33,7.5,1},1e-9,"MATRIX_LITERAL");checks++;GeometryOracle.near(GeometryOracle.point(m,new double[]{2,4,6}),new double[]{12,-21,10.5},1e-9,"POINT_LITERAL");checks++;
        bad(()->GeometryOracle.near(new double[]{1+2e-9},new double[]{1},1e-9,"EPS"),"MATRIX_TOLERANCE");bad(()->GeometryOracle.near(new double[]{6e-6},new double[]{0},5e-6,"EPS"),"SCENE_TOLERANCE");
        double[][]moved=new double[3][];for(int i=0;i<3;i++)moved[i]=GeometryOracle.point(d,parsed.vertices[i]);GeometryOracle.Scene after=new GeometryOracle.Scene(moved,new int[][]{{0,2,1}});GeometryOracle.transformed(parsed,after,d);checks++;moved[1][0]+=0.001;bad(()->GeometryOracle.transformed(parsed,after,d),"BAD_WORLD_VERTEX");
        File fixture=new File(args[0]);FilesUtil.expected(fixture,Pins.ASYMMETRIC);good(GeometryOracle.stlVertices(FilesUtil.read(fixture,4096)).length==8,"REAL_PUBLIC_STL_8_VERTICES");byte[]stl=FilesUtil.read(fixture,4096);bad(()->GeometryOracle.stlVertices(change(stl,80,13)),"STL_COUNT_MISMATCH");bad(()->GeometryOracle.stlVertices(change(stl,96,0x7fc00000)),"STL_NONFINITE");
        File root=new File(args[1]);root.mkdirs();good(FilesUtil.child(root,"own/evidence.json").getCanonicalPath().startsWith(root.getCanonicalPath()+File.separator),"OWN_CHILD");try{FilesUtil.child(root,"../escape");throw new IllegalStateException("ESCAPE_ACCEPTED");}catch(IOException expected){checks++;}
        mirrorRegression(new File(args[2]));
        System.out.println(Json.write(Json.obj("passed",true,"checks",checks,"issue","PROJ-HARNESS-Q01","repairRound",1,"scope","host pureJava tests plus replay of captured actual Android mirror geometry; SDK not loaded or executed")));
    }
}
