# picotls

The protocol of TLS 1.3 from [picotls](https://github.com/h2o/picotls)
(MIT licence, `LICENSE.txt`, which is the text from its source files):
`lib/picotls.c` and `include/picotls.h` of commit
`599baf2fed416f9d2acad15eb99b5489c96492ce` (9 December 2026). It contains no
arithmetic: that comes from `../tls13.c`.

Changed for JAmiga, marked with "JAmiga" in the source:

- `port.h` replaces the headers of the system. On the Amiga memory comes
  from `TlsAllocate()`.
- `ptls_get_time` uses `TlsTime()` of `../tls13.c`.
- Functions for servers, logging, Encrypted Client Hello and export are left
  out (`PTLS_HAVE_SERVER`, `PTLS_HAVE_LOG`, `PTLS_HAVE_ECH` in `port.h`).
- `tls12_offer` in `ptls_context_t`: cipher suites of TLS 1.2, which the
  first message to the server offers, too. If the server chooses TLS 1.2,
  BearSSL goes on (`../tls13.c`).
