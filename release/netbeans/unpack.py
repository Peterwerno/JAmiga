#!/usr/bin/env python3
"""Takes NetBeans IDE 3.5.1 out of its installer for Windows, for JAmiga.

Usage: python3 unpack.py NetBeansIDE-release351-win32.exe <new folder>

Runs on Windows, macOS and Linux and needs only Python 3 (python.org). The
installer itself is not started. Only the modules that are useful on an Amiga
are taken: Java, the text editor, the form editor, HTML, pictures, projects.
With --all as the first argument it takes all of them; NetBeans then starts
much later and prints messages about Tomcat, for example.
"""
import hashlib
import os
import re
import struct
import sys
import zipfile
import zlib

SHA1 = 'aba0b184dec6968ae7bceea4bf14711d1f117a2c'

# What JAmiga needs of modules/
MODULES = ('clazz core-ide core-ui editor form html image java projects properties text utilities '
           'autoload/classfile autoload/core-compiler autoload/core-deprecated autoload/core-execution '
           'autoload/core-output autoload/core-settings autoload/java-api autoload/java-src-model '
           'autoload/javahelp-api autoload/openide-compiler autoload/openide-debugger '
           'autoload/openide-deprecated autoload/openide-execution autoload/openide-io '
           'autoload/openidex autoload/terminalemulator eager/properties-syntax').split()


def wanted(name):
    if name.startswith(('beans/', 'docs/', 'sources/', 'tomcat406/', 'modules/docs/', 'modules/bin/')):
        return False
    if name.startswith('bin/') and name != 'bin/ide.cfg':
        return False
    if name.startswith(('modules/ext/', 'modules/autoload/ext/')) or not name.startswith('modules/'):
        return True
    module = name[len('modules/'):]
    return not module.endswith('.jar') or module[:-4] in MODULES


def entries(index, have):
    """The list of files: MD5 of the content, length and text of the name, ..., size"""
    at = 0
    while at < len(index) - 18:
        md5 = index[at:at + 16].hex()
        if md5 in have:
            length = struct.unpack('>H', index[at + 16:at + 18])[0]
            name = index[at + 18:at + 18 + length]
            end = at + 18 + length
            if 0 < length < 250 and re.fullmatch(rb'[ -~]+', name):
                yield md5, name.decode('ascii'), struct.unpack('>I', index[end + 8:end + 12])[0]
                at = end
                continue
        at += 1


def main():
    args = sys.argv[1:]
    everything = args[:1] == ['--all']
    if everything:
        args = args[1:]
    if len(args) != 2:
        sys.exit(__doc__)
    installer, out = args[0], os.path.abspath(args[1])
    with open(installer, 'rb') as f:
        if hashlib.sha1(f.read()).hexdigest() != SHA1:
            sys.exit('This is not the file NetBeansIDE-release351-win32.exe of NetBeans 3.5.1\n'
                     '(30522863 bytes), or the download is not complete.')
    if os.path.exists(out) and os.listdir(out):
        sys.exit('The folder %s is not empty.' % out)

    count = 0
    with zipfile.ZipFile(installer) as z:
        top = next(n for n in z.namelist() if re.fullmatch(r'[0-9a-f]{32}/index', n))[:-len('index')]
        prefix = top + 'md5/'
        have = {n[len(prefix):] for n in z.namelist() if n.startswith(prefix)}
        files = list(entries(zlib.decompress(z.read(top + 'index')[12:]), have))
        names = {name for _, name, _ in files}
        folders = {name[:i] for name in names for i in range(len(name)) if name[i] == '/'}
        for md5, name, size in files:
            if name in folders or not (everything or wanted(name)):
                continue
            path = os.path.normpath(os.path.join(out, *name.split('/')))
            if not path.startswith(out + os.sep):
                sys.exit('Unexpected name: ' + name)
            data = z.read(prefix + md5)
            try:
                data = zlib.decompress(data)
            except zlib.error:
                pass        # stored without compression
            if len(data) != size:
                sys.exit('%s has %d bytes instead of %d' % (name, len(data), size))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(data)
            count += 1
    long = sum(1 for d, _, fs in os.walk(out) for f in fs if len(f) > 30)
    print('%d files in %s' % (count, out))
    print('%d names have more than 30 letters: the drive must allow that (see NetBeans.txt)' % long)


main()
