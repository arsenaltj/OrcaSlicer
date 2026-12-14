package com.honor.forge.mobile.producerqa23e;

import java.math.BigDecimal;
import java.util.*;

/** Strict small JSON codec. Number tokens survive the JNI boundary without org.json rewriting 0.0. */
public final class Json {
    private Json() {}
    public static final class Num {
        public final String token;
        public Num(String text) {
            if (!text.matches("-?(0|[1-9][0-9]*)(\\.[0-9]+)?([eE][+-]?[0-9]+)?")) throw new IllegalArgumentException("BAD_NUMBER");
            token=text;
        }
        public double value() { double v=Double.parseDouble(token); if(!Double.isFinite(v))throw new IllegalArgumentException("NONFINITE");return v; }
        public long integer() { return new BigDecimal(token).longValueExact(); }
    }
    public static Map<String,Object> obj(Object... pairs) {
        if(pairs.length%2!=0)throw new IllegalArgumentException("PAIRS");
        Map<String,Object> m=new LinkedHashMap<>();for(int i=0;i<pairs.length;i+=2)m.put((String)pairs[i],pairs[i+1]);return m;
    }
    public static List<Object> arr(Object... xs) {return new ArrayList<>(Arrays.asList(xs));}
    @SuppressWarnings("unchecked") public static Map<String,Object> map(Object x){if(!(x instanceof Map))throw new IllegalArgumentException("OBJECT_REQUIRED");return (Map<String,Object>)x;}
    @SuppressWarnings("unchecked") public static List<Object> list(Object x){if(!(x instanceof List))throw new IllegalArgumentException("ARRAY_REQUIRED");return (List<Object>)x;}
    public static Object get(Object x,String k){Map<String,Object> m=map(x);if(!m.containsKey(k))throw new IllegalArgumentException("MISSING_"+k);return m.get(k);}
    public static String str(Object x){if(!(x instanceof String))throw new IllegalArgumentException("STRING_REQUIRED");return (String)x;}
    public static double number(Object x){if(x instanceof Num)return ((Num)x).value();if(x instanceof Number){double n=((Number)x).doubleValue();if(Double.isFinite(n))return n;}throw new IllegalArgumentException("NUMBER_REQUIRED");}
    public static long integer(Object x){if(x instanceof Num)return ((Num)x).integer();return BigDecimal.valueOf(number(x)).longValueExact();}
    public static Object copy(Object x){return parse(write(x));}
    public static boolean same(Object a,Object b){return write(a).equals(write(b));}
    public static String write(Object x){StringBuilder b=new StringBuilder();encode(x,b);return b.toString();}
    private static void encode(Object x,StringBuilder b){
        if(x==null){b.append("null");return;}if(x instanceof Boolean){b.append(x);return;}
        if(x instanceof Num){b.append(((Num)x).token);return;}
        if(x instanceof Number){double n=((Number)x).doubleValue();if(!Double.isFinite(n))throw new IllegalArgumentException("NONFINITE");b.append(x);return;}
        if(x instanceof String){b.append('"');for(char c:((String)x).toCharArray()){switch(c){case '"':b.append("\\\"");break;case '\\':b.append("\\\\");break;case '\b':b.append("\\b");break;case '\f':b.append("\\f");break;case '\n':b.append("\\n");break;case '\r':b.append("\\r");break;case '\t':b.append("\\t");break;default:if(c<32)b.append(String.format(Locale.ROOT,"\\u%04x",(int)c));else b.append(c);}}b.append('"');return;}
        if(x instanceof Map){b.append('{');boolean first=true;for(String k:new TreeSet<>(map(x).keySet())){if(!first)b.append(',');first=false;encode(k,b);b.append(':');encode(map(x).get(k),b);}b.append('}');return;}
        if(x instanceof List){b.append('[');boolean first=true;for(Object v:list(x)){if(!first)b.append(',');first=false;encode(v,b);}b.append(']');return;}
        throw new IllegalArgumentException("UNSUPPORTED_JSON_TYPE");
    }
    public static Object floatTransport(Object x){
        if(x instanceof Num || x instanceof Number){String t=x instanceof Num?((Num)x).token:x.toString();BigDecimal n=new BigDecimal(t);if(n.stripTrailingZeros().scale()<=0)return new Num(n.toPlainString().replaceAll("\\.0+$","")+".0");return new Num(t);}
        if(x instanceof Map){Map<String,Object> r=obj();for(Map.Entry<String,Object> e:map(x).entrySet())r.put(e.getKey(),floatTransport(e.getValue()));return r;}
        if(x instanceof List){List<Object> r=arr();for(Object v:list(x))r.add(floatTransport(v));return r;}return x;
    }
    /** Integral-only first-translation tamper fixture. Not a general SDK/authorization hash implementation. */
    public static Object integralCanonicalTestPayload(Object x){
        if(x instanceof Num || x instanceof Number){double n=number(x);if(Math.abs(n)>9007199254740991d)throw new IllegalArgumentException("TOOL_CANONICAL_NUMBER_RANGE");if(Math.floor(n)!=n)throw new IllegalArgumentException("FRACTIONAL_TEST_HASH_UNSUPPORTED");return new Num(Long.toString((long)n));}
        if(x instanceof Map){Map<String,Object> r=obj();for(Map.Entry<String,Object> e:map(x).entrySet())r.put(e.getKey(),integralCanonicalTestPayload(e.getValue()));return r;}
        if(x instanceof List){List<Object>r=arr();for(Object v:list(x))r.add(integralCanonicalTestPayload(v));return r;}return x;
    }
    public static Object parse(String s){Parser p=new Parser(s);Object x=p.value(0);p.ws();if(p.i!=s.length())throw new IllegalArgumentException("TRAILING_JSON");return x;}
    private static final class Parser {
        final String s;int i;Parser(String s){this.s=s;}
        void ws(){while(i<s.length()&&" \n\r\t".indexOf(s.charAt(i))>=0)i++;}
        char take(){if(i>=s.length())throw new IllegalArgumentException("JSON_EOF");return s.charAt(i++);}
        Object value(int d){if(d>96)throw new IllegalArgumentException("JSON_DEPTH");ws();if(i>=s.length())throw new IllegalArgumentException("JSON_EOF");char c=s.charAt(i);
            if(c=='"')return string();if(c=='{'){i++;Map<String,Object> m=obj();ws();if(i<s.length()&&s.charAt(i)=='}'){i++;return m;}while(true){ws();String k=string();ws();if(take()!=':')throw new IllegalArgumentException("COLON");if(m.containsKey(k))throw new IllegalArgumentException("DUPLICATE_KEY");m.put(k,value(d+1));ws();char t=take();if(t=='}')return m;if(t!=',')throw new IllegalArgumentException("COMMA");}}
            if(c=='['){i++;List<Object>a=arr();ws();if(i<s.length()&&s.charAt(i)==']'){i++;return a;}while(true){a.add(value(d+1));ws();char t=take();if(t==']')return a;if(t!=',')throw new IllegalArgumentException("COMMA");}}
            for(String lit:new String[]{"true","false","null"})if(s.startsWith(lit,i)){i+=lit.length();return lit.equals("null")?null:Boolean.valueOf(lit);}
            int start=i;while(i<s.length()&&"0123456789-+.eE".indexOf(s.charAt(i))>=0)i++;if(start==i)throw new IllegalArgumentException("JSON_TOKEN");return new Num(s.substring(start,i));
        }
        String string(){if(take()!='"')throw new IllegalArgumentException("STRING");StringBuilder b=new StringBuilder();while(true){char c=take();if(c=='"')return b.toString();if(c<32)throw new IllegalArgumentException("CONTROL");if(c=='\\'){c=take();switch(c){case '"':case '\\':case '/':break;case 'b':c='\b';break;case 'f':c='\f';break;case 'n':c='\n';break;case 'r':c='\r';break;case 't':c='\t';break;case 'u':if(i+4>s.length())throw new IllegalArgumentException("UNICODE");c=(char)Integer.parseInt(s.substring(i,i+4),16);i+=4;break;default:throw new IllegalArgumentException("ESCAPE");}}b.append(c);}}
    }
}
