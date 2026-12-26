/* 
 * Copyright (c) 2005, Cameron Zemek
 * 
 * This file is part of JGrid.
 * 
 * JGrid is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * JGrid is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Changed for JAmiga by Peter Werno <pwerno@gmx.de>, 2026-12-26: only the
 * cells that are in use are saved, not all the empty ones (255000 in a sheet
 * of the Spreadsheet Designer). In memory, rows without content are null.
 */
package net.sf.jeppers.grid;

import java.awt.Point;
import java.io.*;
import java.util.ArrayList;
import java.util.List;

/**
 * This is an implementation of <code>GridModel</code> that is backed
 * by arrays. It is suitable for dense data. Use <code>SparseGridModel</code>
 * if you have sparse amounts of data.
 * 
 * @author <a href="mailto:grom@capsicumcorp.com">Cameron Zemek</a>
 */
public class DefaultGridModel extends AbstractGridModel implements ResizableGrid, Serializable {
    // A row is null as long as nothing is in it
    private transient Object[][] data;
    private transient boolean[][] lock;
    private int rowSize;
    private int colSize;
    
    public DefaultGridModel(int rows, int columns) {
        data = new Object[rows][];
        lock = new boolean[rows][];
        rowSize = rows;
        colSize = columns;
    }
    
    public int getRowCount() {
        return rowSize;
    }
    
    public int getColumnCount() {
        return colSize;
    }
    
    /** The cells that are not empty, as Points (x is the column) */
    public List getUsedCells() {
        List cells = new ArrayList();
        for (int row = 0; row < rowSize; row++) {
            Object[] values = data[row];
            for (int column = 0; values != null && column < colSize; column++) {
                if (values[column] != null) {
                    cells.add(new Point(column, row));
                }
            }
        }
        return cells;
    }
    
    private void writeObject(ObjectOutputStream out) throws IOException {
        out.defaultWriteObject();
        List cells = getUsedCells();
        out.writeInt(cells.size());
        for (int i = 0; i < cells.size(); i++) {
            Point cell = (Point) cells.get(i);
            out.writeInt(cell.y);
            out.writeInt(cell.x);
            out.writeObject(data[cell.y][cell.x]);
        }
        // Locked cells: row and column of each, then -1
        for (int row = 0; row < rowSize; row++) {
            boolean[] locks = lock[row];
            for (int column = 0; locks != null && column < colSize; column++) {
                if (locks[column]) {
                    out.writeInt(row);
                    out.writeInt(column);
                }
            }
        }
        out.writeInt(-1);
    }
    
    private void readObject(ObjectInputStream in) throws IOException, ClassNotFoundException {
        in.defaultReadObject();
        data = new Object[rowSize][];
        lock = new boolean[rowSize][];
        for (int i = in.readInt(); i > 0; i--) {
            int row = in.readInt();
            int column = in.readInt();
            setValue(in.readObject(), row, column);
        }
        int row;
        while ((row = in.readInt()) >= 0) {
            setCellLock(true, row, in.readInt());
        }
    }
    
    public Object getValueAt(int row, int column) {
        if (column < 0 || column >= colSize) {
            throw new ArrayIndexOutOfBoundsException(column);
        }
        return data[row] == null ? null : data[row][column];
    }
    
    public boolean isCellEditable(int row, int column) {
        return lock[row] == null || !lock[row][column];
    }
    
    public void setValueAt(Object value, int row, int column) {
        setValue(value, row, column);
        fireGridCellUpdated(row, column);
    }
    
    private void setValue(Object value, int row, int column) {
        if (data[row] == null) {
            if (value == null) {
                return;
            }
            data[row] = new Object[colSize];
        }
        data[row][column] = value;
    }
    
    public void setCellLock(boolean cellLock, int row, int column) {
        if (lock[row] == null) {
            if (!cellLock) {
                return;
            }
            lock[row] = new boolean[colSize];
        }
        lock[row][column] = cellLock;
    }
    
    public void insertRows(int row, int rowCount) {
        Object newData[][] = new Object[rowSize + rowCount][];
        System.arraycopy(data, 0, newData, 0, row);
        System.arraycopy(data, row, newData, row + rowCount, rowSize - row);
        
        boolean newLock[][] = new boolean[rowSize + rowCount][];
        System.arraycopy(lock, 0, newLock, 0, row);
        System.arraycopy(lock, row, newLock, row + rowCount, rowSize - row);        
        
        // Update grid model
        rowSize += rowCount;
        data = newData;
        lock = newLock;
        
        fireGridRowsInserted(row, (row + rowCount - 1));
    }
    
    public void removeRows(int row, int rowCount) {
        Object newData[][] = new Object[rowSize - rowCount][];
        System.arraycopy(data, 0, newData, 0, row);
        System.arraycopy(data, row + rowCount, newData, row, rowSize - rowCount - row);
        
        boolean newLock[][] = new boolean[rowSize - rowCount][];
        System.arraycopy(lock, 0, newLock, 0, row);
        System.arraycopy(lock, row + rowCount, newLock, row, rowSize - rowCount - row);
        
        // Update grid model
        rowSize -= rowCount;
        data = newData;
        lock = newLock;
        
        fireGridRowsDeleted(row, (row + rowCount - 1));        
    }
    
    public void insertColumns(int column, int columnCount) {
        Object newData[][] = new Object[rowSize][];
        boolean newLock[][] = new boolean[rowSize][];
        // copy contents of each row into newData
        for (int row = 0; row < rowSize; row++) {
            if (data[row] != null) {
                newData[row] = new Object[colSize + columnCount];
                System.arraycopy(data[row], 0, newData[row], 0, column);
                System.arraycopy(data[row], column, newData[row], column + columnCount, colSize - column);
            }
            if (lock[row] != null) {
                newLock[row] = new boolean[colSize + columnCount];
                System.arraycopy(lock[row], 0, newLock[row], 0, column);
                System.arraycopy(lock[row], column, newLock[row], column + columnCount, colSize - column);
            }
        }
        
        // Update grid model
        colSize += columnCount;
        data = newData;
        lock = newLock;
        
        fireGridColumnsInserted(column, (column + columnCount - 1));
    }
    
    public void removeColumns(int column, int columnCount) {
        Object newData[][] = new Object[rowSize][];
        boolean newLock[][] = new boolean[rowSize][];
        // copy contents of each row into newData
        for (int row = 0; row < rowSize; row++) {
            if (data[row] != null) {
                newData[row] = new Object[colSize - columnCount];
                System.arraycopy(data[row], 0, newData[row], 0, column);
                System.arraycopy(data[row], column + columnCount, newData[row], column, colSize - columnCount - column);
            }
            if (lock[row] != null) {
                newLock[row] = new boolean[colSize - columnCount];
                System.arraycopy(lock[row], 0, newLock[row], 0, column);
                System.arraycopy(lock[row], column + columnCount, newLock[row], column, colSize - columnCount - column);
            }
        }
        
        // Update grid model
        colSize -= columnCount;
        data = newData;
        lock = newLock;        
        
        fireGridColumnsDeleted(column, (column + columnCount - 1));        
    }
}
