#ifndef DRM_KMS_GLOBAL_H
#define DRM_KMS_GLOBAL_H

#include "stui3/module.h"

#include "stui3.h"
#include "drm-dev.h"
#include "drm-connector.h"
#include "drm-framebuffer.h"

#define INIT_DRM_KMS STUI3_MODULE_NAME(init_drm_kms)
#define EXIT_DRM_KMS STUI3_MODULE_NAME(exit_drm_kms)
#define MAX_CONNECTORS 64
#define CONNECTORS STUI3_MODULE_NAME(connectors)
#define NUM_CONNECTORS STUI3_MODULE_NAME(num_connectors)
#define MAX_DEVICES 16
#define DEVICES STUI3_MODULE_NAME(devices)
#define NUM_DEVICES STUI3_MODULE_NAME(num_devices)
#define MAX_FRAMEBUFFERS (2*MAX_CONNECTORS)
#define FRAMEBUFFERS STUI3_MODULE_NAME(framebuffers)
#define NUM_FRAMEBUFFERS STUI3_MODULE_NAME(num_framebuffers)
#define ACTIVE_CONNECTORS STUI3_MODULE_NAME(active_connectors)
#define NUM_ACTIVE_CONNECTORS STUI3_MODULE_NAME(num_active_connectors)

extern struct DRM_DEVICE DEVICES[MAX_DEVICES];
extern unsigned int NUM_DEVICES;
extern struct DRM_CONNECTOR CONNECTORS[MAX_CONNECTORS];
extern unsigned int NUM_CONNECTORS;
extern struct DRM_FRAMEBUFFER FRAMEBUFFERS[MAX_FRAMEBUFFERS];
extern unsigned int NUM_FRAMEBUFFERS;
extern unsigned int ACTIVE_CONNECTORS[MAX_CONNECTORS];
extern unsigned int NUM_ACTIVE_CONNECTORS;

int INIT_DRM_KMS();
void EXIT_DRM_KMS();

#endif

