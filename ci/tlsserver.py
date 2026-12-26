#!/usr/bin/env python3
"""Web servers with TLS, good and bad ones, to test java-ssl/ and
de.jamiga.ssl (ci/tls-test.sh, ci/SslTest.java).

Makes an authority (root.pem) and the certificates in the directory, starts
a server for each entry of SERVERS on the ports from BASE on, and then two
without TLS: BASE + 40 (http) and BASE + 41 (a proxy that knows CONNECT).

Usage: ci/tlsserver.py <directory> [<base port>]
Creates <directory>/ready when all is up.
"""
import datetime
import os
import socket
import ssl
import subprocess
import sys
import threading

DIR = sys.argv[1]
BASE = int(sys.argv[2]) if len(sys.argv) > 2 else 4430
NAMES = 'DNS:localhost,DNS:*.test.example,IP:127.0.0.1'

# name of the certificate, ciphers
SERVERS = [
    ('rsa', 'ECDHE-RSA-CHACHA20-POLY1305'),
    ('ec', 'ECDHE-ECDSA-AES128-GCM-SHA256'),
    ('ec384', 'ECDHE-ECDSA-AES256-GCM-SHA384'),
    ('rsa', 'ECDHE-RSA-AES128-SHA256'),
    ('ec', 'ECDHE-ECDSA-AES256-SHA384'),
    ('rsa', 'AES128-GCM-SHA256'),
    ('rsa', 'AES256-SHA256'),
    ('rsa4096', 'ECDHE-RSA-AES256-GCM-SHA384'),
    ('ec', 'ECDHE-ECDSA-CHACHA20-POLY1305'),
    ('direct', 'DEFAULT'),              # 9: signed by the root itself
    ('unknown', 'DEFAULT'),             # 10: another authority
    ('expired', 'DEFAULT'),
    ('future', 'DEFAULT'),
    ('name', 'DEFAULT'),                # 13: for another server
    ('noca', 'DEFAULT'),                # 14: signed by one that is no authority
    ('forged', 'DEFAULT'),              # 15: one bit of the signature is wrong
    ('self', 'DEFAULT'),
    ('weak', 'DEFAULT:@SECLEVEL=0'),    # 17: RSA with 1024 bits
    ('usage', 'DEFAULT'),               # 18: not for servers
    ('commonname', 'DEFAULT'),          # 19: the name only in the old place
    ('tls13', 'DEFAULT'),               # 20: only TLS 1.3
    ('nothing', None),                  # 21: ends each connection at once
    ('http', None),                     # 22: no TLS at all
]


def run(*args, **kw):
    subprocess.run(args, check=True, cwd=DIR, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **kw)


def key(name, kind):
    if kind.startswith('P-'):
        run('openssl', 'genpkey', '-algorithm', 'EC', '-pkeyopt', 'ec_paramgen_curve:' + kind, '-out', name + '.key')
    else:
        run('openssl', 'genpkey', '-algorithm', 'RSA', '-pkeyopt', 'rsa_keygen_bits:' + kind, '-out', name + '.key')


def cert(name, kind, by, ext, subject=None, days=(-10, 400), digest='sha256', serial=[1]):
    """Makes name.pem, signed by "by" (None: by itself)"""
    key(name, kind)
    with open(os.path.join(DIR, name + '.ext'), 'w') as f:
        f.write(ext)
    run('openssl', 'req', '-new', '-key', name + '.key', '-subj', subject or '/O=JAmiga/CN=' + name, '-out', name + '.csr')
    with open(os.path.join(DIR, 'index.txt'), 'w'), open(os.path.join(DIR, 'ca.cnf'), 'w') as f:
        f.write('[ca]\ndefault_ca=d\n[d]\ndatabase=index.txt\nnew_certs_dir=.\npolicy=p\nunique_subject=no\nrand_serial=yes\n'
                '[p]\norganizationName=optional\ncommonName=supplied\n')
    now = datetime.datetime.now(datetime.timezone.utc)
    start, end = [(now + datetime.timedelta(days=d)).strftime('%Y%m%d%H%M%SZ') for d in days]
    signer = ['-selfsign', '-keyfile', name + '.key'] if by is None else ['-cert', by + '.pem', '-keyfile', by + '.key']
    run('openssl', 'ca', '-batch', '-notext', '-config', 'ca.cnf', '-md', digest, '-startdate', start, '-enddate', end,
        '-in', name + '.csr', '-extfile', name + '.ext', '-out', name + '.pem', *signer)


CA = 'basicConstraints=critical,CA:TRUE\nkeyUsage=critical,keyCertSign,cRLSign\n'
SERVER = 'basicConstraints=CA:FALSE\nsubjectAltName=%s\nextendedKeyUsage=serverAuth\n' % NAMES


def make():
    os.makedirs(DIR, exist_ok=True)
    cert('root', '2048', None, CA)
    cert('root2', 'P-256', None, CA)
    cert('caR', '2048', 'root', CA)
    cert('caE', 'P-384', 'root', CA, digest='sha384')
    cert('rsa', '2048', 'caR', SERVER)
    cert('rsa4096', '4096', 'caR', SERVER, digest='sha512')
    cert('ec', 'P-256', 'caE', SERVER, digest='sha384')
    cert('ec384', 'P-384', 'caE', SERVER)
    cert('direct', 'P-256', 'root', SERVER)
    cert('unknown', 'P-256', 'root2', SERVER)
    cert('expired', 'P-256', 'root', SERVER, days=(-30, -2))
    cert('future', 'P-256', 'root', SERVER, days=(2, 30))
    cert('name', 'P-256', 'root', SERVER.replace(NAMES, 'DNS:other.example'))
    cert('noca', 'P-256', 'ec', SERVER)
    cert('forged', 'P-256', 'caR', SERVER)
    cert('self', 'P-256', None, SERVER)
    cert('weak', '1024', 'root', SERVER)
    cert('usage', 'P-256', 'root', SERVER.replace('serverAuth', 'clientAuth'))
    cert('commonname', 'P-256', 'root', SERVER.replace('subjectAltName=%s\n' % NAMES, ''), subject='/CN=localhost')
    cert('tls13', 'P-256', 'root', SERVER)
    run('openssl', 'x509', '-in', 'forged.pem', '-outform', 'DER', '-out', 'forged.der')
    path = os.path.join(DIR, 'forged.der')
    der = bytearray(open(path, 'rb').read())
    der[-3] ^= 1
    open(path, 'wb').write(der)
    run('openssl', 'x509', '-inform', 'DER', '-in', 'forged.der', '-out', 'forged.pem')
    chains = {'rsa': ['caR'], 'rsa4096': ['caR'], 'ec': ['caE'], 'ec384': ['caE'], 'noca': ['ec', 'caE'], 'forged': ['caR']}
    for name in {s[0] for s in SERVERS} - {'nothing', 'http'}:
        with open(os.path.join(DIR, name + '.chain'), 'w') as f:
            for c in [name] + chains.get(name, []):
                f.write(open(os.path.join(DIR, c + '.pem')).read())


def pattern(n):
    return bytes((i * 7 + (i >> 8)) & 0xff for i in range(n))


class Server(threading.Thread):
    connections = 0

    def __init__(self, number, name, ciphers):
        super().__init__(daemon=True)
        self.number, self.name_ = number, name
        self.context = None
        if ciphers:
            c = self.context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            c.set_ciphers(ciphers)
            if name == 'tls13':
                c.minimum_version = ssl.TLSVersion.TLSv1_3
            else:
                c.maximum_version = ssl.TLSVersion.TLSv1_2
            c.load_cert_chain(os.path.join(DIR, name + '.chain'), os.path.join(DIR, name + '.key'))
        self.socket = socket.create_server(('127.0.0.1', BASE + number), backlog=20)

    def run(self):
        while True:
            s = self.socket.accept()[0]
            threading.Thread(target=self.serve, args=(s,), daemon=True).start()

    def serve(self, s):
        s.settimeout(100)
        try:
            if self.name_ == 'nothing':
                return
            if self.name_ == 'proxy':
                self.proxy(s)
                return
            Server.connections += 1
            number, resumed, raw = Server.connections, False, s
            if self.context:
                s = self.context.wrap_socket(s, server_side=True)
                resumed = s.session_reused
            if self.name_ == 'http':
                s.recv(1000)
                s.sendall(b'HTTP/1.1 400 Bad Request\r\n\r\n')
                return
            f = s.makefile('rb')
            while self.request(s, f, number, resumed):
                pass
            if self.path != '/cut' and self.context:
                s.unwrap()
            raw.close()
        except (OSError, ValueError) as e:
            if os.environ.get('VERBOSE'):
                print(self.name_, repr(e), flush=True)
        finally:
            s.close()

    path = None

    def request(self, s, f, number, resumed):
        first = f.readline().decode('latin-1').split()
        if len(first) < 3:
            return False
        method, self.path = first[:2]
        headers = {}
        while True:
            line = f.readline().decode('latin-1').strip()
            if not line:
                break
            k, v = line.split(':', 1)
            headers[k.lower()] = v.strip()
        body = f.read(int(headers.get('content-length', 0)))
        path, _, query = self.path.partition('?')
        extra = ''
        code = '200 OK'
        data = b'hello ' + (s.version() if self.context else 'plain').encode()
        keep = headers.get('connection', '') == 'keep-alive'
        if path == '/connection':
            data = ('%d %s' % (number, 'resumed' if resumed else 'new')).encode()
        elif path == '/data':
            data = pattern(int(query))
            extra = 'Transfer-Encoding: chunked\r\n'
        elif path == '/echo':
            ok = body == pattern(len(body))
            data = ('%s %d bytes %s' % (method, len(body), 'ok' if ok else 'WRONG')).encode()
        elif path == '/redirect':
            code, extra = '302 Found', 'Location: /hello?%s\r\n' % query
        elif path == '/up':
            code, extra = '301 Moved Permanently', 'Location: https://localhost:%d/connection\r\n' % (BASE + 1)
        elif path == '/down':
            code, extra = '302 Found', 'Location: http://localhost:%d/hello\r\n' % (BASE + 40)
        elif path == '/missing':
            code = '404 Not Found'
        elif path == '/cut':
            s.sendall(b'HTTP/1.1 200 OK\r\n\r\n' + pattern(5000))
            return False
        head = 'HTTP/1.1 %s\r\nContent-Type: text/plain\r\n%s' % (code, extra)
        if 'chunked' in extra:
            out = b''.join(b'%x\r\n%s\r\n' % (len(c), c) for c in
                           (data[i:i + 5000] for i in range(0, len(data), 5000))) + b'0\r\n\r\n'
        else:
            head += 'Content-Length: %d\r\n' % len(data)
            out = b'' if method == 'HEAD' else data
        if not keep:
            head += 'Connection: close\r\n'
        s.sendall(head.encode() + b'\r\n' + out)
        # "/stale": ends the connection without a word
        return keep and path != '/stale'

    def proxy(self, s):
        f = s.makefile('rb', buffering=0)
        first = f.readline().decode('latin-1').split()
        while f.readline().strip():
            pass
        host, port = first[1].rsplit(':', 1)
        if first[0] != 'CONNECT' or host != 'localhost':
            s.sendall(b'HTTP/1.1 403 Forbidden\r\n\r\n')
            return
        to = socket.create_connection(('127.0.0.1', int(port)))
        s.sendall(b'HTTP/1.1 200 Connection established\r\nVia: test\r\n\r\n')

        def copy(a, b):
            try:
                while True:
                    d = a.recv(8192)
                    if not d:
                        break
                    b.sendall(d)
                b.shutdown(socket.SHUT_WR)
            except OSError:
                pass
        t = threading.Thread(target=copy, args=(to, s), daemon=True)
        t.start()
        copy(s, to)
        t.join()


make()
servers = [Server(i, *s) for i, s in enumerate(SERVERS)]
servers += [Server(40, 'plain', None), Server(41, 'proxy', None)]
for x in servers:
    x.start()
open(os.path.join(DIR, 'ready'), 'w').close()
threading.Event().wait()
