#include "stui3/module.h"

#include "stui3.h"

#include "canvas.h"
#include <stdarg.h>

void pixel_canvas_push_buffer(void *, ...); /* void *, struct stui3_pixel_buffer pixbuf, struct stui3_buffer_rect *rects, unsigned int num_rects) */
void pixel_canvas_flush(void *, ...); /* void *, no arguments */
void pixel_canvas_notify_winch(void *, ...); /* int *, no arguments */
stui3_cbsz pixel_canvas_width;
stui3_cbsz pixel_canvas_height;
uint32_t pixel_canvas_pitch;

static stui3_module_symbol symbols[] = {
	"pixel_canvas_push_buffer",
	//"pixel_canvas_flush",
	//"pixel_canvas_notify_winch",
	"pixel_canvas_width",
	"pixel_canvas_height",
	"pixel_canvas_pitch",
};
static union stui3_module_pointer pointers[] = {
	STUI3_MODULE_POINTER_FTN(&pixel_canvas_push_buffer),
	//STUI3_MODULE_POINTER_FTN(&pixel_canvas_flush),
	//STUI3_MODULE_POINTER_FTN(&pixel_canvas_notify_winch),
	STUI3_MODULE_POINTER_OBJ(&pixel_canvas_width),
	STUI3_MODULE_POINTER_OBJ(&pixel_canvas_height),
	STUI3_MODULE_POINTER_OBJ(&pixel_canvas_pitch),
};

static int on_load() {return 0;}
static void on_configure(void *mctx, struct stui3_module_configure_api *api) {(void)mctx;(void)api;}
static void on_unload() {}
static int command() {return 1;}

/*
	commands:
		- get displays
		- get modes for display
		- set modes for display
		- order displays in imaginary rectangle
	
	on error:
		- light error: log & ignore
		- critical error: relinquish control and enter "bad" state
	
	API:
		- get handed an external pixel canvas and damage
		- flush pixel canvas to screen
		- another function to notify screen size changes
*/

struct stui3_module_description STUI3_MODULE_NAME(stui3_module) = {
	.magic = { STUI3_MODULE_DESCRIPTION_MAGIC_0, STUI3_MODULE_DESCRIPTION_MAGIC_1, STUI3_MODULE_DESCRIPTION_MAGIC_2, STUI3_MODULE_DESCRIPTION_MAGIC_3 },
	.minimum_abi = 31,
	.deprecation_abi = ABI_VERSION + 1,
	.name = "drm-kms",
	.description = "Provides a pixel-only rendering backend",
	.symbols = symbols,
	.pointers = pointers,
	.num_exports = sizeof(symbols)/sizeof(*symbols),
	.load_hook = on_load,
	.configure_hook = on_configure,
	.command = command,
	.unload_hook = on_unload,
};

void
pixel_canvas_push_buffer(void *rptr, ...) {
	va_list args;
	struct stui3_pixel_buffer pixbuf;
	struct stui3_buffer_rect *rects;
	unsigned int num_rects;

	va_start(args, rptr);
	pixbuf = va_arg(args, struct stui3_pixel_buffer);
	rects = va_arg(args, struct stui3_buffer_rect *);
	num_rects = va_arg(args, unsigned int);
	va_end(args);

	BLIT_BUFFERS(pixbuf, rects, num_rects);
}

