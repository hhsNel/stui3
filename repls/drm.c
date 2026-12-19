#define COMPILE_MODULE_BUILTIN 1
#define COMPILE_MODULE_NAME drm_kms
#include "../modules/drm_kms/global.h"
#include "../modules/drm_kms/canvas.h"
#include "symbols/symbol-table.h"
#include "stui3.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

int main() {
	char buf[2048];
	char arg[64];
	int argi;
	char c;
	uint32_t *mmio_ptr;
	size_t w, h, pitch;
	int ret;
	int n;
	struct stui3_pixel_buffer pixbuf;
	uint32_t i_off, j_off;
	struct stui3_buffer_rect rect;

	(void)arg;
	(void)argi;

	srand(time(NULL));

	init_symbols();
	atexit(shutdown_symbols);

	pixbuf.width = pixbuf.height = pixbuf.pitch = 256;
	pixbuf.pixels = malloc(pixbuf.height * pixbuf.pitch * sizeof(uint32_t));
	if(! pixbuf.pixels) {
		perror("malloc pixbuf.pixels");
		exit(1);
	}
	rect.b_x = rect.e_x = 0;
	rect.e_x = pixbuf.width;
	rect.e_y = pixbuf.height;

	puts("ready");

	while(1) {
		if(! (n=scanf("%2047[^\n]", buf)) || n < 0) exit(1);
		if(! scanf("%c", &c)) exit(1);

#define ERROR() \
	do { puts("error"); continue; } while(0);

		if(strncmp(buf, "help", 4) == 0) {
			puts("init|clean|info|square|exit");
		} else if(strncmp(buf, "init", 4) == 0) {
			ret = INIT_DRM_KMS();
			printf("ok %d\n", ret);
			if(ret >= 0) {
				mmio_ptr = CONNECTORS[ACTIVE_CONNECTORS[0]].fb->mmio_ptr;
				w = CONNECTORS[ACTIVE_CONNECTORS[0]].fb->width;
				h = CONNECTORS[ACTIVE_CONNECTORS[0]].fb->height;
				pitch = CONNECTORS[ACTIVE_CONNECTORS[0]].fb->pitch;
			}
		} else if(strncmp(buf, "clean", 5) == 0) {
			EXIT_DRM_KMS();
			printf("ok\n");
		} else if(strncmp(buf, "info", 4) == 0) {
			puts("ok");
			printf("\twidth: %zu\n", w);
			printf("\theight: %zu\n", h);
			printf("\tpitch: 0x%zx\n", pitch);
			printf("\tmmio_ptr: %p\n", (void *)mmio_ptr);
		} else if(strncmp(buf, "square", 6) == 0) {
			n = rand() % 6;
			switch(n) {
			case 0: i_off = 0; j_off = 8; break;
			case 1: i_off = 0; j_off = 16; break;
			case 2: i_off = 8; j_off = 0; break;
			case 3: i_off = 8; j_off = 16; break;
			case 4: i_off = 16; j_off = 0; break;
			case 5: i_off = 16; j_off = 8; break;
			}
			for(unsigned int i = 0; i < pixbuf.width; ++i) {
				for(unsigned int j = 0; j < pixbuf.height; ++j) {
					pixbuf.pixels[i * pixbuf.pitch + j] = (i & 0xff) << i_off | (j & 0xff) << j_off;
				}
			}
			BLIT_BUFFERS(pixbuf, &rect, 1);
			printf("ok\n");
		} else if(strncmp(buf, "exit", 4) == 0) {
			exit(0);
		} else {
			printf("unknown command: %s\n", buf);
		}
	}
}

