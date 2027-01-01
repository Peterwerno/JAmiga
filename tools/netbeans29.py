#!/usr/bin/python3 -I
"""Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
Chooses the parts of NetBeans 29 that Java projects need, and writes where they
are in the ZIP file, for release/netbeans29/Holen.java:
    tools/netbeans29.py netbeans-29-bin.zip release/netbeans29/parts.txt
The ZIP file is https://archive.apache.org/dist/netbeans/netbeans/29/netbeans-29-bin.zip
Lines of the list: "=start length sha-256", a piece of the ZIP file, and then
what is in it: "start length size method name"."""
import hashlib, io, re, sys, zipfile

SHA512 = '62d953d4b7a9ecdfe4db8b51120ad371f9046936af4b24d2ac880b680a5b11cd9475cf899f13d3027986451497cd7f9b5d89620c438d02da7809c38b5332ae83'
CLUSTERS = 'platform', 'nb', 'ide', 'extide', 'java'
M = 'org.netbeans.modules.'
# What must be there; what these need comes with them
ROOTS = ['org.netbeans.libs.nbjavacapi', 'org.netbeans.core.output2', 'org.netbeans.core.io.ui'] + [M + n for n in (
    'ide.branding', 'java.j2seproject', 'java.editor', 'projectui', 'utilities.project', 'editor.search', 'form',
    'java.hints', 'editor.actions', 'progress.ui', 'java.platform.ui', 'java.source.ant', 'java.j2seplatform')]
# What must not: kits that bring everything, the plugin centre, SVG, OSGi
DROP = {M + n for n in ('ide.branding.kit', 'deadlock.detector', 'autoupdate.pluginimporter', 'updatecenters', 'ide.kit',
                        'editor.kit', 'core.kit', 'svg', 'netbinox', 'java.kit', 'debugger.jpda.trufflenode')} | {'org.netbeans.libs.felix'}
GAP, PIECE = 20000, 2 << 20     # bytes that are read and not used; the largest piece


def manifest(data):
    text = zipfile.ZipFile(io.BytesIO(data)).read('META-INF/MANIFEST.MF').decode().replace('\r\n', '\n').replace('\n ', '')
    return dict(line.split(': ', 1) for line in text.split('\n\n')[0].split('\n') if ': ' in line)


def read_modules(z, names):
    modules = {}
    for path in names:
        found = re.fullmatch(r'(\w+)/config/Modules/[^/]+\.xml', path)
        if not found or found[1] not in CLUSTERS:
            continue
        text = z.read('netbeans/' + path).decode()
        param = dict(re.findall(r'<param name="(\w+)">([^<]*)<', text))
        m = manifest(z.read('netbeans/%s/%s' % (found[1], param['jar'])))
        kind = next((k for k, p in (('autoload', 'autoload'), ('eager', 'eager'), ('on', 'enabled')) if param.get(p) == 'true'), 'off')
        several = lambda key: [d.strip() for d in m.get(key, '').split(',') if d.strip()]
        if 'Bundle-SymbolicName' in m and 'OpenIDE-Module' not in m:
            bundles = re.sub(r'"[^"]*"', '', m.get('Require-Bundle', '')).split(',')
            needs = [b.split(';')[0].strip().replace('-', '_') for b in bundles if b.strip() and 'optional' not in b]
        else:
            needs = [re.split(r'[/\s>=]', d)[0] for d in several('OpenIDE-Module-Module-Dependencies')]
        modules[re.search(r'<module name="([^"]+)"', text)[1]] = dict(
            cluster=found[1], kind=kind, needs=needs, provides=several('OpenIDE-Module-Provides'),
            requires=several('OpenIDE-Module-Requires') + several('OpenIDE-Module-Needs'))
    return modules


def choose(modules):
    provider, keep = {}, set()
    for name, m in modules.items():
        for p in m['provides']:
            provider.setdefault(p, []).append(name)

    def add(name):
        if name in keep or name in DROP or name not in modules:
            return
        keep.add(name)
        for n in modules[name]['needs']:
            add(n)
        for r in modules[name]['requires']:
            if not keep.intersection(provider.get(r, [])):
                add(next((p for p in provider.get(r, []) if p not in DROP), None))

    for name, m in modules.items():
        if m['cluster'] in ('platform', 'nb') and m['kind'] == 'on':
            add(name)
    for name in ROOTS:
        assert name in modules, name
        add(name)
    while True:     # "eager" ones come as soon as all they need is there
        before = len(keep)
        for name, m in modules.items():
            if m['kind'] == 'eager' and all(n in keep or n not in modules for n in m['needs']) and \
                    all(r not in provider or keep.intersection(provider[r]) for r in m['requires']):
                add(name)
        if len(keep) == before:
            return keep


def main():
    path, out = sys.argv[1:]
    with open(path, 'rb') as f:
        assert hashlib.file_digest(f, 'sha512').hexdigest() == SHA512, 'another file'
    z = zipfile.ZipFile(path)
    infos = {i.filename[9:]: i for i in z.infolist() if not i.is_dir()}
    modules = read_modules(z, infos)
    keep = choose(modules)
    files = {'LICENSE', 'NOTICE', 'DEPENDENCIES'}
    for name in keep:
        cluster = modules[name]['cluster']
        track = '%s/update_tracking/%s.xml' % (cluster, name.replace('.', '-'))
        files |= {track, cluster + '/.lastModified'}
        files |= {cluster + '/' + n for n in re.findall(r'<file [^>]*name="([^"]+)"', z.read('netbeans/' + track).decode())}
    files |= {n for n in infos if n.startswith(('platform/lib/', 'platform/core/', 'platform/config/ModuleAutoDeps/', 'licenses/'))}
    files = {n for n in files if n in infos and not n.endswith(('.exe', '.dll', '.so', '.dylib', '.jnilib', '/nbexec'))}

    # Pieces of the ZIP file
    raw = open(path, 'rb')
    pieces = []
    for name in sorted(files, key=lambda n: infos[n].header_offset):
        i = infos[name]
        raw.seek(i.header_offset)
        head = raw.read(30)
        start = i.header_offset + 30 + int.from_bytes(head[26:28], 'little') + int.from_bytes(head[28:30], 'little')
        end = start + i.compress_size
        if not pieces or start - pieces[-1][1] > GAP or end - pieces[-1][0] > PIECE:
            pieces.append([start, end, []])
        pieces[-1][1] = end
        pieces[-1][2].append((start - pieces[-1][0], i.compress_size, i.file_size, i.compress_type, name))
    with open(out, 'w', encoding='ascii', newline='\n') as f:
        for start, end, inside in pieces:
            raw.seek(start)
            f.write('=%d %d %s\n' % (start, end - start, hashlib.sha256(raw.read(end - start)).hexdigest()))
            for entry in inside:
                f.write('%d %d %d %d %s\n' % entry)
    print('%d modules, %d files, %.1f MB in %d pieces, %.1f MB unpacked' % (
        len(keep), len(files), sum(p[1] - p[0] for p in pieces) / 1e6, len(pieces), sum(infos[n].file_size for n in files) / 1e6))


main()
