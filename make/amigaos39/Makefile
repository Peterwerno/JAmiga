	# Makefile for JAmiga - AmigaOS 3.9 Version
#
# INSERT GNU GPL LICENSE TEXT HERE
#
#

#CC = g++
CC = gcc

DESTFOLDER=../../bin/amigaos39
SRCFOLDER=../../src
HEADER=../../src

#CFLAGS = -noixemul -m68040 -g -Wall -D__AMIGA__ -I$(HEADER) -O0
CFLAGS = -noixemul -m68040 -g -Wall -D__AMIGA__ -DUSE_JIT -DM68000 -DUSE_NET -I$(HEADER) -O0
#LDFLAGS = -lamiga -lm -lstdc++
LDFLAGS = -lgcc -lm

complete: full

clean:
	rm *.o
	rm -R $(DESTFOLDER)
	mkdir $(DESTFOLDER)

full: compile
	$(CC) -o $(DESTFOLDER)/jamiga $(CFLAGS) *.o $(LDFLAGS) 

compile: root jni native

root: AmigaSpec.o AttributeHandler.o AttributeInfo.o Base.o CodeAttribute.o ConstantValueAttribute.o ConstPool.o DeprecatedAttribute.o Exceptions.o ExceptionsAttribute.o FieldInfo.o FileStack.o Frame.o InnerClassesAttribute.o JAmiga.o JarFileStream.o Java.o JavaStream.o JITCodeAttribute.o LibraryStack.o LineNumberTableAttribute.o LocalVariableTableAttribute.o main.o MethodInfo.o Mnemonics.o Monitor.o NativeCodeAttribute.o ObjectField.o ObjectInfo.o PackageLoader.o SourceFileAttribute.o Stack.o StringRepository.o SyntheticAttribute.o VMThrowable.o

jni: jni.o
	

native: java org

java: java_io java_lang java_net java_util

java_io: FileDescriptor.o JavaIOLoader.o ObjectInputStream.o VMFile.o VMStdOut.o

java_lang: Double.o JavaLangLoader.o Object.o reflect.o Constructor.o Runtime.o StringBuffer.o SystemInputStream.o SystemPrintStream.o Thread.o VMClass.o VMClassLoader.o VMDouble.o VMFloat.o VMMath.o VMObject.o VMSecurityManager.o VMString.o VMSystem.o VMThread.o

java_net: InetAddress.o JavaNetLoader.o NetworkInterface.o PlainDatagramSocketImpl.o PlainSocketImpl.o

java_util: JavaUtilLoader.o TimeZone.o

org: org_jamiga

org_jamiga: org_jamiga_awt

org_jamiga_awt: AWTButton.o AWTWindow.o JAmigaAWTPackageLoader.o WindowGraphics.o

# ---------------------------------------------------------------------------------------
#  Below is the makefile part for the individual .o - files
# ---------------------------------------------------------------------------------------

AmigaSpec.o: $(SRCFOLDER)/AmigaSpec.cpp $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/AmigaSpec.cpp

AttributeHandler.o: $(SRCFOLDER)/AttributeHandler.cpp $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/AttributeHandler.cpp

AttributeInfo.o: $(SRCFOLDER)/AttributeInfo.cpp $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/ConstantValueAttribute.h $(SRCFOLDER)/CodeAttribute.h $(SRCFOLDER)/JITCodeAttribute.h $(SRCFOLDER)/ExceptionsAttribute.h $(SRCFOLDER)/InnerClassesAttribute.h $(SRCFOLDER)/SyntheticAttribute.h $(SRCFOLDER)/SourceFileAttribute.h $(SRCFOLDER)/LineNumberTableAttribute.h $(SRCFOLDER)/LocalVariableTableAttribute.h $(SRCFOLDER)/DeprecatedAttribute.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/AttributeInfo.cpp

Base.o: $(SRCFOLDER)/Base.cpp $(SRCFOLDER)/Base.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Base.cpp

CodeAttribute.o: $(SRCFOLDER)/CodeAttribute.cpp $(SRCFOLDER)/CodeAttribute.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/Mnemonics.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/ObjectInfo.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/native/java/lang/VMString.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/CodeAttribute.cpp

ConstantValueAttribute.o: $(SRCFOLDER)/ConstantValueAttribute.cpp $(SRCFOLDER)/ConstantValueAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/ConstantValueAttribute.cpp

ConstPool.o: $(SRCFOLDER)/ConstPool.cpp $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/Base.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/ConstPool.cpp

DeprecatedAttribute.o: $(SRCFOLDER)/DeprecatedAttribute.cpp $(SRCFOLDER)/DeprecatedAttribute.h 
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/DeprecatedAttribute.cpp

Exceptions.o: $(SRCFOLDER)/Exceptions.cpp $(SRCFOLDER)/Exceptions.h 
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Exceptions.cpp

ExceptionsAttribute.o: $(SRCFOLDER)/ExceptionsAttribute.cpp $(SRCFOLDER)/ExceptionsAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/ExceptionsAttribute.cpp

FieldInfo.o: $(SRCFOLDER)/FieldInfo.cpp $(SRCFOLDER)/FieldInfo.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/FieldInfo.cpp

FileStack.o: $(SRCFOLDER)/FileStack.cpp $(SRCFOLDER)/FileStack.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/FileStack.cpp

Frame.o: $(SRCFOLDER)/Frame.cpp $(SRCFOLDER)/Frame.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Frame.cpp

InnerClassesAttribute.o: $(SRCFOLDER)/InnerClassesAttribute.cpp $(SRCFOLDER)/InnerClassesAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/InnerClassesAttribute.cpp

JAmiga.o: $(SRCFOLDER)/JAmiga.cpp $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/FileStack.h $(SRCFOLDER)/native/java/lang/JavaLangLoader.h $(SRCFOLDER)/native/java/io/JavaIOLoader.h $(SRCFOLDER)/native/java/util/JavaUtilLoader.h $(SRCFOLDER)/native/java/net/JavaNetLoader.h $(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.h $(SRCFOLDER)/native/java/lang/VMThread.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/JAmiga.cpp

JarFileStream.o: $(SRCFOLDER)/JarFileStream.cpp $(SRCFOLDER)/JarFileStream.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/JarFileStream.cpp

Java.o: $(SRCFOLDER)/Java.cpp $(SRCFOLDER)/Java.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/CodeAttribute.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Java.cpp

JavaStream.o: $(SRCFOLDER)/JavaStream.cpp $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/JavaStream.cpp

JITCodeAttribute.o: $(SRCFOLDER)/JITCodeAttribute.cpp $(SRCFOLDER)/JITCodeAttribute.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/Mnemonics.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/JITCodeAttribute.cpp

jni.o: $(SRCFOLDER)/jni/jni.cpp $(SRCFOLDER)/jni/jni.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/jni/jni.cpp

LibraryStack.o: $(SRCFOLDER)/LibraryStack.cpp $(SRCFOLDER)/LibraryStack.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/LibraryStack.cpp

LineNumberTableAttribute.o: $(SRCFOLDER)/LineNumberTableAttribute.cpp $(SRCFOLDER)/LineNumberTableAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/LineNumberTableAttribute.cpp

LocalVariableTableAttribute.o: $(SRCFOLDER)/LocalVariableTableAttribute.cpp $(SRCFOLDER)/LocalVariableTableAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/LocalVariableTableAttribute.cpp

main.o: $(SRCFOLDER)/main.cpp $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/FileStack.h $(SRCFOLDER)/LibraryStack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/main.cpp

MethodInfo.o: $(SRCFOLDER)/MethodInfo.cpp $(SRCFOLDER)/MethodInfo.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/MethodInfo.cpp

Mnemonics.o: $(SRCFOLDER)/Mnemonics.cpp $(SRCFOLDER)/Mnemonics.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Mnemonics.cpp

Monitor.o: $(SRCFOLDER)/Monitor.cpp $(SRCFOLDER)/Monitor.h 
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Monitor.cpp

FileDescriptor.o: $(SRCFOLDER)/native/java/io/FileDescriptor.cpp $(SRCFOLDER)/native/java/io/FileDescriptor.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/io/FileDescriptor.cpp

JavaIOLoader.o: $(SRCFOLDER)/native/java/io/JavaIOLoader.cpp $(SRCFOLDER)/native/java/io/JavaIOLoader.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/native/java/io/FileDescriptor.h $(SRCFOLDER)/native/java/io/VMFile.h $(SRCFOLDER)/native/java/io/ObjectInputStream.h $(SRCFOLDER)/native/java/io/VMStdOut.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/io/JavaIOLoader.cpp

ObjectInputStream.o: $(SRCFOLDER)/native/java/io/ObjectInputStream.cpp $(SRCFOLDER)/native/java/io/ObjectInputStream.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/io/ObjectInputStream.cpp

VMFile.o: $(SRCFOLDER)/native/java/io/VMFile.cpp $(SRCFOLDER)/native/java/io/VMFile.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/native/java/lang/VMString.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/io/VMFile.cpp

VMStdOut.o: $(SRCFOLDER)/native/java/io/VMStdOut.cpp $(SRCFOLDER)/native/java/io/VMStdOut.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/io/VMStdOut.cpp

Double.o: $(SRCFOLDER)/native/java/lang/Double.cpp $(SRCFOLDER)/native/java/lang/Double.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/Double.cpp

JavaLangLoader.o: $(SRCFOLDER)/native/java/lang/JavaLangLoader.cpp $(SRCFOLDER)/native/java/lang/JavaLangLoader.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/native/java/lang/VMObject.h $(SRCFOLDER)/native/java/lang/VMThread.h $(SRCFOLDER)/native/java/lang/VMSystem.h $(SRCFOLDER)/native/java/lang/VMClass.h $(SRCFOLDER)/native/java/lang/VMSecurityManager.h $(SRCFOLDER)/native/java/lang/VMClassLoader.h $(SRCFOLDER)/native/java/lang/Object.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/native/java/lang/StringBuffer.h $(SRCFOLDER)/native/java/lang/SystemPrintStream.h $(SRCFOLDER)/native/java/lang/SystemInputStream.h $(SRCFOLDER)/native/java/lang/Thread.h $(SRCFOLDER)/native/java/lang/Runtime.h $(SRCFOLDER)/native/java/lang/VMMath.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/native/java/lang/reflect/Constructor.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/JavaLangLoader.cpp

Object.o: $(SRCFOLDER)/native/java/lang/Object.cpp $(SRCFOLDER)/native/java/lang/Object.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/Object.cpp

Constructor.o: $(SRCFOLDER)/native/java/lang/reflect/Constructor.cpp $(SRCFOLDER)/native/java/lang/reflect/Constructor.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/reflect/Constructor.cpp

reflect.o: $(SRCFOLDER)/native/java/lang/reflect.cpp $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/reflect.cpp

Runtime.o: $(SRCFOLDER)/native/java/lang/Runtime.cpp $(SRCFOLDER)/native/java/lang/Runtime.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/Runtime.cpp

StringBuffer.o: $(SRCFOLDER)/native/java/lang/StringBuffer.cpp $(SRCFOLDER)/native/java/lang/StringBuffer.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/native/java/lang/VMString.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/StringBuffer.cpp

SystemInputStream.o: $(SRCFOLDER)/native/java/lang/SystemInputStream.cpp $(SRCFOLDER)/native/java/lang/SystemInputStream.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/SystemInputStream.cpp

SystemPrintStream.o: $(SRCFOLDER)/native/java/lang/SystemPrintStream.cpp $(SRCFOLDER)/native/java/lang/SystemPrintStream.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/SystemPrintStream.cpp

Thread.o: $(SRCFOLDER)/native/java/lang/Thread.cpp $(SRCFOLDER)/native/java/lang/Thread.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/Thread.cpp

VMClass.o: $(SRCFOLDER)/native/java/lang/VMClass.cpp $(SRCFOLDER)/native/java/lang/VMClass.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/native/java/lang/reflect/Constructor.h $(SRCFOLDER)/native/java/lang/reflect.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMClass.cpp

VMClassLoader.o: $(SRCFOLDER)/native/java/lang/VMClassLoader.cpp $(SRCFOLDER)/native/java/lang/VMClassLoader.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMClassLoader.cpp

VMDouble.o: $(SRCFOLDER)/native/java/lang/VMDouble.cpp $(SRCFOLDER)/native/java/lang/VMDouble.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMDouble.cpp

VMFloat.o: $(SRCFOLDER)/native/java/lang/VMFloat.cpp $(SRCFOLDER)/native/java/lang/VMFloat.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMFloat.cpp

VMMath.o: $(SRCFOLDER)/native/java/lang/VMMath.cpp $(SRCFOLDER)/native/java/lang/VMMath.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMMath.cpp

VMObject.o: $(SRCFOLDER)/native/java/lang/VMObject.cpp $(SRCFOLDER)/native/java/lang/VMObject.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/Monitor.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMObject.cpp

VMSecurityManager.o: $(SRCFOLDER)/native/java/lang/VMSecurityManager.cpp $(SRCFOLDER)/native/java/lang/VMSecurityManager.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/reflect.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMSecurityManager.cpp

VMString.o: $(SRCFOLDER)/native/java/lang/VMString.cpp $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/native/java/lang/reflect.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMString.cpp

VMSystem.o: $(SRCFOLDER)/native/java/lang/VMSystem.cpp $(SRCFOLDER)/native/java/lang/VMSystem.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMSystem.cpp

VMThread.o: $(SRCFOLDER)/native/java/lang/VMThread.cpp $(SRCFOLDER)/native/java/lang/VMThread.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/ObjectInfo.h $(SRCFOLDER)/ObjectField.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/lang/VMThread.cpp

InetAddress.o: $(SRCFOLDER)/native/java/net/InetAddress.cpp $(SRCFOLDER)/native/java/net/InetAddress.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/native/java/lang/reflect.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/net/InetAddress.cpp

JavaNetLoader.o: $(SRCFOLDER)/native/java/net/JavaNetLoader.cpp $(SRCFOLDER)/native/java/net/JavaNetLoader.h $(SRCFOLDER)/native/java/net/InetAddress.h $(SRCFOLDER)/native/java/net/NetworkInterface.h $(SRCFOLDER)/native/java/net/PlainDatagramSocketImpl.h $(SRCFOLDER)/native/java/net/PlainSocketImpl.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/net/JavaNetLoader.cpp

NetworkInterface.o: $(SRCFOLDER)/native/java/net/NetworkInterface.cpp $(SRCFOLDER)/native/java/net/NetworkInterface.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/net/NetworkInterface.cpp

PlainDatagramSocketImpl.o: $(SRCFOLDER)/native/java/net/PlainDatagramSocketImpl.cpp $(SRCFOLDER)/native/java/net/PlainDatagramSocketImpl.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/net/PlainDatagramSocketImpl.cpp

PlainSocketImpl.o: $(SRCFOLDER)/native/java/net/PlainSocketImpl.cpp $(SRCFOLDER)/native/java/net/PlainSocketImpl.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/net/PlainSocketImpl.cpp

JavaUtilLoader.o: $(SRCFOLDER)/native/java/util/JavaUtilLoader.cpp $(SRCFOLDER)/native/java/util/JavaUtilLoader.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/native/java/util/TimeZone.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/util/JavaUtilLoader.cpp

TimeZone.o: $(SRCFOLDER)/native/java/util/TimeZone.cpp $(SRCFOLDER)/native/java/util/TimeZone.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/native/java/lang/VMString.h $(SRCFOLDER)/Stack.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/java/util/TimeZone.cpp

AWTButton.o: $(SRCFOLDER)/native/org/jamiga/awt/AWTButton.cpp $(SRCFOLDER)/native/org/jamiga/awt/AWTButton.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/org/jamiga/awt/AWTButton.cpp

AWTWindow.o: $(SRCFOLDER)/native/org/jamiga/awt/AWTWindow.cpp $(SRCFOLDER)/native/org/jamiga/awt/AWTWindow.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/org/jamiga/awt/AWTWindow.cpp

JAmigaAWTPackageLoader.o: $(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.cpp $(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.h $(SRCFOLDER)/native/org/jamiga/awt/AWTButton.h $(SRCFOLDER)/native/org/jamiga/awt/AWTWindow.h $(SRCFOLDER)/native/org/jamiga/awt/WindowGraphics.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.cpp

WindowGraphics.o: $(SRCFOLDER)/native/org/jamiga/awt/WindowGraphics.cpp $(SRCFOLDER)/native/org/jamiga/awt/WindowGraphics.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/native/org/jamiga/awt/WindowGraphics.cpp

NativeCodeAttribute.o: $(SRCFOLDER)/NativeCodeAttribute.cpp $(SRCFOLDER)/NativeCodeAttribute.h $(SRCFOLDER)/LibraryStack.h $(SRCFOLDER)/AmigaSpec.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/NativeCodeAttribute.cpp

ObjectField.o: $(SRCFOLDER)/ObjectField.cpp $(SRCFOLDER)/ObjectField.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/ObjectField.cpp

ObjectInfo.o: $(SRCFOLDER)/ObjectInfo.cpp $(SRCFOLDER)/ObjectInfo.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/Stack.h $(SRCFOLDER)/Base.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/ObjectInfo.cpp

PackageLoader.o: $(SRCFOLDER)/PackageLoader.cpp $(SRCFOLDER)/PackageLoader.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/PackageLoader.cpp

SourceFileAttribute.o: $(SRCFOLDER)/SourceFileAttribute.cpp $(SRCFOLDER)/SourceFileAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/SourceFileAttribute.cpp

Stack.o: $(SRCFOLDER)/Stack.cpp $(SRCFOLDER)/Stack.h $(SRCFOLDER)/Exceptions.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/JAmiga.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/Stack.cpp

StringRepository.o: $(SRCFOLDER)/StringRepository.cpp $(SRCFOLDER)/StringRepository.h $(SRCFOLDER)/AmigaSpec.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/StringRepository.cpp

SyntheticAttribute.o: $(SRCFOLDER)/SyntheticAttribute.cpp $(SRCFOLDER)/SyntheticAttribute.h $(SRCFOLDER)/Exceptions.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/SyntheticAttribute.cpp

VMThrowable.o: $(SRCFOLDER)/VMThrowable.cpp $(SRCFOLDER)/VMThrowable.h $(SRCFOLDER)/StringRepository.h
	$(CC) -c $(CFLAGS) $(SRCFOLDER)/VMThrowable.cpp

$(SRCFOLDER)/AmigaSpec.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/AttributeHandler.h: $(SRCFOLDER)/Base.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/ConstPool.h
$(SRCFOLDER)/AttributeInfo.h: $(SRCFOLDER)/Base.h $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h
$(SRCFOLDER)/Base.h: 
$(SRCFOLDER)/CodeAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/AttributeInfo.h $(SRCFOLDER)/Frame.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/ConstPool.h
$(SRCFOLDER)/ConstantValueAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/ConstPool.h
$(SRCFOLDER)/ConstPool.h: $(SRCFOLDER)/Base.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/DeprecatedAttribute.h: $(SRCFOLDER)/SyntheticAttribute.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/Exceptions.h: 
$(SRCFOLDER)/ExceptionsAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/FieldInfo.h: $(SRCFOLDER)/Base.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/AttributeInfo.h $(SRCFOLDER)/ObjectInfo.h
$(SRCFOLDER)/FileStack.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/Frame.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/InnerClassesAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/JAmiga.h: $(SRCFOLDER)/AmigaSpec.h
$(SRCFOLDER)/JarFileStream.h: $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/Java.h: $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/FieldInfo.h $(SRCFOLDER)/MethodInfo.h $(SRCFOLDER)/AttributeInfo.h $(SRCFOLDER)/ObjectInfo.h $(SRCFOLDER)/Frame.h $(SRCFOLDER)/CodeAttribute.h
$(SRCFOLDER)/JavaStream.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/JITCodeAttribute.h: $(SRCFOLDER)/CodeAttribute.h
$(SRCFOLDER)/jni/jni.h:
$(SRCFOLDER)/LibraryStack.h: $(SRCFOLDER)/Base.h $(SRCFOLDER)/AmigaSpec.h
$(SRCFOLDER)/LineNumberTableAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/LocalVariableTableAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/MethodInfo.h: $(SRCFOLDER)/FieldInfo.h $(SRCFOLDER)/JavaStream.h $(SRCFOLDER)/CodeAttribute.h $(SRCFOLDER)/Frame.h
$(SRCFOLDER)/Mnemonics.h: 
$(SRCFOLDER)/Monitor.h: 
$(SRCFOLDER)/native/java/io/FileDescriptor.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/io/JavaIOLoader.h: $(SRCFOLDER)/PackageLoader.h
$(SRCFOLDER)/native/java/io/ObjectInputStream.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/io/VMFile.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/io/VMStdOut.h: $(SRCFOLDER)/native/java/io/FileDescriptor.h
$(SRCFOLDER)/native/java/lang/Double.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/JavaLangLoader.h: $(SRCFOLDER)/PackageLoader.h
$(SRCFOLDER)/native/java/lang/Object.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/reflect/Constructor.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/reflect.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Stack.h
$(SRCFOLDER)/native/java/lang/Runtime.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/StringBuffer.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/SystemInputStream.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/SystemPrintStream.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/Thread.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Frame.h
$(SRCFOLDER)/native/java/lang/VMClass.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMClassLoader.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMDouble.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMFloat.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMMath.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMObject.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMSecurityManager.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMString.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/lang/VMSystem.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Frame.h $(SRCFOLDER)/Base.h
$(SRCFOLDER)/native/java/lang/VMThread.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Base.h $(SRCFOLDER)/Frame.h
$(SRCFOLDER)/native/java/net/InetAddress.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/net/JavaNetLoader.h: $(SRCFOLDER)/PackageLoader.h
$(SRCFOLDER)/native/java/net/NetworkInterface.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/net/PlainDatagramSocketImpl.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/net/PlainSocketImpl.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/java/util/JavaUtilLoader.h: $(SRCFOLDER)/PackageLoader.h
$(SRCFOLDER)/native/java/util/TimeZone.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/org/jamiga/awt/AWTButton.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/native/org/jamiga/awt/AWTWindow.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/AmigaSpec.h
$(SRCFOLDER)/native/org/jamiga/awt/JAmigaAWTPackageLoader.h: $(SRCFOLDER)/PackageLoader.h $(SRCFOLDER)/Java.h $(SRCFOLDER)/AmigaSpec.h
$(SRCFOLDER)/native/org/jamiga/awt/WindowGraphics.h: $(SRCFOLDER)/Java.h
$(SRCFOLDER)/NativeCodeAttribute.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/CodeAttribute.h $(SRCFOLDER)/AmigaSpec.h
$(SRCFOLDER)/ObjectField.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/ObjectInfo.h: $(SRCFOLDER)/ObjectField.h $(SRCFOLDER)/Base.h $(SRCFOLDER)/Monitor.h
$(SRCFOLDER)/PackageLoader.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Base.h
$(SRCFOLDER)/SourceFileAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/Stack.h: $(SRCFOLDER)/Java.h $(SRCFOLDER)/Frame.h $(SRCFOLDER)/Base.h $(SRCFOLDER)/PackageLoader.h
$(SRCFOLDER)/StringRepository.h: $(SRCFOLDER)/Base.h
$(SRCFOLDER)/SyntheticAttribute.h: $(SRCFOLDER)/AttributeHandler.h $(SRCFOLDER)/ConstPool.h $(SRCFOLDER)/JavaStream.h
$(SRCFOLDER)/VMThrowable.h: $(SRCFOLDER)/Java.h


classpath:
	javac $(SRCFOLDER)/classpath/org/jamiga/awt/*.java
	javac $(SRCFOLDER)/classpath/org/jamiga/startup/*.java

link:
	$(CC) -o $(DESTFOLDER)/JAmiga $(CFLAGS) $(LDFLAGS) *.o
