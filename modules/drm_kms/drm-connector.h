#ifndef DRM_KMS_CONNECTOR_H
#define DRM_KMS_CONNECTOR_H

#include "stui3/module.h"

#include "stui3.h"
#include "drm-dev.h"
#include "drm-framebuffer.h"
#include <stdint.h>
#include <sys/types.h>
#include <drm/drm.h>

#define DRM_CONNECTOR STUI3_MODULE_NAME(drm_connector)
#define INIT_CONNECTOR STUI3_MODULE_NAME(init_connector)
#define CONNECTOR_MODES STUI3_MODULE_NAME(connector_modes)
#define RECHECK_CONNECTOR STUI3_MODULE_NAME(recheck_connector)
#define CONNECTOR_FIND_CRTC STUI3_MODULE_NAME(connector_find_crtc)
#define CONNECTOR_PREFER_MODE STUI3_MODULE_NAME(connector_prefer_mode)
#define CONNECTOR_SET_CRTC STUI3_MODULE_NAME(connector_set_crtc)

struct DRM_CONNECTOR {
	struct DRM_DEVICE *dev;
	uint32_t connector_id;
	uint32_t encoder_id;
	uint32_t crtc_id;
	int available;
	struct drm_mode_modeinfo mode;
	struct DRM_FRAMEBUFFER *fb;
	struct stui3_buffer_rect displayed_rect;
};

int INIT_CONNECTOR(struct DRM_CONNECTOR *conn, struct DRM_DEVICE *dd, uint32_t connector_id);
ssize_t CONNECTOR_MODES(struct DRM_CONNECTOR *conn, struct drm_mode_modeinfo *modes, size_t num_modes);
int RECHECK_CONNECTOR(struct DRM_CONNECTOR *conn);
int64_t CONNECTOR_FIND_CRTC(struct DRM_CONNECTOR *conn);
int CONNECTOR_PREFER_MODE(struct DRM_CONNECTOR *conn);

#endif

