/*
 * IIORegistry.java
 *
 * Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
 */

package javax.imageio.spi;

import java.util.Iterator;
import java.util.Vector;
import de.jamiga.imageio.Formats;
import de.jamiga.sound.Providers;

/** All readers, writers and kinds of streams for pictures */
public final class IIORegistry extends ServiceRegistry {
    private static final Vector categories = new Vector();
    private static IIORegistry instance;

    static {
        categories.add(ImageReaderSpi.class);
        categories.add(ImageWriterSpi.class);
        categories.add(ImageTranscoderSpi.class);
        categories.add(ImageInputStreamSpi.class);
        categories.add(ImageOutputStreamSpi.class);
    }

    private IIORegistry() {
        super(categories.iterator());
        Formats.register(this);
        registerApplicationClasspathSpis();
    }

    public static synchronized IIORegistry getDefaultInstance() {
        if(instance == null) instance = new IIORegistry();
        return instance;
    }

    /** Those that the JARs of a program name in META-INF/services */
    public void registerApplicationClasspathSpis() {
        for(Iterator i = getCategories(); i.hasNext();) registerServiceProviders(Providers.search((Class)i.next()).iterator());
    }
}
