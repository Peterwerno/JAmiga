import java.awt.*;

class TestTextOut extends Frame {
	static boolean mouseDown = false;

	TestTextOut() {
		super("Graphics Test");
		setBounds(0, 0, 500, 400);

		addWindowListener(new java.awt.event.WindowAdapter() {
			public void windowClosing(java.awt.event.WindowEvent evt) {
				System.out.println("Trying to close application");
				exitForm(evt);
			}
		});
		
		addMouseListener(new java.awt.event.MouseAdapter() {
/*			public void mouseClicked(java.awt.event.MouseEvent evt) {
				mouseClick(evt);
			}*/

			public void mousePressed(java.awt.event.MouseEvent evt) {
				mouseDown = true;
				mouseClick(evt);
			}

			public void mouseReleased(java.awt.event.MouseEvent evt) {
				mouseDown = false;
				mouseClick(evt);
			}
		});

		addMouseMotionListener(new java.awt.event.MouseMotionAdapter() {
			public void mouseDragged(java.awt.event.MouseEvent evt) {
				System.out.println("MOUSE DRAGGED !!!!");
				if(mouseDown) mouseClick(evt);
			}

			public void mouseMoved(java.awt.event.MouseEvent evt) {
				System.out.println("Mouse moved !!!");
				if(mouseDown) mouseClick(evt);
			}
		});
	}
	
	public void paint(Graphics g) {
		Dimension size = getSize();
		double winWidth = size.getWidth();
		double winHeight = size.getHeight();
		for(int i=0; i<100; i++) {
			int x = (int)(Math.random() * winWidth);
			int y = (int)(Math.random() * winHeight);

			g.setColor(new Color((float)Math.random(), (float)Math.random(), (float)Math.random()));
			
			switch((int)(Math.random() * 3)) {
				case 0:	// English
					g.drawString("Hello World", x, y);
					break;
				case 1: // Deutsch
					g.drawString("Hallo Welt", x, y);
					break;
				case 2: // Francaise
					g.drawString("Bonjour", x, y);
					break;
			}
		}
	}

	private void mouseClick(java.awt.event.MouseEvent evt) {
		Graphics g = this.getGraphics();
		g.setColor(new Color(0.0f, 0.0f, 0.0f));
		int x = evt.getX();
		int y = evt.getY();
		System.out.println("drawing " + x + ", " + y);
		g.fillOval(x-15, y-15, 30, 30);
	}

	private void exitForm(java.awt.event.WindowEvent evt) {
		System.exit(0);
	}

	public static void main(String[] args) {
		Frame f = new TestTextOut();
		f.show();
		f.repaint();
	}
}