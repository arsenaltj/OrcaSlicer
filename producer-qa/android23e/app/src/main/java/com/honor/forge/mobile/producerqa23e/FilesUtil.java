package com.honor.forge.mobile.producerqa23e;

import java.io.*;
import java.nio.*;
import java.nio.charset.*;
import java.security.*;

public final class FilesUtil {
    private FilesUtil() {}
    public static byte[] read(File f,int max) throws IOException {try(InputStream in=new FileInputStream(f)){return read(in,max);}}
    public static byte[] read(InputStream in,int max) throws IOException {ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] block=new byte[32768];int n;while((n=in.read(block))!=-1){if(n>max-out.size())throw new IOException("FILE_LIMIT");out.write(block,0,n);}return out.toByteArray();}
    public static byte[] utf8(String s){return s.getBytes(StandardCharsets.UTF_8);}
    public static String text(byte[] b) throws CharacterCodingException{return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(b)).toString();}
    public static String sha(byte[] b){try{return hex(MessageDigest.getInstance("SHA-256").digest(b));}catch(NoSuchAlgorithmException e){throw new IllegalStateException(e);}}
    public static String sha(File f) throws IOException {try{MessageDigest h=MessageDigest.getInstance("SHA-256");try(InputStream in=new FileInputStream(f)){byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)h.update(b,0,n);}return hex(h.digest());}catch(NoSuchAlgorithmException e){throw new IllegalStateException(e);}}
    public static String hex(byte[] b){StringBuilder s=new StringBuilder();for(byte v:b)s.append(String.format(java.util.Locale.ROOT,"%02x",v&255));return s.toString();}
    public static void require(boolean value,String what){if(!value)throw new IllegalStateException(what);}
    public static File child(File root,String relative) throws IOException {File base=root.getCanonicalFile(),out=new File(base,relative).getCanonicalFile();if(!out.getPath().startsWith(base.getPath()+File.separator)||out.equals(base))throw new IOException("OUTSIDE_RUN");return out;}
    public static void expected(File file,String sha) throws IOException {require(file.isFile()&&sha(file).equals(sha),"FILE_IDENTITY_MISMATCH:"+file.getName());}
    public static void atomic(File f,byte[] content) throws IOException {File parent=f.getCanonicalFile().getParentFile();if(!parent.isDirectory()&&!parent.mkdirs())throw new IOException("MKDIR");File tmp=new File(parent,f.getName()+".pending");try(FileOutputStream stream=new FileOutputStream(tmp)){stream.write(content);stream.getFD().sync();}if(!tmp.renameTo(f))throw new IOException("ATOMIC_RENAME_FAILED");}
}
