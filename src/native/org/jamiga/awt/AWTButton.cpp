/*
 * File:    native/org/jamiga/awt/AWTButton.cpp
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
 * Implementation of the Button Peer methods
 */

#include "native/org/jamiga/awt/AWTButton.h"
#include "StringRepository.h"
#include "Stack.h"
#include "AmigaSpec.h"
#include <gadgets/button.h>

extern Library *ButtonBase;

// Create a new instance of JAmigaAWTButton

JAWTButton::JAWTButton() : Java() {
	load("org/jamiga/awt/JAmigaButtonPeer.class");
	ref_setLabelL = globalStringRepository->addString("setLabel(Ljava/lang/String;)V");
	ref_setBoundsIIII = globalStringRepository->addString("setBounds(IIII)V");
	ref_createAndAddI = globalStringRepository->addString("createAndAdd(I)V");
	ref_finalize = globalStringRepository->addString("finalize()V");

	refBoopsi = globalStringRepository->addString("boopsi");
	refX = globalStringRepository->addString("x");
	refY = globalStringRepository->addString("y");
	refWidth = globalStringRepository->addString("width");
	refHeight = globalStringRepository->addString("height");
	refTarget = globalStringRepository->addString("target");
	refLabel = globalStringRepository->addString("label");
	refLength = globalStringRepository->addString("<length>");
	refContent = globalStringRepository->addString("<content>");
}

// Remove JAmigaAWTButton from memory

JAWTButton::~JAWTButton() {
	// Do nothing
}

unsigned long JAWTButton::j_setLabelL(Frame *callerFrame) {
	return 0;
}

unsigned long JAWTButton::j_setBoundsIIII(Frame *callerFrame) {
	return 0;
}

unsigned long JAWTButton::j_createAndAddI(Frame *callerFrame) {
	unsigned long winPtr = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	Forbid(); printf("createAndAdd Check 1\n"); Permit();
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refTarget);
		Forbid(); printf("createAndAdd Check 2\n"); Permit();
	if(!field) return newException("java/lang/NullPointerException", callerFrame);

	ObjectInfo *targetInf = globalObjectStack->getObjectInfo(field->getLong());
	Forbid(); printf("createAndAdd Check 3\n"); Permit();
	if(!targetInf) return newException("java/lang/NullPointerException", callerFrame);

	unsigned long x = 10, y = 10, width = 80, height = 20;
	char *labelString = "";
	unsigned long labelRef = 0;
	field = targetInf->getField(refX);
	if(field) x = field->getLong();

	field = targetInf->getField(refY);
	if(field) y = field->getLong();

	field = targetInf->getField(refWidth);
	if(field) width = field->getLong();

	field = targetInf->getField(refHeight);
	if(field) height = field->getLong();

	field = targetInf->getField(refLabel);
	if(field) labelRef = field->getLong();

	if(labelRef) {
		Forbid();
		printf("In here \n");
		Permit();
		ObjectInfo *strInf = globalObjectStack->getObjectInfo(labelRef);
		if(strInf) {
			unsigned long strLength = 0;
			unsigned short *strContent = NULL;

			field = strInf->getField(refLength);
			if(field) strLength = field->getLong();
			field = strInf->getField(refContent);
			if(field) strContent = (unsigned short *)field->getGeneric();

			if(strContent && strLength) {
				int id = globalStringRepository->addJavaString(strLength, strContent);
				RepositoryEntry *entry = globalStringRepository->getEntry(id);
				if(entry) {
					if(entry->getCString()) labelString = entry->getCString();
				}
			}
		}
	}

	field = objInf->getField(refBoopsi);
	Forbid(); printf("createAndAdd Check 4\n"); Permit();
	if(!field) return newException("java/lang/NullPointerException", callerFrame);

	Object *Button;

	Forbid();
	printf("Button %i,%i,%i,%i\n", x,y,width,height);
	Permit();
	if(ButtonBase) {
		Button = (Object *)NewObject(NULL, "button.gadget",
					GA_Left, x,
					GA_Top, y,
					GA_Width, width,
					GA_Height, height,
					GA_Text, (unsigned long)labelString,
					GA_ID, 12345,
					TAG_DONE);
		Forbid();
		printf("Button = %x\n", (int)Button);
		Permit();

		if(Button) {
			AddGadget((Window *)winPtr, (Gadget *)Button, ~0);
			RefreshGList((Gadget *)Button, (Window *)winPtr, NULL, 1);
		}
	}

	field->setLong((unsigned long)Button);

	return 0;
}

unsigned long JAWTButton::j_finalize(Frame *callerFrame) {
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refBoopsi);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);

	Object *Button;

	Button = (Object *)field->getLong();
	// RemoveGadget((Window *)winPtr, (Gadget *)Button);
	if(Button) DisposeObject(Button);

	return 0;
}

// runMethod: filter native method calls

unsigned long JAWTButton::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_setLabelL) return j_setLabelL(callerFrame);
	if(methodNum == ref_setBoundsIIII) return j_setBoundsIIII(callerFrame);
	if(methodNum == ref_createAndAddI) return j_createAndAddI(callerFrame);
	if(methodNum == ref_finalize) return j_finalize(callerFrame);

	Forbid();
	printf("ButtonPeer -> %s\n", globalStringRepository->getEntry(methodNum)->getCString());
	Permit();



	return Java::runMethod(methodNum, callerFrame);
}
