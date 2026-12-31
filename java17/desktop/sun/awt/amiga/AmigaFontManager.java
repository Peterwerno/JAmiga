/*
 * File:    java17/desktop/sun/awt/amiga/AmigaFontManager.java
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

import java.io.File;
import sun.awt.FontConfiguration;
import sun.font.SunFontManager;

/**
 * The fonts: those in lib/fonts beside java, and the TrueType fonts that the
 * system has.
 */
public final class AmigaFontManager extends SunFontManager {
    /** Where AmigaOS 4 and MorphOS have them, as Java sees the names. */
    private static final String[] SYSTEM = { "/FONTS:_TrueType", "/FONTS:_ttf", "/FONTS:TrueType" };

    @Override
    protected FontConfiguration createFontConfiguration() {
        AmigaFontConfiguration config = new AmigaFontConfiguration(this);
        config.init();
        return config;
    }

    @Override
    public FontConfiguration createFontConfiguration(boolean preferLocaleFonts, boolean preferPropFonts) {
        AmigaFontConfiguration config = new AmigaFontConfiguration(this, preferLocaleFonts, preferPropFonts);
        config.init();
        return config;
    }

    @Override
    protected String[] getDefaultPlatformFont() {
        return new String[] { "DejaVu Sans", AmigaFontConfiguration.path("DejaVuSans.ttf") };
    }

    @Override
    protected String getFontPath(boolean noType1Fonts) {
        StringBuilder path = new StringBuilder(getJDKFontDir());
        for (String s : SYSTEM) {
            if (new File(s).isDirectory()) path.append(File.pathSeparator).append(s);
        }
        return path.toString();
    }
}
