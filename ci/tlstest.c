/*
 * Tests java-ssl/ on the machine that builds: connects like the Java classes
 * do, checks the certificates, and prints what the server sends. See
 * ci/tls-test.sh.
 *
 * Usage: tlstest [-r roots directory] [-a file.der (own root)] [-t day]
 *                [-n name to check] [-c (no check)] [-x host:port of a proxy]
 *                [-s (once more with the same session)] [-b bytes to send] host port [path]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>

#include "tls.h"

static const char *rootsDir = "/tmp/roots", *proxy, *checkName;
static unsigned char own[65536];
static size_t ownLength;
static long day;
static int noCheck, bulk, all;
static br_ssl_session_parameters session;
static int haveSession;

static int Connect(const char *host, const char *port) {
	struct addrinfo hints, *list, *a;
	int s = -1;

	memset(&hints, 0, sizeof(hints));
	hints.ai_socktype = SOCK_STREAM;
	if(getaddrinfo(host, port, &hints, &list)) return -1;
	for(a = list; a; a = a->ai_next) {
		s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
		if(!connect(s, a->ai_addr, a->ai_addrlen)) break;
		close(s);
		s = -1;
	}
	freeaddrinfo(list);
	return s;
}

static int Roots(unsigned long hash, unsigned char *to, size_t max) {
	char name[300];
	FILE *f;
	size_t n = ownLength;

	memcpy(to, own, ownLength);
	snprintf(name, sizeof(name), "%s/roots%lx", rootsDir, hash >> 28);
	f = fopen(name, "rb");
	if(f) {
		n += fread(to + n, 1, max - n, f);
		fclose(f);
	}
	return n;
}

/* The end of the reply */
static char last[41];

static void Keep(const unsigned char *data, size_t n) {
	size_t have = strlen(last), old;

	if(n > 40) data += n - 40, n = 40;
	old = have + n > 40 ? 40 - n : have;
	memmove(last, last + have - old, old);
	memcpy(last + old, data, n);
	last[old + n] = 0;
}

static int Fail(const char *what, int error) {
	printf("%s: %d\n", what, error);
	return 1;
}

static int Run(const char *host, const char *port, const char *path) {
	static unsigned char roots[200000];
	unsigned char data[3000], seed[32];
	struct Tls *tls;
	size_t n, total = 0, sent = 0;
	int s, requested = 0, verified = 0, resumed = 0, i;
	char request[600];
	FILE *f;

	snprintf(request, sizeof(request), "%s", proxy ? proxy : "");
	if(proxy) *strchr(request, ':') = 0;
	s = Connect(proxy ? request : host, proxy ? strchr(proxy, ':') + 1 : port);
	if(s < 0) return Fail("connect", 0);
	if(proxy) {
		snprintf(request, sizeof(request), "CONNECT %s:%s HTTP/1.1\r\nHost: %s:%s\r\n\r\n", host, port, host, port);
		if(write(s, request, strlen(request)) < 0) return 1;
		for(n = 0; n < 4 || memcmp(data + n - 4, "\r\n\r\n", 4); n++) if(read(s, data + n, 1) != 1) return Fail("proxy", 0);
		if(memcmp(data + 9, "200", 3)) return Fail("proxy", 1);
	}
	f = fopen("/dev/urandom", "rb");
	if(!f || fread(seed, 1, 32, f) != 32) return 1;
	fclose(f);
	tls = TlsCreate(host, seed, 32);
	if(all) TlsAllCurves(tls);
	TlsPrepare(tls);
	TlsStart(tls, haveSession ? &session : NULL);
	for(;;) {
		unsigned state = TlsState(tls);

		if(state & BR_SSL_SENDREC) {
			n = TlsToSend(tls, data, sizeof(data));
			if(write(s, data, n) != (ssize_t)n) return Fail("write", 0);
			continue;
		}
		if(state & BR_SSL_CLOSED) break;
		if(!verified && TlsConnected(tls)) {
			int r = 0;

			resumed = TlsResumed(tls);
			if(noCheck || resumed) r = TlsTrust(tls);
			else for(i = 0; !r; i++) {
				unsigned long issuer = TlsIssuer(tls);
				if(i) printf("next certificate\n");
				else if(TlsKnown(tls)) printf("known\n");
				r = TlsVerify(tls, day ? day : 719528 + time(NULL) / 86400, time(NULL) % 86400, roots, Roots(issuer, roots, sizeof(roots)), 1);
			}
			if(r != 1) return Fail("verify", r);
			if(!resumed && !noCheck && !TlsMatches(tls, checkName ? checkName : host)) return Fail("wrong name", 0);
			verified = 1;
			printf("cipher %04x curve %d certificates %d%s\n", tls->client.eng.session.cipher_suite, tls->client.eng.ecdhe_curve, tls->count, resumed ? " resumed" : "");
			session = tls->client.eng.session;
			haveSession = 1;
			continue;
		}
		if(state & BR_SSL_RECVAPP) {
			n = TlsRead(tls, data, sizeof(data));
			if(!total) printf("%.*s\n", (int)strcspn((char *)data, "\r\n"), data);
			total += n;
			Keep(data, n);
			continue;
		}
		if((state & BR_SSL_SENDAPP) && (!requested || (int)sent < bulk)) {
			if(!requested) {
				snprintf(request, sizeof(request), "%s %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: tlstest\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", bulk ? "POST" : "GET", path, host, bulk);
				if(TlsWrite(tls, (unsigned char *)request, strlen(request)) != strlen(request)) return Fail("request", 0);
				requested = 1;
			} else {
				for(n = 0; n < sizeof(data); n++) data[n] = (sent + n) * 7 + ((sent + n) >> 8);
				n = bulk - sent < sizeof(data) ? bulk - sent : sizeof(data);
				sent += TlsWrite(tls, data, n);
			}
			TlsFlush(tls);
			continue;
		}
		if(!(state & BR_SSL_RECVREC)) return Fail("stuck", state);
		n = read(s, data, sizeof(data));
		if((ssize_t)n <= 0) {
			if(!TlsError(tls)) printf("end without close\n");
			break;
		}
		for(i = 0; i < (int)n; ) {
			int k = TlsReceived(tls, data + i, n - i);
			if(!k) {
				// first take out what has arrived
				unsigned char out[3000];
				size_t m = TlsRead(tls, out, sizeof(out));
				if(m) {
					if(!total) printf("%.*s\n", (int)strcspn((char *)out, "\r\n"), out);
					total += m;
					Keep(out, m);
				} else if((m = TlsToSend(tls, out, sizeof(out)))) {
					if(write(s, out, m) != (ssize_t)m) break;
				} else break;
			}
			i += k;
		}
	}
	i = strlen(last);
	while(i && last[i-1] != '\n') i--;
	printf("%s\n%zu bytes, error %d\n", last + i, total, TlsError(tls));
	i = TlsError(tls) || !total;
	TlsFree(tls);
	close(s);
	return i;
}

int main(int argc, char **argv) {
	static unsigned char der[20000];
	int c, again = 0;
	FILE *f;

	while((c = getopt(argc, argv, "r:a:t:n:cx:sb:p")) > 0) switch(c) {
	case 'r': rootsDir = optarg; break;
	case 'a':
		f = fopen(optarg, "rb");
		if(!f) return Fail(optarg, 0);
		ownLength += TlsMakeRoot(der, fread(der, 1, sizeof(der), f), own + ownLength, sizeof(own) - ownLength);
		fclose(f);
		break;
	case 't': day = atol(optarg); break;
	case 'n': checkName = optarg; break;
	case 'c': noCheck = 1; break;
	case 'x': proxy = optarg; break;
	case 'p': all = 1; break;
	case 's': again = 1; break;
	case 'b': bulk = atoi(optarg); break;
	default: return 2;
	}
	if(argc - optind < 2) return 2;
	TlsInit(1);
	c = Run(argv[optind], argv[optind+1], argc - optind > 2 ? argv[optind+2] : "/");
	if(!c && again) c = Run(argv[optind], argv[optind+1], argc - optind > 2 ? argv[optind+2] : "/");
	return c;
}
