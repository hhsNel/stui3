#include "drm-connector.h"

#define STUI3_NO_CONTENT_BUFFERS
#include "stui3.h"

#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>

/* libdrm? */
#define DRM_MODE_CONNECTED 1

#define MIN(A, B) (((A) < (B)) ? (A) : (B))

int
INIT_CONNECTOR(struct DRM_CONNECTOR *conn, struct DRM_DEVICE *dd, uint32_t connector_id) {
	int ret;

	conn->dev = dd;
	conn->connector_id = connector_id;

	if((ret = RECHECK_CONNECTOR(conn)) < 0) return ret;

	return 0;
}

ssize_t
CONNECTOR_MODES(struct DRM_CONNECTOR *conn, struct drm_mode_modeinfo *modes, size_t num_modes) {
	struct drm_mode_get_connector conn_req;
	struct drm_mode_modeinfo *a_modes;
	size_t num;

	memset(&conn_req, 0, sizeof(conn_req));
	conn_req.connector_id = conn->connector_id;
	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn_req) < 0) {
		return -STUI3_EUPSTM;
	}

	if(conn_req.count_modes == 0) return 0;
	a_modes = malloc(conn_req.count_modes * sizeof(struct drm_mode_modeinfo));
	if(! a_modes) {
		return -STUI3_EUPSTM;
	}
	conn_req.modes_ptr = (uint64_t)(uintptr_t)a_modes;
	conn_req.count_encoders = 0;
	conn_req.count_props = 0;

	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn_req) < 0) {
		free(a_modes);
		return -STUI3_EUPSTM;
	}

	num = MIN(num_modes, conn_req.count_modes);
	memcpy(modes, a_modes, num * sizeof(struct drm_mode_modeinfo));
	free(a_modes);
	return num;
}

int
RECHECK_CONNECTOR(struct DRM_CONNECTOR *conn) {
	struct drm_mode_get_connector conn_req;

	memset(&conn_req, 0,sizeof(conn_req));
	conn_req.connector_id = conn->connector_id;
	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn_req) < 0) {
		return -STUI3_EUPSTM;
	}

	conn->encoder_id = conn_req.encoder_id;
	conn->available = (conn_req.connection == DRM_MODE_CONNECTED && conn_req.count_modes != 0);

	return 0;
}

int64_t
CONNECTOR_FIND_CRTC(struct DRM_CONNECTOR *conn) {
	struct drm_mode_get_connector conn_req;
	struct drm_mode_get_encoder enc_req;
	struct drm_mode_card_res res_req;
	uint32_t *encoders;
	uint32_t *crtcs;
	unsigned int num_encoders;
	unsigned int i, j;
	uint32_t crtc;

	if(conn->encoder_id) {
		memset(&enc_req, 0, sizeof(enc_req));
		enc_req.encoder_id = conn->encoder_id;
		if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETENCODER, &enc_req) >= 0) {
			if(enc_req.crtc_id){
				return enc_req.crtc_id;
			}
		}
	}

	memset(&conn_req, 0, sizeof(conn_req));
	conn_req.connector_id = conn->connector_id;
	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn_req) < 0) {
		return -STUI3_EUPSTM;
	}
	if(conn_req.count_encoders == 0) {
		return -STUI3_ENOENT;
	}

	do {
		num_encoders = conn_req.count_encoders;
		encoders = malloc(num_encoders * sizeof(uint32_t));
		if(! encoders) {
			return -STUI3_EUPSTM;
		}
		conn_req.encoders_ptr = (uint64_t)(uintptr_t)encoders;
		conn_req.count_modes = 0;
		conn_req.count_props = 0;
		if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn_req) < 0) {
			free(encoders);
			return -STUI3_EUPSTM;
		}

		if(conn_req.count_encoders > num_encoders) free(encoders);
	} while(conn_req.count_encoders > num_encoders);

	memset(&res_req, 0, sizeof(res_req));
	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETRESOURCES, &res_req) < 0) {
		free(encoders);
		return -STUI3_EUPSTM;
	}
	if(res_req.count_crtcs == 0) {
		free(encoders);
		return -STUI3_EUPSTM;
	}

	crtcs = malloc(res_req.count_crtcs * sizeof(uint32_t));
	if(! crtcs) {
		free(encoders);
		return -STUI3_EUPSTM;
	}
	res_req.crtc_id_ptr = (uint64_t)(uintptr_t)crtcs;
	res_req.count_connectors = 0;
	res_req.count_encoders = 0;
	res_req.count_fbs = 0;
	if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETRESOURCES, &res_req) < 0) {
		free(encoders);
		free(crtcs);
		return -STUI3_EUPSTM;
	}

	for(i = 0; i < conn_req.count_encoders; ++i) {
		memset(&enc_req, 0, sizeof(enc_req));
		enc_req.encoder_id = encoders[i];
		if(ioctl(conn->dev->fd, DRM_IOCTL_MODE_GETENCODER, &enc_req) >= 0) {
			for(j = 0; j < MIN(res_req.count_crtcs, 32); ++j) {
				/* TODO: skip if already used by another active connector */
				if(enc_req.possible_crtcs & (1 << j)){
					free(encoders);
					crtc = crtcs[j];
					free(crtcs);
					return crtc;
				}
			}
		}
	}

	free(encoders);
	free(crtcs);
	return -STUI3_ENOENT;
}

int
CONNECTOR_PREFER_MODE(struct DRM_CONNECTOR *conn) {
	struct drm_mode_modeinfo modes[64];
	ssize_t num;
	unsigned int preferred;
	unsigned int i;

	num = CONNECTOR_MODES(conn, modes, sizeof(modes)/sizeof(*modes));
	if(num < 0) {
		return num;
	}
	if(num == 0) {
		return -STUI3_ENOENT;
	}

	preferred = 0;
	for(i = 1; i < num; ++i) {
		if(modes[i].type & DRM_MODE_TYPE_PREFERRED) {
			preferred = i;
			break;
		}
		/* higher res */
		if(modes[i].hdisplay * modes[i].vdisplay > modes[preferred].hdisplay * modes[preferred].vdisplay) {
			preferred = i;
		}
	}

	conn->mode = modes[preferred];
	return 0;
}

