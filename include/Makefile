#
# Makefile for JAmiga includes
#

default: os3

os3:
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO inline special 40
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO proto special 35
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO pragmas special 80
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO inline special 40
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO proto special 35
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO pragmas special 80

os4:
	ppc-amigaos-fd2pragma --infile fd/jamiga_lib.sfd --clib clib/jamiga_protos.h --special 140
	ppc-amigaos-idltool --proto --inline --interface jamiga.xml
	ppc-amigaos-fd2pragma --infile fd/nativelib.fd --clib clib/nativelib_protos.h --special 140
	ppc-amigaos-idltool --proto --inline --interface nativelib.xml
	echo "To be defined"

mos:
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO inline special 130
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO proto special 38
	fd2pragma fd/jamiga_lib.sfd CLIB clib/jamiga_protos.h TO pragmas special 80
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO inline special 130
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO proto special 38
	fd2pragma fd/nativelib.fd CLIB clib/nativelib_protos.h TO pragmas special 80

