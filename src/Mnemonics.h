#ifndef MNEMONICS_H
#define MNEMONICS_H

char *mnemonics[256] = {
	"nop",				// 0x00 (0)
	"aconst_null",
	"iconst_m1",
	"iconst_0",
	"iconst_1",
	"iconst_2",
	"iconst_3",
	"iconst_4",
	"iconst_5",
	"lconst_0",
	"lconst_1",
	"fconst_0",
	"fconst_1",
	"fconst_2",
	"dconst_0",
	"dconst_1",
	
	"bipush",			// 0x10 (16)
	"sipush",
	"ldc",
	"ldc_w",
	"ldc2_w",
	"iload",
	"lload",
	"fload",
	"dload",
	"aload",
	"iload_0",
	"iload_1",
	"iload_2",
	"iload_3",
	"lload_0",
	"lload_1",
	
	"lload_2",			// 0x20 (32)
	"lload_3",
	"fload_0",
	"fload_1",
	"fload_2",
	"fload_3",
	"dload_0",
	"dload_1",
	"dload_2",
	"dload_3",
	"aload_0",
	"aload_1",
	"aload_2",
	"aload_3",
	"iaload",
	"laload",
	
	"faload",			// 0x30 (48)
	"daload",
	"aaload",
	"baload",
	"caload",
	"saload",
	"istore",
	"lstore",
	"fstore",
	"dstore",
	"astore",
	"istore_0",
	"istore_1",
	"istore_2",
	"istore_3",
	"lstore_0",
	
	"lstore_1",			// 0x40 (64)
	"lstore_2",
	"lstore_3",
	"fstore_0",
	"fstore_1",
	"fstore_2",
	"fstore_3",
	"dstore_0",
	"dstore_1",
	"dstore_2",
	"dstore_3",
	"astore_0",
	"astore_1",
	"astore_2",
	"astore_3",
	"iastore",
	
	"lastore",			// 0x50 (80)
	"fastore",
	"dastore",
	"aastore",
	"bastore",
	"castore",
	"sastore",
	"pop",
	"pop2",
	"dup",
	"dup_x1",
	"dup_x2",
	"dup2",
	"dup2_x1",
	"dup2_x2",
	"swap",
	
	"iadd",				// 0x60 (96)
	"ladd",
	"fadd",
	"dadd",
	"isub",
	"lsub",
	"fsub",
	"dsub",
	"imul",
	"lmul",
	"fmul",
	"dmul",
	"idiv",
	"ldiv",
	"fdiv",
	"ddiv",
	
	"irem",				// 0x70 (112)
	"lrem",
	"frem",
	"drem",
	"ineg",
	"lneg",
	"fneg",
	"dneg",
	"ishl",
	"lshl",
	"ishr",
	"lshr",
	"iushr",
	"lushr",
	"iand",
	"land",
	
	"ior",				// 0x80 (128)
	"lor",
	"ixor",
	"lxor",
	"iinc",
	"i2l",
	"i2f",
	"i2d",
	"l2i",
	"l2f",
	"l2d",
	"f2i",
	"f2l",
	"f2d",
	"d2i",
	"d2l",
	
	"d2f",				// 0x90 (144)
	"i2b",
	"i2c",
	"i2s",
	"lcmp",
	"fcmpl",
	"fcmpg",
	"dcmpl",
	"dcmpg",
	"ifeq",
	"ifne",
	"iflt",
	"ifge",
	"ifgt",
	"ifle",
	"if_icmpeq",
	
	"if_icmpne",		// 0xA0 (160)
	"if_icmplt",
	"if_icmpge",
	"if_icmpgt",
	"if_icmple",
	"if_acmpeq",
	"if_acmpne",
	"goto",
	"jsr",
	"ret",
	"tableswitch",
	"lookupswitch",
	"ireturn",
	"lreturn",
	"freturn",
	"dreturn",
	
	"areturn",			// 0xB0 (176)
	"return",
	"getstatic",
	"putstatic",
	"getfield",
	"putfield",
	"invokevirtual",
	"invokespecial",
	"invokestatic",
	"invokeinterface",
	"UNUSED",
	"new",
	"newarray",
	"anewarray",
	"arraylength",
	"athrow",
	
	"checkcast",		// 0xC0 (192)
	"instanceof",
	"monitorenter",
	"monitorexit",
	"wide",
	"multianewarray",
	"ifnull",
	"ifnonnull",
	"goto_w",
	"jsr_w",
	"BREAKPOINT",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	
	"UNUSED",			// 0xD0 (208)
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",

	"UNUSED",			// 0xE0 (224)
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	
	"UNUSED",			// 0xF0 (240)
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"UNUSED",
	"impdep1",
	"impdep2",
};

int opSize[256] = {
	1,	//  0 nop
	1,	//  1 aconst_null
	1,	//  2 iconst_m1
	1,	//  3 iconst_0
	1,	//  4 iconst_1
	1,	//  5 iconst_2
	1,	//  6 iconst_3
	1,	//  7 iconst_4
	1,	//  8 iconst_5
	1,	//  9 lconst_0
	1,	//  A lconst_1
	1,	//  B fconst_0
	1,	//  C fconst_1
	1,	//  D	fconst_2
	1,	//  E dconst_0
	1,	//  F dconst_1
	2,	// 10 bipush
	3,	// 11 sipush
	2,	// 12 ldc
	3,	// 13 ldc_w
	3,	// 14 ldc2_w
	2,	// 15 iload
	2,	// 16 lload
	2,	// 17 fload
	2, // 18 dload
	2, // 19 aload
	1,	// 1A iload_0
	1,	// 1B iload_1
	1,	// 1C iload_2
	1,	// 1D iload_3
	1,	// 1E lload_0
	1,	// 1F lload_1
	1,	// 20 lload_2
	1,	// 21 lload_3
	1,	// 22 fload_0
	1,	// 23 fload_1
	1,	// 24 fload_2
	1,	// 25 fload_3
	1,	// 26 dload_0
	1,	// 27 dload_1
	1,	// 28 dload_2
	1,	// 29 dload_3
	1,	// 2A aload_0
	1,	// 2B aload_1
	1,	// 2C aload_2
	1,	// 2D aload_3
	1,	// 2E	iaload
	1,	// 2F laload
	1,	// 30 faload
	1,	// 31 daload
	1,	// 32 aaload
	1,	// 33 baload
	1,	// 34 caload
	1,	// 35 saload
	2,	// 36 istore
	2,	// 37 lstore
	2,	// 38 fstore
	2,	// 39 dstore
	2,	// 3A astore
	1,	// 3B istore_0
	1,	// 3C istore_1
	1,	// 3D istore_2
	1,	// 3E istore_3
	1,	// 3F lstore_0
	1,	// 40 lstore_1
	1,	// 41 lstore_2
	1,	// 42 lstore_3
	1,	// 43 fstore_0
	1,	// 44 fstore_1
	1,	// 45 fstore_2
	1,	// 46 fstore_3
	1,	// 47 dstore_0
	1,	// 48 dstore_1
	1,	// 49 dstore_2
	1,	// 4A dstore_3
	1,	// 4B astore_0
	1,	// 4C astore_1
	1,	// 4D astore_2
	1,	// 4E astore_3
	1,	// 4F iastore
	1,	// 50 lastore
	1,	// 51 fastore
	1,	// 52 dastore
	1,	// 53 aastore
	1,	// 54 bastore
	1,	// 55 castore
	1,	// 56 sastore
	1,	// 57 pop
	1,	// 58 pop2
	1,	// 59 dup
	1,	// 5A dup_x1
	1,	// 5B dup_x2
	1,	// 5C dup2
	1,	// 5D dup2_x1
	1,	// 5E dup2_x2
	1,	// 5F swap
	1,	// 60 iadd
	1,	// 61 ladd
	1,	// 62 fadd
	1,	// 63 dadd
	1,	// 64 isub
	1,	// 65 lsub
	1,	// 66 fsub
	1,	// 67 dsub
	1,	// 68 imul
	1,	// 69 lmul
	1,	// 6A fmul
	1,	// 6B dmul
	1,	// 6C idiv
	1,	// 6D ldiv
	1,	// 6E fdiv
	1,	// 6F ddiv
	1,	// 70 irem
	1,	// 71 lrem
	1,	// 72 frem
	1,	// 73 drem
	1,	// 74 ineg
	1,	// 75 lneg
	1,	// 76 fneg
	1,	// 77 dneg
	1,	// 78 ishl
	1,	// 79 lshl
	1,	// 7A ishr
	1,	// 7B lshr
	1,	// 7C iushr
	1,	// 7D lushr
	1,	// 7E iand
	1,	// 7F land
	1,	// 80 ior
	1,	// 81 lor
	1,	// 82 ixor
	1,	// 83 lxor
	3,	// 84 iinc
	1,	// 85 i2l
	1,	// 86 i2f
	1,	// 87 i2d
	1,	// 88 l2i
	1,	// 89 l2f
	1,	// 8A l2d
	1,	// 8B f2i
	1,	// 8C f2l
	1,	// 8D f2d
	1,	// 8E d2i
	1,	// 8F d2l
	1,	// 90 d2f
	1,	// 91 i2b
	1,	// 92 i2c
	1,	// 93 i2s
	1,	// 94 lcmp
	1,	// 95 fcmpl
	1,	// 96 fcmpg
	1,	// 97 dcmpl
	1,	// 98 dcmpg
	3,	// 99 ifeq
	3,	// 9A ifne
	3,	// 9B iflt
	3,	// 9C ifge
	3,	// 9D ifgt
	3,	// 9E ifle
	3,	// 9F if_icmpeq
	3,	// A0 if_icmpne
	3,	// A1 if_icmplt
	3,	// A2 if_icmpge
	3,	// A3 if_icmpgt
	3,	// A4 if_icmple
	3,	// A5 if_acmpeq
	3,	// A6 if_acmpne
	3,	// A7 goto
	3,	// A8 jsr
	2,	// A9 ret
	-4,	// AA tableswitch
	-4,	// AB lookupswitch
	1,	// AC ireturn
	1,	// AD lreturn
	1,	// AE freturn
	1,	// AF dreturn
	1,	// B0 areturn
	1,	// B1 return
	3,	// B2 getstatic
	3,	// B3 putstatic
	3,	// B4 getfield
	3,	// B5 putfield
	3,	// B6 invokevirtual
	3,	// B7 invokespecial
	3,	// B8 invokestatic
	5,	// B9 invokeinterface
	1,	// BA unused
	3,	// BB new
	2,	// BC newarray
	3,	// BD anewarray
	1,	// BE arraylength
	1,	// BF athrow
	3,	// C0 checkcast
	3,	// C1 instanceof
	1,	// C2 monitorenter
	1,	// C3 monitorexit
	-1,	// C4 wide
	4,	// C5 multianewarray
	3,	// C6 ifnull
	3,	// C7 ifnonnull
	5,	// C8 goto_w
	5,	// C9 jsr_w
	1,	// CA breakpoint
	1,	// CB unused
	1,	// CC unused
	1,	// CD unused
	1,	// CE unused
	1,	// CF unused
	1,	// D0 unused
	1,	// D1 unused
	1,	// D2 unused
	1,	// D3 unused
	1,	// D4 unused
	1,	// D5 unused
	1,	// D6 unused
	1,	// D7 unused
	1,	// D8 unused
	1,	// D9 unused
	1,	// DA unused
	1,	// DB unused
	1,	// DC unused
	1,	// DD unused
	1,	// DE unused
	1,	// DF unused
	1,	// E0 unused
	1,	// E1 unused
	1,	// E2 unused
	1,	// E3 unused
	1,	// E4 unused
	1,	// E5 unused
	1,	// E6 unused
	1,	// E7 unused
	1,	// E8 unused
	1,	// E9 unused
	1,	// EA unused
	1,	// EB unused
	1,	// EC unused
	1,	// ED unused
	1,	// EE unused
	1,	// EF unused
	1,	// F0 unused
	1,	// F1 unused
	1,	// F2 unused
	1,	// F3 unused
	1,	// F4 unused
	1,	// F5 unused
	1,	// F6 unused
	1,	// F7 unused
	1,	// F8 unused
	1,	// F9 unused
	1,	// FA unused
	1,	// FB unused
	1,	// FC unused
	1,	// FD unused
	1,	// FE unused
	1	// FF unused
};


#endif