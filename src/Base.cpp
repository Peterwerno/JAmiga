/*
 * File:    Base.cpp
 * Project: JAmiga
 *
 * Copyright (C) 2003-2004 Peter Werno
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Peter Werno
 * Alpenroderstr. 26
 * 65936 Frankfurt
 * Germany
 *
 * info -at- jamiga -dot- org
 */


/*
 * Implements a base class that holds all info that ALL classes should have
 */

#include "Base.h"
#ifndef __AMIGA__
#include <pthread.h>
#endif

// Create a new Base Object

Base::Base() {
    errorCode = 0;
#ifndef __AMIGA__
    pthread_mutex_init(&my_sync, NULL);
#endif
}

Base::~Base() {
    // Do nothing. This is great. that way, all subclasses will have virtual descriptor!!
#ifndef __AMIGA__
    pthread_mutex_destroy(&my_sync);
    lockThreadID = 0;
    lockNest = 0;
#endif
}

int Base::getError() {
    return errorCode;
}

void Base::lock() {
#ifndef __AMIGA__
    int currentThread = pthread_self();
    if(currentThread == lockThreadID) { lockNest++; return; }
    pthread_mutex_lock(&my_sync);
    lockThreadID = currentThread;
    lockNest = 1;
#endif
}

void Base::unlock() {
#ifndef __AMIGA__
    if(lockNest > 1) { lockNest--; return; }
    pthread_mutex_unlock(&my_sync);
    lockNest = 0;
    lockThreadID = 0;
#endif
}