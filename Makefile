CXX ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude -Isrc
WEBP_LIBS ?= $(shell pkg-config --libs libwebp 2>/dev/null || echo -l:libwebp.so.7)
BUILD := .build

.PHONY: all run site mesh previews assets check check-xml check-glb
all: $(BUILD)/fugu

$(BUILD):
	mkdir -p $@

$(BUILD)/fugu: src/terminal.cpp src/volume.hpp src/raster.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

run: $(BUILD)/fugu
	./$(BUILD)/fugu

$(BUILD)/site: src/site.cpp include/fugu.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

$(BUILD)/glb: src/glb.cpp src/volume.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

$(BUILD)/preview: src/preview.cpp src/raster.hpp src/volume.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@ $(WEBP_LIBS)

site: $(BUILD)/site api
	mkdir -p public/v1
	./$(BUILD)/site

mesh: $(BUILD)/glb
	mkdir -p public/v1
	./$(BUILD)/glb

previews: $(BUILD)/preview
	mkdir -p public/v1
	./$(BUILD)/preview

assets: site mesh previews

$(BUILD)/check: tests/check.cpp include/fugu.hpp src/raster.hpp src/volume.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

check: $(BUILD)/check $(BUILD)/fugu site mesh
	./$(BUILD)/check
	./$(BUILD)/fugu --once --plain | grep -q '@'
	./$(BUILD)/fugu --frames 60 > /dev/null

check-xml: site
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/xml.cpp -o $(BUILD)/xml -lexpat
	./$(BUILD)/xml public/*.svg public/v1/*.svg public/api/v1/*.svg public/api/v1/*/*/*.svg

check-glb: mesh
	godot --headless --script tests/import.gd

.PHONY: api serve check-api
PORT ?= 8787
HTTP_HEADER := $(BUILD)/api-deps/httplib.h
HTTP_SHA := e319edbd4013038d77ed4ed682f82f9c143a656da5cd06cd7546495da76a6363

$(BUILD)/catalog: src/catalog.cpp src/api.hpp include/fugu.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

api: $(BUILD)/catalog
	./$(BUILD)/catalog

$(HTTP_HEADER): | $(BUILD)
	mkdir -p $(@D)
	curl -fsSL --retry 2 https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.73.0/httplib.h -o $@.tmp
	@if command -v sha256sum >/dev/null; then printf '%s  %s\n' "$(HTTP_SHA)" "$@.tmp" | sha256sum -c -; \
	else printf '%s  %s\n' "$(HTTP_SHA)" "$@.tmp" | shasum -a 256 -c -; fi
	mv $@.tmp $@

$(BUILD)/server: src/server.cpp src/api.hpp include/fugu.hpp $(HTTP_HEADER) | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -isystem $(BUILD)/api-deps -pthread $< -o $@

serve: $(BUILD)/server
	./$(BUILD)/server $(PORT)

check-api: api $(BUILD)/server check-xml
	bash tests/api.sh
