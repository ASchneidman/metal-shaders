CXX = clang++
CXXFLAGS = -std=c++17 -O2 -Wall \
           -I./metal-cpp \
           -framework Metal -framework Foundation

run: build
	./compute

build: main.cpp
	$(CXX) $(CXXFLAGS) -o compute main.cpp

clean:
	rm -f compute

.PHONY: run build clean
