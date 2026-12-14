SHELL := /bin/sh

CONFIG ?= lightbar.yaml
ESPHOME ?= $(if $(wildcard .venv/bin/esphome),.venv/bin/esphome,esphome)
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic

TEST_BINARY := .build/test_protocol
TEST_SOURCES := tests/test_protocol.cpp esphome/components/lightbar/protocol.cpp

.PHONY: help config compile run test clean

help:
	@printf '%s\n' \
	  '  make config   - validate $(CONFIG)' \
	  '  make compile  - compile ESPHome firmware' \
	  '  make run      - compile and upload ESPHome firmware' \
	  '  make test     - run host-side radio protocol tests' \
	  '  make clean    - remove the host-side test binary'

config:
	$(ESPHOME) config $(CONFIG)

compile:
	$(ESPHOME) compile $(CONFIG)

run:
	$(ESPHOME) run $(CONFIG)

$(TEST_BINARY): $(TEST_SOURCES) esphome/components/lightbar/protocol.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(TEST_SOURCES) -o $@

test: $(TEST_BINARY)
	$(TEST_BINARY)

clean:
	rm -f $(TEST_BINARY)
