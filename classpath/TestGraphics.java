import java.awt.*;

class TestGraphics extends Frame {
	TestGraphics() {
		super("Graphics Test");
		setBounds(0, 0, 500, 400);
	}
	
	public void paint(Graphics g) {
		Dimension size = getSize();
		double winWidth = size.getWidth();
		double winHeight = size.getHeight();
		for(int i=0; i<100; i++) {
			int x = (int)(Math.random() * winWidth);
			int y = (int)(Math.random() * winHeight);
			int width = (int)(Math.random() * (winWidth-(double)x));
			int height = (int)(Math.random() * (winHeight-(double)y));

			g.setColor(new Color((float)Math.random(), (float)Math.random(), (float)Math.random()));

			switch((int)(Math.random()*3.0)) {
				case 0:	// Draw Rectangle
					g.fillRect(x, y, width, height);
					break;
				case 1:	// Draw Oval
					g.fillOval(x, y, width, height);
					break;
				case 2: // Draw Line
					g.drawLine(x, y, width, height);
					break;
			}
		}
	}

	public static void main(String[] args) {
		Frame f = new TestGraphics();
		f.show();
		f.repaint();
	}
}