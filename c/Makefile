# Builds and tests the CatFind C/C++ library.

CC ?= cc
CXX ?= c++
CFLAGS ?= -O2 -Wall -Wextra -std=c99
CXXFLAGS ?= -O2 -Wall -Wextra -std=c++17
CFLAGS += -fPIC

all: build

catfind.o: catfind.c catfind.h
	$(CC) $(CFLAGS) -c catfind.c -o catfind.o

test_catfind: test_catfind.c catfind.o catfind.h
	$(CC) $(CFLAGS) -o test_catfind test_catfind.c catfind.o

test_catfindpp: test_catfind.cpp catfind.o catfind.hpp
	$(CXX) $(CXXFLAGS) -o test_catfindpp test_catfind.cpp catfind.o

libcatfind.a: catfind.o
	ar rcs $@ catfind.o

libcatfind.so: catfind.o
	$(CC) $(CFLAGS) -shared -o $@ catfind.o

build: libcatfind.a libcatfind.so test_catfind test_catfindpp

test: build
	./test_catfind

test-cpp: build
	./test_catfindpp

install: build
	install -d $(DESTDIR)/usr/local/include $(DESTDIR)/usr/local/lib
	install -m 644 catfind.h catfind.hpp $(DESTDIR)/usr/local/include
	install -m 644 libcatfind.a libcatfind.so $(DESTDIR)/usr/local/lib

clean:
	rm -f catfind.o libcatfind.a libcatfind.so test_catfind test_catfindpp

.PHONY: build test test-cpp install clean
