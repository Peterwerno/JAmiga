/* 
 * Copyright (c) 2002, Cameron Zemek
 * 
 * This file is part of JSpread.
 * 
 * JSpread is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * JSpread is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Changed for JAmiga by Peter Werno <pwerno@gmx.de>, 2026-12-26: workbooks
 * with formulas can be saved, and their formulas work after loading. Files of
 * the original version cannot be read.
 */
package com.capsicumcorp.swing.spreadsheet;

import java.awt.Point;
import java.io.*;
import java.util.*;

import net.sf.jeppers.expression.Expression;
import net.sf.jeppers.grid.*;

/**
 * WorkbookCodec allows serialization and deserialization of <code>JWorkbook</code>. This
 * class is necessary due to bugs in using normal serialization (even when using custom 
 * serialization methods) when the component is displayed.
 * 
 * @author <a href="grom@capsicumcorp.com">Cameron Zemek</a>
 */
public class WorkbookCodec {    
	public static void encode(OutputStream outStream, JWorkbook workbook)
		throws IOException {
		ObjectOutputStream out =
			new ObjectOutputStream(new BufferedOutputStream(outStream));

		/* Workbook header information */
		out.writeInt(workbook.getSheetCount());

		/* Worksheets */
		Collection sheetNames = workbook.getSheetNames();
		Iterator i = sheetNames.iterator();
		while (i.hasNext()) {
			String sheetName = (String) i.next();
			JSpread sheet = workbook.getSheet(sheetName);

			/* Worksheets header information */
			int rowSize = sheet.getRowCount();
			int colSize = sheet.getColumnCount();
			boolean showHeader = sheet.getShowHeader();
			boolean showGrid = sheet.getShowGrid();

			out.writeUTF(sheetName);
			out.writeInt(rowSize);
			out.writeInt(colSize);
			out.writeBoolean(showHeader);
			out.writeBoolean(showGrid);
		}

        // write out worksheets
		i = workbook.getSheetNames().iterator();
		while (i.hasNext()) {
			String sheetName = (String) i.next();
			JSpread sheet = workbook.getSheet(sheetName);
			JGrid grid = sheet.getGrid();
            
            out.writeObject(grid.getGridModel());
            out.writeObject(grid.getSpanModel());
            out.writeObject(grid.getStyleModel());
            out.writeObject(grid.getRowModel());
            out.writeObject(grid.getColumnModel());
            out.writeObject(grid.getSelectionModel());
		}

		out.flush();
	} //end encode

	public static JWorkbook decode(InputStream inStream)
		throws ClassNotFoundException, IOException {
		JWorkbook workbook = new JWorkbook();
		ObjectInputStream in =
			new ObjectInputStream(new BufferedInputStream(inStream));

		/* Workbook header information */
		int sheetCount = in.readInt();

		/* Worksheets */
		String[] names = new String[sheetCount];
		boolean[] showHeaders = new boolean[sheetCount];
		boolean[] showGrids = new boolean[sheetCount];
		for (int i = 0; i < sheetCount; i++) {
			/* Worksheets header information */
			names[i] = in.readUTF();
			in.readInt(); // rows and columns: the model has them, too
			in.readInt();
			showHeaders[i] = in.readBoolean();
			showGrids[i] = in.readBoolean();
		}

        // read in workbooks
		for (int i = 0; i < sheetCount; i++) {
			JSpread sheet = new JSpread(1, 1);
			JGrid grid = sheet.getGrid();
            
            grid.setGridModel((DefaultGridModel) in.readObject());
            grid.setSpanModel((DefaultSpanModel) in.readObject());
            DefaultStyleModel styleModel = (DefaultStyleModel) in.readObject();
            styleModel.setRenderer(Expression.class, new ExpressionCellRenderer());
            styleModel.setEditor(Expression.class, new ExpressionCellEditor());
            grid.setStyleModel(styleModel);
            grid.setRowModel((DefaultRulerModel) in.readObject());
            grid.setColumnModel((DefaultRulerModel) in.readObject());
            grid.setSelectionModel((DefaultSelectionModel) in.readObject());

			// The headers and the workbook take the models of the grid
			sheet.setShowHeader(showHeaders[i]);
			sheet.setShowGrid(showGrids[i]);
			workbook.addSheet(names[i], sheet);
		}

		// Formulas are saved as text. Now that all sheets are there, the
		// workbook makes formulas of them again
		for (int i = 0; i < sheetCount; i++) {
			DefaultGridModel model = (DefaultGridModel) workbook.getSheet(names[i]).getGrid().getGridModel();
			Iterator cells = model.getUsedCells().iterator();
			while (cells.hasNext()) {
				Point cell = (Point) cells.next();
				Object value = model.getValueAt(cell.y, cell.x);
				if (value.toString().startsWith("=")) {
					try {
						model.setValueAt(value, cell.y, cell.x);
					} catch (RuntimeException e) {
						// Not a valid formula: the cell shows its text, as
						// it did before it was saved
					}
				}
			}
		}
		
		workbook.revalidate();
		workbook.repaint();
		return workbook;
	} //end decode
} //end Workbook Codec
