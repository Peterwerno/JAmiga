/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Tests saving of objects, StackWalker, java.lang.reflect.Array and logging.
 * The output must be that of the JDK.
 */
import java.io.*;import java.lang.reflect.*;import java.util.*;import java.util.logging.*;import java.util.stream.*;
public class ObjectTest {
 interface R{Object r()throws Throwable;}
 static void t(String n,R r){String s;try{Object o=r.r();s=String.valueOf(o);}catch(Throwable e){s=e.getClass().getName()+": "+e.getMessage();}System.out.println(n+" -> "+s);}
 static class Tier implements Serializable{ static final int X=new Random(5).nextInt(); String n;int[] a;transient int weg=3;Tier next; Tier(String n,int... a){this.n=n;this.a=a;}}
 record Punkt(int x,String y) implements Serializable{}
 enum F{ROT,BLAU}
 static class Ext implements Externalizable{int z;public Ext(){} public void writeExternal(ObjectOutput o)throws IOException{o.writeInt(z);}public void readExternal(ObjectInput i)throws IOException{z=i.readInt();}}
 static byte[] ser(Object o)throws Exception{var b=new ByteArrayOutputStream();try(var s=new ObjectOutputStream(b)){s.writeObject(o);}return b.toByteArray();}
 static Object de(byte[] b)throws Exception{return new ObjectInputStream(new ByteArrayInputStream(b)).readObject();}
 class Innen{} static class Stat{} interface If{} 
 static List<String> walk(){return StackWalker.getInstance().walk(s->s.map(f->f.getClassName()+"."+f.getMethodName()+":"+f.getLineNumber()+" "+f.toStackTraceElement()).collect(Collectors.toList()));}
 static Class<?> caller(){return StackWalker.getInstance(StackWalker.Option.RETAIN_CLASS_REFERENCE).getCallerClass();}
 static int deep(int n){return n==0?(int)(long)StackWalker.getInstance().walk(s->s.filter(f->f.getMethodName().equals("deep")).count()):deep(n-1);}
 static class SM extends SecurityManager{Class<?>[] c(){return getClassContext();}}
 public static void main(String[] a)throws Throwable{
  t("ser",()->{var l=new ArrayList<Object>(List.of(1,"zwei",3.0,F.BLAU,new Punkt(4,"p"),Map.of("k",List.of(1,2))));l.add(l.size());byte[] b=ser(l);return b.length+" "+de(b)+" "+Arrays.hashCode(b);});
  t("ser2",()->{var x=new Tier("a",1,2);x.next=x;byte[] b=ser(x);var y=(Tier)de(b);return b.length+" "+y.n+Arrays.toString(y.a)+y.weg+(y.next==y)+" "+ObjectStreamClass.lookup(Tier.class).getSerialVersionUID();});
  t("ext",()->{var e=new Ext();e.z=77;return ((Ext)de(ser(e))).z;});
  t("lambdaser",()->{Comparator<String> c=(Comparator<String>&Serializable)(p,q)->q.compareTo(p);@SuppressWarnings("unchecked") var d=(Comparator<String>)de(ser(c));return d.compare("a","b");});
  t("notser",()->ser(new Object()));
  t("exc",()->{var e=(Exception)de(ser(new IllegalStateException("x")));return e+" "+e.getStackTrace()[0];});
  t("walk",()->walk());
  t("caller",()->caller());
  t("deep",()->deep(40));
  t("ctx",()->Arrays.stream(new SM().c()).limit(3).map(c->c.getName().replaceAll("[0-9]+/.*","")).toList());
  t("decl",()->Arrays.stream(ObjectTest.class.getDeclaredClasses()).map(Class::getName).sorted().toList());
  t("multi",()->Arrays.deepToString((int[][])Array.newInstance(int.class,2,3))+Array.newInstance(String.class,1,2,3).getClass()+Array.newInstance(long[].class,2,2).getClass()+Arrays.deepToString((String[][][])Array.newInstance(String.class,1,2,1)));
  t("multi2",()->Array.newInstance(int.class,2,-3)); t("multi3",()->Array.newInstance(int.class,new int[0])); 
  Object[] arr={new int[]{1,-2},new long[]{3,1L<<40},new byte[]{-1,2},new char[]{'a','b'},new short[]{-5,6},new float[]{1.5f,2},new double[]{2.5,3},new boolean[]{true,false},new String[]{"s",null}};
  for(Object o:arr){String n=o.getClass().getSimpleName();
   t(n+" get",()->Array.get(o,0)); t("i",()->Array.getInt(o,0));t("l",()->Array.getLong(o,0));t("d",()->Array.getDouble(o,0));t("f",()->Array.getFloat(o,0));t("b",()->Array.getByte(o,0));t("c",()->Array.getChar(o,0));t("s",()->Array.getShort(o,0));t("z",()->Array.getBoolean(o,0));
   t("set",()->{Array.set(o,1,(byte)7);return Array.get(o,1);});t("setS",()->{Array.set(o,1,"x");return Array.get(o,1);});t("setI",()->{Array.setInt(o,1,9);return Array.get(o,1);});t("setC",()->{Array.setChar(o,1,'q');return Array.get(o,1);});t("setJ",()->{Array.setLong(o,1,1L<<33);return Array.get(o,1);});t("setD",()->{Array.setDouble(o,1,1e10);return Array.get(o,1);});
   t("oob",()->Array.get(o,2));t("null",()->{Array.set(o,1,null);return Array.get(o,1);});}
  t("noarr",()->Array.get("x",0));t("nullarr",()->Array.get(null,0));
  t("file",()->{File f=new File("ObjectTest.tmp");new FileOutputStream(f).close();boolean q=f.setLastModified(1000000000000L);var r=q+" "+f.lastModified()+f.setReadOnly()+f.setWritable(true)+f.canWrite()+(f.getUsableSpace()>=0)+(new File("ObjectTest.weg").setLastModified(5));f.delete();return r;});
  t("pid",()->ProcessHandle.current().pid()>0);
  t("log",()->{var l=Logger.getLogger("test");l.setUseParentHandlers(false);var o=new ByteArrayOutputStream();var h=new StreamHandler(o,new SimpleFormatter(){public String format(LogRecord r){return r.getLevel()+" "+r.getSourceClassName()+"."+r.getSourceMethodName()+" "+formatMessage(r);}});l.addHandler(h);l.warning("Achtung");l.log(Level.INFO,"{0} und {1}",new Object[]{1,"b"});l.fine("nicht");h.flush();return o;});
  t("dump",()->Thread.getAllStackTraces().size()>0);
  t("st",()->Thread.currentThread().getStackTrace().length>1);
 }}
