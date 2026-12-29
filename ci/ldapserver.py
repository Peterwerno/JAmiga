#!/usr/bin/env python3
"""Two LDAP servers (OpenLDAP) with some entries, for ci/LdapTest.java.

The first has dc=jamiga,dc=test on <port> and with TLS on <port + 1>; the
second has dc=elsewhere on <port + 2>, and the first refers to it. The user is
cn=admin,dc=jamiga,dc=test (or dc=elsewhere) with the password "geheim".

Usage: ci/ldapserver.py <directory> [<port>]
Needs slapd and openssl. Creates root.pem, and <directory>/ready when all is
up; runs until it is stopped.
"""
import os
import shutil
import signal
import subprocess
import sys
import time

DIR = os.path.abspath(sys.argv[1])
PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 3890

PEOPLE = ''.join('''dn: cn=Person %03d,ou=many,dc=jamiga,dc=test
objectClass: person
cn: Person %03d
sn: P%d

''' % (i, i, i % 7) for i in range(120))

FIRST = '''dn: dc=jamiga,dc=test
objectClass: dcObject
objectClass: organization
dc: jamiga
o: JAmiga

dn: ou=people,dc=jamiga,dc=test
objectClass: organizationalUnit
ou: people

dn: cn=Peter Test,ou=people,dc=jamiga,dc=test
objectClass: inetOrgPerson
cn: Peter Test
sn: Test
mail: peter@jamiga.test
mail: test@jamiga.test
description:: R3LDvMOfZSBhdXMgS8O2bG4=
jpegPhoto:: /9j/4AAQ
userPassword: amiga

dn: cn=Anna Beispiel,ou=people,dc=jamiga,dc=test
objectClass: inetOrgPerson
cn: Anna Beispiel
sn: Beispiel
mail: anna@jamiga.test
telephoneNumber: +49 221 12345

dn: cn=Slash/Quote\\"Comma\\, Inc.,ou=people,dc=jamiga,dc=test
objectClass: person
cn: Slash/Quote"Comma, Inc.
sn: Special
description: a (b) * c \\ d

dn: ou=many,dc=jamiga,dc=test
objectClass: organizationalUnit
ou: many

dn: ou=work,dc=jamiga,dc=test
objectClass: organizationalUnit
ou: work

dn: ou=refs,dc=jamiga,dc=test
objectClass: organizationalUnit
ou: refs

dn: ou=other,ou=refs,dc=jamiga,dc=test
objectClass: referral
objectClass: extensibleObject
ou: other
ref: ldap://localhost:%d/ou=other,dc=elsewhere

dn: ou=second,ou=refs,dc=jamiga,dc=test
objectClass: referral
objectClass: extensibleObject
ou: second
ref: ldap://localhost:%d/ou=second,dc=elsewhere

''' % (PORT + 2, PORT + 2) + PEOPLE

SECOND = '''dn: dc=elsewhere
objectClass: dcObject
objectClass: organization
dc: elsewhere
o: Elsewhere

dn: ou=other,dc=elsewhere
objectClass: organizationalUnit
ou: other
description: on the second server

dn: cn=Far Away,ou=other,dc=elsewhere
objectClass: person
cn: Far Away
sn: Away

dn: ou=second,dc=elsewhere
objectClass: organizationalUnit
ou: second

'''


def run(*args, **kw):
    subprocess.run(args, check=True, cwd=DIR, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, **kw)


def certificates():
    run('openssl', 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-keyout', 'root.key', '-out', 'root.pem',
        '-subj', '/O=JAmiga/CN=LDAP test root', '-days', '400', '-addext', 'keyUsage=critical,keyCertSign')
    run('openssl', 'req', '-newkey', 'rsa:2048', '-nodes', '-keyout', 'server.key', '-out', 'server.csr',
        '-subj', '/O=JAmiga/CN=localhost')
    with open(os.path.join(DIR, 'ext'), 'w') as f:
        f.write('subjectAltName=DNS:localhost\nbasicConstraints=CA:FALSE\n')
    run('openssl', 'x509', '-req', '-in', 'server.csr', '-CA', 'root.pem', '-CAkey', 'root.key', '-CAcreateserial',
        '-days', '400', '-extfile', 'ext', '-out', 'server.pem')


def server(name, suffix, ldif, urls):
    os.makedirs(os.path.join(DIR, name))
    conf = os.path.join(DIR, name + '.conf')
    with open(conf, 'w') as f:
        for s in ('core', 'cosine', 'inetorgperson', 'java'):
            f.write('include /etc/ldap/schema/%s.schema\n' % s)
        f.write('''modulepath /usr/lib/ldap
moduleload back_mdb
pidfile {dir}/{name}.pid
TLSCACertificateFile {dir}/root.pem
TLSCertificateFile {dir}/server.pem
TLSCertificateKeyFile {dir}/server.key
access to attrs=userPassword by anonymous auth by self write by * none
access to * by * read
database mdb
maxsize 16777216
suffix "{suffix}"
rootdn "cn=admin,{suffix}"
rootpw geheim
directory {dir}/{name}
'''.format(dir=DIR, name=name, suffix=suffix))
    with open(os.path.join(DIR, name + '.ldif'), 'w') as f:
        f.write(ldif)
    # A copy: AppArmor lets the installed one read only the usual places
    program = os.path.join(DIR, 'slapd')
    if not os.path.exists(program):
        shutil.copy(shutil.which('slapd', path='/usr/sbin:/usr/local/sbin:/usr/libexec'), program)
    subprocess.run([program, '-T', 'add', '-f', conf, '-l', name + '.ldif'], check=True, cwd=DIR)
    return subprocess.Popen([program, '-f', conf, '-h', urls, '-d', '0'], cwd=DIR)


shutil.rmtree(DIR, ignore_errors=True)
os.makedirs(DIR)
certificates()
servers = [server('first', 'dc=jamiga,dc=test', FIRST, 'ldap://127.0.0.1:%d ldaps://127.0.0.1:%d' % (PORT, PORT + 1)),
           server('second', 'dc=elsewhere', SECOND, 'ldap://127.0.0.1:%d' % (PORT + 2))]


def stop(*_):
    for s in servers:
        s.terminate()
    sys.exit(0)


signal.signal(signal.SIGTERM, stop)
signal.signal(signal.SIGINT, stop)
time.sleep(1)
if any(s.poll() is not None for s in servers):
    stop()
open(os.path.join(DIR, 'ready'), 'w').close()
for s in servers:
    s.wait()
