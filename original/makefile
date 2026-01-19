# GNU make compatible

MAKEDIR=$(CURDIR)
MKFROOT=$(MAKEDIR)/../../mkf

# Include any user defined settings.
# (hint: This is a good way to set TARGET)
-include makefile.user

include $(MKFROOT)/defines.mkf
include $(MKFROOT)/targets.mkf

# ?= means only set if undefined
MAINMAKEFILE ?= build.mkf
include $(MAINMAKEFILE)

include $(MKFROOT)/rules.mkf
