#ifndef STUI3_MODULE_H
#define STUI3_MODULE_H

#define STUI3_NO_CONTENT_BUFFERS
#include "stui3.h"

STUI3_STUI3_LIB_DECLS_BEGIN

#define STUI3_MODULE_SYMBOL_LENGTH 32
#define STUI3_MODULE_NAME_LENGTH 32

#include <stdint.h>
#include <stddef.h>

typedef char stui3_module_symbol[STUI3_MODULE_SYMBOL_LENGTH];
enum stui3_module_pointer_type {
	STUI3_MODULE_POBJ,
	STUI3_MODULE_PFTN,
};
union stui3_module_pointer {
	void *obj;
	void (*ftn)(void *, ...); /* 1st argument is the return type, then come all arguments */
};
typedef uint32_t stui3_module_abi;

#define STUI3_MODULE_POINTER_OBJ(PTR) \
	{.obj = (PTR)}
#define STUI3_MODULE_POINTER_FTN(PTR) \
	{.ftn = (PTR)}


#define STUI3_MODULE_DESCRIPTION_MAGIC_0 (0x9A)
#define STUI3_MODULE_DESCRIPTION_MAGIC_1 (0x87)
#define STUI3_MODULE_DESCRIPTION_MAGIC_2 (0x6E)
#define STUI3_MODULE_DESCRIPTION_MAGIC_3 (0x95)

struct stui3_module_configure_api {
	int (*get_appuse_signal)(void *mctx);
	void (*free_appuse_signal)(void *mctx, int sig);
	int (*register_poll_fd)(void *mctx, int fd, short events, void (*handler)(unsigned int));
	void (*free_poll_fd)(void *mctx, unsigned int id);
	void *(*lookup_symbol_obj)(void *mctx, char const *const symbol_name);
	void (*(*lookup_symbol_ftn)(void *mctx, char const *const symbol_name))(void *, ...);
	void (*request_unload)(void *mctx);
};

struct stui3_module_description {
	uint8_t magic[4];
	stui3_module_abi minimum_abi;
	stui3_module_abi deprecation_abi;
	char name[STUI3_MODULE_NAME_LENGTH];
	char *description;
	stui3_module_symbol *symbols;
	union stui3_module_pointer *pointers;
	size_t num_exports;
	int (*load_hook)();
	void (*configure_hook)(void *mctx, struct stui3_module_configure_api *api);
	int (*command)(char const *const in, char *const out, size_t const out_sz);
	void (*unload_hook)();
};

/* struct stui3_module_description stui3_module; */
/* or */
/* struct stui3_module_description THIS_MODULE_NAME_stui3_module; */

#if !defined(COMPILE_MODULE_BUILTIN) && !defined(COMPILE_MODULE_LOADABLE)
	#define COMPILE_MODULE_BUILTIN 0
	#define COMPILE_MODULE_LOADABLE 1
#elif !defined(COMPILE_MODULE_BUILTIN)
	#if COMPILE_MODULE_LOADABLE
		#define COMPILE_MODULE_BUILTIN 0
	#else
		#define COMPILE_MODULE_BUILTIN 1
	#endif
#elif !defined(COMPILE_MODULE_LOADABLE)
	#if COMPILE_MODULE_BUILTIN
		#define COMPILE_MODULE_LOADABLE 0
	#else
		#define COMPILE_MODULE_LOADABLE 1
	#endif
#endif
#if (COMPILE_MODULE_BUILTIN) && (COMPILE_MODULE_LOADABLE)
	#define COMPILE_MODULE_BUILTIN 0
#elif !(COMPILE_MODULE_BUILTIN) && !(COMPILE_MODULE_LOADABLE)
	#define COMPILE_MODULE_LOADABLE 1
#endif

#if COMPILE_MODULE_LOADABLE
#define STUI3_MODULE_NAME(NAME) NAME
#else
#ifndef COMPILE_MODULE_NAME
#error Expected COMPILE_MODULE_NAME as a name.
#endif
#ifndef CONCAT3
#define __CONCAT3(A,B,C) A##B##C
#define CONCAT3(A,B,C) __CONCAT3(A,B,C)
#endif
#define STUI3_MODULE_NAME(NAME) CONCAT3(COMPILE_MODULE_NAME,_,NAME)
#endif

STUI3_STUI3_LIB_DECLS_END

#endif

