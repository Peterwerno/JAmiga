/*
 * Exceptions.cpp
 *
 * This file implements all the C-NATIVE Exceptions
 * that will get used within the Java Runtime
 * Environment. Please differentiate from the
 * JAVA-EXCEPTIONS that get defined in the
 * respective Packages (see java/lang/... for example)
 *
 * Version: 1.0
 * Author: Peter Werno
 * (C) 2002 Peter Werno
 */

#include "Exceptions.h"

#include <stdio.h>
#include <string.h>

/*
 * EEEEE X   X  CCCC EEEEE PPPP  TTTTT III  OOO  N   N
 * E      X X  C     E     P   P   T    I  O   O NN  N
 * EEE     X   C     EEE   PPPP    T    I  O   O N N N
 * E      X X  C     E     P       T    I  O   O N  NN
 * EEEEE X   X  CCCC EEEEE P       T   III  OOO  N   N
 */

Exception::Exception() {
	message = new char[20];
	if(message) strcpy(message, "General Exception");
}

Exception::Exception(char *msg) {
	message = new char[1+strlen(msg)];
	if(message) strcpy(message, msg);
}

Exception::~Exception() {
	if(message) delete[] message;
}

void Exception::printMessage() {
	printf("%s\n", message);
}

char *Exception::getMessage() {
	return message;
}

/*
 *  OOO  U   U TTTTT  OOO  FFFFF M   M EEEEE M   M  OOO  RRRR  Y   Y
 * O   O U   U   T   O   O F     MM MM E     MM MM O   O R   R Y   Y
 * O   O U   U   T   O   O FFF   M M M EEE   M M M O   O RRRR   YYY
 * O   O U   U   T   O   O F     M   M E     M   M O   O R   R   Y
 *  OOO   UUU    T    OOO  F     M   M EEEEE M   M  OOO  R   R   Y
 */

OutOfMemoryException::OutOfMemoryException() : Exception("Out of Memory Exception") {
	// Do nothing
}

OutOfMemoryException::OutOfMemoryException(char *msg) : Exception(msg) {
	// Do nothing again ...
}

/*
 * III N   N DDDD  EEEEE X   X  OOO  U   U TTTTT  OOO  FFFFF BBBB   OOO  U   U N   N DDDD   SSSS
 *  I  NN  N D   D E      X X  O   O U   U   T   O   O F     B   B O   O U   U NN  N D   D S
 *  I  N N N D   D EEE     X   O   O U   U   T   O   O FFF   BBBB  O   O U   U N N N D   D  SSS
 *  I  N  NN D   D E      X X  O   O U   U   T   O   O F     B   B O   O U   U N  NN D   D     S
 * III N   N DDDD  EEEEE X   X  OOO   UUU    T    OOO  F     BBBB   OOO   UUU  N   N DDDD  SSSS
 */

IndexOutOfBoundsException::IndexOutOfBoundsException() : Exception("Index Out of Bounds Exception") {
	// Do nothing
}

IndexOutOfBoundsException::IndexOutOfBoundsException(char *msg) : Exception(msg) {
	// Do nithing
}

/*
 *  SSSS TTTTT  AAA   CCCC K   K  OOO  V   V EEEEE RRRR  FFFFF L      OOO  W   W
 * S       T   A   A C     K  K  O   O V   V E     R   R F     L     O   O W   W
 *  SSS    T   AAAAA C     KKK   O   O V   V EEE   RRRR  FFF   L     O   O W W W
 *     S   T   A   A C     K  K  O   O  V V  E     R   R F     L     O   O WW WW
 * SSSS    T   A   A  CCCC K   K  OOO    V   EEEEE R   R F     LLLLL  OOO  W   W
 */

StackOverflowException::StackOverflowException() : Exception("Stack Overflow Exception") {
	// Do nothing
}

StackOverflowException::StackOverflowException(char *msg) : Exception(msg) {
	// Do nothing
}

