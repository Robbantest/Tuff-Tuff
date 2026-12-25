CXX := clang++
CXXFLAGS := --target=wasm32 -std=c++20 -O2 -nostdlib -fno-exceptions -fno-rtti \
            -fno-threadsafe-statics -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter \
            -Isrc -MMD -MP
LDFLAGS := -target wasm32 -nostdlib -fuse-ld=lld \
           -Wl,--no-entry -Wl,--allow-undefined -Wl,--stack-first \
           -Wl,-z,stack-size=1048576 -Wl,--initial-memory=33554432 \
           -Wl,--max-memory=268435456 -Wl,--gc-sections

SRCS := $(shell find src -name '*.cpp' | sort)
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := web/game.wasm
JS_FALLBACK := web/game.wasm.js

HOST_CXX := clang++
HOST_FLAGS := -std=c++20 -O2 -DHOST_TEST -Wall -Wextra -Wno-unused-parameter -Isrc
TEST_SRCS := tests/test_track.cpp src/world/catalog.cpp src/world/track_graph.cpp src/world/train_sim.cpp

.PHONY: all clean test serve

all: $(TARGET) $(JS_FALLBACK)

$(TARGET): $(OBJS)
	@mkdir -p web
	$(CXX) $(LDFLAGS) $(OBJS) -o $@
	@ls -lh $@

$(JS_FALLBACK): $(TARGET) scripts/gen_wasm_js.py
	python3 scripts/gen_wasm_js.py $(TARGET) $(JS_FALLBACK)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(DEPS)

test: build/test_track
	./build/test_track

build/test_track: $(TEST_SRCS) src/core/types.hpp src/core/math.hpp src/core/containers.hpp src/world/catalog.hpp src/world/track_graph.hpp src/world/train_sim.hpp
	@mkdir -p build
	$(HOST_CXX) $(HOST_FLAGS) $(TEST_SRCS) -o $@ -lm

serve: $(TARGET) $(JS_FALLBACK)
	python3 -m http.server 8090 --directory web

clean:
	rm -rf build $(TARGET) $(JS_FALLBACK)
