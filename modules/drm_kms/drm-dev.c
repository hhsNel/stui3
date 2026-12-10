#include "drm-dev.h"

#define STUI3_NO_CONTENT_BUFFERS
#include "stui3.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>
#include <stdlib.h>

int
MAKE_DRM_DEV(struct DRM_DEVICE *dd, char *path) {
	struct drm_get_cap cap_req;

	dd->fd = open(path, O_RDWR | O_CLOEXEC);
	if(dd->fd < 0) {
		return -STUI3_EUPSTM;
	}

	memset(&cap_req, 0, sizeof(cap_req));
	cap_req.capability = DRM_CAP_DUMB_BUFFER;
	if(ioctl(dd->fd, DRM_IOCTL_GET_CAP, &cap_req) < 0) {
		close(dd->fd);
		return -STUI3_EUPSTM;
	}
	if(cap_req.value == 0) {
		close(dd->fd);
		return -STUI3_EUPSTM;
	}

	dd->has_master = 0;
	dd->num_saved = 0;

	return 0;
}

void
DEL_DRM_DEV(struct DRM_DEVICE *dd) {
	if(dd->fd < 0) {
		return;
	}

	DROP_MASTER(dd);
	close(dd->fd);
}

int
GET_MASTER(struct DRM_DEVICE *dd) {
	int ret;
	struct drm_mode_card_res res;
	uint32_t *crtcs;
	uint32_t *connectors;
	unsigned int num_crtcs, num_connectors;
	unsigned int i, j, k;
	struct drm_mode_crtc crtc;
	struct drm_mode_get_connector conn;
	uint32_t *encoders;
	struct drm_mode_get_encoder enc;

	if(dd->fd < 0) {
		return -STUI3_EIDATA;
	}
	if(dd->has_master) {
		return 0;
	}

	ret = ioctl(dd->fd, DRM_IOCTL_SET_MASTER, NULL);
	if(ret < 0) {
		return -STUI3_EUPSTM;
	}
	dd->has_master = 1;

	memset(&res, 0, sizeof(res));
	if(ioctl(dd->fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) return 0;
	if(res.count_crtcs == 0) return 0;

	num_crtcs = res.count_crtcs;
	crtcs = malloc(num_crtcs * sizeof(uint32_t));
	if(! crtcs) return 0;
	num_connectors = (res.count_connectors ? res.count_connectors : 1);
	connectors = malloc(num_connectors * sizeof(uint32_t));
	if(! connectors) {
		free(crtcs);
		return 0;
	}
	res.crtc_id_ptr = (uint64_t)(uintptr_t)crtcs;
	res.connector_id_ptr = (uint64_t)(uintptr_t)connectors;
	res.count_encoders = 0;
	if(ioctl(dd->fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) {
		free(crtcs);
		free(connectors);
		return 0;
	}
	if(res.count_crtcs > num_crtcs || res.count_connectors > num_connectors) {
		free(crtcs);
		free(connectors);
		return 0;
	}

	dd->num_saved = 0;
	for(i = 0; i < res.count_crtcs; ++i) {
		if(dd->num_saved == DRM_DEV_MAX_SAVED) break;

		memset(&crtc, 0, sizeof(crtc));
		crtc.crtc_id = crtcs[i];
		if(ioctl(dd->fd, DRM_IOCTL_MODE_GETCRTC, &crtc) < 0) {
			continue;
		}
		if(! crtc.mode_valid || crtc.fb_id == 0) continue;

		dd->original_crtcs[dd->num_saved] = crtc;
		dd->original_connectors[dd->num_saved] = 0;
		for(j = 0; j < res.count_connectors; ++j) {
			memset(&conn, 0, sizeof(conn));
			conn.connector_id = connectors[j];
			if(ioctl(dd->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0) {
				continue;
			}
			if(conn.count_encoders == 0) continue;

			encoders = malloc(conn.count_encoders * sizeof(uint32_t));
			if(! encoders) {
				continue;
			}
			conn.encoders_ptr = (uint64_t)(uintptr_t)encoders;
			conn.count_modes = 0;
			conn.count_props = 0;
			if(ioctl(dd->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0) {
				free(encoders);
				continue;
			}

			for(k = 0; k < conn.count_encoders; ++k) {
				memset(&enc, 0, sizeof(enc));
				enc.encoder_id = encoders[k];
				if(ioctl(dd->fd, DRM_IOCTL_MODE_GETENCODER, &enc) < 0) {
					free(encoders);
					continue;
				}
				if(enc.crtc_id == crtc.crtc_id) {
					dd->original_connectors[dd->num_saved] = connectors[j];
					break;
				}
			}
			free(encoders);
			if(dd->original_connectors[dd->num_saved]) break;
		}
		if(dd->original_connectors[dd->num_saved]) {
			++dd->num_saved;
		}
	}

	free(crtcs);
	free(connectors);
	return 0;
}

void
DROP_MASTER(struct DRM_DEVICE *dd) {
	unsigned int i;
	int ret;

	if(dd->fd < 0 || !dd->has_master) {
		return;
	}

	for(i = 0; i < dd->num_saved; ++i) {
		dd->original_crtcs[i].set_connectors_ptr = (uint64_t)(uintptr_t)&dd->original_connectors[i];
		dd->original_crtcs[i].count_connectors = 1;
		ioctl(dd->fd, DRM_IOCTL_MODE_SETCRTC, &dd->original_crtcs[i]);
	}

	ret = ioctl(dd->fd, DRM_IOCTL_DROP_MASTER, NULL);
	if(ret >= 0) {
		dd->has_master = 0;
	}
}

