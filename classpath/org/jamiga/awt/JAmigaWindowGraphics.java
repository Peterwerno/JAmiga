package org.jamiga.awt;

import java.awt.*;
import java.awt.image.ImageObserver;
import java.text.AttributedCharacterIterator;
import java.awt.peer.*;

class JAmigaWindowGraphics extends Graphics {
	WindowPeer peer;
	int trX, trY, mode;
	Color color;
	Font font;

	public JAmigaWindowGraphics(WindowPeer peer) {
		this.peer = peer;
		color = new Color(0.5f, 0.5f, 0.5f);
		trX = trY = mode = 0;
	}

	public Graphics create() {
		return new JAmigaWindowGraphics(peer);
	}

	public void translate(int x, int y) {
		trX = x;
		trY = y;
	}

	public Color getColor() {
		return color;
	}

	public void setPaintMode() {
		mode = 0;
	}

	public void setColor(Color color) {
		this.color = color;
	}

	public void setXORMode(Color color) {
		System.out.println("In WindowGraphics::setXORMode(color)");
		this.color = color;
		mode = 1;
	}

	public Font getFont() {
		System.out.println("In WindowGraphics::getFont()");
		return font;
	}

	public void setFont(Font font) {
		System.out.println("In WindowGraphics::setFont(font)");
		this.font = font;
	}

	public FontMetrics getFontMetrics(Font font) {
		System.out.println("In WindowGraphics::getFontMetrics(font)");
		return null;
	}

	public Rectangle getClipBounds() {
		System.out.println("In WindowGraphics::getClipBounds()");
		return null;
	}

	public void clipRect(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::clipRect(" + x + "," + y + "," + width + "," + height + ")");
	}

	public void setClip(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::setClip(" + x + "," + y + "," + width + "," + height + ")");
	}

	public Shape getClip() {
		System.out.println("In WindowGraphics::getClip()");
		return null;
	}

	public void setClip(Shape shape) {
		System.out.println("In WindowGraphics::setClip(shape)");
	}

	public void copyArea(int x, int y, int width, int height, int dx, int dy) {
		System.out.println("In WindowGraphics::copyArea(" + x + "," + y + "," + width + "," + height + "," + dx + "," + dy + ")");
	}

	public void drawLine(int x1, int y1, int x2, int y2) {
		System.out.println("In WindowGraphics::drawLine(" + x1 + "," + y1 + "," + x2 + "," + y2 + ")");
	}

	public void fillRect(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::fillRect(" + x + "," + y + "," + width + "," + height + ")");
	}

	public void clearRect(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::clearRect(" + x + "," + y + "," + width + "," + height + ")");
	}

	public void drawRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
		System.out.println("In WindowGraphics::drawRoundRect(" + x + "," + y + "," + width + "," + height + "," + arcWidth + "," + arcHeight + ")");
	}

	public void fillRoundRect(int x, int y, int width, int height, int arcWidth, int arcHeight) {
		System.out.println("In WindowGraphics::fillRoundRect(" + x + "," + y + "," + width + "," + height + "," + arcWidth + "," + arcHeight + ")");
	}

	public void drawOval(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::drawOval(" + x + "," + y + "," + width + "," + height + ")");
	}

	public void fillOval(int x, int y, int width, int height) {
		System.out.println("In WindowGraphics::fillOval(" + x + "," + y + "," + width + "," + height + ")");
	}

	public void drawArc(int x, int y, int width, int height, int startAngle, int arcAngle) {
		System.out.println("In WindowGraphics::drawArc(" + x + "," + y + "," + width + "," + height + "," + startAngle + "," + arcAngle + ")");
	}

	public void fillArc(int x, int y, int width, int height, int startAngle, int arcAngle) {
		System.out.println("In WindowGraphics::fillArc(" + x + "," + y + "," + width + "," + height + "," + startAngle + "," + arcAngle + ")");
	}

	public void drawPolyline(int xPoints[], int yPoints[], int npoints) {
		System.out.println("In WindowGraphics::drawPolyline(x[], y[], npoints)");
	}

	public void drawPolygon(int xPoints[], int yPoints[], int npoints) {
		System.out.println("In WindowGraphics::drawPolygon(x[], y[], npoints)");
	}

	public void fillPolygon(int xPoints[], int yPoints[], int npoints) {
		System.out.println("In WindowGraphics::fillPolygon(x[], y[], npoints)");
	}

	public void drawString(String string, int x, int y) {
		System.out.println("In WindowGraphics::drawString(\"" + string + "\"," + x + "," + y + ")");
	}

	public void drawString(AttributedCharacterIterator ci, int x, int y) {
		System.out.println("In WindowGraphics::drawString(iterator," + x + "," + y + ")");
	}

	public boolean drawImage(Image image, int x, int y, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image," + x + "," + y + ",observer)");
		return true;
	}

	public boolean drawImage(Image image, int x, int y, int width, int height, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image," + x + "," + y + "," + width + "," + height + ",observer)");
		return true;
	}

	public boolean drawImage(Image image, int x, int y, Color bgcolor, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image," + x + "," + y + ",bgcolor,observer)");
		return true;
	}

	public boolean drawImage(Image image, int x, int y, int width, int height, Color bgcolor, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image," + x + "," + y + "," + width + "," + height + ",bgcolor,observer)");
		return true;
	}

	public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image,dx1,dy2,dx2,dy2,sx1,sy1,sx2,sy2,observer)");
		return true;
	}

	public boolean drawImage(Image image, int dx1, int dy1, int dx2, int dy2, int sx1, int sy1, int sx2, int sy2, Color bgColor, ImageObserver observer) {
		System.out.println("In WindowGraphics::drawImage(image,dx1,dy2,dx2,dy2,sx1,sy1,sx2,sy2,bgcolor,observer)");
		return true;
	}

	public void dispose() {
		System.out.println("In WindowGraphics::dispose()");
	}
}