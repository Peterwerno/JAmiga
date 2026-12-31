#!/usr/bin/env python3
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
"""A random Java program, to compare what JAmiga and the JDK make of it.

    random-java.py <number> [methods] > F<number>.java

The program calls methods with random arithmetic, conditions, loops, arrays,
fields, calls and exceptions many times and prints the results. The same
number always gives the same program. ci/ppc-test.sh uses it.
"""
import random,sys
seed=int(sys.argv[1])
R = random.Random(seed);NM=int(sys.argv[2]) if len(sys.argv)>2 else 25
T=['int','long','float','double']
IC=[0,1,-1,2,3,5,7,10,-7,16,31,32,63,64,100,255,256,1000,32767,-32768,32768,65535,65536,0x7fffffff,-0x80000000,0x12345678,-0x1234567,0x10000000]
LC=IC+[0xffffffff,0x100000000,-0x100000000,0x7fffffffffffffff,-0x8000000000000000,1000000007*12345,0x123456789abcdef]
FC=['0.0','1.0','-1.0','0.5','3.25','1e10','-2.5e-3','1e30','123456.7','2.0']
sigs=[]
def const(t):
    if t=='int':
        v=R.choice(IC+[R.randrange(-2**31,2**31),R.randrange(-300,300)]);return '(%d)'%v if v!=-2**31 else '(-2147483647-1)'
    if t=='long':
        v=R.choice(LC+[R.randrange(-2**63,2**63),R.randrange(-2**33,2**33)]);return '(%dL)'%v if v!=-2**63 else '(-9223372036854775807L-1L)'
    return ('(%sF)' if t=='float' else '(%s)')%R.choice(FC)
class M: pass
def expr(m,t,d):
    v=[x for x in m.vars if x[1]==t]
    if d<=0 or R.random()<.12:
        k=R.random()
        if v and k<.75: return R.choice(v)[0]
        if k<.82: return {'int':'fi','long':'fl','float':'ff','double':'fd'}[t]
        if k<.9: return {'int':'this.oi','long':'this.ol','float':'this.of','double':'this.od'}[t]
        return const(t)
    E=lambda tt=t:expr(m,tt,d-1)
    k=R.random()
    if t in('int','long'):
        if k<.45: return '(%s %s %s)'%(E(),R.choice(['+','-','*','&','|','^','+','-']),E())
        if k<.6:
            c=R.choice([E('int'),str(R.choice([0,1,3,8,16,24,31,32,33,40,48,63]))])
            return '(%s %s %s)'%(E(),R.choice(['<<','>>','>>>']),c)
        if k<.7:
            if R.random()<.6:
                c=const(t)
                if c not in('(0)','(0L)'): return '(%s %s %s)'%(E(),R.choice('/%'),c)
            return '(%s %s (%s | 1))'%(E(),R.choice('/%'),E())
        if k<.75: return R.choice(['(-%s)','(~%s)'])%E()
        if k<.85:
            if t=='long': return '((long) %s)'%E(R.choice(['int','int','float','double']))
            return R.choice(['((int) %s)'%E(R.choice(['long','long','float','double'])),'((byte) %s)'%E('int'),'((char) %s)'%E('int'),'((short) %s)'%E('int')])
        if k<.92: return '(%s ? %s : %s)'%(cond(m,d-1),E(),E())
        if k<.96: return {'int':R.choice(['ai[%s & 7]','ab[%s & 7]','as[%s & 7]','ac[%s & 7]']),'long':'al[%s & 7]'}[t]%E('int')
    else:
        if k<.6: return '(%s %s %s)'%(E(),R.choice('+-*/+-*'),E())
        if k<.65: return '(-%s)'%E()
        if k<.7: return '(%s %% %s)'%(E(),E())
        if k<.85: return '((%s) %s)'%(t,E(R.choice([x for x in T if x!=t])))
        if k<.9: return '(%s ? %s : %s)'%(cond(m,d-1),E(),E())
        if k<.95: return {'float':'af[%s & 7]','double':'ad[%s & 7]'}[t]%E('int')
    c=[s for s in sigs if s[1]==t]
    if c and m.calls<4:
        m.calls+=1
        s=R.choice(c); return '%s(%s)'%(s[0],', '.join(expr(m,p,min(d-1,1)) for p in s[2]))
    return const(t)
def cond(m,d):
    t=R.choice(T+['int','long']);
    c='%s %s %s'%(expr(m,t,d-1),R.choice(['<','<=','>','>=','==','!=']),R.choice([expr(m,t,d-1),const(t),'0']))
    if d>1 and R.random()<.25: c='(%s) %s (%s)'%(c,R.choice(['&&','||']),cond(m,d-1))
    return c
def stmts(m,n,dep,ind):
    o=[]
    for _ in range(n):
        k=R.random();asg=[x for x in m.vars if x[2]]
        t=R.choice(T+['int','long'])
        if k<.12 and asg:
            x=R.choice(asg)
            if x[1] in('int','long'): o.append('%s = %s %s %s;'%(x[0],x[0],R.choice(['<<','>>','>>>','&','|','+','-','*']),R.choice(['32','(31)','1','0xff','(-1)','(-65536)',const('int')] if x[1]=='int' else ['32','33','8','0xffffffff','0xffffffffL','(~0xffffffffL)',const('long')])))
            else: o.append('%s = %s %s %s;'%(x[0],x[0],R.choice('+-*'),expr(m,x[1],1)))
        elif k<.35 and asg:
            x=R.choice(asg);o.append('%s = %s;'%(x[0],expr(m,x[1],3)))
        elif k<.45:
            nm='v%d'%m.n;m.n+=1;s='%s %s = %s;'%(t,nm,expr(m,t,3));m.vars.append((nm,t,1));o.append(s)
        elif k<.5 and [x for x in asg if x[1]=='int']: o.append('%s += %d;'%(R.choice([x for x in asg if x[1]=='int'])[0],R.randrange(-200,200)))
        elif k<.6: o.append({'int':R.choice(['ai[%s & 7] = @;','ab[%s & 7] = (byte) @;','as[%s & 7] = (short) @;','ac[%s & 7] = (char) @;'])%expr(m,'int',1),'long':'al[%s & 7] = @;'%expr(m,'int',1),'float':'af[%s & 7] = @;'%expr(m,'int',1),'double':'ad[%s & 7] = @;'%expr(m,'int',1)}[t].replace('@',expr(m,t,2)))
        elif k<.7: o.append('%s = %s;'%(R.choice({'int':['fi','this.oi'],'long':['fl','this.ol'],'float':['ff','this.of'],'double':['fd','this.od']}[t]),expr(m,t,2)))
        elif k<.8 and dep:
            l=len(m.vars);a=stmts(m,R.randrange(1,3),dep-1,ind+1);del m.vars[l:];b=stmts(m,R.randrange(0,3),dep-1,ind+1);del m.vars[l:]
            o.append('if(%s) {\n%s\n} else {\n%s\n}'%(cond(m,2),a,b))
        elif k<.9 and dep:
            l=len(m.vars);i='i%d'%m.n;m.n+=1;m.vars.append((i,'int',0));m.calls+=2;b=stmts(m,R.randrange(1,4),dep-1,ind+1);m.calls-=2;del m.vars[l:]
            o.append('for(int %s = %d; %s < %d; %s++) {\n%s\n}'%(i,R.randrange(-3,3),i,R.randrange(1,9),i,b))
        elif dep and k<.92:
            o.append('try { %s } catch(RuntimeException e) { fi += %s; }'%(R.choice(['fi = ai[%s];','ai[%s] = 5;','fl -= al[%s];','fd = ad[%s];','af[%s] = ff;','fi /= %s & 3;','fl %%= (long) (%s & 1);','ob[%s] = "x";','ob[%s & 3] = o1;','fi += ob[%s & 3].toString().length();','synchronized(o1) { ai[%s] = 7; }','fi += ((String) ob[%s & 3]).length();'])%expr(m,'int',1),expr(m,'int',1)))
        elif dep and k<.94:
            l=len(m.vars);a=stmts(m,2,0,0);del m.vars[l:]
            o.append('try { %s\nif(%s) throw new RuntimeException(); fi += 3; } catch(RuntimeException e) { fi ^= %s; }'%(a,cond(m,2),expr(m,'int',1)))
        elif dep:
            l=len(m.vars);c=[]
            for q in range(4): c.append('case %d: %s %s'%(R.choice([q,q*1000]) if 0 else q*R.choice([1]),stmts(m,1,0,0).replace('\n',' '),R.choice(['break;','']))); del m.vars[l:]
            o.append('switch(%s & 5) { %s default: fi--; }'%(expr(m,'int',2),'\n'.join('{0}'.format(x) for x in c)))
    return '\n'.join(o)
def scoped(s): return s
out=['public class F%d {'%seed,'static int fi=1; static long fl=2; static float ff=3; static double fd=4; int oi=5; long ol=6; float of=7; double od=8;',
'static Object o1=new Integer(1); static Object[] ob=new Object[4]; static int[] ai=new int[8]; static byte[] ab=new byte[8]; static short[] as=new short[8]; static char[] ac=new char[8]; static long[] al=new long[8]; static float[] af=new float[8]; static double[] ad=new double[8];']
for i in range(NM):
    t=R.choice(T);ps=[R.choice(T) for _ in range(R.randrange(0,6))]
    m=M();m.n=0;m.calls=0;m.vars=[('p%d'%j,p,1) for j,p in enumerate(ps)]
    b=stmts(m,R.choice([0,0,1,3,6,10]),2,1)
    out.append('%s %s m%d(%s) {\n%s\nreturn %s;\n}'%(R.choice(['','final','private','synchronized']),t,i,', '.join('%s p%d'%(p,j) for j,p in enumerate(ps)),b,expr(m,t,3)))
    sigs.append(('m%d'%i,t,ps))
out.append('static String h(double d) { return d != d ? "NaN" : Long.toHexString(Double.doubleToLongBits(d)); }\nstatic String h(float d) { return d != d ? "NaN" : Integer.toHexString(Float.floatToIntBits(d)); }\nstatic String h(long d) { return Long.toHexString(d); }\nstatic String h(int d) { return Integer.toHexString(d); }')
out.append('public static void main(String[] a) { F%d o = new F%d(); for(int r = 0; r < 60; r++) { boolean p = r %% 7 == 0 || r > 56; String s = r + ":";'%(seed,seed))
for n,t,ps in sigs:
    args=[]
    for p in ps: args.append({'int':'%s + r * %d','long':'%s + r * %dL','float':'%s * r + %d','double':'%s * r + %d'}[p]%(const(p),R.choice([0,1,77,-12345])))
    out.append('{ %s x = o.%s(%s); if(p) s += " " + h(x); }'%(t,n,', '.join(args)))
out.append('if(p) { s += " | " + h(fi) + " " + h(fl) + " " + h(ff) + " " + h(fd) + " " + h(o.oi) + " " + h(o.ol) + " " + h(o.of) + " " + h(o.od); for(int i = 0; i < 8; i++) s += " " + ai[i] + "," + ab[i] + "," + as[i] + "," + (int) ac[i] + "," + h(al[i]) + "," + h(af[i]) + "," + h(ad[i]); System.out.println(s); } } } }')
print('\n'.join(out))
