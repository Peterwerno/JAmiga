/*
 * java_util.cpp
 *
 * This implements the native methods of the
 * Java-Package java.util.*
 * Some of the more frequently used classes will
 * actually be COMPLETELY natively coded
 *
 * Author: Peter Werno
 * Version: 1.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <dos/dostags.h>

#include "java_lang.h"
#include "java_util.h"
#include "JavaStream.h"
#include "monitor.h"

