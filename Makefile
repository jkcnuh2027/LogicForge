CXX = clang++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS = -Iinclude
.PHONY: all test sanitize benchmark clean
all: build/logicforge
build/logicforge: src/logicforge.cpp src/main.cpp include/logicforge.hpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/logicforge.cpp src/main.cpp -o $@
build/tests: src/logicforge.cpp tests/unit.cpp include/logicforge.hpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/logicforge.cpp tests/unit.cpp -o $@
test: all build/tests
	./build/tests
	python3 tests/integration.py
sanitize:
	$(MAKE) clean
	$(MAKE) test CXXFLAGS='-std=c++17 -O1 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer'
benchmark: all
	python3 benchmarks/run.py
clean:
	rm -rf build
build/benchmark: src/logicforge.cpp benchmarks/performance.cpp include/logicforge.hpp
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/logicforge.cpp benchmarks/performance.cpp -o $@
perf: build/benchmark
	./build/benchmark
