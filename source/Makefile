THEOS ?= $(HOME)/theos
ARCHS = arm64e
TARGET = iphone:clang:16.5:16.0
THEOS_PACKAGE_SCHEME = roothide
FINALPACKAGE = 1
include $(THEOS)/makefiles/common.mk
TOOL_NAME = huad
huad_FILES = Sources/HuaDaemon.m
huad_CFLAGS = -fobjc-arc -Wall -Wextra
huad_FRAMEWORKS = Foundation
huad_CODESIGN_FLAGS = -Sentitlements.plist -Cadhoc
HuaPrefs_CODESIGN_FLAGS = -S -Cadhoc
huad_LDFLAGS = -Wl,-no_adhoc_codesign
huad_INSTALL_PATH = /usr/libexec/hua
BUNDLE_NAME = HuaPrefs
HuaPrefs_FILES = Sources/HuaPrefs.m
HuaPrefs_CFLAGS = -fobjc-arc -Wall -Wextra
HuaPrefs_FRAMEWORKS = UIKit Foundation
HuaPrefs_PRIVATE_FRAMEWORKS = Preferences
HuaPrefs_LDFLAGS = -Wl,-no_adhoc_codesign
HuaPrefs_INSTALL_PATH = /Library/PreferenceBundles
HuaPrefs_RESOURCE_DIRS = Resources
include $(THEOS_MAKE_PATH)/tool.mk
include $(THEOS_MAKE_PATH)/bundle.mk

after-stage::
	chmod 755 $(THEOS_STAGING_DIR)

before-package::
	chmod 755 $(THEOS_STAGING_DIR)/DEBIAN/postinst $(THEOS_STAGING_DIR)/DEBIAN/prerm
