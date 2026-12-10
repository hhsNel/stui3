#ifndef DRM_KMS_DRM_DEV_H
#define DRM_KMS_DRM_DEV_H

#include "stui3/module.h"

#include <drm/drm.h>
#include <stdint.h>

#define DRM_DEVICE STUI3_MODULE_NAME(drm_device)
#define MAKE_DRM_DEV STUI3_MODULE_NAME(make_drm_dev)
#define DEL_DRM_DEV STUI3_MODULE_NAME(del_drm_dev)
#define GET_MASTER STUI3_MODULE_NAME(get_master)
#define DROP_MASTER STUI3_MODULE_NAME(drop_master)

#define DRM_DEV_MAX_SAVED 16

struct DRM_DEVICE {
	int fd;
	int has_master;

	struct drm_mode_crtc original_crtcs[DRM_DEV_MAX_SAVED];
	uint32_t original_connectors[DRM_DEV_MAX_SAVED];
	unsigned int num_saved;
};

int MAKE_DRM_DEV(struct DRM_DEVICE *dd, char *path);
void DEL_DRM_DEV(struct DRM_DEVICE *dd);
int GET_MASTER(struct DRM_DEVICE *dd);
void DROP_MASTER(struct DRM_DEVICE *dd);

#endif

