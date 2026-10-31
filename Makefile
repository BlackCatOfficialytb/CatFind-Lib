# Top-level build & test orchestration for all CatFind languages.
#
#   make            - build the C/C++ library artifacts
#   make test       - run every language's conformance tests
#   make clean      - remove build artifacts

CC      ?= cc
CXX     ?= c++
LUA     ?= lua5.4
LUA51   ?= lua5.1
PYTHON  ?= python3

.PHONY: all build c-cxx test test-c test-cpp test-rust test-lua test-python clean

all: build

# Build the C/C++ library artifacts into c/
build:
	-@$(MAKE) -s -C c build

test: test-c test-cpp test-rust test-lua test-python

test-c:
	-@$(MAKE) -s -C c test

test-cpp:
	-@$(MAKE) -s -C c test-cpp

test-rust:
	cd rust && cargo test --quiet

test-lua:
	$(LUA) lua/test_catfind.lua
	if command -v $(LUA51) >/dev/null 2>&1; then $(LUA51) lua/test_catfind.lua; fi

test-python:
	$(PYTHON) tests/test_catfind.py

clean:
	-@$(MAKE) -s -C c clean
	rm -rf rust/target
	$(PYTHON) -B -c "import pathlib, shutil;" \
		"for p in pathlib.Path('.').rglob('__pycache__'): shutil.rmtree(p, ignore_errors=True)"
