/*
 * JAmigaImage.java
 *
 * Created on 12. Januar 2004, 22:22
 */

package org.jamiga.awt;

import java.util.*;
import java.awt.*;
import java.awt.image.*;

/**
 *
 * @author  Peter Werno
 */
public class JAmigaImage extends Image implements ImageConsumer {
    
    /** Creates a new instance of JAmigaImage */
    public JAmigaImage() {
    }
    
    /** The imageComplete method is called when the ImageProducer is
     * finished delivering all of the pixels that the source image
     * contains, or when a single frame of a multi-frame animation has
     * been completed, or when an error in loading or producing the
     * image has occured.  The ImageConsumer should remove itself from the
     * list of consumers registered with the ImageProducer at this time,
     * unless it is interested in successive frames.
     * @param status the status of image loading
     * @see ImageProducer#removeConsumer
     *
     */
    public void imageComplete(int status) {
        System.out.println("In JAmigaImage::imageComplete(" + status + ")");
    }
    
    /** Sets the ColorModel object used for the majority of
     * the pixels reported using the setPixels method
     * calls.  Note that each set of pixels delivered using setPixels
     * contains its own ColorModel object, so no assumption should
     * be made that this model will be the only one used in delivering
     * pixel values.  A notable case where multiple ColorModel objects
     * may be seen is a filtered image when for each set of pixels
     * that it filters, the filter
     * determines  whether the
     * pixels can be sent on untouched, using the original ColorModel,
     * or whether the pixels should be modified (filtered) and passed
     * on using a ColorModel more convenient for the filtering process.
     * @param model the specified <code>ColorModel</code>
     * @see ColorModel
     *
     */
    public void setColorModel(ColorModel model) {
        System.out.println("In JAmigaImage::setColorModel(model)");
    }
    
    /** The dimensions of the source image are reported using the
     * setDimensions method call.
     * @param width the width of the source image
     * @param height the height of the source image
     *
     */
    public void setDimensions(int width, int height) {
        System.out.println("In JAmigaImage::setDimensions(" + width + "," + height + ")");
    }
    
    /** Sets the hints that the ImageConsumer uses to process the
     * pixels delivered by the ImageProducer.
     * The ImageProducer can deliver the pixels in any order, but
     * the ImageConsumer may be able to scale or convert the pixels
     * to the destination ColorModel more efficiently or with higher
     * quality if it knows some information about how the pixels will
     * be delivered up front.  The setHints method should be called
     * before any calls to any of the setPixels methods with a bit mask
     * of hints about the manner in which the pixels will be delivered.
     * If the ImageProducer does not follow the guidelines for the
     * indicated hint, the results are undefined.
     * @param hintflags a set of hints that the ImageConsumer uses to
     *        process the pixels
     *
     */
    public void setHints(int hintflags) {
        System.out.println("In JAmigaImage::setHints(" + hintflags + ")");
    }
    
    /** The pixels of the image are delivered using one or more calls
     * to the setPixels method.  Each call specifies the location and
     * size of the rectangle of source pixels that are contained in
     * the array of pixels.  The specified ColorModel object should
     * be used to convert the pixels into their corresponding color
     * and alpha components.  Pixel (m,n) is stored in the pixels array
     * at index (n * scansize + m + off).  The pixels delivered using
     * this method are all stored as ints.
     * this method are all stored as ints.
     * @param x,&nbsp;y the coordinates of the upper-left corner of the
     *        area of pixels to be set
     * @param w the width of the area of pixels
     * @param h the height of the area of pixels
     * @param model the specified <code>ColorModel</code>
     * @param pixels the array of pixels
     * @param off the offset into the <code>pixels</code> array
     * @param scansize the distance from one row of pixels to the next in
     * the <code>pixels</code> array
     * @see ColorModel
     *
     */
    public void setPixels(int x, int y, int w, int h, ColorModel model, int[] pixels, int off, int scansize) {
        System.out.println("In JAmigaImage::setPixels(" + x + "," + y + "," + w + "," + h + ",model,pixels," + off + "," + scansize + ")");
    }
    
    /** Delivers the pixels of the image with one or more calls
     * to this method.  Each call specifies the location and
     * size of the rectangle of source pixels that are contained in
     * the array of pixels.  The specified ColorModel object should
     * be used to convert the pixels into their corresponding color
     * and alpha components.  Pixel (m,n) is stored in the pixels array
     * at index (n * scansize + m + off).  The pixels delivered using
     * this method are all stored as bytes.
     * @param x,&nbsp;y the coordinates of the upper-left corner of the
     *        area of pixels to be set
     * @param w the width of the area of pixels
     * @param h the height of the area of pixels
     * @param model the specified <code>ColorModel</code>
     * @param pixels the array of pixels
     * @param off the offset into the <code>pixels</code> array
     * @param scansize the distance from one row of pixels to the next in
     * the <code>pixels</code> array
     * @see ColorModel
     *
     */
    public void setPixels(int x, int y, int w, int h, ColorModel model, byte[] pixels, int off, int scansize) {
        System.out.println("In JAmigaImage::setPixels(" + x + "," + y + "," + w + "," + h + ",model,byte[] pixels," + off + "," + scansize + ")");
    }
    
    /** Sets the extensible list of properties associated with this image.
     * @param props the list of properties to be associated with this
     *        image
     *
     */
    public void setProperties(Hashtable props) {
        System.out.println("In JAmigaImage::setProperties(props)");
    }
    
    /** Flushes all resources being used by this Image object.  This
     * includes any pixel data that is being cached for rendering to
     * the screen as well as any system resources that are being used
     * to store data or pixels for the image.  The image is reset to
     * a state similar to when it was first created so that if it is
     * again rendered, the image data will have to be recreated or
     * fetched again from its source.
     * <p>
     * This method always leaves the image in a state such that it can
     * be reconstructed.  This means the method applies only to cached
     * or other secondary representations of images such as those that
     * have been generated from an <tt>ImageProducer</tt> (read from a
     * file, for example). It does nothing for off-screen images that
     * have only one copy of their data.
     *
     */
    public void flush() {
        System.out.println("In JAmigaImage::flush()");
    }
    
    /** Creates a graphics context for drawing to an off-screen image.
     * This method can only be called for off-screen images.
     * @return  a graphics context to draw to the off-screen image.
     * @see     java.awt.Graphics
     * @see     java.awt.Component#createImage(int, int)
     *
     */
    public Graphics getGraphics() {
        System.out.println("In JAmigaImage::getGraphics()");
        return null;
    }
    
    /** Determines the height of the image. If the height is not yet known,
     * this method returns <code>-1</code> and the specified
     * <code>ImageObserver</code> object is notified later.
     * @param     observer   an object waiting for the image to be loaded.
     * @return    the height of this image, or <code>-1</code>
     *                   if the height is not yet known.
     * @see       java.awt.Image#getWidth
     * @see       java.awt.image.ImageObserver
     *
     */
    public int getHeight(ImageObserver observer) {
        System.out.println("In JAmigaImage::getHeight(observer)");
        return 0;
    }
    
    /** Gets a property of this image by name.
     * <p>
     * Individual property names are defined by the various image
     * formats. If a property is not defined for a particular image, this
     * method returns the <code>UndefinedProperty</code> object.
     * <p>
     * If the properties for this image are not yet known, this method
     * returns <code>null</code>, and the <code>ImageObserver</code>
     * object is notified later.
     * <p>
     * The property name <code>"comment"</code> should be used to store
     * an optional comment which can be presented to the application as a
     * description of the image, its source, or its author.
     * @param       name   a property name.
     * @param       observer   an object waiting for this image to be loaded.
     * @return      the value of the named property.
     * @see         java.awt.image.ImageObserver
     * @see         java.awt.Image#UndefinedProperty
     *
     */
    public Object getProperty(String name, ImageObserver observer) {
        System.out.println("In JAmigaImage::getProperty(\"" + name + "\",observer)");
        return null;
    }
    
    /** Gets the object that produces the pixels for the image.
     * This method is called by the image filtering classes and by
     * methods that perform image conversion and scaling.
     * @return     the image producer that produces the pixels
     *                                  for this image.
     * @see        java.awt.image.ImageProducer
     *
     */
    public ImageProducer getSource() {
        System.out.println("In JAmigaImage::getSource()");
        return null;
    }
    
    /** Determines the width of the image. If the width is not yet known,
     * this method returns <code>-1</code> and the specified
     * <code>ImageObserver</code> object is notified later.
     * @param     observer   an object waiting for the image to be loaded.
     * @return    the width of this image, or <code>-1</code>
     *                   if the width is not yet known.
     * @see       java.awt.Image#getHeight
     * @see       java.awt.image.ImageObserver
     *
     */
    public int getWidth(ImageObserver observer) {
        System.out.println("In JAmigaImage::getWidth(observer)");
        return 0;
    }
}
