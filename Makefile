CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
LDLIBS   := -lsqlite3

EJEMPLOS := ejemplos/ejemplo1 ejemplos/ejemplo2 ejemplos/ejemplo3

.PHONY: all clean

all: servidor $(EJEMPLOS)

servidor: servidor.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

ejemplos/%: ejemplos/%.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f servidor $(EJEMPLOS) IE0217.db
