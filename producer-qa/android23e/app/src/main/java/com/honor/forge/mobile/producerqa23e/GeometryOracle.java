package com.honor.forge.mobile.producerqa23e;

import java.nio.*;
import java.util.*;

/** Independent arithmetic/parser, no SDK/Eigen dependency. Fixed card tolerances cannot be raised by arguments. */
public final class GeometryOracle {
    private GeometryOracle() {}
    public static final double MATRIX_EPS=1e-9,SCENE_EPS=5e-6;
    public static final class Scene {
        public final double[][] vertices;public final int[][] faces;
        Scene(double[][]v,int[][]f){vertices=v;faces=f;}
    }
    public static Scene scene(byte[] b){
        FilesUtil.require(b.length>=32&&new String(b,0,8,java.nio.charset.StandardCharsets.US_ASCII).equals("ORCASC01"),"SCENE_MAGIC");
        ByteBuffer in=ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN);in.position(8);long nv=in.getInt()&0xffffffffL,nt=in.getInt()&0xffffffffL,np=in.getInt()&0xffffffffL;int flags=in.getInt();long reserved=in.getLong();
        FilesUtil.require(nv>0&&nv<=2000000&&nt>0&&nt<=1000000&&np>0&&np<=65536&&flags==1&&reserved==0,"SCENE_COUNTS_FLAGS");
        long needed=32+nv*12+nt*12+nt*2+np*4;FilesUtil.require(needed==b.length,"SCENE_LENGTH");
        double[][]v=new double[(int)nv][3];for(double[]p:v)for(int k=0;k<3;k++){p[k]=in.getFloat();FilesUtil.require(Double.isFinite(p[k]),"SCENE_NONFINITE");}
        int[][]f=new int[(int)nt][3];for(int[]face:f)for(int k=0;k<3;k++){long index=in.getInt()&0xffffffffL;FilesUtil.require(index<nv,"SCENE_INDEX");face[k]=(int)index;}
        for(int i=0;i<nt;i++)FilesUtil.require((in.getShort()&0xffff)<np,"SCENE_PALETTE");
        return new Scene(v,f);
    }
    public static double[][] stlVertices(byte[] b){
        FilesUtil.require(b.length>=84,"STL_HEADER");ByteBuffer in=ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN);long n=in.getInt(80)&0xffffffffL;FilesUtil.require(n>0&&n<=200001&&84+n*50==b.length,"STL_SIZE");
        LinkedHashMap<String,double[]> unique=new LinkedHashMap<>();for(int i=0;i<n;i++){in.position(84+i*50+12);for(int p=0;p<3;p++){double[]v={in.getFloat(),in.getFloat(),in.getFloat()};for(double x:v)FilesUtil.require(Double.isFinite(x),"STL_NONFINITE");unique.put(Arrays.toString(v),v);}}
        return unique.values().toArray(new double[0][]);
    }
    public static double[] matrix(Object x){List<Object>a=Json.list(x);FilesUtil.require(a.size()==16,"MATRIX16");double[]m=new double[16];for(int i=0;i<16;i++)m[i]=Json.number(a.get(i));return m;}
    public static Object json(double[] v){List<Object>a=Json.arr();for(double n:v)a.add(n);return a;}
    public static double[] identity(){return new double[]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
    public static double[] multiply(double[] a,double[] b){FilesUtil.require(a.length==16&&b.length==16,"MATRIX16");double[]c=new double[16];for(int col=0;col<4;col++)for(int row=0;row<4;row++)for(int k=0;k<4;k++)c[col*4+row]+=a[k*4+row]*b[col*4+k];return c;}
    public static double[] point(double[]m,double[]v){double[]r=new double[3];for(int row=0;row<3;row++){r[row]=m[12+row];for(int k=0;k<3;k++)r[row]+=m[k*4+row]*v[k];}return r;}
    public static void near(double[]actual,double[]expected,double eps,String what){FilesUtil.require(actual.length==expected.length,what+"_LENGTH");for(int k=0;k<actual.length;k++)FilesUtil.require(Double.isFinite(actual[k])&&Double.isFinite(expected[k])&&Math.abs(actual[k]-expected[k])<=eps,what+"_"+k+" actual="+actual[k]+" expected="+expected[k]);}
    public static double[] vector(Object x){List<Object>a=Json.list(x);FilesUtil.require(a.size()==3,"VECTOR3");return new double[]{Json.number(a.get(0)),Json.number(a.get(1)),Json.number(a.get(2))};}
    public static void descriptor(double[][]source,double[]m,Scene baseline,Object ctx){
        double[]lo={Double.POSITIVE_INFINITY,Double.POSITIVE_INFINITY,Double.POSITIVE_INFINITY},hi={Double.NEGATIVE_INFINITY,Double.NEGATIVE_INFINITY,Double.NEGATIVE_INFINITY};
        List<double[]>world=new ArrayList<>();for(double[]s:source){double[]p=point(m,s);world.add(p);for(int k=0;k<3;k++){lo[k]=Math.min(lo[k],p[k]);hi[k]=Math.max(hi[k],p[k]);}}
        // Both sets checked: no unexpected native vertex and no missing original source vertex.
        for(double[]p:baseline.vertices)FilesUtil.require(world.stream().anyMatch(q->distance(p,q)<=SCENE_EPS),"BASELINE_UNEXPECTED_VERTEX");
        for(double[]p:world)FilesUtil.require(Arrays.stream(baseline.vertices).anyMatch(q->distance(p,q)<=SCENE_EPS),"BASELINE_MISSING_VERTEX");
        Object bounds=Json.get(ctx,"canonicalBoundsWorld");near(vector(Json.get(bounds,"min")),lo,MATRIX_EPS,"MIN");near(vector(Json.get(bounds,"max")),hi,MATRIX_EPS,"MAX");
        double[]pivot=new double[3];for(int k=0;k<3;k++)pivot[k]=(lo[k]+hi[k])/2;near(vector(Json.get(ctx,"pivotWorld")),pivot,MATRIX_EPS,"PIVOT");
    }
    private static double distance(double[]a,double[]b){return Math.max(Math.abs(a[0]-b[0]),Math.max(Math.abs(a[1]-b[1]),Math.abs(a[2]-b[2])));}
    private static double[] cross(double[]a,double[]b){return new double[]{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
    private static double dot(double[]a,double[]b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
    private static double[] subtract(double[]a,double[]b){return new double[]{a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
    public static double determinant(double[]d){return dot(new double[]{d[0],d[1],d[2]},cross(new double[]{d[4],d[5],d[6]},new double[]{d[8],d[9],d[10]}));}
    private static void validFaces(Scene s){Set<String>seen=new HashSet<>();for(int[]f:s.faces){FilesUtil.require(f.length==3,"FACE_ARITY");for(int i:f)FilesUtil.require(i>=0&&i<s.vertices.length,"FACE_INDEX");FilesUtil.require(f[0]!=f[1]&&f[1]!=f[2]&&f[0]!=f[2],"FACE_COLLAPSED");int lo=Math.min(f[0],Math.min(f[1],f[2])),hi=Math.max(f[0],Math.max(f[1],f[2]));FilesUtil.require(seen.add(lo+":"+(f[0]+f[1]+f[2]-lo-hi)+":"+hi),"DUPLICATE_FACE");}}
    private static boolean closed(Scene s){Map<String,Integer>counts=new HashMap<>(),balance=new HashMap<>();for(int[]f:s.faces)for(int k=0;k<3;k++){int a=f[k],b=f[(k+1)%3];String key=Math.min(a,b)+":"+Math.max(a,b);counts.put(key,counts.getOrDefault(key,0)+1);balance.put(key,balance.getOrDefault(key,0)+(a<b?1:-1));}for(String k:counts.keySet())if(counts.get(k)!=2||balance.get(k)!=0)return false;return true;}
    public static double signedVolume(Scene s){double volume=0;for(int[]f:s.faces)volume+=dot(s.vertices[f[0]],cross(s.vertices[f[1]],s.vertices[f[2]]))/6;return volume;}
    public static void publicationIdentity(Object before,Object after){
        FilesUtil.require(Json.same(Json.get(before,"entityAliasTableV1"),Json.get(after,"entityAliasTableV1")),"SOURCE_ALIAS_OCCURRENCE_CHANGED");
        Object a=Json.get(before,"canonicalFaceMapping"),b=Json.get(after,"canonicalFaceMapping");
        for(String k:new String[]{"sha256","entryCount","format","complete"})FilesUtil.require(Json.same(Json.get(a,k),Json.get(b,k)),"CANONICAL_FACE_MAP_CHANGED_"+k);
    }
    /** Frozen23e exporter swaps exactly slots1/2 when world determinant is negative.
     * Relative negative determinant therefore flips every existing face once. No cyclic/reindex equivalence. */
    public static void transformed(Scene before,Scene after,double[]delta){
        FilesUtil.require(before.vertices.length==after.vertices.length&&before.faces.length==after.faces.length,"TOPOLOGY_COUNT_CHANGED");validFaces(before);validFaces(after);
        double det=determinant(delta);FilesUtil.require(Double.isFinite(det)&&Math.abs(det)>1e-12,"DELTA_DETERMINANT");
        for(int i=0;i<before.vertices.length;i++)near(after.vertices[i],point(delta,before.vertices[i]),SCENE_EPS,"WORLD_VERTEX_"+i);
        double[][]cofactor={cross(new double[]{delta[4],delta[5],delta[6]},new double[]{delta[8],delta[9],delta[10]}),cross(new double[]{delta[8],delta[9],delta[10]},new double[]{delta[0],delta[1],delta[2]}),cross(new double[]{delta[0],delta[1],delta[2]},new double[]{delta[4],delta[5],delta[6]})};
        for(int i=0;i<before.faces.length;i++){
            int[]a=before.faces[i],b=after.faces[i];FilesUtil.require(b[0]==a[0]&&b[1]==a[det<0?2:1]&&b[2]==a[det<0?1:2],"DIRECTED_FACE_SLOT_"+i);
            double[]n=cross(subtract(before.vertices[a[1]],before.vertices[a[0]]),subtract(before.vertices[a[2]],before.vertices[a[0]])),actual=cross(subtract(after.vertices[b[1]],after.vertices[b[0]]),subtract(after.vertices[b[2]],after.vertices[b[0]])),expected=new double[3];
            for(int r=0;r<3;r++)for(int c=0;c<3;c++)expected[r]+=(det<0?-1:1)*cofactor[c][r]*n[c];double en=Math.sqrt(dot(expected,expected)),an=Math.sqrt(dot(actual,actual));FilesUtil.require(en>0&&an>0,"DEGENERATE_FACE_NORMAL");for(int k=0;k<3;k++){expected[k]/=en;actual[k]/=an;}near(actual,expected,MATRIX_EPS,"INVERSE_TRANSPOSE_NORMAL_"+i);
        }
        // Volume is translation invariant only for closed oriented surfaces. The qualified asymmetric fixture is closed.
        if(closed(before)){FilesUtil.require(closed(after),"CLOSED_SURFACE_CHANGED");near(new double[]{signedVolume(after)},new double[]{Math.abs(det)*signedVolume(before)},SCENE_EPS,"SIGNED_VOLUME");}
    }
}
