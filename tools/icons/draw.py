# The drawings of the icons, as SVG with 48 x 48 units, see make.py.
# Every shape has a dark outline: icons have no half transparent pixels.
import base64, io
from PIL import Image

INK = '#1d2230'


def grad(name, top, bottom):
    return ('<linearGradient id="%s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="%s"/>'
            '<stop offset="1" stop-color="%s"/></linearGradient>' % (name, top, bottom))


DEFS = '<defs>' + ''.join(grad(*g) for g in [
    ('red', '#ff8a70', '#c81e1e'), ('blue', '#8cc4ff', '#1f5fc4'), ('green', '#a4e878', '#2a8f2a'),
    ('yellow', '#fff0a0', '#eda51c'), ('grey', '#f4f6fa', '#a8b0c0'), ('dark', '#5a6478', '#262c3a'),
    ('paper', '#ffffff', '#dde3ee'), ('wood', '#e8b070', '#9a5a24'), ('sky', '#6db8ff', '#d8f0ff'),
    ('violet', '#d0a4ff', '#6a32b8'), ('screen', '#143a2a', '#06180f'), ('drawer', '#a9c4ea', '#5479b4'),
    ('orange', '#ffc070', '#e0661a'), ('teal', '#8ce8dc', '#148a84'), ('navy', '#3a5fa8', '#152a5c'),
]) + ('<radialGradient id="ball" cx=".35" cy=".3" r=".8"><stop offset="0" stop-color="#8a94a8"/>'
      '<stop offset=".4" stop-color="#363d4c"/><stop offset="1" stop-color="#10131b"/></radialGradient>'
      '<radialGradient id="pearl" cx=".35" cy=".3" r=".8"><stop offset="0" stop-color="#ffffff"/>'
      '<stop offset=".6" stop-color="#e8ecf4"/><stop offset="1" stop-color="#9aa4b8"/></radialGradient>'
      '<radialGradient id="sea" cx=".35" cy=".3" r=".85"><stop offset="0" stop-color="#b8e4ff"/>'
      '<stop offset=".5" stop-color="#3f8fe6"/><stop offset="1" stop-color="#123f94"/></radialGradient>') + '</defs>'


def rect(x, y, w, h, fill, r=0, line=INK, width=1.6):
    return '<rect x="%g" y="%g" width="%g" height="%g" rx="%g" fill="%s" stroke="%s" stroke-width="%g"/>' % (
        x, y, w, h, r, fill, line, width)


def plain(x, y, w, h, fill, r=0):
    return '<rect x="%g" y="%g" width="%g" height="%g" rx="%g" fill="%s"/>' % (x, y, w, h, r, fill)


def circle(x, y, r, fill, line=INK, width=1.6):
    return '<circle cx="%g" cy="%g" r="%g" fill="%s" stroke="%s" stroke-width="%g"/>' % (x, y, r, fill, line, width)


def dot(x, y, r, fill):
    return '<circle cx="%g" cy="%g" r="%g" fill="%s"/>' % (x, y, r, fill)


def path(d, fill='none', line=INK, width=1.6):
    return '<path d="%s" fill="%s" stroke="%s" stroke-width="%g" stroke-linejoin="round" stroke-linecap="round"/>' % (
        d, fill, line, width)


def edged(d, colour, width, edge=1.6):
    """A thick line with an outline."""
    return path(d, 'none', INK, width + 2 * edge) + path(d, 'none', colour, width)


def move(x, y, s, scale=1, turn=0):
    return '<g transform="translate(%g %g) rotate(%g) scale(%g)">%s</g>' % (x, y, turn, scale, s)


def window(inner, x=2, y=5, w=44, h=38, title='url(#blue)', back='url(#paper)'):
    return (rect(x, y, w, h, back, 2) + path('M%g %gv-6q0-2 2-2h%gq2 0 2 2v6z' % (x, y + 8, w - 4), title) +
            plain(x + 3, y + 2.4, 3.4, 3.4, '#fff') + plain(x + w - 6.4, y + 2.4, 3.4, 3.4, '#fff') + inner)


def sheet(x, y, w=26, h=34, c=8, fill='url(#paper)'):
    """A page with a folded corner."""
    return (path('M%g %gh%gl%g %gv%gh%gz' % (x, y, w - c, c, c, h - c, -w), fill) +
            path('M%g %gv%gh%gz' % (x + w - c, y, c, c), '#b8c4d8'))


def lines(x, y, widths, step=4, colour='#7888a4', h=1.8):
    return ''.join(plain(x, y + i * step, w, h, colour) for i, w in enumerate(widths))


def pencil(x, y, scale=1, turn=45, body='url(#yellow)'):
    """The point is at x, y."""
    return move(x, y, path('M0 0l-3.4-8h6.8z', '#f6d8b0') + path('M0 0l-1.3-3.2h2.6z', INK, INK, .6) +
                rect(-3.4, -27, 6.8, 19, body) + plain(-1.1, -26, 2.2, 17.4, '#ffffff70') +
                rect(-3.4, -31.5, 6.8, 4.5, '#e86a78', 1), scale, turn)


def lens(x, y, r=8, turn=0):
    return move(x, y, edged('M%g %gl8 8' % (r * .75, r * .75), '#c07a34', 3.6, 1.4) + circle(0, 0, r, '#cfeaffc0', INK, 4.4) +
                circle(0, 0, r, 'none', '#dfe5f0', 1.8) + path('M%g %gq1-4 4.5-4.5' % (-r * .55, -r * .05), 'none', '#ffffff', 1.6), 1, turn)


def landscape(x, y, w, h):
    return ('<svg x="%g" y="%g" width="%g" height="%g" viewBox="0 0 30 22" preserveAspectRatio="none">' % (x, y, w, h) +
            plain(0, 0, 30, 22, 'url(#sky)') + dot(23, 6, 3.2, '#ffe04a') +
            '<path d="M0 17l9-11 8 10 4-5 9 8v5H0z" fill="#7a6aa8"/><path d="M6.2 9.6L9 6l3 3.8-2 .8-1.4-1z" fill="#fff"/>'
            '<path d="M0 16q8-4 16 1t14-1v6H0z" fill="#3fa23c"/></svg>')


def record(x, y, r=7):
    return circle(x, y, r + 1.6, '#f4f6fa') + dot(x, y, r - .6, 'url(#red)') + dot(x - 1.8, y - 2, 1.4, '#ffd0c4')


def play(x, y, r=8):
    return circle(x, y, r, 'url(#green)') + path('M%g %gv%gl%g %gz' % (x - r * .3, y - r * .5, r, r * .85, -r * .5), '#fff', INK, 1)


def note(x, y, scale=1, fill=INK):
    """Two quavers; the head on the left is at x, y."""
    return move(x, y, '<ellipse rx="4.4" ry="3.3" transform="rotate(-20)" fill="{0}"/><ellipse cx="14" cy="-3" rx="4.4" ry="3.3" '
                'transform="rotate(-20 14 -3)" fill="{0}"/><path d="M2.4-1V-20L18-23.500V-4h-2.400V-16.500L4.800-14.200V-1z" fill="{0}"/>'.format(fill), scale)


def mug(x, y, scale=1):
    """The sign of JAmiga: a cup of coffee with a chequered band."""
    band = ''.join(plain(-10 + i * 4, 1 + j * 4, 4, 4, '#d8281e' if (i + j) % 2 == 0 else '#ffffff') for i in range(5) for j in range(2))
    steam = ''.join(path('M%g-10q-3-3 0-6t0-6' % i, 'none', INK, 4.6) for i in (-4, 4)) + \
        ''.join(path('M%g-10q-3-3 0-6t0-6' % i, 'none', '#ffffff', 2) for i in (-4, 4))
    return move(x, y, steam + path('M10-3h4q5 0 5 5.500t-5 5.500h-5', 'none', INK, 6) + path('M10-3h4q5 0 5 5.500t-5 5.500h-5', 'none', '#e4e9f2', 2.8) +
                path('M-10-7h20v16q0 5-5 5h-10q-5 0-5-5z', 'url(#paper)') + band + path('M-10-7h20v16q0 5-5 5h-10q-5 0-5-5z') +
                '<ellipse cy="-7" rx="10" ry="2.6" fill="#6a3a18" stroke="%s" stroke-width="1.600"/>' % INK, scale)


def drawer(sign):
    """An open drawer, what is in it looks out."""
    return (path('M5 20l5-9h28l5 9z', '#33507e') + sign + path('M2 20h44v22q0 2-2 2H4q-2 0-2-2z', 'url(#drawer)') +
            path('M4 21.600h40', 'none', '#d4e4fa', 1.4) + rect(16, 29, 16, 6, 'url(#grey)', 3) + plain(19, 32.6, 10, 1.4, '#6a7690'))


def folder(x, y, fill, w=24, h=18):
    return path('M%g %gv%gq0-2 2-2h7l2 3h%gq2 0 2 2v%gz' % (x, y + h, 2 - h, w - 13, h - 3), fill)


def mandelbrot():
    n = 160
    im = Image.new('RGB', (n, n))
    colours = ['#0a1450', '#1b3f9c', '#2f86dc', '#86d6f4', '#fff6c0', '#ffc030', '#e8601c', '#8c1c3c', '#401050']
    rgb = [tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for c in colours]
    for py in range(n):
        for px in range(n):
            c = complex(-2.15 + px * 2.8 / n, -1.4 + py * 2.8 / n)
            z, k = 0, 0
            while abs(z) < 4 and k < 60:
                z, k = z * z + c, k + 1
            im.putpixel((px, py), (8, 6, 20) if k == 60 else rgb[min(len(rgb) - 1, max(0, k - 2) * 2 // 3)])
    out = io.BytesIO()
    im.save(out, 'PNG')
    return ('<image x="4" y="4" width="40" height="40" href="data:image/png;base64,%s"/>' % base64.b64encode(out.getvalue()).decode())


def chars(s, x, y, colour):
    """Small letters of 3 x 5 points, drawn as squares: text would be a blur."""
    shapes = {'4': '101101111001001', 'A': '010101111101101', 'F': '111100110100100', '0': '111101101101111',
              '1': '010110010010111', 'C': '111100100100111', '7': '111001010010010', 'E': '111100110100111', 'B': '110101110101110',
              'P': '110101110100100', 'U': '101101101101111'}
    out = ''
    for i, c in enumerate(s):
        if c != ' ':
            for k, on in enumerate(shapes[c]):
                if on == '1':
                    out += plain(x + i * 4 + k % 3, y + k // 3, 1, 1, colour)
    return out


def icons():
    d = {}
    # ---- Programs
    d['TicTacToe'] = (rect(3, 3, 42, 42, 'url(#paper)', 4) +
                      path('M17 7v34M31 7v34M7 17h34M7 31h34', 'none', '#4a5a7c', 2.2) +
                      ''.join(path('M%g %gl6 6m0-6l-6 6' % p, 'none', '#d42020', 3) for p in ((8, 8), (21, 21), (35, 35), (35, 8))) +
                      ''.join(circle(x, y, 3.6, 'none', '#1f5fc4', 2.6) for x, y in ((24, 11), (11, 38), (38, 24))))
    d['MineSweeper'] = (rect(3, 3, 42, 42, 'url(#grey)', 3) + path('M5 43V5h38', 'none', '#ffffff', 2) +
                        path('M21 12v30M6 27h30M10.400 16.400l21.200 21.200M31.600 16.400L10.400 37.600', 'none', INK, 3) +
                        circle(21, 27, 10, 'url(#ball)') + dot(17.4, 23.4, 2.6, '#ffffff') +
                        path('M35 7v16', 'none', INK, 2.4) + path('M35 7l-11 4.500 11 4.500z', 'url(#red)', INK, 1.4) + plain(31.5, 22, 7, 2.6, INK))
    d['Bedienelemente'] = window(
        rect(6, 17, 7, 7, '#fff', 1, INK, 1.4) + path('M7.500 20.500l2 2 4.500-6', 'none', '#2a8f2a', 2.4) + lines(17, 19.4, [12]) +
        circle(9.5, 32, 3.6, '#fff', INK, 1.4) + dot(9.5, 32, 1.9, '#1f5fc4') + lines(17, 31, [12]) +
        rect(34, 16, 7, 23, '#c4ccda', 1, INK, 1.2) + rect(33, 22, 9, 7, 'url(#orange)', 1, INK, 1.4))
    d['Zeichenbrett'] = (rect(3, 6, 36, 38, 'url(#paper)', 1) + path('M8 24l11-10 11 10', 'url(#red)') +
                         rect(11, 24, 16, 13, '#ffe9a0', 0, INK, 1.4) + plain(17, 29, 5, 8, '#8a5a30') + path('M6 38h29', 'none', '#2a8f2a', 2.4) +
                         pencil(25, 30, .92, 40))
    d['Bilder'] = (move(4, 11, rect(0, 0, 34, 27, '#fff', 1), 1, -9) + rect(9, 12, 36, 30, '#fff', 1) + landscape(12, 15, 30, 21) +
                   rect(12, 15, 30, 21, 'none', 0, INK, 1))
    d['Drucken'] = (path('M12 18V4h20l5 5v9z', 'url(#paper)') + lines(16, 8, [12, 16]) + rect(3, 17, 42, 18, 'url(#grey)', 3) +
                    plain(8, 22, 32, 3, '#4a566c') + dot(39.5, 29, 1.8, '#30b030') + dot(34.5, 29, 1.8, '#e8a020') +
                    path('M10 30h28v14H10z', 'url(#paper)') + landscape(14, 32.5, 20, 9))
    d['Adressen'] = (rect(8, 3, 35, 42, 'url(#red)', 3) + plain(39, 6, 2, 36, '#8a1414') + rect(13, 9, 23, 25, 'url(#paper)', 1.5, INK, 1.4) +
                     path('M16 32q0-8 8.500-8t8.500 8z', 'url(#blue)', INK, 1.3) + circle(24.5, 18, 4.6, '#f6c898', INK, 1.3) +
                     lines(17, 38, [15], colour='#ffe0d8') +
                     ''.join(edged('M5.500 %gh5' % y, '#e4e9f2', 1.6, 1) for y in (10, 19, 28, 37)))
    d['Browser'] = (circle(21, 23, 18.5, 'url(#sea)') +
                    '<g fill="none" stroke="#e4f4ff" stroke-width="1.500"><ellipse cx="21" cy="23" rx="8" ry="17.500"/><path d="M21 5.500v35M3.500 23h35M6 14h30M6 32h30"/></g>' +
                    path('M27 23l15 14-6.500.7 3.700 6.800-4 2-3.600-7-4.600 4.500z', '#ffffff'))
    d['Uhr'] = (circle(24, 24, 21, 'url(#blue)') + circle(24, 24, 16.4, 'url(#pearl)', INK, 1.4) +
                ''.join(move(24, 24, plain(-1, -15, 2, 3.6, INK), 1, a) for a in range(0, 360, 30)) +
                path('M24 24L17 17.500', 'none', INK, 3.4) + path('M24 24L33 15', 'none', INK, 2.4) + path('M22 20l4.500 14', 'none', '#d42020', 1.4) + dot(24, 24, 2.4, '#d42020'))
    d['Mandelbrot'] = rect(3, 3, 42, 42, '#000', 2, INK, 2) + mandelbrot() + rect(3.6, 3.6, 40.8, 40.8, 'none', 2, INK, 1.8)
    d['MandelbrotFPU'] = d['Mandelbrot'] + rect(17, 29, 27, 15, 'url(#yellow)', 2) + move(19.5, 31.5, chars('FPU', 0, 0, INK), 2)
    d['Klavier'] = (path('M3 12q0-4 4-4h34q4 0 4 4v28H3z', 'url(#wood)') + plain(7, 11, 34, 3, '#c81e1e') +
                    ''.join(rect(5 + i * 5.43, 16, 5.43, 25, 'url(#paper)', 0, INK, 1) for i in range(7)) +
                    ''.join(plain(8.9 + i * 5.43, 16, 3.4, 15, INK) for i in (0, 1, 3, 4, 5)))
    d['MidiSpieler'] = (sheet(5, 3, 32, 42, 9) + ''.join(plain(9, y, 24, 1.2, '#9aa8c0') for y in (17, 22, 27, 32)) +
                        note(13, 31, 1) + play(36, 36, 9))
    pins = ''.join(dot(21 + x, 23 + y, 2.3, INK) for x, y in ((-10, 0), (-7.4, 7), (0, 10), (7.4, 7), (10, 0)))
    d['MidiAufnahme'] = (circle(21, 23, 19, 'url(#dark)') + circle(21, 23, 14.6, 'url(#grey)', INK, 1.4) + plain(18, 8.6, 6, 4.4, INK) + pins + record(37, 36, 7.6))
    d['Tonaufnahme'] = (path('M9 20v3q0 11 11 11t11-11v-3', 'none', INK, 5.4) + path('M9 20v3q0 11 11 11t11-11v-3', 'none', '#c8d0de', 2.4) +
                        path('M20 35v7M12 43h16', 'none', INK, 5.4) + path('M20 35v7M12 43h16', 'none', '#c8d0de', 2.4) +
                        rect(13, 3, 14, 27, 'url(#grey)', 7) + path('M14 10h12M14 14h12M14 18h12', 'none', '#6a7690', 1.4) + plain(13.8, 21, 12.4, 2.6, '#d42020') + record(37, 36, 7.6))
    snake = 'M8 39h22q8 0 8-7t-8-7H16q-7 0-7-6.500t7-6.500h10'
    d['Schlange'] = (path(snake, 'none', INK, 11) + path(snake, 'none', '#3fae34', 7.6) + path(snake, 'none', '#b8ee7c', 2) +
                     '<ellipse cx="28" cy="12" rx="7.500" ry="6.500" fill="url(#green)" stroke="%s" stroke-width="1.600"/>' % INK +
                     dot(30, 9.6, 2.2, '#fff') + dot(30.7, 9.6, 1.1, INK) + path('M35 13.500l4 1m-4-1l3.600-1.600', 'none', '#d42020', 1.4) +
                     circle(42, 21, 4.4, 'url(#red)', INK, 1.4) + path('M42 16.500q0-3 2.500-3.500', 'none', '#2a7a20', 1.8))
    d['Plauderei'] = (path('M6 4h24q4 0 4 4v11q0 4-4 4H16l-8 7 1-7H6q-4 0-4-4V8q0-4 4-4z', 'url(#yellow)') + lines(8, 9, [20, 14], 5, '#8a5a10', 2.2) +
                      path('M20 20h22q4 0 4 4v11q0 4-4 4h-2l1 7-9-7H20q-4 0-4-4V24q0-4 4-4z', 'url(#blue)') + ''.join(dot(x, 29.5, 2.4, '#fff') for x in (23, 31, 39)))
    small = lambda x, y, f, back: window('', x, y, 27, 25, f, back)
    d['Ziehen'] = (small(2, 3, 'url(#blue)', 'url(#paper)') + lines(6, 15, [15, 9], 5) + small(19, 20, 'url(#orange)', 'url(#paper)') + lines(23, 40, [12]) +
                   rect(20, 12, 17, 9, 'url(#yellow)', 1.5) + plain(23, 15.4, 11, 2.2, '#8a5a10') +
                   path('M31 19v15l3.600-3.400 2.700 6 3.200-1.500-2.700-5.700h5z', '#fff', INK, 1.6))
    ball = lambda x, y, r, f: circle(x, y, r, f) + '<ellipse cx="%g" cy="%g" rx="%g" ry="%g" fill="#ffffffd0"/>' % (x - r * .35, y - r * .4, r * .3, r * .22)
    d['Baelle'] = window(path('M6 24q5-9 11 14q6-24 17-13', 'none', '#9aa4b8', 1.8) + ball(36, 29, 7.5, 'url(#red)') + ball(17, 33, 6.5, 'url(#blue)') +
                         ball(10, 20, 4.6, 'url(#green)') + ball(25, 19, 4.2, 'url(#yellow)'))
    d['Geisterhand'] = (path('M4 41V20q0-16 15-16t15 16v21l-5-4-5 4-5-4-5 4-5-4z', 'url(#pearl)') + dot(14, 18, 2.6, INK) + dot(24, 18, 2.6, INK) +
                        '<ellipse cx="19" cy="25.500" rx="2.600" ry="3.200" fill="%s"/>' % INK + path('M29 22v19l4.400-4.200 3.200 7.400 4-1.800-3.200-7h6z', 'url(#red)', INK, 1.6))
    # ---- Apps
    d['JIU'] = (rect(3, 8, 36, 30, 'url(#wood)', 1) + landscape(7, 12, 28, 22) + rect(7, 12, 28, 22, 'none', 0, INK, 1) +
                path('M44 11L30 30', 'none', INK, 6) + path('M44 11L30 30', 'none', '#e8c060', 3) +
                path('M31.500 27l4 3q0 9-13 13 6-6 4.500-12z', 'url(#red)'))
    pegs = [(c, r) for r in range(5) for c in range(5) if 1 <= c <= 3 or 1 <= r <= 3]
    d['HSolitaire'] = (path('M16 3h16v10h12v22H32v10H16V35H4V13h12z', 'url(#wood)') +
                       ''.join((circle(24 + (c - 2) * 7.8, 24 + (r - 2) * 7.8, 2.9, 'url(#red)' if (c + r) % 2 else 'url(#blue)', INK, 1.1) if (c, r) != (2, 2) else
                                dot(24, 24, 2.9, '#4a2a10')) for c, r in pegs))
    d['Jeppers'] = (rect(3, 5, 42, 38, '#fff', 2) + plain(4, 6, 40, 7, '#3fa23c') + plain(4, 13, 8, 29, '#c6e6b4') +
                    path('M4 13h40M4 20.500h40M4 28h40M4 35.500h40M12 6v36M22.700 6v36M33.400 6v36', 'none', '#5a7a68', 1.1) +
                    rect(22.7, 20.5, 10.7, 7.5, '#fff2a0', 0, '#1f5fc4', 2.2) + lines(14.5, 16, [6]) + lines(25, 23.4, [6], colour=INK) + lines(36, 31, [6]) + lines(14.5, 38, [6]) + lines(25, 16, [6]))
    handles = ''.join(rect(x - 2, y - 2, 4, 4, '#fff', 0, INK, 1.2) for x in (18, 31, 44) for y in (18, 31, 44) if (x, y) != (31, 31))
    d['JHotDraw'] = (rect(3, 3, 24, 24, 'url(#yellow)', 1) + path('M5 43l10-19 10 19z', 'url(#green)') + circle(31, 31, 12.4, 'url(#red)') + rect(18, 18, 26, 26, 'none', 0, INK, 1) + handles)
    d['HexEdit'] = (rect(2, 4, 44, 40, 'url(#grey)', 3) + rect(6, 8, 36, 32, 'url(#screen)', 1.5, INK, 1.4) +
                    move(10.3, 11, chars('4A 0F', 0, 0, '#6cf08c') + chars('C0', 0, 7.2, '#6cf08c') + plain(11, 6.2, 9, 7, '#ffd040') + chars('E1', 12, 7.2, INK) + chars('7B 4C', 0, 14.4, '#6cf08c'), 1.36))
    d['FindDup'] = (sheet(3, 3, 22, 29, 7) + lines(7, 13, [13, 10, 13]) + sheet(15, 11, 22, 29, 7) + lines(19, 21, [13, 10, 13]) + lens(33, 32, 7.5))
    d['Checksum'] = (sheet(5, 3, 31, 42, 9) + path('M26 15H13l7 8-7 8h13', 'none', '#1f5fc4', 3.4) +
                     path('M23 35l7 7 14-17', 'none', INK, 8.4) + path('M23 35l7 7 14-17', 'none', '#46bc3c', 5))
    d['Compare'] = (folder(2, 4, 'url(#yellow)', 26, 20) + folder(20, 24, 'url(#blue)', 26, 20) +
                    path('M33 5h7q3 0 3 3v5h4l-6.500 7-6.500-7h4V9.500h-5z', 'url(#green)', INK, 1.4) + path('M15 43H8q-3 0-3-3v-5H1l6.500-7 6.500 7h-4v3.500h5z', 'url(#green)', INK, 1.4))
    can = lambda y, f: path('M5 %gv9q0 5 16 5t16-5v-9q0 5-16 5T5 %gz' % (y, y), f)
    d['HSQLDB'] = (can(29, 'url(#blue)') + can(19, 'url(#blue)') + can(9, 'url(#blue)') +
                   '<ellipse cx="21" cy="9" rx="16" ry="5" fill="#cfe6ff" stroke="%s" stroke-width="1.600"/>' % INK +
                   path('M37 14l-13 17h8l-5 14 17-19h-8l6-12z', 'url(#yellow)'))
    # The brass lantern, the hat of the wizard, the key; the numeral below on the right
    roman = lambda s: rect(46 - 6 - 5 * len(s), 31, 5 + 5 * len(s), 14, 'url(#paper)', 2) + ''.join(plain(46 - 3.6 - 5 * i - 1.6, 34, 2.6, 8, '#a01818') for i in range(len(s)))
    d['Zork1'] = (path('M12 13q0-10 9-10t9 10', 'none', INK, 4.6) + path('M12 13q0-10 9-10t9 10', 'none', '#eab040', 1.8) + path('M11 17l4-6h12l4 6z', 'url(#yellow)') +
                  rect(12, 17, 18, 18, '#fff6b0', 1) + path('M21 20q6 6 3.500 10.500-3.500 3.500-7 0Q15 26 21 20z', 'url(#orange)', '#b04010', 1) + path('M16.500 17v18M25.500 17v18', 'none', '#a86c14', 1.6) +
                  path('M8 43l3-8h20l3 8z', 'url(#yellow)') + roman('I'))
    d['Zork2'] = (path('M7 36Q18 24 20 4q3-2 5 1 1 18 14 31z', 'url(#violet)') + '<ellipse cx="22" cy="37" rx="20" ry="5.500" fill="url(#violet)" stroke="%s" stroke-width="1.600"/>' % INK +
                  path('M11.500 32q11 4.500 22.500 0', 'none', '#ffd84a', 3) + ''.join(path('M%g %gl1.200 2.800 3 .2-2.300 2 .8 3-2.700-1.700-2.700 1.700.8-3-2.300-2 3-.2z' % p, '#ffe04a', '#a86c14', .5) for p in ((22, 9), (19, 20), (28, 21))) + roman('II'))
    d['Zork3'] = (path('M12 45V20Q12 3 24 3t12 17v25z', '#4a5468') + path('M16 45V21q0-13 8-13t8 13v24z', '#0c1018') + path('M12 26h4M32 26h4M12 36h4M14 13l4 2.500M34 13l-4 2.500', 'none', INK, 1.4) +
                  move(22.5, 17, circle(0, 0, 4.2, 'none', '#ffd040', 2.8) + path('M0 4.500v16M0 15h4.500M0 20h4.500', 'none', '#ffd040', 2.8)) + roman('III'))
    d['ZPlet'] = (path('M9 5h32q-4 3-4 8v27q0 4-4 4H7q5-1 5-6V13q0-5-3-8z', '#f4e2b4') + path('M7 44q5-1 5-6v-2h21v4q0 4 4 4z', '#d8bc80') + path('M41 5q5 1 5 8h-9q0-7 4-8z', '#d8bc80') +
                  path('M16 13l5 4-5 4', 'none', '#7a3a10', 2.6) + plain(24, 19.4, 8, 2.4, '#7a3a10') + lines(16, 25.5, [16, 12], 4.4, '#a8804a'))
    board = path('M14 4v40M24 4v40M34 4v40M4 14h40M4 24h40M4 34h40', 'none', '#145c22', 1.4)
    stones = {(1, 1): 0, (2, 2): 0, (1, 2): 1, (2, 1): 1, (3, 0): 1, (0, 2): 1, (2, 3): 0, (3, 1): 0}
    d['Reversi'] = (rect(3, 3, 42, 42, '#35a048', 3, INK, 2) + board + ''.join(circle(9 + x * 10, 9 + y * 10, 3.8, 'url(#pearl)' if s else 'url(#ball)', INK, 1) for (x, y), s in stones.items()))
    d['Telnet'] = (path('M15 36h18l3 8H12z', 'url(#grey)') + rect(3, 4, 42, 32, 'url(#grey)', 4) + rect(8, 9, 32, 22, 'url(#screen)', 2, INK, 1.4) + path('M12 14l6 5-6 5', 'none', '#6cf08c', 3) + plain(21, 23.4, 10, 3, '#6cf08c'))
    code = plain(10, 12, 9, 2.2, '#1f5fc4') + plain(20.5, 12, 11, 2.2, '#5a6880') + plain(13, 17, 13, 2.2, '#2a8f2a') + plain(13, 22, 8, 2.2, '#c84a10') + plain(22.5, 22, 7, 2.2, '#5a6880') + plain(13, 27, 11, 2.2, '#8a3ac0') + plain(10, 32, 5, 2.2, '#1f5fc4')
    d['jEdit'] = (sheet(5, 3, 33, 42, 8) + code + pencil(24, 41, .9, 38, 'url(#blue)'))
    d['Pooka'] = (path('M4 20L24 5l20 15v24H4z', 'url(#orange)') + rect(10, 9, 28, 26, 'url(#paper)', 1.5) + lines(14, 14, [20, 20, 13], 5, '#5a6880', 2) + path('M4 20l20 15 20-15v24H4z', 'url(#yellow)') + path('M4 44l15-13M44 44L29 31', 'none', INK, 1.6))
    d['Jext'] = (sheet(6, 3, 36, 42, 10, '#fff8dc') + path('M21 14q-5 0-5 5v3q0 4-4 4 4 0 4 4v3q0 5 5 5', 'none', '#c84a10', 3.2) + path('M27 14q5 0 5 5v3q0 4 4 4-4 0-4 4v3q0 5-5 5', 'none', '#1f5fc4', 3.2) + dot(24, 26, 2, INK))
    node = lambda x, y, w, f: rect(x, y, w, 8, f, 4, INK, 1.4)
    links = 'M20 24Q14 10 13 9M20 24Q14 38 12 39M28 24Q34 12 37 9M28 24h10M28 24Q34 36 36 39'
    d['FreeMind'] = (path(links, 'none', INK, 5) + path(links, 'none', '#f0f4fa', 2) + node(2, 4, 15, 'url(#yellow)') + node(2, 36, 15, 'url(#green)') + node(31, 3, 15, 'url(#red)') + node(35, 20, 11.5, 'url(#violet)') + node(30, 37, 15, 'url(#orange)') +
                     '<ellipse cx="22" cy="24" rx="11" ry="7.500" fill="url(#blue)" stroke="%s" stroke-width="1.600"/>' % INK + lines(16.5, 21.4, [11, 7], 4, '#fff'))
    d['GanttProject'] = (rect(3, 5, 42, 39, 'url(#paper)', 2) + path('M3 14V7q0-2 2-2h38q2 0 2 2v7z', 'url(#navy)') + path('M13.500 15v28M24 15v28M34.500 15v28', 'none', '#b4c0d4', 1.2) +
                         rect(6, 17.5, 15, 5.4, 'url(#green)', 1, INK, 1.2) + rect(15, 25.5, 17, 5.4, 'url(#orange)', 1, INK, 1.2) + rect(28, 33.5, 14, 5.4, 'url(#red)', 1, INK, 1.2) +
                         path('M21 20.200h5.500v4M32 28.200h4v4', 'none', INK, 1.4) + ''.join(plain(x, 8.4, 5, 2, '#dfe9ff') for x in (6.5, 16.5, 27, 37)))
    d['ImageJ'] = (path('M27 15q13 3 12 15-1 6-6 9', 'none', INK, 7.6) + path('M27 15q13 3 12 15-1 6-6 9', 'none', '#d4dbe8', 4.4) + rect(7, 38, 34, 6.4, 'url(#dark)', 3) + rect(8, 31, 20, 4, 'url(#grey)', 1, INK, 1.4) +
                   move(20, 17, rect(-5, -12, 10, 18, 'url(#blue)', 1.5) + rect(-3.6, -16, 7.2, 5, 'url(#dark)', 1, INK, 1.4) + rect(-3, 6, 6, 5, 'url(#grey)', 1, INK, 1.4), 1, 14) + dot(18, 31, 1.6, '#e03030'))
    gear = ''.join(move(35, 34, plain(-2.6, -11.6, 5.2, 6, INK), 1, a) for a in range(0, 360, 45)) + ''.join(move(35, 34, plain(-1.4, -10.4, 2.8, 5, '#ffc84a'), 1, a) for a in range(0, 360, 45)) + circle(35, 34, 7.4, 'url(#yellow)', INK, 1.4) + circle(35, 34, 2.8, '#fff', INK, 1.4)
    d['NetBeans'] = window(plain(3, 13, 11, 29, '#d2dff4') + path('M14.500 13v29', 'none', INK, 1.2) + ''.join(plain(5.5 + (i % 2) * 2, 16.5 + i * 4.6, 5, 2, c) for i, c in enumerate(('#e08a20', '#1f5fc4', '#1f5fc4', '#e08a20', '#1f5fc4'))) +
                           move(8, 4.6, code, .85) + gear, 2, 4, 42, 39, 'url(#violet)')
    # The one for Java 17: two versions can lie side by side
    d['NetBeans29'] = d['NetBeans'] + label(0, 27, '29', 2)
    d['NetBeans'] += label(0, 33, '3.5.1')
    # ---- Drawers, the CD and what is on it
    d['JAmiga'] = drawer(mug(23, 15.5, .72))
    d['Programs'] = drawer(move(10, 3, rect(0, 0, 14, 20, 'url(#red)', 1) + plain(3, 4, 8, 2, '#ffe0d8')) + move(21, 1, rect(0, 0, 16, 22, 'url(#paper)', 1) + note(3.4, 14, .5)))
    d['Apps'] = drawer(circle(24, 14, 11.5, 'url(#sea)') + '<g fill="none" stroke="#e4f4ff" stroke-width="1.300"><ellipse cx="24" cy="14" rx="5" ry="11"/><path d="M13 14h22M15 8h18"/></g>')
    disc = (circle(24, 24, 21.4, 'url(#grey)') + '<path d="M24 24L10 8.500A21 21 0 0 1 22 3z" fill="#ffd8a0"/><path d="M24 24L22 3a21 21 0 0 1 11 2z" fill="#d8ffc8"/><path d="M24 24l14 15.500A21 21 0 0 1 26 45z" fill="#a8d4ff"/><path d="M24 24l2 21a21 21 0 0 1-11-2z" fill="#e4c4ff"/>')
    d['Disk'] = disc + circle(24, 24, 21.4, 'none') + mug(21.5, 29, .86)
    d['Start'] = disc + circle(24, 24, 21.4, 'none') + circle(24, 24, 6.4, 'url(#paper)', INK, 1.4) + path('M21 20h12v11h8L27 46 13 31h8z', 'url(#green)')
    # For LIESMICH and README
    d['Text'] = sheet(8, 3, 32, 42, 9) + rect(13, 9, 11, 11, 'url(#blue)', 1, INK, 1.4) + plain(17.4, 10.8, 2.4, 2.2, '#fff') + plain(17.4, 14, 2.4, 4.6, '#fff') + lines(13, 24, [22, 22, 17, 22], 4.6)
    return d


# Digits of 5 x 7 points, sharp at the size of the icons
DIGITS = {'1': (3, '010 110 010 010 010 010 111'), '2': (5, '01110 10001 00001 00110 01000 10000 11111'),
          '3': (5, '11110 00001 00001 01110 00001 00001 11110'), '5': (5, '11111 10000 11110 00001 00001 10001 01110'),
          '9': (5, '01110 10001 10001 01111 00001 00010 01100'), '.': (1, '0 0 0 0 0 0 1')}


def label(x, y, text, size=1):
    """A version number on a small sign, x and y at the left and top."""
    out, at = '', x + 3
    for c in text:
        width, rows = DIGITS[c]
        for j, row in enumerate(rows.split()):
            out += ''.join(plain(at + i * size, y + 3 + j * size, size, size, INK) for i, on in enumerate(row) if on == '1')
        at += (width + 1) * size
    return rect(x + .5, y + .5, at - size - x + 2, 7 * size + 5, '#fff6b8', 1.5, INK, 1) + out


def svg(body):
    # Two units of room around for the glow
    return '<svg xmlns="http://www.w3.org/2000/svg" width="54" height="54" viewBox="-3 -3 54 54">%s%s</svg>' % (DEFS, body)
