#ifndef DRM_KMS_CANVAS_H
#define DRM_KMS_CANVAS_H

#include "stui3/module.h"

#include "stui3.h"

#define BLIT_BUFFERS STUI3_MODULE_NAME(blit_buffers)

void BLIT_BUFFERS(struct stui3_pixel_buffer, struct stui3_buffer_rect *rects, unsigned int num_rects);

#endif

