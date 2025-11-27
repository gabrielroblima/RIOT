# TinyContainer
#
#  Copyright (C) 2025 Orange
#
# This file is subject to the terms and conditions of the GNU Lesser
# General Public License v2.1. See the file LICENSE in the top level
# directory for more details.

PKG_NAME    = cs4wamr
PKG_URL     = https://github.com/Orange-OpenSource/cs4wamr
PKG_VERSION = a8dc0dbaefc3402703dc6232a4b02837ab26fe18
PKG_LICENSE = MIT

include $(RIOTBASE)/pkg/pkg.mk

all:
	# It seems required to create the module package directory to avoid
	# having a post-build complaint about an unknown module.
	mkdir -p $(PKG_BUILD_DIR)
