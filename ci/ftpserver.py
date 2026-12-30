#!/usr/bin/env python3
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
"""A small FTP server for ci/UrlTest.java, and one that takes mails.

Usage: ci/ftpserver.py <port> [<port for mails>]
Users: anonymous, and "peter" with the password "a:b@c". The files are in
memory; the mails come back as file "mail" of the FTP server.
"""
import os
import socketserver
import sys
import threading
import socket

BIG = bytes((i * 7 + i // 251) & 255 for i in range(70000))
FILES = {'/pub/readme.txt': b'Hello\r\nAmiga\r\n', '/pub/big.bin': BIG, '/pub/with space#1.txt': b'space',
         '/home/peter/own.txt': b'own file'}
DIRS = {'/', '/pub', '/pub/empty', '/home', '/home/peter'}


class Ftp(socketserver.StreamRequestHandler):
    def say(self, s):
        self.wfile.write(s.encode('latin-1') + b'\r\n')

    def path(self, name):
        p = name if name.startswith('/') else self.cwd.rstrip('/') + '/' + name
        return p.rstrip('/') or '/'

    def handle(self):
        self.cwd, user, ok, data = '/', None, False, None
        self.say('220-Welcome\r\n 220 to the\r\n220 test server')
        for line in self.rfile:
            cmd, _, arg = line.decode('latin-1').rstrip('\r\n').partition(' ')
            if cmd == 'USER':
                user = arg
                self.say('331 Password, please')
            elif cmd == 'PASS':
                ok = user == 'anonymous' or (user, arg) == ('peter', 'a:b@c')
                self.cwd = '/home/peter' if user == 'peter' else '/'
                self.say('230 Hello' if ok else '530 Login incorrect.')
            elif cmd == 'QUIT':
                self.say('221 Bye')
                return
            elif not ok:
                self.say('530 Please login')
            elif cmd == 'CWD':
                if self.path(arg) in DIRS:
                    self.cwd = self.path(arg)
                    self.say('250 OK')
                else:
                    self.say('550 No such directory')
            elif cmd == 'TYPE':
                self.say('200 Type ' + arg)
            elif cmd == 'SIZE':
                f = FILES.get(self.path(arg))
                self.say('550 No such file' if f is None else '213 %d' % len(f))
            elif cmd == 'PASV':
                data = socket.create_server((self.connection.getsockname()[0], 0))
                port = data.getsockname()[1]
                # (ROUTER: a wrong address, as behind some routers; a JDK refuses it)
                host = '10,1,2,3' if os.environ.get('ROUTER') else self.connection.getsockname()[0].replace('.', ',')
                self.say('227 Entering Passive Mode (%s,%d,%d).' % (host, port >> 8, port & 255))
            elif cmd in ('RETR', 'LIST', 'NLST', 'STOR'):
                p = self.path(arg)
                if cmd == 'RETR' and p not in FILES:
                    self.say('550 %s: No such file' % arg)
                    continue
                if cmd == 'STOR' and not p.startswith('/home/peter/'):
                    self.say('553 Not allowed')
                    continue
                self.say('150 Here it comes')
                c, _ = data.accept()
                data.close()
                if cmd == 'STOR':
                    b = b''
                    while True:
                        part = c.recv(4096)
                        if not part:
                            break
                        b += part
                    if len(b) > 100000:
                        c.close()
                        self.say('552 Disk full')
                        continue
                    FILES[p] = b
                elif cmd == 'RETR':
                    try:
                        c.sendall(FILES[p])
                    except OSError:
                        pass
                else:
                    top = self.cwd.rstrip('/') + '/'
                    names = [n for n in sorted(DIRS | set(FILES)) if n != '/' and n.startswith(top) and '/' not in n[len(top):]]
                    for n in names:
                        s = n[len(top):]
                        if cmd == 'LIST':
                            s = '%srw-r--r-- 1 peter users %8d Jan  1  2020 %s' % ('d' if n in DIRS else '-', len(FILES.get(n, b'')), s)
                        c.sendall(s.encode('latin-1') + b'\r\n')
                c.close()
                self.say('226 Done')
            else:
                self.say('502 Unknown: ' + cmd)


class Smtp(Ftp):
    def handle(self):
        self.say('220 mail')
        text = b''
        for line in self.rfile:
            cmd = line[:4].upper()
            if cmd in (b'MAIL', b'RCPT'):
                text += line.upper().replace(b': ', b':')
            if cmd == b'RCPT' and b'nobody' in line:
                self.say('550 Unknown user')
            elif cmd == b'DATA':
                self.say('354 Go on')
                for line in self.rfile:
                    if line == b'.\r\n':
                        break
                    text += line
                FILES['/pub/mail'] = text
                self.say('250 Taken')
            elif cmd == b'QUIT':
                self.say('221 Bye')
                return
            else:
                self.say('250 OK')


socketserver.ThreadingTCPServer.allow_reuse_address = True
if len(sys.argv) > 2:
    threading.Thread(target=socketserver.ThreadingTCPServer(('', int(sys.argv[2])), Smtp).serve_forever, daemon=True).start()
socketserver.ThreadingTCPServer(('', int(sys.argv[1])), Ftp).serve_forever()
