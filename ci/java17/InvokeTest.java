/*
 * Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
 * Tests lambdas, string concatenation, method handles, variable handles and
 * the parts of the library that need them. The output must be that of the JDK.
 */
import java.lang.invoke.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import java.util.function.*;
import java.util.stream.*;
public class InvokeTest {
  record P(int x, String s, double d, long l, boolean b, char c) {}
  record Q(P a, int[] n) {}
  interface Op { long go(int a, long b, double c); }
  int field = 5; static String st = "static"; volatile long vl = 7; volatile int vi; byte by=3; char ch='a'; boolean bo; short sh=-2; Object ob="o";
  final int fin = 9;
  InvokeTest() {} InvokeTest(int f) { field = f; }
  int inst(int a) { return a * field; }
  private String priv(String s) { return "priv " + s + field; }
  static void t(String name, Callable<?> c) {
    try { Object o = c.call(); System.out.println(name + ": " + (o instanceof Object[] a ? Arrays.toString(a) : o)); }
    catch (Throwable e) { System.out.println(name + " -> " + e); }
  }
  static String many(int a,long b,double c,float d,byte e,short f,char g,boolean h,String i,Object j){return a+"/"+b+"/"+c+"/"+d+"/"+e+"/"+f+"/"+g+"/"+h+"/"+i+"/"+j;}
  static int sum(int... a){int s=0;for(int x:a)s+=x;return s;}
  static MethodHandle mh(String n, MethodType t) throws Exception { return MethodHandles.lookup().findStatic(InvokeTest.class,n,t); }
  public static void main(String[] args) throws Throwable {
    Locale.setDefault(Locale.US);	// (numbers look different in other languages)
    MethodHandles.Lookup l = MethodHandles.lookup();
    int cap = 11; long lc = 1L<<40; double dc = 2.5;
    t("op", () -> { Op o = (a,b,c) -> a + b + (long)(c*dc) + lc + cap; return o.go(1,2,3.0); });
    t("concat", () -> many(1,2L,3.5,4.5f,(byte)5,(short)6,'g',true,"i",null));
    t("concat2", () -> { String s=""; for(int i=0;i<20;i++) s += i + "," + (char)('a'+i) + (i%2==0) + (i*1L<<33) + (i/3.0); return s; });
    t("concat3", () -> ("\u00e4" + cap + "\u20ac" + lc).hashCode());
    t("record", () -> new P(1,"zwei",3.0,4L,true,'5').toString() + new P(1,"zwei",3.0,4L,true,'5').equals(new P(1,"zwei",3.0,4L,true,'5')) + new P(1,"zwei",3.0,4L,true,'5').hashCode());
    t("record2", () -> new Q(new P(1,null,3.0,4L,true,'5'),null));
    t("mref", () -> Stream.of("b","c","a").sorted(Comparator.reverseOrder()).map(String::toUpperCase).collect(Collectors.toList()));
    t("ctor", () -> { IntFunction<InvokeTest> f = InvokeTest::new; return f.apply(6).inst(7); });
    t("actor", () -> { IntFunction<int[]> f = int[]::new; return f.apply(6).length; });
    t("bound", () -> { IntUnaryOperator f = new InvokeTest(3)::inst; return f.applyAsInt(7); });
    t("sum", () -> IntStream.rangeClosed(1,1000).filter(i->i%3==0).mapToLong(i->(long)i*i).sum());
    t("group", () -> new TreeMap<>(Stream.of("Agnus","Alice","Paula","Denise","Lisa").collect(Collectors.groupingBy(s->s.charAt(0), Collectors.joining("+")))));
    t("stats", () -> DoubleStream.of(1,2,3.5).summaryStatistics());
    t("format", () -> String.format("%5d|%-8s|%08.3f|%x|%,d|%s|%c|%b|%e", 42,"ab",3.14159,255,1234567,List.of(1,2),'c',true,12345.678));
    t("format2", () -> "%s %S".formatted("x","y"));
    t("regex", () -> "a1b22c333".replaceAll("[0-9]+","<$0>") + Arrays.toString("a, b,c".split(",\\s*")));
    t("compute", () -> { Map<String,Integer> m=new TreeMap<>(); for(String s:"a b a c a b".split(" ")) m.merge(s,1,Integer::sum); m.computeIfAbsent("z",k->26); m.replaceAll((k,v)->v*2); return m; });
    t("optional", () -> Optional.of("x").map(s->s+"y").filter(s->s.length()==2).orElseGet(()->"none"));
    t("executor", () -> { ExecutorService e=Executors.newFixedThreadPool(3); List<Future<Integer>> f=new ArrayList<>(); for(int i=0;i<5;i++){int k=i; f.add(e.submit(()->k*k));} int s=0; for(var x:f)s+=x.get(); e.shutdown(); return s+" "+e.awaitTermination(5,TimeUnit.SECONDS); });
    t("cf", () -> CompletableFuture.supplyAsync(()->20).thenApply(x->x+1).thenCombine(CompletableFuture.supplyAsync(()->2),(a,b)->a*b).get());
    t("parallel", () -> IntStream.range(0,10000).parallel().map(x->x%7).sum());
    t("atomic", () -> { AtomicInteger a=new AtomicInteger(); LongAdder la=new LongAdder(); Thread[] th=new Thread[4]; for(int i=0;i<4;i++){th[i]=new Thread(()->{for(int j=0;j<500;j++){a.incrementAndGet();la.add(2);}});th[i].start();} for(Thread x:th)x.join(); return a+" "+la; });
    t("virtual", () -> { try { return (int)l.findVirtual(InvokeTest.class,"inst",MethodType.methodType(int.class,int.class)).invokeExact(new InvokeTest(4),5);} catch(Throwable e){throw new Exception(e);} });
    t("special", () -> { try { return (String)l.findSpecial(InvokeTest.class,"priv",MethodType.methodType(String.class,String.class),InvokeTest.class).invokeExact(new InvokeTest(4),"q");} catch(Throwable e){throw new Exception(e);} });
    t("newinst", () -> { try { return ((InvokeTest)l.findConstructor(InvokeTest.class,MethodType.methodType(void.class,int.class)).invoke(8)).field;} catch(Throwable e){throw new Exception(e);} });
    t("getter", () -> { try { InvokeTest o=new InvokeTest(); l.findSetter(InvokeTest.class,"field",int.class).invokeExact(o,77); l.findStaticSetter(InvokeTest.class,"st",String.class).invokeExact("neu"); return (int)l.findGetter(InvokeTest.class,"field",int.class).invokeExact(o)+(String)l.findStaticGetter(InvokeTest.class,"st",String.class).invokeExact()+(byte)l.findGetter(InvokeTest.class,"by",byte.class).invokeExact(o)+(char)l.findGetter(InvokeTest.class,"ch",char.class).invokeExact(o)+(short)l.findGetter(InvokeTest.class,"sh",short.class).invokeExact(o);} catch(Throwable e){throw new Exception(e);} });
    t("wrongtype", () -> { try { return mh("sum",MethodType.methodType(int.class,int[].class)).invokeExact(3);} catch(Throwable e){throw new Exception(e);} });
    t("varargs", () -> { try { return mh("sum",MethodType.methodType(int.class,int[].class)).invoke(3,4,5);} catch(Throwable e){throw new Exception(e);} });
    t("args", () -> { try { return mh("sum",MethodType.methodType(int.class,int[].class)).invokeWithArguments(1,2,3,4);} catch(Throwable e){throw new Exception(e);} });
    t("combin", () -> { try { MethodHandle m=l.findVirtual(String.class,"concat",MethodType.methodType(String.class,String.class)); MethodHandle f=MethodHandles.filterArguments(m,1,l.findVirtual(Object.class,"toString",MethodType.methodType(String.class)).asType(MethodType.methodType(String.class,String.class))); MethodHandle b=MethodHandles.insertArguments(f,0,"pre-"); MethodHandle g=MethodHandles.guardWithTest(l.findVirtual(String.class,"isEmpty",MethodType.methodType(boolean.class)),MethodHandles.dropArguments(MethodHandles.constant(String.class,"leer"),0,String.class),b); return (String)g.invokeExact("")+(String)g.invokeExact("x");} catch(Throwable e){throw new Exception(e);} });
    t("many", () -> { try { return mh("many",MethodType.methodType(String.class,int.class,long.class,double.class,float.class,byte.class,short.class,char.class,boolean.class,String.class,Object.class)).invoke(1,2,3,4,(byte)5,(short)6,'7',false,"9",10);} catch(Throwable e){throw new Exception(e);} });
    t("catch", () -> { try { MethodHandle p=l.findStatic(Integer.class,"parseInt",MethodType.methodType(int.class,String.class)); MethodHandle c=MethodHandles.catchException(p,NumberFormatException.class,MethodHandles.dropArguments(MethodHandles.constant(int.class,-1),0,NumberFormatException.class)); return (int)c.invokeExact("12")+" "+(int)c.invokeExact("xx");} catch(Throwable e){throw new Exception(e);} });
    t("loop", () -> { try { return (int)MethodHandles.countedLoop(MethodHandles.constant(int.class,5),MethodHandles.constant(int.class,1),l.findStatic(Math.class,"addExact",MethodType.methodType(int.class,int.class,int.class))).invoke();} catch(Throwable e){throw new Exception(e);} });
    t("varhandle", () -> { VarHandle v=l.findVarHandle(InvokeTest.class,"vi",int.class), w=l.findVarHandle(InvokeTest.class,"vl",long.class); InvokeTest o=new InvokeTest(); v.set(o,3); boolean c=v.compareAndSet(o,3,10); int g=(int)v.getAndAdd(o,5); long z=(long)w.getAndAdd(o,1L<<35); return c+" "+g+" "+(int)v.getVolatile(o)+" "+z+" "+(long)w.getAcquire(o)+" "+w.compareAndSet(o,1L,2L); });
    t("varhandle2", () -> { InvokeTest o=new InvokeTest(); VarHandle b=l.findVarHandle(InvokeTest.class,"bo",boolean.class), y=l.findVarHandle(InvokeTest.class,"by",byte.class), c=l.findVarHandle(InvokeTest.class,"ch",char.class), r=l.findVarHandle(InvokeTest.class,"ob",Object.class), s=l.findStaticVarHandle(InvokeTest.class,"st",String.class); b.set(o,true); y.set(o,(byte)-9); c.setVolatile(o,'Z'); boolean q=y.compareAndSet(o,(byte)-9,(byte)100), k=c.compareAndSet(o,'Z','Y'), m=b.compareAndSet(o,true,false); Object old=r.getAndSet(o,"new"); s.set("vh"); return q+" "+k+" "+m+" "+o.bo+o.by+o.ch+old+o.ob+st; });
    t("vharray", () -> { VarHandle v=MethodHandles.arrayElementVarHandle(int[].class); int[] a=new int[4]; v.set(a,2,9); v.getAndAdd(a,2,1); VarHandle w=MethodHandles.byteArrayViewVarHandle(int[].class,java.nio.ByteOrder.LITTLE_ENDIAN); byte[] bb={1,2,3,4,5}; return a[2]+" "+Integer.toHexString((int)w.get(bb,1))+" "+v.compareAndSet(a,2,10,11)+a[2]; });
    t("vhindex", () -> { VarHandle v=MethodHandles.arrayElementVarHandle(int[].class); return (int)v.get(new int[2],5); });
    t("final", () -> { try { return l.findSetter(InvokeTest.class,"fin",int.class); } catch(IllegalAccessException e) { return e.getClass(); } });
    t("nosuch", () -> l.findVirtual(InvokeTest.class,"nix",MethodType.methodType(void.class)));
    t("type", () -> MethodType.fromMethodDescriptorString("(I[Ljava/lang/String;J)V",null));
    t("names", () -> { Runnable r=()->{}; Class<?> c=r.getClass(); return c.isHidden()+" "+c.isSynthetic()+" "+c.getName().startsWith("InvokeTest$$Lambda$")+" "+c.getName().contains("/0x")+" "+c.getPackageName()+"|"+c.getInterfaces()[0]+" "+c.getNestHost(); });
    t("trace", () -> { Supplier<String> s=()->{ StackTraceElement[] e=new Throwable().getStackTrace(); StringBuilder b=new StringBuilder(); for(var x:e) b.append(x.getMethodName()).append(' '); return b.toString(); }; return s.get(); });
    t("npe", () -> { Function<String,Integer> f=String::length; return f.apply(null); });
    t("cce", () -> { Function f=(Function<String,Integer>)String::length; return f.apply(3); });
    t("proxy", () -> { Comparator<String> c=(Comparator<String>)java.lang.reflect.Proxy.newProxyInstance(InvokeTest.class.getClassLoader(),new Class[]{Comparator.class},(p,m,a)->m.getName().equals("compare")?((String)a[0]).length()-((String)a[1]).length():null); return c.compare("abc","z"); });
    t("serial", () -> { Runnable r=(Runnable & java.io.Serializable)()->{}; return r instanceof java.io.Serializable; });
    t("defaultm", () -> { Predicate<String> p=String::isEmpty; return p.negate().or(s->true).test("")+" "+Function.<Integer>identity().andThen(x->x+1).apply(4); });
    t("enumswitch", () -> { TimeUnit u=TimeUnit.DAYS; return switch(u){case DAYS->"d"; default->"x";}; });
    t("iter", () -> { var it=Stream.iterate(1,x->x*2).limit(12).iterator(); int s=0; while(it.hasNext()) s+=it.next(); return s; });
    t("flat", () -> Arrays.stream(new int[][]{{1,2},{3}}).flatMapToInt(Arrays::stream).boxed().map(String::valueOf).collect(Collectors.joining("-","[","]")));
    t("scanner", () -> { var s=new Scanner("12 ab 3,5\nzeile zwei"); s.useLocale(Locale.US); return s.nextInt()+s.next()+s.nextLine()+s.nextLine(); });
    t("time", () -> java.time.LocalDate.of(2026,12,31).plusDays(1)+" "+java.time.Duration.ofSeconds(3725)+" "+java.time.LocalDate.of(2026,12,31).getDayOfWeek());
    t("timefmt", () -> java.time.format.DateTimeFormatter.ofPattern("dd.MM.yyyy HH:mm").format(java.time.LocalDateTime.of(2026,12,31,14,5)));
    t("date", () -> new java.text.SimpleDateFormat("yyyy-MM-dd").format(new GregorianCalendar(2026,11,31).getTime()));
    t("random", () -> new Random(42).ints(3,0,100).boxed().toList());
    t("bits", () -> Long.toBinaryString(5)+Integer.bitCount(255)+Long.numberOfTrailingZeros(1L<<40)+" "+Math.floorMod(-3,5)+" "+Math.fma(2.0,3.0,1.0));
    System.out.println("Ende");
  }
}
