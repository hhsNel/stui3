#ifndef DRM_KMS_FRAMEBUFFER_H
#define DRM_KMS_FRAMEBUFFER_H

#include "stui3/module.h"

#include "drm-dev.h"
#include "stui3.h"

#include <drm/drm.h>
#include <stdint.h>

#define DRM_FRAMEBUFFER STUI3_MODULE_NAME(drm_framebuffer)
#define INIT_FRAMEBUFFER STUI3_MODULE_NAME(init_framebuffer)
#define DEL_FRAMEBUFFER STUI3_MODULE_NAME(del_framebuffer)

struct DRM_FRAMEBUFFER {
	struct DRM_DEVICE *dev;
	uint32_t fb_id;
	uint32_t gem_handle;

	uint32_t *mmio_ptr;
	size_t mmio_sz;
	stui3_cbsz width, height;
	size_t pitch;
};

int INIT_FRAMEBUFFER(struct DRM_FRAMEBUFFER *fb, struct DRM_DEVICE *dd, stui3_cbsz x, stui3_cbsz y);
void DEL_FRAMEBUFFER(struct DRM_FRAMEBUFFER *fb);

#endif

