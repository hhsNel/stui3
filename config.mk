DEBUG ?= 1

# builtin | module | off
$(eval $(call MODULE,dummy,module))
$(eval $(call MODULE,dummy2,module))

$(eval $(call MODULE,dynlog,builtin))
$(eval $(call MODULE,drm_kms,builtin))

