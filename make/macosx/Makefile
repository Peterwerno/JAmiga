# Makefile for JAmiga - Mac OS X Version
#
# INSERT GNU GPL LICENSE TEXT HERE
#
#

CC = c++

DESTFOLDER=../../bin/macosx
SRCFOLDER=../../src
HEADER=../../src

CFLAGS = -g -Wall
IFLAGS = -I$(HEADER)
LDFLAGS = -lm

complete: clean full

clean:
	rm *.o
	rm -R $(DESTFOLDER)
	mkdir $(DESTFOLDER)

full: compile
	$(CC) -o $(DESTFOLDER)/jamiga $(CFLAGS) $(LDFLAGS) *.o

compile: root jni native classpath

root:
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/*.cpp

jni:
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/jni/*.cpp

native:
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/java/io/*.cpp
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/java/lang/*.cpp
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/java/lang/reflect/*.cpp
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/java/net/*.cpp
	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/java/util/*.cpp
#	$(CC) -c $(CFLAGS) $(IFLAGS) $(LDFLAGS) $(SRCFOLDER)/native/org/jamiga/awt/*.cpp

classpath:
	javac $(SRCFOLDER)/classpath/org/jamiga/awt/*.java
	javac $(SRCFOLDER)/classpath/org/jamiga/startup/*.java
	
