# BearSSL

A part of [BearSSL](https://bearssl.org) 0.6 by Thomas Pornin (MIT licence,
`LICENSE.txt`): what a TLS 1.2 client needs, and the arithmetic for TLS 1.3
(`gcm.c`, `mgf1.c`, SHA-2, AES and ChaCha20; see `../tls13.c`). Taken from
`bearssl_0.6+dfsg.1.orig.tar.xz` of Ubuntu; all files of `src/` are in one
directory here.

Changed for JAmiga: `src/ssl_hs_client.c` asks `TlsPreparedKey()` for a key
that was made before the connection (`make_pms_ecdh()`), and knows signatures
with RSA-PSS of a server (`TlsSignatureByte()`, `TlsCheckPss()`), which a
server may choose since the first message offers TLS 1.3, too. Everything
else is as it was.
