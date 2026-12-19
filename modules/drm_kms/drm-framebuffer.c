#include "drm-framebuffer.h"

#define STUI3_NO_CONTENT_BUFFERS
#include "stui3.h"
#include "drm-dev.h"

#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <drm/drm_fourcc.h>
#include <sys/mman.h>
#include <string.h>
#include <sys/ioctl.h>

int
INIT_FRAMEBUFFER(struct DRM_FRAMEBUFFER *fb, struct DRM_DEVICE *dd, stui3_cbsz x, stui3_cbsz y) {
	struct drm_mode_create_dumb creat_req;
	struct drm_mode_fb_cmd2 fb2_req;
	struct drm_mode_fb_cmd fb1_req;
	struct drm_mode_map_dumb map_req;
	struct drm_mode_destroy_dumb destroy_req;

	memset(&creat_req, 0, sizeof(creat_req));
	creat_req.width = x;
	creat_req.height = y;
	creat_req.bpp = 32;
	if(ioctl(dd->fd, DRM_IOCTL_MODE_CREATE_DUMB, &creat_req) < 0) {
		return -STUI3_EUPSTM;
	}

	fb->dev = dd;
	fb->gem_handle = creat_req.handle;
	fb->mmio_sz = creat_req.size;
	fb->width = x;
	fb->height = y;
	fb->pitch = creat_req.pitch / sizeof(uint32_t);

	memset(&fb2_req, 0, sizeof(fb2_req));
	fb2_req.width = x;
	fb2_req.height = y;
	fb2_req.pixel_format = DRM_FORMAT_XRGB8888;
	fb2_req.handles[0] = fb->gem_handle;
	fb2_req.pitches[0] = creat_req.pitch;
	fb2_req.offsets[0] = 0;
	if(ioctl(dd->fd, DRM_IOCTL_MODE_ADDFB2, &fb2_req) >= 0) {
		fb->fb_id = fb2_req.fb_id;
	} else {
		memset(&fb1_req, 0, sizeof(fb1_req));
		fb1_req.width = x;
		fb1_req.height = y;
		fb1_req.pitch = creat_req.pitch;
		fb1_req.bpp = 32;
		fb1_req.depth = 24;
		fb1_req.handle = fb->gem_handle;

		if(ioctl(dd->fd, DRM_IOCTL_MODE_ADDFB, &fb1_req) < 0) {
			goto err_destroy_dumb;
		}
		fb->fb_id = fb1_req.fb_id;
	}

	memset(&map_req, 0, sizeof(map_req));
	map_req.handle = fb->gem_handle;
	if(ioctl(dd->fd, DRM_IOCTL_MODE_MAP_DUMB, &map_req) < 0) {
		goto err_rmfb;
	}

	fb->mmio_ptr = mmap(NULL, fb->mmio_sz, PROT_READ | PROT_WRITE, MAP_SHARED, dd->fd, map_req.offset);
	if(fb->mmio_ptr == MAP_FAILED) {
		goto err_rmfb;
	}
	

	return 0;

err_rmfb:
	ioctl(dd->fd, DRM_IOCTL_MODE_RMFB, &fb->fb_id);
err_destroy_dumb:
	memset(&destroy_req, 0, sizeof(destroy_req));
	destroy_req.handle = fb->gem_handle;
	ioctl(dd->fd, DRM_IOCTL_MODE_DESTROY_DUMB, &destroy_req);
	return -STUI3_EUPSTM;
}

void
DEL_FRAMEBUFFER(struct DRM_FRAMEBUFFER *fb) {
	struct drm_mode_destroy_dumb destroy_req;

	munmap(fb->mmio_ptr, fb->mmio_sz);

	ioctl(fb->dev->fd, DRM_IOCTL_MODE_RMFB, &fb->fb_id);

	memset(&destroy_req, 0, sizeof(destroy_req));
	destroy_req.handle = fb->gem_handle;
	ioctl(fb->dev->fd, DRM_IOCTL_MODE_DESTROY_DUMB, &destroy_req);
}

