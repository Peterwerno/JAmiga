#
# File:    m68k/Makefile
# Project: JAmiga
#
# Copyright (C) 2027 Peter Werno
#
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, see
# <https://www.gnu.org/licenses/>.
#
# Peter Werno <pwerno@gmx.de>
#
#

# The version with the classes of OpenJDK 17 for fast classic Amigas (68020 and
# better, much memory): one program with all native methods, like the versions
# for PowerPC (ppc/Makefile). The version for Java 1.4 is made by ci/build.sh:
#   make -C m68k ../out/m68k-amigaos-17/java

R = ..
CC = m68k-amigaos-gcc
# FPU=1: for an FPU (68881, 68882, 68040, 68060), also in the parts in C
#   make -C m68k FPU=1 ../out/m68k-amigaos-17-fpu/java
OUT = $(R)/out/m68k-amigaos-17$(if $(FPU),-fpu)
CPU = -m68020-60 $(if $(FPU),-m68881)
CFLAGS = -O2 -Wall -Wno-pointer-sign -Wno-deprecated-declarations -Wno-unused-value -fno-strict-aliasing \
	$(CPU) -noixemul -D__USE_INLINE__ -include $(R)/m68k/native.h -DJAMIGA_JDK17 $(EXTRA)
INCLUDES = -I. -I$(R) -I$(R)/src -I$(R)/include -I$(R)/m68k

SSL = java-ssl
CRYPTO_INC = -I$(R)/$(SSL) -I$(R)/$(SSL)/picotls -I$(R)/$(SSL)/bearssl/inc -I$(R)/$(SSL)/bearssl/src
FREETYPE = base/ftbase.c base/ftbbox.c base/ftbitmap.c base/ftmm.c base/ftdebug.c base/ftinit.c base/ftsystem.c psnames/psnames.c raster/raster.c sfnt/sfnt.c smooth/smooth.c truetype/truetype.c
VM = $(wildcard $(R)/src/*.c) $(wildcard $(R)/java17/*.c $(R)/java17/zlib/*.c $(R)/java17/jpeg/*.c $(R)/java17/lcms/*.c) $(addprefix $(R)/java17/freetype/src/,$(FREETYPE))
PARTS = java-lang java-io java-nio java-net java-ssl java-crypto java-print java-sound java-util jamiga/jamint jamiga/jammsg
SOURCES = $(VM) $(foreach p,$(PARTS),$(wildcard $(R)/$(p)/*.c)) \
	$(R)/$(SSL)/picotls/picotls.c $(wildcard $(R)/$(SSL)/bearssl/src/*.c) $(R)/m68k/native.c $(R)/m68k/jit68k.c $(R)/m68k/jitemit.c
OBJECTS = $(patsubst $(R)/%.c,$(OUT)/%.o,$(SOURCES)) $(OUT)/m68k/jitmath.o $(OUT)/m68k/bignum68k.o $(OUT)/m68k/cipher68k.o

all: $(OUT)/java $(OUT)/javac

# The compiler: starts java with ecj.jar
$(OUT)/javac: $(R)/tools/javac17.c $(R)/config.h
	@mkdir -p $(dir $@)
	$(CC) -O2 -Wall -Wno-pointer-sign -m68020 -noixemul -D__USE_INLINE__ -o $@ $<
	$(CC:gcc=strip) $@

$(OUT)/java: $(OBJECTS)
	$(CC) $(CPU) -noixemul -o $@.debug $(OBJECTS) -lm -Wl,-Map,$@.map
	$(CC:gcc=strip) -o $@ $@.debug

# Names that several of the libraries have get one for each here
libname = $(notdir $(basename $<))
$(OUT)/%.o: $(R)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -DvmLibrary=vmLibrary_$(libname) \
		$(INCLUDES) -I$(dir $<) $(if $(filter $(R)/java-ssl/% $(R)/java-crypto/% $(R)/java17/random.c,$<),$(CRYPTO_INC)) \
		$(if $(filter %/curves.c %/cipher.c %/bignum.c %/hash.c %/block.c %/power.c %/picotls.c $(R)/java-ssl/bearssl/% %/jitemit.c $(R)/java17/zlib/% $(R)/java17/freetype/% $(R)/java17/jpeg/% $(R)/java17/lcms/%,$<),-DJA_PLAIN_C) \
		$(if $(filter $(R)/java17/%,$<),-DZ_PREFIX -DZ_SOLO) \
		$(if $(filter $(R)/java17/freetype/% $(R)/java17/font.c,$<),-I$(R)/java17/freetype/include -DFT2_BUILD_LIBRARY) \
		$(if $(filter $(R)/java17/lcms/% $(R)/java17/cmm.c,$<),-DCMS_USE_BIG_ENDIAN=1 -DCMS_NO_PTHREADS) \
		$(if $(filter $(R)/java-io/% $(R)/java-nio/% $(R)/jamiga/%,$<),-DThrowException=$(subst -,_,$(notdir $(patsubst %/,%,$(dir $<))))_ThrowException) \
		$(if $(filter-out %/jamint.c,$(filter $(R)/java-% $(R)/jamiga/%,$<)),-D__NOLIBBASE__) \
		$(if $(findstring picotls/picotls.c,$<),-Wno-unused-function -Wno-unused-variable) $(if $(filter %/tls13.c,$<),-fno-split-wide-types) -c -MMD -o $@ $<

$(OUT)/m68k/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CPU) -I$(R)/src -I$(R)/java-ssl -c -o $@ $<

clean:
	rm -rf $(OUT)

-include $(OBJECTS:.o=.d)

.PHONY: all clean
