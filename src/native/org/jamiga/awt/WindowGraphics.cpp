/*
 * File:    native/org/jamiga/awt/WindowGraphics.cpp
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
 * Implementation of WindowGraphics Routines
 */

#include <string.h>
#include "native/org/jamiga/awt/WindowGraphics.h"
#include "Stack.h"
#include "StringRepository.h"

#ifdef __AMIGA__
#include <proto/graphics.h>
#include <intuition/intuition.h>

// Create a new instance of JWindowGraphics

JWindowGraphics::JWindowGraphics() : Java() {
	load("org/jamiga/awt/JAmigaWindowGraphics.class");

	ref_clearRectIIII = globalStringRepository->addString("clearRect(IIII)V");
	ref_drawArcIIIIII = globalStringRepository->addString("drawArc(IIIIII)V");
	ref_drawLineIIII = globalStringRepository->addString("drawLine(IIII)V");
	ref_drawOvalIIII = globalStringRepository->addString("drawOval(IIII)V");
	ref_drawPolygonAIAII = globalStringRepository->addString("drawPolygon([I[II)V");
	ref_drawPolylineAIAII = globalStringRepository->addString("drawPolyline([I[II)V");
	ref_drawRoundRectIIIIII = globalStringRepository->addString("drawRoundRect(IIIIII)V");
	ref_drawStringLII = globalStringRepository->addString("drawString(Ljava/lang/String;II)V");
	ref_drawStringL2II = globalStringRepository->addString("drawString(Ljava/text/AttributedCharacterIterator;II)V");
	ref_fillArcIIIIII = globalStringRepository->addString("fillArc(IIIIII)V");
	ref_fillOvalIIII = globalStringRepository->addString("fillOval(IIII)V");
	ref_fillPolygonAIAII = globalStringRepository->addString("fillPolygon([I[II)V");
	ref_fillRectIIII = globalStringRepository->addString("fillRect(IIII)V");
	ref_fillRoundRectIIIIII = globalStringRepository->addString("fillRoundRect(IIIIII)V");
	ref_setColorL = globalStringRepository->addString("setColor(Ljava/awt/Color;)V");

	refPeer = globalStringRepository->addString("peer");
	refWindow = globalStringRepository->addString("<window>");
	refValue = globalStringRepository->addString("value");
	refSize = globalStringRepository->addString("<size>");
	refLength = globalStringRepository->addString("<length>");
	refContent = globalStringRepository->addString("<content>");
	refToString = globalStringRepository->addString("toString()Ljava/lang/String;");
}

// Remove JWindowGraphics from memory

JWindowGraphics::~JWindowGraphics() {
	// Do nothing (yet)
}

// runMethod: filters native implemented methods

unsigned long JWindowGraphics::runMethod(int methodNum, Frame *callerFrame) {
	if(!(status & JAVA_STATUS_INITIALIZED)) initialize();

	if(methodNum == ref_clearRectIIII) return j_clearRectIIII(callerFrame);
	if(methodNum == ref_drawArcIIIIII) return j_drawArcIIIIII(callerFrame);
	if(methodNum == ref_drawLineIIII) return j_drawLineIIII(callerFrame);
	if(methodNum == ref_drawOvalIIII) return j_drawOvalIIII(callerFrame);
	if(methodNum == ref_drawPolygonAIAII) return j_drawPolygonAIAII(callerFrame);
	if(methodNum == ref_drawPolylineAIAII) return j_drawPolylineAIAII(callerFrame);
	if(methodNum == ref_drawRoundRectIIIIII) return j_drawRoundRectIIIIII(callerFrame);
	if(methodNum == ref_drawStringLII) return j_drawStringLII(callerFrame);
	if(methodNum == ref_drawStringL2II) return j_drawStringL2II(callerFrame);
	if(methodNum == ref_fillArcIIIIII) return j_fillArcIIIIII(callerFrame);
	if(methodNum == ref_fillOvalIIII) return j_fillOvalIIII(callerFrame);
	if(methodNum == ref_fillPolygonAIAII) return j_fillPolygonAIAII(callerFrame);
	if(methodNum == ref_fillRectIIII) return j_fillRectIIII(callerFrame);
	if(methodNum == ref_fillRoundRectIIIIII) return j_fillRoundRectIIIIII(callerFrame);
	if(methodNum == ref_setColorL) return j_setColorL(methodNum, callerFrame);

	return Java::runMethod(methodNum, callerFrame);
}

// j_clearRectIIII: Clear a rectangle shape

unsigned long JWindowGraphics::j_clearRectIIII(Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint line:

			EraseRect(win->RPort, x, y, x+width-1, y+height-1);
		}
	}
	return 0L;
}

// j_drawArcIIIIII: draw an arc piece

unsigned long JWindowGraphics::j_drawArcIIIIII(Frame *callerFrame) {
	/*signed long arcAngle = */callerFrame->pop();
	/*signed long startAngle = */callerFrame->pop();
	/*signed long height = */callerFrame->pop();
	/*signed long width = */callerFrame->pop();
	/*signed long y = */callerFrame->pop();
	/*signed long x = */callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint line:

			// COME BACK !!!!
		}
	}
	return 0L;
}

// j_drawLineIIII: Draw a line

unsigned long JWindowGraphics::j_drawLineIIII(Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint line:

			Move(win->RPort, x, y);
			Draw(win->RPort, width, height);
		}
	}
	return 0L;
}

// j_drawOvalIIII: Draw an oval

unsigned long JWindowGraphics::j_drawOvalIIII(Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint oval:

			DrawEllipse(win->RPort, x + width/2, y + height/2, width/2, height/2);
		}
	}

	return 0L;
}

// j_drawPoligon: Draw a closed polygon

unsigned long JWindowGraphics::j_drawPolygonAIAII(Frame *callerFrame) {
	unsigned long npoints = callerFrame->pop();
	unsigned long yArrRef = callerFrame->pop();
	unsigned long xArrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *xArrInf = globalObjectStack->getObjectInfo(xArrRef);
	ObjectInfo *yArrInf = globalObjectStack->getObjectInfo(yArrRef);
	if(!objInf || !xArrInf || !yArrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = xArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = xArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *xPoints = (signed long *)field->getGeneric();
	field = yArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = yArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *yPoints = (signed long *)field->getGeneric();
	if(!xPoints || !yPoints) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint polygon

			Move(win->RPort, xPoints[0], yPoints[0]);
			for(unsigned long i=1; i<npoints; i++) Draw(win->RPort, xPoints[i], yPoints[i]);
			Draw(win->RPort, xPoints[0], yPoints[0]);
		}
	}
	return 0L;
}

// j_drawPolylineAIAII: Draw a number of lines but don't close to polygon

unsigned long JWindowGraphics::j_drawPolylineAIAII(Frame *callerFrame) {
	unsigned long npoints = callerFrame->pop();
	unsigned long yArrRef = callerFrame->pop();
	unsigned long xArrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *xArrInf = globalObjectStack->getObjectInfo(xArrRef);
	ObjectInfo *yArrInf = globalObjectStack->getObjectInfo(yArrRef);
	if(!objInf || !xArrInf || !yArrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = xArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = xArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *xPoints = (signed long *)field->getGeneric();
	field = yArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = yArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *yPoints = (signed long *)field->getGeneric();
	if(!xPoints || !yPoints) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint polygon

			Move(win->RPort, xPoints[0], yPoints[0]);
			for(unsigned long i=1; i<npoints; i++) Draw(win->RPort, xPoints[i], yPoints[i]);
		}
	}
	return 0L;
}

// j_drawRoundRectIIIIII: Draw a rectangle with rounded corners

unsigned long JWindowGraphics::j_drawRoundRectIIIIII(Frame *callerFrame) {
	unsigned long arcHeight = callerFrame->pop();
	unsigned long arcWidth = callerFrame->pop();
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	// make sure, arc is not too big
	if(arcHeight * 2 > height) arcHeight = height / 2 -1;
	if(arcHeight * 2 > width) arcHeight = width / 2 -1;
	if(arcWidth * 2 > width) arcWidth = width / 2 -1;
	if(arcWidth * 2 > height) arcWidth = height / 2 -1;

	// Obtain info
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint line:

			//start at top left:
			Move(win->RPort, x + arcWidth, y);
			Draw(win->RPort, x + width - arcWidth - 1, y);

			// right side
			Move(win->RPort, x + width - 1, y + arcHeight);
			Draw(win->RPort, x + width - 1, y + height - arcHeight - 1);

			// Bottom side
			Move(win->RPort, x + arcWidth, y + height - 1);
			Draw(win->RPort, x + width - arcWidth - 1, y + height - 1);

			// Left side
			Move(win->RPort, x, y + arcHeight);
			Draw(win->RPort, x, y + height - arcHeight - 1);

			// Draw arcs
			// COME BACK !!!!
			Move(win->RPort, x + arcWidth, y);
			Draw(win->RPort, x, y+arcHeight);

			Move(win->RPort, x, y + width - arcHeight);
			Draw(win->RPort, x + arcWidth, y + height - 1);

			Move(win->RPort, x + width - arcWidth, y);
			Draw(win->RPort, x + width - 1, y + arcHeight);

			Move(win->RPort, x + width - arcWidth, y + height - 1);
			Draw(win->RPort, x + width - 1, y + height - arcHeight);
		}
	}
	return 0L;
}

// j_drawStringLII: Draw a String (first param = Java-String)

unsigned long JWindowGraphics::j_drawStringLII(Frame *callerFrame) {
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long strRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *strInf = globalObjectStack->getObjectInfo(strRef);
	if(!objInf || !strInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = strInf->getField(refLength);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long strLength = field->getLong();
	field = strInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned short *strContent = (unsigned short *)field->getGeneric();
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so draw text:
			RepositoryEntry *re = new RepositoryEntry(strLength, strContent, -1, 1);

			Move(win->RPort, x, y);
			char *cstr = re->getCString();
			Forbid();
			printf("Writing to RastPort: %s\n", cstr);
			Permit();
			Text(win->RPort, (CONST_STRPTR)cstr, strlen(cstr));

			delete re;
		}
	}
	return 0L;
}

// j_drawStringL2II: Draw an interator-output string

unsigned long JWindowGraphics::j_drawStringL2II(Frame *callerFrame) {
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long itrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *itrInf = globalObjectStack->getObjectInfo(itrRef);
	if(!itrInf) return newException("java/lang/NullPointerException", callerFrame);

	Java *clRef = itrInf->getClassHandler();
	if(!clRef) return newException("java/lang/NullPointerException", callerFrame);
	callerFrame->push(itrRef);
	unsigned long exc = clRef->runMethod(refToString, callerFrame);
	if(exc != 0L) return exc;

	unsigned long strRef = callerFrame->pop();

	callerFrame->push(me);
	callerFrame->push(strRef);
	callerFrame->push(x);
	callerFrame->push(y);
	return j_drawStringLII(callerFrame);
}

// j_fillArc: Draw a filled piece of an ellipse

unsigned long JWindowGraphics::j_fillArcIIIIII(Frame *callerFrame) {
	/*signed long arcAngle = */callerFrame->pop();
	/*signed long startAngle = */callerFrame->pop();
	/*signed long height = */callerFrame->pop();
	/*signed long width = */callerFrame->pop();
	/*signed long y = */callerFrame->pop();
	/*signed long x = */callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint line:

			// COME BACK !!!!
		}
	}
	return 0L;
}

// j_fillOval: Draw a filled ellipse

unsigned long JWindowGraphics::j_fillOvalIIII(Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint oval:
			AreaInfo *oldArea = win->RPort->AreaInfo;
			win->RPort->AreaInfo = new struct AreaInfo;
			char *buffer = new char[1024];
			if(!buffer) return 0;
			InitArea(win->RPort->AreaInfo, (void *)buffer, 10);
			AreaEllipse(win->RPort, x + (width/2), y + (height/2), width/2, height/2);
			AreaEnd(win->RPort);
			delete[] buffer;
			delete win->RPort->AreaInfo;
			win->RPort->AreaInfo = oldArea;
		}
	}
	return 0L;
}

// j_fillPolygonAIAII: Draw a filled polygon

unsigned long JWindowGraphics::j_fillPolygonAIAII(Frame *callerFrame) {
	unsigned long npoints = callerFrame->pop();
	unsigned long yArrRef = callerFrame->pop();
	unsigned long xArrRef = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *xArrInf = globalObjectStack->getObjectInfo(xArrRef);
	ObjectInfo *yArrInf = globalObjectStack->getObjectInfo(yArrRef);
	if(!objInf || !xArrInf || !yArrInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = xArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = xArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *xPoints = (signed long *)field->getGeneric();
	field = yArrInf->getField(refSize);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	if(field->getLong() < npoints) return newException("java/lang/ArrayIndexOutOfBoundsException", callerFrame);
	field = yArrInf->getField(refContent);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	signed long *yPoints = (signed long *)field->getGeneric();
	if(!xPoints || !yPoints) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint polygon

			AreaInfo *oldArea = win->RPort->AreaInfo;
			win->RPort->AreaInfo = new struct AreaInfo;
			char *buffer = new char[5*npoints + 50];
			if(!buffer) return 0;
			InitArea(win->RPort->AreaInfo, (void *)buffer, npoints+10);

			AreaMove(win->RPort, xPoints[0], yPoints[0]);
			for(unsigned long i=1; i<npoints; i++) AreaDraw(win->RPort, xPoints[i], yPoints[i]);
			AreaEnd(win->RPort);
			delete[] buffer;
			delete win->RPort->AreaInfo;
			win->RPort->AreaInfo = oldArea;
		}
	}
	return 0L;
}

// j_fillRectIIII: Draw a filled rectangle

unsigned long JWindowGraphics::j_fillRectIIII(Frame *callerFrame) {
	unsigned long height = callerFrame->pop();
	unsigned long width = callerFrame->pop();
	unsigned long y = callerFrame->pop();
	unsigned long x = callerFrame->pop();
	unsigned long me = callerFrame->pop();

	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	if(!objInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			// Okay, window is open, so paint oval:

			RectFill(win->RPort, x, y, x + width-1, y + height-1);
		}
	}

	return 0L;
}

// j_fillRoundRectIIIIII: fill a rounded rectangle

unsigned long JWindowGraphics::j_fillRoundRectIIIIII(Frame *callerFrame) {
	// COME BACK !!!!
	return j_drawRoundRectIIIIII(callerFrame);
}

// j_setColorL: Change the drawing color

unsigned long JWindowGraphics::j_setColorL(int methodNum, Frame *callerFrame) {
	unsigned long colRef = callerFrame->peek(0);
	unsigned long me = callerFrame->peek(1);
	ObjectInfo *objInf = globalObjectStack->getObjectInfo(me);
	ObjectInfo *colInf = globalObjectStack->getObjectInfo(colRef);
	if(!objInf || !colInf) return newException("java/lang/NullPointerException", callerFrame);
	ObjectField *field = objInf->getField(refPeer);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long peerRef = field->getLong();
	field = colInf->getField(refValue);
	if(!field) return newException("java/lang/NullPointerException", callerFrame);
	unsigned long colVal = field->getLong() & 0x00FFFFFFL;	// Remove alpha channel
	ObjectInfo *peerInf = globalObjectStack->getObjectInfo(peerRef);
	if(!peerInf) return newException("java/lang/NullPointerException", callerFrame);
	field = peerInf->getField(refWindow);
	if(field) {
		Window *win = (Window *)field->getGeneric();
		if(win) {
			int bVal = ((colVal & 0x000000FFL)) << 24;
			int gVal = ((colVal & 0x0000FF00L) >> 8) << 24;
			int rVal = ((colVal & 0x00FF0000L) >> 16) << 24;

			int colNum = FindColor(win->WScreen->ViewPort.ColorMap, rVal, gVal, bVal, -1);
			// Okay, window is open, so paint oval:
			SetAPen(win->RPort, colNum);
		}
	}

	return Java::runMethod(methodNum, callerFrame);
}

#endif
