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

site: $(BUILD)/site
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
	./$(BUILD)/xml public/*.svg public/v1/*.svg

check-glb: mesh
	godot --headless --script tests/import.gd
