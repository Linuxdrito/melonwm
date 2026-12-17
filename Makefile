PREFIX ?= /usr/local
DESTDIR ?=
ASAN ?= 0
CC ?= cc
PKG_CONFIG ?= pkg-config
WAYLAND_SCANNER ?= wayland-scanner
STRIP ?= strip

VERSION_NUM := 0.19.15
VERSION := $(VERSION_NUM)

OBJDIR := build
.DEFAULT_GOAL := all

OPTFLAGS ?= -O3 -flto -march=native
BASE_LDFLAGS := $(filter -flto%,$(OPTFLAGS))

USE_MOLD ?= 1
ifeq ($(USE_MOLD),1)
ifneq ($(shell command -v mold 2>/dev/null),)
BASE_LDFLAGS += -fuse-ld=mold
endif
endif

BASE_CFLAGS := -g $(OPTFLAGS) -U_FORTIFY_SOURCE -Wno-unused-function -Wno-unused-parameter -DWLR_USE_UNSTABLE -D_POSIX_C_SOURCE=200809L
MELONWC_CFLAGS := $(BASE_CFLAGS) -Wno-unused-result -DVERSION=\"$(VERSION)\"
MMSG_CFLAGS := $(BASE_CFLAGS)

ifeq ($(shell $(PKG_CONFIG) --exists scenefx-0.5 && echo 1),1)
MELONWC_CFLAGS += -DMELONWC_SCENEFX
endif

MELONWC_LDFLAGS :=
ifeq ($(ASAN),1)
MELONWC_CFLAGS += -fsanitize=address -fno-omit-frame-pointer -fno-optimize-sibling-calls
MELONWC_LDFLAGS += -fsanitize=address
endif

INCLUDES := -I. -Iinclude -I$(OBJDIR)

MELONWC_PKGS := libdrm "wayland-server >= 1.23.1" "wlroots-0.20 >= 0.20.0" xkbcommon "libinput >= 1.27.1" wayland-client libpcre2-8 "scenefx-0.5 >= 0.5.0" pixman-1 libcjson pangocairo glesv2
MELONWC_CFLAGS += $(shell $(PKG_CONFIG) --cflags $(MELONWC_PKGS))
MELONWC_LIBS := -lm $(shell $(PKG_CONFIG) --libs $(MELONWC_PKGS))

MMSG_PKGS := wayland-client "wlroots-0.20 >= 0.20.0" libpcre2-8
MMSG_CFLAGS += $(shell $(PKG_CONFIG) --cflags $(MMSG_PKGS))
MMSG_LIBS := $(shell $(PKG_CONFIG) --libs $(MMSG_PKGS))

WL_PROTO_DIR := $(shell $(PKG_CONFIG) --variable=pkgdatadir wayland-protocols)

PROTO_XMLS := \
	$(WL_PROTO_DIR)/stable/xdg-shell/xdg-shell.xml \
	$(WL_PROTO_DIR)/unstable/pointer-constraints/pointer-constraints-unstable-v1.xml \
	$(WL_PROTO_DIR)/unstable/xdg-output/xdg-output-unstable-v1.xml \
	$(WL_PROTO_DIR)/staging/cursor-shape/cursor-shape-v1.xml \
	$(WL_PROTO_DIR)/stable/tablet/tablet-v2.xml \
	$(WL_PROTO_DIR)/staging/ext-image-copy-capture/ext-image-copy-capture-v1.xml \
	$(WL_PROTO_DIR)/staging/ext-image-capture-source/ext-image-capture-source-v1.xml \
	$(WL_PROTO_DIR)/staging/ext-foreign-toplevel-list/ext-foreign-toplevel-list-v1.xml \
	$(WL_PROTO_DIR)/staging/ext-workspace/ext-workspace-v1.xml \
	$(WL_PROTO_DIR)/staging/tearing-control/tearing-control-v1.xml \
	protocols/wlr-foreign-toplevel-management-unstable-v1.xml \
	protocols/wlr-layer-shell-unstable-v1.xml \
	protocols/wlr-output-power-management-unstable-v1.xml

PROTO_NAMES := $(foreach x,$(PROTO_XMLS),$(basename $(notdir $(x))))
PROTO_HDRS := $(foreach n,$(PROTO_NAMES),$(OBJDIR)/$(n)-protocol.h)
PROTO_SRCS := $(foreach n,$(PROTO_NAMES),$(OBJDIR)/$(n)-protocol.c)

define PROTO_RULE
$(OBJDIR)/$(basename $(notdir $(1)))-protocol.h $(OBJDIR)/$(basename $(notdir $(1)))-protocol.c &: $(1)
	@mkdir -p $(OBJDIR)
	$$(WAYLAND_SCANNER) server-header $$< $(OBJDIR)/$(basename $(notdir $(1)))-protocol.h
	$$(WAYLAND_SCANNER) private-code $$< $(OBJDIR)/$(basename $(notdir $(1)))-protocol.c
endef
$(foreach x,$(PROTO_XMLS),$(eval $(call PROTO_RULE,$(x))))

MELONWC_SRC := $(shell find src -name '*.c')
MELONWC_OBJ := $(patsubst src/%.c,$(OBJDIR)/melonwc/src/%.o,$(MELONWC_SRC)) $(patsubst $(OBJDIR)/%.c,$(OBJDIR)/melonwc/%.o,$(PROTO_SRCS))
MMSG_SRC := mmsg/mmsg.c src/common/log.c src/common/util.c
MMSG_OBJ := $(patsubst %.c,$(OBJDIR)/mmsg-obj/%.o,$(MMSG_SRC)) $(patsubst $(OBJDIR)/%.c,$(OBJDIR)/mmsg-obj/proto/%.o,$(PROTO_SRCS))

all: $(OBJDIR)/melon $(OBJDIR)/mmsg

$(OBJDIR)/melon: $(MELONWC_OBJ)
	$(CC) $(LDFLAGS) $(BASE_LDFLAGS) $(MELONWC_LDFLAGS) -o $@ $(MELONWC_OBJ) $(MELONWC_LIBS)
	$(STRIP) $@

$(OBJDIR)/mmsg: $(MMSG_OBJ)
	$(CC) $(LDFLAGS) $(BASE_LDFLAGS) -o $@ $(MMSG_OBJ) $(MMSG_LIBS)
	$(STRIP) $@

$(OBJDIR)/melonwc/src/%.o: src/%.c $(PROTO_HDRS)
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDES) $(MELONWC_CFLAGS) -MMD -MP -c $< -o $@

$(OBJDIR)/melonwc/%.o: $(OBJDIR)/%.c $(PROTO_HDRS)
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDES) $(MELONWC_CFLAGS) -MMD -MP -c $< -o $@

$(OBJDIR)/mmsg-obj/proto/%.o: $(OBJDIR)/%.c $(PROTO_HDRS)
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDES) $(MMSG_CFLAGS) -MMD -MP -c $< -o $@

$(OBJDIR)/mmsg-obj/%.o: %.c $(PROTO_HDRS)
	@mkdir -p $(dir $@)
	$(CC) $(INCLUDES) $(MMSG_CFLAGS) -MMD -MP -c $< -o $@

install: all
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(OBJDIR)/melon $(OBJDIR)/mmsg $(DESTDIR)$(PREFIX)/bin/
	install -d $(DESTDIR)$(PREFIX)/share/wayland-sessions $(DESTDIR)$(PREFIX)/share/xdg-desktop-portal
	install -m 644 assets/melonwc.desktop $(DESTDIR)$(PREFIX)/share/wayland-sessions/
	install -m 644 assets/melonwc-portals.conf $(DESTDIR)$(PREFIX)/share/xdg-desktop-portal/
	install -d $(DESTDIR)$(PREFIX)/lib/systemd/user
	install -m 644 assets/melonwc-session.target $(DESTDIR)$(PREFIX)/lib/systemd/user/

clean:
	find $(OBJDIR) -name '*.o' -exec rm -f {} + 2>/dev/null; \
	find $(OBJDIR) -name '*.d' -exec rm -f {} + 2>/dev/null; \
	rm -f $(OBJDIR)/melon $(OBJDIR)/mmsg $(PROTO_HDRS) $(PROTO_SRCS)

.PHONY: all install clean

-include $(shell find $(OBJDIR) -name '*.d' 2>/dev/null)
