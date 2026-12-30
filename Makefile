CXX ?= g++
PREFIX ?= /usr/local
LUA := $(firstword $(foreach name,lua55 lua5.5 lua-55 lua-5.5 lua,$(shell pkg-config --exists $(name) && echo $(name))) lua)
PKGS := hyprland pixman-1 libdrm libinput libudev wayland-server xkbcommon cairo pangocairo $(LUA) hyprgraphics mpv glesv2
BUILD := out/obj
PLUGIN := out/hyprbehind.so
SHADERS := $(wildcard src/shaders/*.glsl)
SOURCES := $(wildcard src/*.cpp src/*/*.cpp)
OBJECTS := $(SOURCES:src/%.cpp=$(BUILD)/%.o)
CXXFLAGS ?= -O2
FLAGS := -std=c++23 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -fPIC

ifneq ($(findstring g++,$(notdir $(CXX))),)
FLAGS += -fno-gnu-unique
endif

.PHONY: all clean install
all: $(PLUGIN)

$(PLUGIN): $(OBJECTS)
	$(CXX) -shared $(LDFLAGS) $^ -o $@.tmp $$(pkg-config --libs glesv2 hyprgraphics cairo mpv) $(LDLIBS)
	mv $@.tmp $@

$(OBJECTS): $(BUILD)/%.o: src/%.cpp Makefile
	@mkdir -p $(@D)
	pkg-config --print-errors --exists $(PKGS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -I$(BUILD) $$(pkg-config --cflags $(PKGS)) -MMD -MP -c $< -o $@

$(BUILD)/shaders.hpp: $(SHADERS) Makefile
	@mkdir -p $(@D)
	{ echo '#pragma once'; echo 'namespace HyprBehind::Shaders {'; \
	for file in $(SHADERS); do \
		printf 'inline constexpr char %s[] = R"glsl(' "$$(basename $$file .glsl)"; cat $$file; echo ')glsl";'; \
	done; echo '}'; } > $@.tmp
	mv $@.tmp $@

$(BUILD)/render/painter.o: $(BUILD)/shaders.hpp

-include $(OBJECTS:.o=.d)

install: all
	install -Dm755 $(PLUGIN) $(DESTDIR)$(PREFIX)/lib/hyprbehind.so

clean:
	$(RM) -r $(BUILD)
	$(RM) $(PLUGIN) $(PLUGIN).tmp
