/*
 * File:    jamiga/jamint/math32.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

/*
 * 32 bit multiplication and division for the 68000, which gcc calls for
 * "a * b" and "a / b" of ints. Those of libnix call utility.library through
 * a base that nobody has opened in this library, and crash. With these in
 * the library the linker does not take the others.
 *
 * The VM has them too (src/Makefile): on AmigaOS 4.1 the call of UDivMod32()
 * crashed now and then, at the first start of java after a boot.
 */

#if defined(__m68k__) || defined(__mc68000__)

typedef unsigned long u32;
typedef unsigned short u16;

static inline u32 Mul(u16 a, u16 b) {
    u32 r = a;
    __asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
    return r;
}

/* 32 by 16 bits; the quotient must fit into 16. Remainder in the upper half */
static inline u32 Div(u32 a, u16 b) {
    __asm__("divu.w %1,%0" : "+d"(a) : "d"(b));
    return a;
}

long __mulsi3(long a, long b) {
    u32 x = a, y = b;
    return Mul(x, y) + ((Mul(x >> 16, y) + Mul(x, y >> 16)) << 16);
}

static u32 Divide(u32 a, u32 b, u32 *rest) {
    u32 q, r;

    if(!(b >> 16)) {
        // By a word: two steps
        u32 high;
        if(!b) {
            *rest = 0;
            return 0;
        }
        high = Div(a >> 16, b);
        q = Div((high & 0xFFFF0000) | (a & 0xFFFF), b);
        *rest = q >> 16;
        return (high << 16) | (q & 0xFFFF);
    }
    // The quotient has 16 bits at most
    q = 0;
    r = a >> 16;
    a <<= 16;
    {
        int i;
        for(i = 0; i < 16; i++) {
            r = (r << 1) | (a >> 31);
            a <<= 1;
            q <<= 1;
            if(r >= b) {
                r -= b;
                q |= 1;
            }
        }
    }
    *rest = r;
    return q;
}

unsigned long __udivsi3(unsigned long a, unsigned long b) {
    u32 r;
    return Divide(a, b, &r);
}

unsigned long __umodsi3(unsigned long a, unsigned long b) {
    u32 r;
    Divide(a, b, &r);
    return r;
}

long __divsi3(long a, long b) {
    u32 r, q = Divide(a < 0 ? -a : a, b < 0 ? -b : b, &r);
    return (a ^ b) < 0 ? -q : q;
}

long __modsi3(long a, long b) {
    u32 r;
    Divide(a < 0 ? -a : a, b < 0 ? -b : b, &r);
    return a < 0 ? -r : r;
}

#endif
