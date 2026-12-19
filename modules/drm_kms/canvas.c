#include "canvas.h"

#include "global.h"
#include "drm-connector.h"
#include <string.h>

#define MIN(A, B) (((A) < (B)) ? (A) : (B))
#define MAX(A, B) (((A) > (B)) ? (A) : (B))

void
BLIT_BUFFERS(struct stui3_pixel_buffer pixbuf, struct stui3_buffer_rect *rects, unsigned int num_rects) {
	unsigned int i, j, k;
	unsigned int x_begin, x_end;
	unsigned int y_begin, y_end;
	struct DRM_CONNECTOR *con;
	struct DRM_FRAMEBUFFER *fb;

	for(i = 0; i < num_rects; ++i) {
		for(j = 0; j < NUM_ACTIVE_CONNECTORS; ++j) {
			con = &CONNECTORS[ACTIVE_CONNECTORS[j]];

			x_begin = MAX(rects[i].b_x, con->displayed_rect.b_x);
			x_end = MIN(rects[i].e_x, con->displayed_rect.e_x);
			y_begin = MAX(rects[i].b_y, con->displayed_rect.b_y);
			y_end = MIN(rects[i].e_y, con->displayed_rect.e_y);

			if(x_begin >= x_end || y_begin >= y_end) {
				continue;
			}

			fb = con->fb;
			for(k = y_begin; k < y_end; ++k) {
				memcpy(fb->mmio_ptr + k*fb->pitch + x_begin,
				pixbuf.pixels + k*pixbuf.pitch + x_begin,
				(x_end - x_begin) * sizeof(uint32_t));
			}
		}
	}
}

