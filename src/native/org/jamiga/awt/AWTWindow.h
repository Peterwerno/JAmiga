/*
 * File:    native/org/jamiga/awt/AWTWindow.h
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
 * Definition of the Frame class
 */

#ifndef ORG_JAMIGA_AWT_AWTWINDOW_H
#define ORG_JAMIGA_AWT_AWTWINDOW_H

#include "Java.h"
#include "AmigaSpec.h"

#ifdef __AMIGA__
//extern Library* IntuitionBase;
#endif

class JAWTWindow : public Java {
protected:
	int ref_initL;
	int ref_setVisibleZ;
	int ref_toFront;
	int ref_toBack;
	int ref_dispose;
	int ref_setBoundsIIII;
	
	int refNewWindow;
	int refWindow;
	int refX;
	int refY;
	int refWidth;
	int refHeight;
	int refTitle;
	int refContent;
	int refLength;
	int refSize;
	int refTarget;
	int refncomponents;
	int refComponent;
	int refPeer;
	int refRepaintJIIII;
	int refCreateAndAddI;
	
	virtual unsigned long j_initL(int methodNum, Frame *callerFrame);
	virtual unsigned long j_setVisibleZ(Frame *callerFrame);
	virtual unsigned long j_toFront(Frame *callerFrame);
	virtual unsigned long j_toBack(Frame *callerFrame);
	virtual unsigned long j_dispose(int methodNum, Frame *callerFrame);
	virtual unsigned long j_setBoundsIIII(int methodNum, Frame *callerFrame);

public:
	JAWTWindow();
	virtual ~JAWTWindow();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif
