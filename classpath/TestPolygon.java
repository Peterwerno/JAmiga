import java.awt.*;

class TestPolygon extends Frame {
	TestPolygon() {
		super("Graphics Test");
		setBounds(0, 0, 500, 400);
	}
	
	public void paint(Graphics g) {
		Dimension size = getSize();
		double winWidth = size.getWidth();
		double winHeight = size.getHeight();
		for(int i=0; i<100; i++) {
			int npoints = (int)(Math.random() * 4.0) + 3;
			int[] xPoints = new int[npoints];
			int[] yPoints = new int[npoints];

			for(int k=0; k<npoints; k++) {
				xPoints[k] = (int)(Math.random() * winWidth);
				yPoints[k] = (int)(Math.random() * winHeight);
			}

			g.setColor(new Color((float)Math.random(), (float)Math.random(), (float)Math.random()));
			
			g.fillPolygon(xPoints, yPoints, npoints);
		}
	}

	public static void main(String[] args) {
		Frame f = new TestPolygon();
		f.show();
//		f.repaint();
	}
}