/*
 * File:    java17/jpeg.c
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */
/*
 * JPEG pictures: java.awt.Image (sun.awt.image.JPEGImageDecoder) and
 * javax.imageio (com.sun.imageio.plugins.jpeg), with the library of the
 * Independent JPEG Group in java17/jpeg.
 */

#include "draw.h"
#include <stdio.h>
#include <setjmp.h>
#undef GLOBAL
#include "jpeg/jpeglib.h"
#include "jpeg/jerror.h"

#define BUFFER 8192
#define READER "com/sun/imageio/plugins/jpeg/JPEGImageReader"
#define WRITER "com/sun/imageio/plugins/jpeg/JPEGImageWriter"
#define DECODER "sun/awt/image/JPEGImageDecoder"

struct Jpeg {
	union {
		struct jpeg_common_struct common;
		struct jpeg_decompress_struct read;
		struct jpeg_compress_struct write;
	} c;	/* first */
	struct jpeg_error_mgr errors;
	struct jpeg_source_mgr source;
	struct jpeg_destination_mgr dest;
	jmp_buf failed;
	JNIEnv *env;	/* of the call that is running */
	jobject object;
	jobject stream;	/* InputStream of the decoder */
	jobject array;	/* byte[]; also a global reference in the reader and writer */
	jmethodID transfer, pushBack, warning;
	long length;	/* of the array */
	int begun, tables, warned;
	volatile int stop;
};

#define JPEG(cinfo) ((struct Jpeg *)(cinfo))

static void Failed(j_common_ptr cinfo) {
	struct Jpeg *j = JPEG(cinfo);
	char text[JMSG_LENGTH_MAX];

	if(!(*j->env)->ExceptionOccurred(j->env)) {
		cinfo->err->format_message(cinfo, text);
		RaiseException(j->env, j->stream ? "sun/awt/image/ImageFormatException" : "javax/imageio/IIOException", text);
	}
	longjmp(j->failed, 1);
}

static void Check(struct Jpeg *j) {
	if((*j->env)->ExceptionOccurred(j->env)) longjmp(j->failed, 1);
}

/* Only the first one of a picture, a broken file has thousands */
static void Warn(j_common_ptr cinfo, int level) {
	struct Jpeg *j = JPEG(cinfo);
	char text[JMSG_LENGTH_MAX];

	if(level >= 0) return;
	cinfo->err->num_warnings++;
	if(j->warned || !j->warning) return;
	j->warned = 1;
	cinfo->err->format_message(cinfo, text);
	(*j->env)->CallVoidMethod(j->env, j->object, j->warning, (*j->env)->NewStringUTF(j->env, text));
	Check(j);
}

static void Print(j_common_ptr cinfo) { }

static void InitErrors(struct Jpeg *j) {
	j->c.common.err = jpeg_std_error(&j->errors);
	j->errors.error_exit = Failed;
	j->errors.emit_message = Warn;
	j->errors.output_message = Print;
}

/* --- reading --- */

static void Begin(j_decompress_ptr cinfo) { }

static boolean Fill(j_decompress_ptr cinfo) {
	struct Jpeg *j = JPEG(cinfo);
	JNIEnv *env = j->env;
	long got;

	if(j->stream) got = (*env)->CallIntMethod(env, j->stream, j->transfer, j->array, 0, j->length);
	else got = (*env)->CallIntMethod(env, j->object, j->transfer, j->array, 0, j->length);
	Check(j);
	if(got <= 0) {
		// The file is too short: show what is there
		if(!j->begun) ERREXIT(cinfo, JERR_INPUT_EMPTY);
		WARNMS(cinfo, JWRN_JPEG_EOF);
		((unsigned char *)ELEMENTS(j->array))[0] = 0xff;
		((unsigned char *)ELEMENTS(j->array))[1] = JPEG_EOI;
		got = 2;
	}
	j->begun = 1;
	j->source.next_input_byte = ELEMENTS(j->array);
	j->source.bytes_in_buffer = got;
	return TRUE;
}

static void Skip(j_decompress_ptr cinfo, long count) {
	struct jpeg_source_mgr *s = cinfo->src;

	if(count <= 0) return;
	while(count > (long)s->bytes_in_buffer) {
		count -= s->bytes_in_buffer;
		Fill(cinfo);
	}
	s->next_input_byte += count;
	s->bytes_in_buffer -= count;
}

static void EndOfPicture(j_decompress_ptr cinfo) {
	struct Jpeg *j = JPEG(cinfo);

	// What comes after the picture is for others
	if(j->pushBack && j->source.bytes_in_buffer) {
		(*j->env)->CallVoidMethod(j->env, j->object, j->pushBack, j->source.bytes_in_buffer);
		j->source.bytes_in_buffer = 0;
		Check(j);
	}
}

static void InitSource(struct Jpeg *j) {
	j->c.read.src = &j->source;
	j->source.init_source = Begin;
	j->source.fill_input_buffer = Fill;
	j->source.skip_input_data = Skip;
	j->source.resync_to_restart = jpeg_resync_to_restart;
	j->source.term_source = EndOfPicture;
}

/* Files without a word about their colours: YCbCr nearly always has fewer
   pixels for the colours than for the brightness */
static int Equal(struct jpeg_decompress_struct *d, int i) {
	return d->comp_info[i].h_samp_factor == d->comp_info[0].h_samp_factor && d->comp_info[i].v_samp_factor == d->comp_info[0].v_samp_factor;
}

static int IsExif(struct jpeg_decompress_struct *d) {
	struct jpeg_marker_struct *m;

	for(m = d->marker_list; m; m = m->next)
		if(m->marker == JPEG_APP0 + 1 && m->data_length >= 6 && !memcmp(m->data, "Exif\0", 6)) return 1;
	return 0;
}

static void GuessColours(struct jpeg_decompress_struct *d) {
	switch(d->jpeg_color_space) {
	case JCS_YCbCr:
		if(!d->saw_JFIF_marker && !d->saw_Adobe_marker && !IsExif(d) && Equal(d, 1) && Equal(d, 2)) d->jpeg_color_space = d->out_color_space = JCS_RGB;
		break;
	case JCS_CMYK:
		if(!d->saw_Adobe_marker && !(Equal(d, 1) && Equal(d, 2))) d->jpeg_color_space = d->out_color_space = JCS_YCCK;
		break;
	default:
		break;
	}
}

/* --- tables of Java --- */

static void SetQuant(struct Jpeg *j, jobject tables) {
	static long data;
	int i, k;

	if(!tables) return;
	if(!data) data = FieldOf(j->env, "javax/imageio/plugins/jpeg/JPEGQTable", "qTable", "[I");
	for(i = 0; i < LENGTH(tables) && i < NUM_QUANT_TBLS; i++) {
		jobject table = ((jobject *)ELEMENTS(tables))[i], values = table ? (jobject)FIELD(table, data) : NULL;
		JQUANT_TBL **to = j->c.common.is_decompressor ? &j->c.read.quant_tbl_ptrs[i] : &j->c.write.quant_tbl_ptrs[i];

		if(!values || LENGTH(values) < DCTSIZE2) continue;
		if(!*to) *to = jpeg_alloc_quant_table(&j->c.common);
		for(k = 0; k < DCTSIZE2; k++) (*to)->quantval[k] = ((jint *)ELEMENTS(values))[k];
		(*to)->sent_table = FALSE;
	}
}

static void SetHuffman(struct Jpeg *j, jobject tables, int ac) {
	static long lengths, values;
	int i, k;

	if(!tables) return;
	if(!values) {
		lengths = FieldOf(j->env, "javax/imageio/plugins/jpeg/JPEGHuffmanTable", "lengths", "[S");
		values = FieldOf(j->env, "javax/imageio/plugins/jpeg/JPEGHuffmanTable", "values", "[S");
	}
	for(i = 0; i < LENGTH(tables) && i < NUM_HUFF_TBLS; i++) {
		jobject table = ((jobject *)ELEMENTS(tables))[i], l = table ? (jobject)FIELD(table, lengths) : NULL, v = table ? (jobject)FIELD(table, values) : NULL;
		JHUFF_TBL **to = j->c.common.is_decompressor ? (ac ? &j->c.read.ac_huff_tbl_ptrs[i] : &j->c.read.dc_huff_tbl_ptrs[i])
			: (ac ? &j->c.write.ac_huff_tbl_ptrs[i] : &j->c.write.dc_huff_tbl_ptrs[i]);

		if(!l || !v) continue;
		if(!*to) *to = jpeg_alloc_huff_table(&j->c.common);
		memset((*to)->bits, 0, sizeof((*to)->bits));
		memset((*to)->huffval, 0, sizeof((*to)->huffval));
		for(k = 0; k < LENGTH(l) && k < 16; k++) (*to)->bits[k + 1] = ((jshort *)ELEMENTS(l))[k];
		for(k = 0; k < LENGTH(v) && k < 256; k++) (*to)->huffval[k] = ((jshort *)ELEMENTS(v))[k];
		(*to)->sent_table = FALSE;
	}
}

/* --- sun.awt.image.JPEGImageDecoder --- */

/* CMYK or YCCK, as Adobe writes it, in one row of RGB */
static void FromInk(unsigned char *p, jint *to, long width, int inverted) {
	for(; width > 0; width--, p += 4) {
		int c = p[0], m = p[1], y = p[2], k = p[3];

		if(!inverted) {
			c = 255 - c;
			m = 255 - m;
			y = 255 - y;
			k = 255 - k;
		}
		*to++ = 0xff000000 | MUL(c, k) << 16 | MUL(m, k) << 8 | MUL(y, k);
	}
}

/* readImage(InputStream, byte[] buf) */
static NATIVE(DecodeImage) {
	static jmethodID header, sendInts, sendBytes, read;
	struct Jpeg *j = calloc(1, sizeof(struct Jpeg));
	struct jpeg_decompress_struct *d;
	jobject row;
	int grey, ink;
	long i;

	if(!j) {
		RaiseException(env, "java/lang/OutOfMemoryError", "JPEG");
		return;
	}
	if(!read) {
		jclass c = (*env)->FindClass(env, DECODER);

		header = (*env)->GetMethodID(env, c, "sendHeaderInfo", "(IIZZZ)Z");
		sendInts = (*env)->GetMethodID(env, c, "sendPixels", "([II)Z");
		sendBytes = (*env)->GetMethodID(env, c, "sendPixels", "([BI)Z");
		read = (*env)->GetMethodID(env, (*env)->FindClass(env, "java/io/InputStream"), "read", "([BII)I");
	}
	d = &j->c.read;
	j->env = env;
	j->object = OBJ(0);
	j->stream = OBJ(1);
	j->array = OBJ(2);
	j->length = LENGTH(OBJ(2));
	j->transfer = read;
	InitErrors(j);
	if(!setjmp(j->failed)) {
		jpeg_create_decompress(d);
		InitSource(j);
		jpeg_save_markers(d, JPEG_APP0 + 1, 16);
		jpeg_read_header(d, TRUE);
		GuessColours(d);
		grey = d->out_color_space == JCS_GRAYSCALE;
		ink = d->num_components == 4;
		if(ink) d->out_color_space = JCS_CMYK;
		else if(!grey) d->out_color_space = JCS_RGB;
		if(!(*env)->CallBooleanMethod(env, j->object, header, d->image_width, d->image_height, grey, 0, 0)) goto ended;
		Check(j);
		jpeg_start_decompress(d);
		// (the native method's frame does not keep it, this does)
		row = (*env)->NewGlobalRef(env, grey ? (jobject)(*env)->NewByteArray(env, d->output_width) : (jobject)(*env)->NewIntArray(env, d->output_width));
		if(row) {
			unsigned char *line = grey ? ELEMENTS(row) : (*d->mem->alloc_small)((j_common_ptr)d, JPOOL_IMAGE, d->output_width * d->output_components);

			// (the errors in here must drop the row)
			if(!setjmp(j->failed)) {
				while(d->output_scanline < d->output_height) {
					long y = d->output_scanline;

					jpeg_read_scanlines(d, &line, 1);
					if(ink) FromInk(line, ELEMENTS(row), d->output_width, d->saw_Adobe_marker);
					else if(!grey) {
						unsigned char *p = line;
						jint *to = ELEMENTS(row);

						for(i = d->output_width; i > 0; i--, p += 3) *to++ = 0xff000000 | p[0] << 16 | p[1] << 8 | p[2];
					}
					if(!(*env)->CallBooleanMethod(env, j->object, grey ? sendBytes : sendInts, row, y)) break;
					Check(j);
				}
			}
			(*env)->DeleteGlobalRef(env, row);
		}
	}
ended:
	jpeg_destroy_decompress(d);
	free(j);
}

/* --- the reader of javax.imageio --- */

#define STRUCT(n) struct Jpeg *j = (struct Jpeg *)(unsigned long)ARGLONG(n)

/* For a call from Java: errors of the library come to the else of if(ENTER) */
#define ENTER (j->env = env, j->object = OBJ(0), !setjmp(j->failed))

static struct Jpeg *NewJpeg(JNIEnv *env) {
	struct Jpeg *j = calloc(1, sizeof(struct Jpeg));
	jobject array = j ? (*env)->NewByteArray(env, BUFFER) : NULL;

	if(!array) {
		free(j);
		if(!(*env)->ExceptionOccurred(env)) RaiseException(env, "java/lang/OutOfMemoryError", "JPEG");
		return NULL;
	}
	j->array = (*env)->NewGlobalRef(env, array);
	j->length = BUFFER;
	j->env = env;
	InitErrors(j);
	return j;
}

static NATIVE(NewReader) {
	jclass c = (*env)->FindClass(env, READER);
	struct Jpeg *j = NewJpeg(env);

	RESULTLONG((unsigned long)j);
	if(!j || !ENTER) return;
	jpeg_create_decompress(&j->c.read);
	InitSource(j);
	jpeg_save_markers(&j->c.read, JPEG_APP0 + 1, 16);
	j->transfer = (*env)->GetMethodID(env, c, "readInputData", "([BII)I");
	j->pushBack = (*env)->GetMethodID(env, c, "pushBack", "(I)V");
	j->warning = (*env)->GetMethodID(env, c, "warningWithMessage", "(Ljava/lang/String;)V");
}

static void ForgetInput(struct Jpeg *j) {
	j->source.bytes_in_buffer = 0;
	j->source.next_input_byte = NULL;
	j->begun = 0;
}

static NATIVE(SetSource) {
	STRUCT(1);
	if(j) ForgetInput(j);
}

/* boolean readImageHeader(long, boolean clearBuffer, boolean reset): true if there are only tables */
static NATIVE(ReadHeader) {
	static jmethodID set;
	struct jpeg_decompress_struct *d;
	int tables;
	STRUCT(1);

	RESULT(0);
	if(!j) return;
	d = &j->c.read;
	if(!set) set = (*env)->GetMethodID(env, (*env)->FindClass(env, READER), "setImageData", "(IIIII[B)V");
	if(ENTER) {
		j->warned = 0;
		if(ARG(3)) ForgetInput(j);
		jpeg_abort_decompress(d);
		tables = jpeg_read_header(d, FALSE) == JPEG_HEADER_TABLES_ONLY;
		if(tables) {
			EndOfPicture(d);
			frame->stack[frame->stackPointer - 1] = 1;
			return;
		}
		GuessColours(d);
		(*env)->CallVoidMethod(env, j->object, set, d->image_width, d->image_height, d->jpeg_color_space, d->out_color_space, d->num_components, NULL);
		Check(j);
		if(!ARG(4)) return;
	}
	jpeg_abort_decompress(d);
}

static NATIVE(SetOutput) {
	STRUCT(1);
	if(j) j->c.read.out_color_space = ARG(3);
}

/* boolean readImage(int, long, byte[] buffer, int bands, int[] srcBands, int[] bandSizes, int x, int y, int w, int h, int stepX,
   int stepY, JPEGQTable[], JPEGHuffmanTable[] dc, ac, int minPass, int maxPass, boolean wantUpdates): true if it was stopped */
static NATIVE(ReadImage) {
	static jmethodID accept, passBegins, passEnds;
	struct jpeg_decompress_struct *d;
	jobject buffer = OBJ(4), sources = OBJ(6), sizes = OBJ(7);
	long bands = ARG(5), x0 = ARG(8), y0 = ARG(9), w = ARG(10), h = ARG(11), stepX = ARG(12), stepY = ARG(13), minPass = ARG(17), maxPass = ARG(18);
	int updates = ARG(19), passes, i, done = 0, reduced = 0;
	unsigned char *line, scale[4][256];
	STRUCT(2);

	RESULT(0);
	if(!j) return;
	d = &j->c.read;
	if(!accept) {
		jclass c = (*env)->FindClass(env, READER);

		accept = (*env)->GetMethodID(env, c, "acceptPixels", "(IZ)V");
		passBegins = (*env)->GetMethodID(env, c, "passStarted", "(I)V");
		passEnds = (*env)->GetMethodID(env, c, "passComplete", "()V");
	}
	if(ENTER) {
		if(bands < 1 || bands > 4 || stepX < 1 || stepY < 1 || !sources || LENGTH(sources) < bands || x0 + w > (long)d->image_width || y0 + h > (long)d->image_height
			|| LENGTH(buffer) < (w + stepX - 1) / stepX * bands) {
			RaiseException(env, "javax/imageio/IIOException", "Invalid argument to native readImage");
			return;
		}
		// Destinations with fewer bits
		for(i = 0; i < bands && sizes && i < LENGTH(sizes); i++) {
			long most = (1 << ((jint *)ELEMENTS(sizes))[i]) - 1, k;

			if(most < 255) reduced = 1;
			for(k = 0; k < 256; k++) scale[i][k] = (k * most + 127) / 255;
		}
		if(i < bands) reduced = 0;
		SetQuant(j, OBJ(14));
		SetHuffman(j, OBJ(15), 0);
		SetHuffman(j, OBJ(16), 1);
		// Nobody sees the passes before the last one, or somebody does
		passes = jpeg_has_multiple_scans(d) && (updates || minPass > 0 || maxPass < 0x7fffffff);
		d->buffered_image = passes;
		jpeg_start_decompress(d);
		for(i = 0; i < bands; i++) {
			jint s = ((jint *)ELEMENTS(sources))[i];

			if(s < 0 || s >= d->output_components) {
				RaiseException(env, "javax/imageio/IIOException", "Invalid argument to native readImage");
				longjmp(j->failed, 1);
			}
		}
		line = (*d->mem->alloc_small)((j_common_ptr)d, JPOOL_IMAGE, d->output_width * d->output_components);
		while(!done && !j->stop) {
			long target = 0, y;

			if(passes) {
				// (the first one that is wanted)
				while(d->input_scan_number <= minPass && !jpeg_input_complete(d)) if(jpeg_consume_input(d) == JPEG_REACHED_EOI) break;
				jpeg_start_output(d, d->input_scan_number);
			}
			if(updates) {
				(*env)->CallVoidMethod(env, j->object, passBegins, passes ? d->output_scan_number - 1 : 0);
				Check(j);
			}
			for(y = 0; y < y0 + h && !j->stop; y++) {
				const unsigned char *from;
				unsigned char *to;
				long n;

				jpeg_read_scanlines(d, &line, 1);
				if(y < y0 || (y - y0) % stepY) continue;
				from = line + x0 * d->output_components;
				to = ELEMENTS(buffer);
				if(bands == d->output_components && stepX == 1 && !reduced && (bands == 1 || (bands == 3 && ((jint *)ELEMENTS(sources))[0] == 0
					&& ((jint *)ELEMENTS(sources))[1] == 1 && ((jint *)ELEMENTS(sources))[2] == 2))) memcpy(to, from, w * bands);
				else for(n = w; n > 0; n -= stepX, from += stepX * d->output_components) for(i = 0; i < bands; i++) {
					int v = from[((jint *)ELEMENTS(sources))[i]];

					*to++ = reduced ? scale[i][v] : v;
				}
				(*env)->CallVoidMethod(env, j->object, accept, target++, passes);
				Check(j);
			}
			if(passes && !j->stop) {
				jpeg_finish_output(d);
				if(jpeg_input_complete(d) || d->input_scan_number - 1 > maxPass) done = 1;
			} else done = 1;
			if(updates) {
				(*env)->CallVoidMethod(env, j->object, passEnds);
				Check(j);
			}
		}
		// The end of the file is only looked for if all was read
		if(!j->stop && (passes ? jpeg_input_complete(d) : d->output_scanline == d->output_height)) jpeg_finish_decompress(d);
		else jpeg_abort_decompress(d);
		frame->stack[frame->stackPointer - 1] = j->stop;
		return;
	}
	jpeg_abort_decompress(d);
}

static NATIVE(ClearStop) { STRUCT(1); if(j) j->stop = 0; }
static NATIVE(Stop) { STRUCT(1); if(j) j->stop = 1; }

static NATIVE(ResetLibrary) {
	STRUCT(1);
	if(j && ENTER) jpeg_abort(&j->c.common);
}

static NATIVE(ResetReader) {
	STRUCT(1);
	if(!j) return;
	if(ENTER) jpeg_abort(&j->c.common);
	j->stop = 0;
	ForgetInput(j);
}

/* static, for both */
static NATIVE(Dispose17) {
	STRUCT(0);
	if(!j) return;
	j->env = env;
	jpeg_destroy(&j->c.common);
	(*env)->DeleteGlobalRef(env, j->array);
	free(j);
}

/* --- the writer --- */

static void BeginOutput(j_compress_ptr cinfo) {
	struct Jpeg *j = JPEG(cinfo);

	j->dest.next_output_byte = ELEMENTS(j->array);
	j->dest.free_in_buffer = j->length;
}

static void Send(struct Jpeg *j, long count) {
	if(count > 0) (*j->env)->CallVoidMethod(j->env, j->object, j->transfer, j->array, 0, count);
	Check(j);
}

static boolean Full(j_compress_ptr cinfo) {
	Send(JPEG(cinfo), JPEG(cinfo)->length);
	BeginOutput(cinfo);
	return TRUE;
}

static void EmptyOutput(j_compress_ptr cinfo) {
	Send(JPEG(cinfo), JPEG(cinfo)->length - JPEG(cinfo)->dest.free_in_buffer);
	BeginOutput(cinfo);
}

static NATIVE(NewWriter) {
	jclass c = (*env)->FindClass(env, WRITER);
	struct Jpeg *j = NewJpeg(env);

	RESULTLONG((unsigned long)j);
	if(!j || !ENTER) return;
	jpeg_create_compress(&j->c.write);
	j->c.write.dest = &j->dest;
	j->dest.init_destination = BeginOutput;
	j->dest.empty_output_buffer = Full;
	j->dest.term_destination = EmptyOutput;
	j->transfer = (*env)->GetMethodID(env, c, "writeOutputData", "([BII)V");
	j->warning = (*env)->GetMethodID(env, c, "warningWithMessage", "(Ljava/lang/String;)V");
}

static void Sent(struct jpeg_compress_struct *c, int quant, int huffman) {
	int i;

	for(i = 0; i < NUM_QUANT_TBLS; i++) if(c->quant_tbl_ptrs[i]) c->quant_tbl_ptrs[i]->sent_table = quant;
	for(i = 0; i < NUM_HUFF_TBLS; i++) {
		if(c->dc_huff_tbl_ptrs[i]) c->dc_huff_tbl_ptrs[i]->sent_table = huffman;
		if(c->ac_huff_tbl_ptrs[i]) c->ac_huff_tbl_ptrs[i]->sent_table = huffman;
	}
}

/* writeTables(long, JPEGQTable[], JPEGHuffmanTable[] dc, JPEGHuffmanTable[] ac): a file with nothing else */
static NATIVE(WriteTables) {
	STRUCT(1);
	if(!j || !ENTER) return;
	jpeg_suppress_tables(&j->c.write, TRUE);
	SetQuant(j, OBJ(3));
	SetHuffman(j, OBJ(4), 0);
	SetHuffman(j, OBJ(5), 1);
	jpeg_write_tables(&j->c.write);
}

#define SCAN 9	/* numbers for a scan */

/* boolean writeImage(long, byte[] data, int inType, int outType, int bands, int[] bandSizes, int srcWidth, int width, int height,
   int stepX, int stepY, JPEGQTable[], boolean writeDQT, JPEGHuffmanTable[] dc, ac, boolean writeDHT, boolean optimize,
   boolean progressive, int numScans, int[] scans, int[] componentIds, int[] h, int[] v, int[] quant, boolean haveMetadata,
   int restart): true if it was stopped */
static NATIVE(WriteImage) {
	static jmethodID grab, metadata;
	struct jpeg_compress_struct *c;
	jobject data = OBJ(3), sizes = OBJ(7), scans = OBJ(21), ids = OBJ(22), across = OBJ(23), down = OBJ(24), quant = OBJ(25);
	long bands = ARG(6), srcWidth = ARG(8), width = ARG(9), height = ARG(10), stepX = ARG(11), stepY = ARG(12), numScans = ARG(20), y;
	int i, k, reduced = 0;
	unsigned char *line, scale[4][256];
	STRUCT(1);

	RESULT(0);
	if(!j) return;
	c = &j->c.write;
	if(!grab) {
		jclass w = (*env)->FindClass(env, WRITER);

		grab = (*env)->GetMethodID(env, w, "grabPixels", "(I)V");
		metadata = (*env)->GetMethodID(env, w, "writeMetadata", "()V");
	}
	if(ENTER) {
		if(!data || bands < 1 || bands > 4 || stepX < 1 || stepY < 1 || width < 1 || height < 1 || srcWidth < 1 || (width - 1) * stepX >= srcWidth || LENGTH(data) < srcWidth * bands
			|| !sizes || LENGTH(sizes) < bands || !ids || !across || !down || !quant) {
			RaiseException(env, "javax/imageio/IIOException", "Invalid argument to native writeImage");
			return;
		}
		for(i = 0; i < bands; i++) {
			long most = (1 << ((jint *)ELEMENTS(sizes))[i]) - 1;

			if(most < 255) reduced = 1;
			for(k = 0; k < 256; k++) scale[i][k] = k >= most ? 255 : (k * 255 + most / 2) / most;
		}
		j->stop = j->warned = 0;
		c->image_width = width;
		c->image_height = height;
		c->input_components = bands;
		c->in_color_space = ARG(4);
		jpeg_set_defaults(c);
		jpeg_set_colorspace(c, ARG(5));
		c->optimize_coding = ARG(18) || ARG(19);
		c->restart_interval = ARG(27);
		c->restart_in_rows = 0;
		SetQuant(j, OBJ(13));
		SetHuffman(j, OBJ(15), 0);
		SetHuffman(j, OBJ(16), 1);
		if(numScans > 0 && scans && LENGTH(scans) >= numScans * SCAN) {
			jpeg_scan_info *s = (*c->mem->alloc_small)((j_common_ptr)c, JPOOL_IMAGE, numScans * sizeof(jpeg_scan_info));
			const jint *v = ELEMENTS(scans);

			c->scan_info = s;
			c->num_scans = numScans;
			for(i = 0; i < numScans; i++, s++) {
				s->comps_in_scan = *v++;
				for(k = 0; k < 4; k++) s->component_index[k] = *v++;
				s->Ss = *v++;
				s->Se = *v++;
				s->Ah = *v++;
				s->Al = *v++;
			}
		} else if(ARG(19)) jpeg_simple_progression(c);
		for(i = 0; i < c->num_components && i < LENGTH(ids); i++) {
			c->comp_info[i].component_id = ((jint *)ELEMENTS(ids))[i];
			c->comp_info[i].h_samp_factor = ((jint *)ELEMENTS(across))[i];
			c->comp_info[i].v_samp_factor = ((jint *)ELEMENTS(down))[i];
			c->comp_info[i].quant_tbl_no = ((jint *)ELEMENTS(quant))[i];
		}
		if(ARG(26)) c->write_JFIF_header = c->write_Adobe_marker = FALSE;
		Sent(c, !ARG(14), !ARG(17));
		jpeg_start_compress(c, FALSE);
		if(ARG(26)) {
			// Java writes straight into the file
			EmptyOutput(c);
			(*env)->CallVoidMethod(env, j->object, metadata);
			Check(j);
		}
		line = (*c->mem->alloc_small)((j_common_ptr)c, JPOOL_IMAGE, width * bands);
		for(y = 0; y < height && !j->stop; y++) {
			const unsigned char *from;
			unsigned char *to = line;
			long n;

			(*env)->CallVoidMethod(env, j->object, grab, y * stepY);
			Check(j);
			from = ELEMENTS(data);
			for(n = 0; n < width; n++, from += stepX * bands) for(i = 0; i < bands; i++) *to++ = reduced ? scale[i][from[i]] : from[i];
			jpeg_write_scanlines(c, &line, 1);
		}
		if(!j->stop) jpeg_finish_compress(c);
		else jpeg_abort_compress(c);
		c->scan_info = NULL;
		c->num_scans = 0;
		frame->stack[frame->stackPointer - 1] = j->stop;
		return;
	}
	c->scan_info = NULL;
	c->num_scans = 0;
	jpeg_abort_compress(c);
}

#define QUANTS "[Ljavax/imageio/plugins/jpeg/JPEGQTable;"
#define HUFFMANS "[Ljavax/imageio/plugins/jpeg/JPEGHuffmanTable;"

static struct JNINativeMethod methods[] = {
	{ DECODER, "initIDs", "(Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ DECODER, "readImage", "(Ljava/io/InputStream;[B)V", DecodeImage, SPECIAL },
	{ READER, "initReaderIDs", "(Ljava/lang/Class;Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ READER, "initJPEGImageReader", "()J", NewReader, SPECIAL },
	{ READER, "setSource", "(J)V", SetSource, SPECIAL },
	{ READER, "readImageHeader", "(JZZ)Z", ReadHeader, SPECIAL },
	{ READER, "setOutColorSpace", "(JI)V", SetOutput, SPECIAL },
	{ READER, "readImage", "(IJ[BI[I[IIIIIII" QUANTS HUFFMANS HUFFMANS "IIZ)Z", ReadImage, SPECIAL },
	{ READER, "clearNativeReadAbortFlag", "(J)V", ClearStop, SPECIAL },
	{ READER, "abortRead", "(J)V", Stop, SPECIAL },
	{ READER, "resetLibraryState", "(J)V", ResetLibrary, SPECIAL },
	{ READER, "resetReader", "(J)V", ResetReader, SPECIAL },
	{ READER, "disposeReader", "(J)V", Dispose17, SPECIAL },
	{ WRITER, "initWriterIDs", "(Ljava/lang/Class;Ljava/lang/Class;)V", J17_Nothing, SPECIAL },
	{ WRITER, "initJPEGImageWriter", "()J", NewWriter, SPECIAL },
	{ WRITER, "setDest", "(J)V", J17_Nothing, SPECIAL },
	{ WRITER, "writeImage", "(J[BIII[IIIIII" QUANTS "Z" HUFFMANS HUFFMANS "ZZZI[I[I[I[I[IZI)Z", WriteImage, SPECIAL },
	{ WRITER, "writeTables", "(J" QUANTS HUFFMANS HUFFMANS ")V", WriteTables, SPECIAL },
	{ WRITER, "abortWrite", "(J)V", Stop, SPECIAL },
	{ WRITER, "resetWriter", "(J)V", ResetReader, SPECIAL },
	{ WRITER, "disposeWriter", "(J)V", Dispose17, SPECIAL },
};

struct JNINativeLibrary java17Jpeg = { "java17Jpeg", 1, COUNT(methods), methods };
