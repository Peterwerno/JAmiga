/*
 * File:    java17/desktop/sun/awt/amiga/IlbmDecoder.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

package sun.awt.amiga;

import java.awt.image.ColorModel;
import java.awt.image.DirectColorModel;
import java.awt.image.ImageConsumer;
import java.io.IOException;
import java.io.InputStream;
import sun.awt.image.ImageDecoder;
import sun.awt.image.ImageFormatException;
import sun.awt.image.InputStreamImageSource;

/** IFF ILBM for Toolkit.getImage(); InputStreamImageSource calls it. */
public final class IlbmDecoder extends ImageDecoder {
    private final InputStream in;

    public IlbmDecoder(InputStreamImageSource source, InputStream in) {
        super(source, in);
        this.in = in;
    }

    public void produceImage() throws IOException, ImageFormatException {
        try {
            Ilbm picture;
            try { picture = new Ilbm(in, false); }
            catch (IOException e) { throw new ImageFormatException(e.getMessage()); }
            ColorModel model = picture.transparent ? ColorModel.getRGBdefault() : new DirectColorModel(24, 0xFF0000, 0xFF00, 0xFF);
            setDimensions(picture.width, picture.height);
            setColorModel(model);
            setHints(ImageConsumer.TOPDOWNLEFTRIGHT | ImageConsumer.COMPLETESCANLINES | ImageConsumer.SINGLEPASS | ImageConsumer.SINGLEFRAME);
            headerComplete();
            int[] row = new int[picture.width];
            for (int y = 0; y < picture.height; y++) {
                picture.row(row);
                // (nobody wants it any more)
                if (setPixels(0, y, picture.width, 1, model, row, 0, picture.width) <= 0) return;
            }
            imageComplete(ImageConsumer.STATICIMAGEDONE, true);
        }
        finally { close(); }
    }
}
