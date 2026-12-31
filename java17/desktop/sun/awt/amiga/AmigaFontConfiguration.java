/*
 * File:    java17/desktop/sun/awt/amiga/AmigaFontConfiguration.java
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
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.LinkedHashSet;
import java.util.Set;
import sun.awt.FontConfiguration;
import sun.awt.FontDescriptor;
import sun.font.CompositeFontDescriptor;
import sun.font.SunFontManager;

/**
 * Which files the fonts have that every Java has: Dialog, SansSerif, Serif,
 * Monospaced and DialogInput. Letters that are not in the first file come from
 * the next ones, and those in lib/fonts/fallback.
 */
final class AmigaFontConfiguration extends FontConfiguration {
    /** Each with the plain and the bold file; there are no italic ones, they are made from these. */
    private static final String[][] SANS = {
        { "DejaVuSans.ttf", "DejaVu Sans" }, { "DejaVuSans-Bold.ttf", "DejaVu Sans Bold" }
    };
    private static final String[][] SERIF = {
        { "DejaVuSerif.ttf", "DejaVu Serif" }, { "DejaVuSerif-Bold.ttf", "DejaVu Serif Bold" }
    };
    private static final String[][] MONO = {
        { "DejaVuSansMono.ttf", "DejaVu Sans Mono" }, { "DejaVuSansMono-Bold.ttf", "DejaVu Sans Mono Bold" }
    };

    private boolean ready;

    AmigaFontConfiguration(SunFontManager manager) {
        super(manager);
    }

    AmigaFontConfiguration(SunFontManager manager, boolean preferLocaleFonts, boolean preferPropFonts) {
        super(manager, preferLocaleFonts, preferPropFonts);
    }

    static String path(String file) {
        return SunFontManager.getJDKFontDir() + File.separator + file;
    }

    @Override
    public synchronized boolean init() {
        if (!ready) {
            setFontConfiguration();
            getInstalledFallbackFonts(System.getProperty("java.home") + File.separator + "lib");
            ready = true;
        }
        return true;
    }

    private static String[][][] files(String name) {
        switch (name) {
        case "serif":
            return new String[][][] { SERIF, SANS };
        case "monospaced":
        case "dialoginput":
            return new String[][][] { MONO, SANS };
        default:
            return new String[][][] { SANS };
        }
    }

    @Override
    public CompositeFontDescriptor[] get2DCompositeFontInfo() {
        CompositeFontDescriptor[] result = new CompositeFontDescriptor[NUM_FONTS * NUM_STYLES];
        int more = installedFallbackFontFiles == null ? 0 : installedFallbackFontFiles.length;
        for (int font = 0; font < NUM_FONTS; font++) {
            String[][][] all = files(fontNames[font]);
            for (int style = 0; style < NUM_STYLES; style++) {
                String[] names = new String[all.length + more], faces = new String[all.length + more];
                for (int i = 0; i < all.length; i++) {
                    names[i] = path(all[i][style & 1][0]);
                    faces[i] = all[i][style & 1][1];
                }
                if (more > 0) System.arraycopy(installedFallbackFontFiles, 0, names, all.length, more);
                result[font * NUM_STYLES + style] = new CompositeFontDescriptor(
                        publicFontNames[font] + "." + styleNames[style], 1, faces, names, null, null);
            }
        }
        return result;
    }

    @Override
    public String[] getPlatformFontNames() {
        Set<String> names = new LinkedHashSet<>();
        for (String[][] family : new String[][][] { SANS, SERIF, MONO }) {
            for (String[] font : family) names.add(path(font[0]));
        }
        return names.toArray(new String[0]);
    }

    @Override
    public String getFallbackFamilyName(String name, String otherwise) {
        String known = getCompatibilityFamilyName(name);
        return known != null ? known : otherwise;
    }

    @Override
    protected FontDescriptor[] buildFontDescriptors(int font, int style) {
        String[] faces = get2DCompositeFontInfo()[font * NUM_STYLES + style].getComponentFaceNames();
        FontDescriptor[] result = new FontDescriptor[faces.length];
        for (int i = 0; i < faces.length; i++) {
            result[i] = new FontDescriptor(faces[i], StandardCharsets.ISO_8859_1.newEncoder(), new int[0]);
        }
        return result;
    }

    @Override
    protected String getFaceNameFromComponentFontName(String name) {
        return null;
    }

    @Override
    protected String getFileNameFromComponentFontName(String name) {
        return null;
    }

    @Override
    public String getFileNameFromPlatformName(String name) {
        return null;
    }

    @Override
    protected Charset getDefaultFontCharset(String name) {
        return StandardCharsets.ISO_8859_1;
    }

    @Override
    protected String getEncoding(String name, String subset) {
        return "default";
    }

    @Override
    protected void initReorderMap() {
        reorderMap = new HashMap<>();
    }

    @Override
    public int getNumberCoreFonts() {
        return 1;
    }

    @Override
    public String getExtraFontPath() {
        return null;
    }
}
