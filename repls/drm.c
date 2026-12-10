#define COMPILE_MODULE_BUILTIN 1
#define COMPILE_MODULE_NAME drm_kms
#include "../modules/drm_kms/global.h"
#include "symbols/symbol-table.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main() {
	char buf[2048];
	char arg[64];
	int argi;
	char c;
	uint32_t *mmio_ptr;
	size_t w, h, pitch;
	int ret;

	(void)arg;
	(void)argi;

	init_symbols();
	atexit(shutdown_symbols);

	puts("ready");

	while(1) {
		if(scanf("%2047[^\n]", buf) <= 0) exit(1);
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
			for(unsigned int i = 256; i < 512; ++i) {
				for(unsigned int j = 256; j < 512; ++j) {
					mmio_ptr[i * pitch/4 + j] = (i & 0xff) << 8 | (j & 0xff);
				}
			}
			printf("ok\n");
		} else if(strncmp(buf, "exit", 4) == 0) {
			exit(0);
		} else {
			printf("unknown command: %s\n", buf);
		}
	}
}

