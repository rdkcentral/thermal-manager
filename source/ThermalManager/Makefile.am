##########################################################################
# If not stated otherwise in this file or this component's LICENSE
# file the following copyright and licenses apply:
#
# Copyright 2020 Comcast Cable Communications Management, LLC
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
##########################################################################

AM_CFLAGS = -D_ANSC_LINUX
AM_CFLAGS += -D_ANSC_USER
AM_CFLAGS += -D_TIME_BITS=64
AM_LDFLAGS = -lccsp_common
AM_LDFLAGS +=

AM_LDFLAGS += -lulog
AM_CPPFLAGS = -Wall -Werror
ACLOCAL_AMFLAGS = -I m4
hardware_platform = i686-linux-gnu
bin_PROGRAMS = rdkthermalmanager
rdkthermalmanager_CPPFLAGS = -I$(top_srcdir)/../hal/include                          \
        -I$(top_srcdir)/../CcspCommonLibrary/source/cosa/include/                  \
        -I$(top_srcdir)/../CcspCommonLibrary/source/ccsp/components/include/       \
        -I${PKG_CONFIG_SYSROOT_DIR}$(includedir)/rbus                              \
        -I$(top_srcdir)/source/TR-181/middle_layer_src $(CPPFLAGS)

rdkthermalmanager_DEPENDENCIES= \
    $(EXTRA_DEPENDENCIES) \
    ${top_builddir}/source/TR-181/middle_layer_src/libthermalmanager_middle_layer_src.la

rdkthermalmanager_CFLAGS = $(SYSTEMD_CFLAGS) $(NONROOT_CFLAGS)
rdkthermalmanager_SOURCES = thermal_manager.c thermal_manager_sm.c thermal_manager_utils.c thermal_manager_dbus_utils.c
rdkthermalmanager_LDFLAGS = -lccsp_common -lrdkloggers $(DBUS_LIBS) $(SYSTEMD_LDFLAGS) -lhal_platform -lrbus
rdkthermalmanager_LDADD =  $(rdkthermalmanager_DEPENDENCIES)
