CXX      := clang++
CC       := clang
CXXFLAGS := -std=c++23 -Wall -Wextra -O3
SRCDIR   := src
EXDIR    := examples
SOURCES  := $(wildcard $(SRCDIR)/*.cxx)
OBJECTS  := $(SOURCES:.cxx=.o)
TARGET   := io
READCOUNT := libreadcount.dylib

EXAMPLES := $(EXDIR)/ex1 $(EXDIR)/ex2 $(EXDIR)/ex3 $(EXDIR)/ex4 $(EXDIR)/ex5 $(EXDIR)/ex6 $(EXDIR)/ex7 $(EXDIR)/ex8
PROBED   := probed/ex1 probed/ex2 probed/ex2_2 probed/ex3 probed/ex4 probed/ex5 probed/ex6

all: $(TARGET) $(READCOUNT) $(EXAMPLES) $(PROBED) generate

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(SRCDIR)/%.o: $(SRCDIR)/%.cxx
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(READCOUNT): $(SRCDIR)/readcount.c
	$(CC) -shared -o $@ $<

input.txt: $(TARGET)
	./$(TARGET) generate path .

generate: input.txt

DYLD := DYLD_INSERT_LIBRARIES=./$(READCOUNT)

$(EXDIR)/%: $(EXDIR)/%.cxx
	$(CXX) $(CXXFLAGS) -o $@ $<

probed/%: probed/%.cxx
	$(CXX) $(CXXFLAGS) -o $@ $<

run-%: $(EXDIR)/% $(READCOUNT) input.txt
	$(DYLD) ./$(EXDIR)/$* < input.txt

probe-%: probed/% $(READCOUNT) input.txt
	./probed/$* < input.txt

run-all: $(EXAMPLES) $(READCOUNT) input.txt
	@for e in $(EXAMPLES); do echo "=== $$e ===" && $(DYLD) ./$$e < input.txt; done

probe-all: $(PROBED) input.txt
	@for p in $(PROBED); do echo "=== $$p ===" && ./$$p < input.txt; done

clean:
	rm -f $(OBJECTS) $(TARGET) $(READCOUNT) input.txt
	rm -f $(EXAMPLES) $(PROBED) probed/*.trace.json

.PHONY: all clean generate run-% run-all probe-% probe-all
