# The native versions of JAmiga for AmigaOS 4 and MorphOS (PowerPC): one
# program with all native methods inside.
#
#   make CC=ppc-amigaos-gcc       -> out/ppc-amigaos/java
#   make CC=ppc-morphos-gcc       -> out/ppc-morphos/java
#
# ci/build-ppc.sh does it with the images of the compilers.

CC = ppc-amigaos-gcc
TARGET := $(shell $(CC) -dumpmachine)
R = ..
# make JDK17=1: with the class library of OpenJDK 17 (java17/)
OUT = $(R)/out/$(TARGET)$(if $(JDK17),-17)

ifneq ($(findstring morphos,$(TARGET)),)
SYSTEM = -noixemul
LIBS = -labox -lm
INC = -Imorphos
else
SYSTEM = -mcrt=clib2
LIBS = -lamiga -lm
INC = -idirafter $(shell $(CC) -print-prog-name=as | xargs dirname)/../../../SDK/include/netinclude
endif

# (the VM compares and copies data under other types, like the 68k version)
CFLAGS = -O2 -Wall -Wno-pointer-sign -Wno-deprecated-declarations -Wno-unused-value -fno-strict-aliasing -fno-asynchronous-unwind-tables \
	-mcpu=powerpc $(SYSTEM) -D__USE_INLINE__ -D__USE_BASETYPE__ -D__USE_OLD_TIMEVAL__ \
	-include $(R)/ppc/native.h $(if $(JDK17),-DJAMIGA_JDK17) $(EXTRA)
INCLUDES = -I. $(INC) -I$(R) -I$(R)/src -I$(R)/include -I$(R)/include/SDI

SSL = java-ssl
CRYPTO_INC = -I$(R)/$(SSL) -I$(R)/$(SSL)/picotls -I$(R)/$(SSL)/bearssl/inc -I$(R)/$(SSL)/bearssl/src

FREETYPE = base/ftbase.c base/ftbbox.c base/ftbitmap.c base/ftmm.c base/ftdebug.c base/ftinit.c base/ftsystem.c psnames/psnames.c raster/raster.c sfnt/sfnt.c smooth/smooth.c truetype/truetype.c
VM = $(wildcard $(R)/src/*.c) $(if $(JDK17),$(wildcard $(R)/java17/*.c $(R)/java17/zlib/*.c $(R)/java17/jpeg/*.c $(R)/java17/lcms/*.c) $(addprefix $(R)/java17/freetype/src/,$(FREETYPE)))
PARTS = java-lang java-io java-nio java-net java-ssl java-crypto java-print java-sound java-util jamiga/jamint jamiga/jammsg
SOURCES = $(VM) $(foreach p,$(PARTS),$(wildcard $(R)/$(p)/*.c)) \
	$(R)/$(SSL)/picotls/picotls.c $(wildcard $(R)/$(SSL)/bearssl/src/*.c) $(R)/ppc/native.c $(R)/ppc/jitppc.c $(R)/ppc/jitemit.c
OBJECTS = $(patsubst $(R)/%.c,$(OUT)/%.o,$(SOURCES)) $(OUT)/ppc/call.o $(OUT)/ppc/jitstub.o

all: $(OUT)/java $(addprefix $(OUT)/,javac rmic rmiregistry rmid)

# The small commands start java
TOOL = $(CC) -O2 -Wall -Wno-pointer-sign -mcpu=powerpc $(SYSTEM) -D__USE_INLINE__ -D__USE_BASETYPE__
$(OUT)/javac: $(R)/tools/javac$(if $(JDK17),17).c $(R)/config.h
	$(TOOL) -o $@ $<
	$(CC:gcc=strip) $@
$(OUT)/rmic $(OUT)/rmiregistry $(OUT)/rmid: $(R)/tools/rmi.c $(R)/config.h
	$(TOOL) $(if $(findstring rmic,$@),,$(if $(findstring rmid,$@),-DRMID,-DREGISTRY)) -o $@ $<
	$(CC:gcc=strip) $@

$(OUT)/java: $(OBJECTS)
	$(CC) $(SYSTEM) -o $@.debug $(OBJECTS) $(LIBS) -Wl,-Map,$@.map
	$(CC:gcc=strip) -o $@ $@.debug

# Names that several of the libraries have get one for each here
libname = $(notdir $(basename $<))
$(OUT)/%.o: $(R)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DvmLibrary=vmLibrary_$(libname) \
		$(INCLUDES) -I$(dir $<) $(if $(filter $(R)/java-ssl/% $(R)/java-crypto/% $(R)/java17/random.c,$<),$(CRYPTO_INC)) \
		$(if $(filter %/curves.c %/cipher.c %/bignum.c %/hash.c %/block.c %/power.c %/picotls.c $(R)/java-ssl/bearssl/% %/ppc/jitemit.c $(R)/java17/zlib/% $(R)/java17/freetype/% $(R)/java17/jpeg/% $(R)/java17/lcms/%,$<),-DJA_PLAIN_C) \
		$(if $(filter $(R)/java17/%,$<),-DZ_PREFIX -DZ_SOLO) \
		$(if $(filter $(R)/java17/freetype/% $(R)/java17/font.c,$<),-I$(R)/java17/freetype/include -DFT2_BUILD_LIBRARY) \
		$(if $(filter $(R)/java17/lcms/% $(R)/java17/cmm.c,$<),-DCMS_USE_BIG_ENDIAN=1 -DCMS_NO_PTHREADS) \
		$(if $(filter $(R)/java-io/% $(R)/java-nio/% $(R)/jamiga/%,$<),-DThrowException=$(subst -,_,$(notdir $(patsubst %/,%,$(dir $<))))_ThrowException) \
		$(if $(filter $(R)/ppc/%,$<),-DJA_NATIVE_C) \
		$(if $(findstring picotls/picotls.c,$<),-Wno-unused-function -Wno-unused-variable) -c -MMD -o $@ $<

$(OUT)/ppc/%.o: %.S jitemit.h $(R)/src/jitcode.h $(R)/src/jitcache.h
	@mkdir -p $(dir $@)
	$(CC) -I$(R)/src $(if $(JDK17),-DJAMIGA_JDK17) -c -o $@ $<

clean:
	rm -rf $(OUT)

-include $(OBJECTS:.o=.d)

.PHONY: all clean
