# SPDX-License-Identifier: GPL-3.0-or-later
CC = clang
CFLAGS = -O2 -std=c11 -ffp-contract=off -Wall -Wextra -Wno-unused-function -Wno-unused-parameter
CPPFLAGS = -Icore -Izoom -D__fp16=_Float16
PROGRAM = build/flick
ZOOM = valve spring63 brown tapeplus verb trem ht spring42 harm42
HEADERS = $(wildcard */*.h) $(wildcard */*.inc)
SOURCES = host/render.c host/tonex.c host/pocket.c host/spark.c pocketflick/flick.c spark-mini/f63.c spark-mini/flick_delay.c
OBJECTS = $(addprefix build/,$(addsuffix .o,$(ZOOM)))

.PHONY: all test
all: $(PROGRAM)

build:
	mkdir -p $@

define voice
build/$(1).o: host/zoom.c $(HEADERS) | build
	$$(CC) $$(CPPFLAGS) $$(CFLAGS) -DENTRY=$(1) -DVOICE='"$(2).h"' -c $$< -o $$@
endef
$(eval $(call voice,valve,valveecho))
$(eval $(call voice,spring63,spring63))
$(eval $(call voice,brown,brown61))
$(eval $(call voice,tapeplus,tapeplus))
$(eval $(call voice,verb,verb))
$(eval $(call voice,trem,trem))
$(eval $(call voice,ht,zoom))
$(eval $(call voice,spring42,spring))
$(eval $(call voice,harm42,harm))

$(PROGRAM): $(SOURCES) $(HEADERS) $(OBJECTS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(OBJECTS) -lm -o $@

build/check: tests/check.c $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $< -lm -o $@

test: $(PROGRAM) build/check
	./build/check
	python3 -B tests/verify.py

.PHONY: editors
editors: | build
	swiftc editors/*.swift -o build/editor-check
	./build/editor-check
