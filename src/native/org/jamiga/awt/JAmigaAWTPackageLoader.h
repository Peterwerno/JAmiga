/*
 * File:    native/org/jamiga/awt/JAmigaAWTPackageLoader.h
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
 * Header file describing the package loader for the AWT Package
 */

#ifndef JAMIGAAWTPACKAGELOADER_H
#define JAMIGAAWTPACKAGELOADER_H

#include "PackageLoader.h"
#include "Java.h"
#include "AmigaSpec.h"

class JAmigaAWTPackageLoader : public PackageLoader {
protected:
	int refButton;
	int refCanvas;
	int refCheckboxMenuItem;
	int refCheckbox;
	int refChoice;
	int refComponent;
	int refContainer;
	int refDialog;
	int refFileDialog;
	int refFrame;
	int refImage;
	int refLabel;
	int refList;
	int refMenuBar;
	int refMenuComponent;
	int refMenuItem;
	int refMenu;
	int refPanel;
	int refPopupMenu;
	int refScrollbar;
	int refScrollPane;
	int refTextArea;
	int refTextComponent;
	int refWindow;
	
	int refWindowGraphics;
	int refImageGraphics;
	
public:
	JAmigaAWTPackageLoader();
	virtual ~JAmigaAWTPackageLoader();
	
	virtual Java *loadClass(int classRef);
};

void startNativeAWTThread();
int stopNativeAWTThread();
void awtNativeThread();

extern MsgPort *awtPort;

#endif