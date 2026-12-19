#include "global.h"

#include <linux/limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#define SCANNED_DEVS 64

struct DRM_DEVICE DEVICES[MAX_DEVICES];
unsigned int NUM_DEVICES;
struct DRM_CONNECTOR CONNECTORS[MAX_CONNECTORS];
unsigned int NUM_CONNECTORS;
struct DRM_FRAMEBUFFER FRAMEBUFFERS[MAX_FRAMEBUFFERS];
unsigned int NUM_FRAMEBUFFERS;
unsigned int ACTIVE_CONNECTORS[MAX_CONNECTORS];
unsigned int NUM_ACTIVE_CONNECTORS;

static int connector_set_preferred_crtc(unsigned int i);

int
INIT_DRM_KMS() {
	unsigned int i, j;
	char path_buf[PATH_MAX];
	struct drm_mode_card_res res_req;
	uint32_t *connectors;
	int kill_device;

	NUM_DEVICES = 0;
	NUM_CONNECTORS = 0;
	NUM_FRAMEBUFFERS = 0;
	NUM_ACTIVE_CONNECTORS = 0;

	for(i = 0; i < SCANNED_DEVS; ++i) {
		if(NUM_DEVICES == MAX_DEVICES) break;

		snprintf(path_buf, sizeof(path_buf), "/dev/dri/card%u", i);
		if(MAKE_DRM_DEV(&DEVICES[NUM_DEVICES], path_buf) < 0) {
			continue;
		}
		++NUM_DEVICES;

		memset(&res_req, 0, sizeof(res_req));
		if(ioctl(DEVICES[NUM_DEVICES-1].fd, DRM_IOCTL_MODE_GETRESOURCES, &res_req) < 0) {
			continue;
		}

		if(res_req.count_connectors == 0) {
			continue;
		}
		connectors = malloc(res_req.count_connectors * sizeof(uint32_t));
		if(! connectors) {
			continue;
		}
		res_req.connector_id_ptr = (uint64_t)(uintptr_t)connectors;
		res_req.count_encoders = 0;
		res_req.count_fbs = 0;
		res_req.count_crtcs = 0;
		if(ioctl(DEVICES[NUM_DEVICES-1].fd, DRM_IOCTL_MODE_GETRESOURCES, &res_req) < 0) {
			free(connectors);
			continue;
		}
		kill_device = 1;
		for(j = 0; j < res_req.count_connectors; ++j) {
			if(NUM_CONNECTORS == MAX_CONNECTORS) break;

			if(INIT_CONNECTOR(&CONNECTORS[NUM_CONNECTORS], &DEVICES[NUM_DEVICES-1], connectors[j]) < 0) {
				continue;
			}
			kill_device = 0;
			++NUM_CONNECTORS;
		}
		if(kill_device) {
			free(connectors);
			--NUM_DEVICES;
			DEL_DRM_DEV(&DEVICES[NUM_DEVICES]);
			continue;
		}
		if(NUM_CONNECTORS == MAX_CONNECTORS) break;
		free(connectors);
	}

	for(i = 0; i < NUM_CONNECTORS; ++i) {
		if(CONNECTORS[i].available) {
			if(GET_MASTER(CONNECTORS[i].dev) < 0) {
				continue;
			}

			if(connector_set_preferred_crtc(i) < 0) {
				continue;
			}

			CONNECTORS[i].displayed_rect.b_x = CONNECTORS[i].displayed_rect.b_y = 0;
			CONNECTORS[i].displayed_rect.e_x = CONNECTORS[i].fb->width;
			CONNECTORS[i].displayed_rect.e_y = CONNECTORS[i].fb->height;
			ACTIVE_CONNECTORS[NUM_ACTIVE_CONNECTORS] = i;
			++NUM_ACTIVE_CONNECTORS;
			if(NUM_ACTIVE_CONNECTORS == MAX_CONNECTORS) break;
		}
	}

	if(NUM_ACTIVE_CONNECTORS == 0) return -STUI3_ENOENT;

	return 0;
}

void EXIT_DRM_KMS() {
	unsigned int i;

	for(i = 0; i < NUM_DEVICES; ++i) {
		DROP_MASTER(&DEVICES[i]);
	}

	for(i = 0; i < NUM_FRAMEBUFFERS; ++i) {
		DEL_FRAMEBUFFER(&FRAMEBUFFERS[i]);
	}

	for(i = 0; i < NUM_DEVICES; ++i) {
		DEL_DRM_DEV(&DEVICES[i]);
	}

	NUM_DEVICES = NUM_FRAMEBUFFERS = NUM_CONNECTORS = NUM_ACTIVE_CONNECTORS = 0;
}

static int connector_set_preferred_crtc(unsigned int i) {
	int64_t ret;
	struct drm_mode_crtc crtc;

	if(NUM_FRAMEBUFFERS == MAX_FRAMEBUFFERS) {
		return -STUI3_ELIMIT;
	}

	if((ret = CONNECTOR_FIND_CRTC(&CONNECTORS[i])) < 0) {
		return ret;
	}
	CONNECTORS[i].crtc_id = ret;
	if((ret = CONNECTOR_PREFER_MODE(&CONNECTORS[i])) < 0) {
		return ret;
	}

	if((ret = INIT_FRAMEBUFFER(&FRAMEBUFFERS[NUM_FRAMEBUFFERS], CONNECTORS[i].dev, CONNECTORS[i].mode.hdisplay, CONNECTORS[i].mode.vdisplay)) < 0) {
		return ret;
	}
	++NUM_FRAMEBUFFERS;

	memset(&crtc, 0, sizeof(crtc));
	crtc.crtc_id = CONNECTORS[i].crtc_id;
	crtc.fb_id = FRAMEBUFFERS[NUM_FRAMEBUFFERS-1].fb_id;
	crtc.set_connectors_ptr = (uint64_t)(uintptr_t)&CONNECTORS[i].connector_id;
	crtc.count_connectors = 1;
	crtc.mode_valid = 1;
	crtc.mode = CONNECTORS[i].mode;
	if(ioctl(CONNECTORS[i].dev->fd, DRM_IOCTL_MODE_SETCRTC, &crtc) < 0) {
		--NUM_FRAMEBUFFERS;
		DEL_FRAMEBUFFER(&FRAMEBUFFERS[NUM_FRAMEBUFFERS]);
		return -STUI3_EUPSTM;
	}

	CONNECTORS[i].fb = &FRAMEBUFFERS[NUM_FRAMEBUFFERS-1];
	return 0;
}

