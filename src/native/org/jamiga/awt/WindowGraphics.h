/*
 * File:    native/org/jamiga/awt/WindowGraphics.h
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
 * Definition of the graphics routines
 */

#ifndef ORG_JAMIGA_AWT_WINDOWGRAPHICS_H
#define ORG_JAMIGA_AWT_WINDOWGRAPHICS_H

#include "Java.h"

class JWindowGraphics : public Java {
protected:
	int ref_clearRectIIII;
	int ref_drawArcIIIIII;
	int ref_drawLineIIII;
	int ref_drawOvalIIII;
	int ref_drawPolygonAIAII;
	int ref_drawPolylineAIAII;
	int ref_drawRoundRectIIIIII;
	int ref_drawStringLII;
	int ref_drawStringL2II;
	int ref_fillArcIIIIII;
	int ref_fillOvalIIII;
	int ref_fillPolygonAIAII;
	int ref_fillRectIIII;
	int ref_fillRoundRectIIIIII;
	int ref_setColorL;
	
	int refPeer;
	int refWindow;
	int refValue;
	int refSize;
	int refLength;
	int refContent;
	int refToString;
	
	virtual unsigned long j_clearRectIIII(Frame *callerFrame);
	virtual unsigned long j_drawArcIIIIII(Frame *callerFrame);
	virtual unsigned long j_drawLineIIII(Frame *callerFrame);
	virtual unsigned long j_drawOvalIIII(Frame *callerFrame);
	virtual unsigned long j_drawPolygonAIAII(Frame *callerFrame);
	virtual unsigned long j_drawPolylineAIAII(Frame *callerFrame);
	virtual unsigned long j_drawRoundRectIIIIII(Frame *callerFrame);
	virtual unsigned long j_drawStringLII(Frame *callerFrame);
	virtual unsigned long j_drawStringL2II(Frame *callerFrame);
	virtual unsigned long j_fillArcIIIIII(Frame *callerFrame);
	virtual unsigned long j_fillOvalIIII(Frame *callerFrame);
	virtual unsigned long j_fillPolygonAIAII(Frame *callerFrame);
	virtual unsigned long j_fillRectIIII(Frame *callerFrame);
	virtual unsigned long j_fillRoundRectIIIIII(Frame *callerFrame);
	virtual unsigned long j_setColorL(int methodNum, Frame *callerFrame);
	
public:
	JWindowGraphics();
	virtual ~JWindowGraphics();
	
	virtual unsigned long runMethod(int methodNum, Frame *callerFrame);
};

#endif