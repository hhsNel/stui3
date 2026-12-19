/* global, main declarations */
/* mandatory inclusion */
/* #ifndef STUI3_NO_GLOBAL_DECLS */
#ifndef STUI3_STUI3_H
#define STUI3_STUI3_H

#ifdef __cplusplus
#define STUI3_STUI3_LIB_DECLS_BEGIN extern "C" {
#define STUI3_STUI3_LIB_DECLS_END };
#else
#define STUI3_STUI3_LIB_DECLS_BEGIN
#define STUI3_STUI3_LIB_DECLS_END
#endif

STUI3_STUI3_LIB_DECLS_BEGIN

	#define STUI3_ENOENT (1)
	#define STUI3_EUPSTM (2)
	#define STUI3_EIACTN (3)
	#define STUI3_EIDATA (4)
	#define STUI3_ELIMIT (5)
	#define STUI3_ECHECK (6)

STUI3_STUI3_LIB_DECLS_END

#endif
/* #else */
/* #undef STUI3_NO_GLOBAL_DECLS */
/* #endif */

/* content buffers */
#ifndef STUI3_NO_CONTENT_BUFFERS
#ifndef STUI3_STUI3_CBUFS_H
#define STUI3_STUI3_CBUFS_H

STUI3_STUI3_LIB_DECLS_BEGIN

	#include <stdint.h>

	typedef uint32_t stui3_cbsz; /* TODO: maybe make it signed? */

	struct stui3_pixel_buffer {
		/* 0xAARRGGBB */
		/* no matter the endianness */
		/* TODO: maybe change that? */
		uint32_t *pixels;
		stui3_cbsz width;
		stui3_cbsz height;
		uint32_t pitch; /* in uint32_t-sized blocks */
	};

	struct stui3_character_cell {
		uint32_t x_chr; /* unicode */
		uint32_t dia_idx; /* set to UINT32_MAX if unused */
		/* TODO: maybe try to merge this into x_chr? iirc, unicode uses */
		/* 27 bits per char max? that leaves 5 bits = 31 diacritic combos */
	};

	struct stui3_text_buffer {
		struct stui3_character_cell *text;
		stui3_cbsz width;
		stui3_cbsz height;
		uint32_t (* diacritics)[4]; /* up to 4 diacritics per character */
		stui3_cbsz num_diacritics;
	};

	struct stui3_buffer_rect {
		stui3_cbsz b_x, b_y;
		stui3_cbsz e_x, e_y; /* exclusive */
	};

STUI3_STUI3_LIB_DECLS_END

#endif
#else
#undef STUI3_NO_CONTENT_BUFFERS
#endif

