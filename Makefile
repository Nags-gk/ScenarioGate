CXX ?= clang++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude

BUILD_DIR = build
SRC_FILES = src/csv_reader.cpp src/metrics.cpp src/json_writer.cpp src/gate.cpp
HEADERS = $(wildcard include/scenariogate/*.hpp)

.PHONY: all test run gen-data bench clean

all: $(BUILD_DIR)/scenariogate $(BUILD_DIR)/scenariogate_tests

$(BUILD_DIR)/scenariogate: $(SRC_FILES) src/main.cpp $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SRC_FILES) src/main.cpp -o $@

$(BUILD_DIR)/scenariogate_tests: $(SRC_FILES) tests/test_main.cpp $(HEADERS)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SRC_FILES) tests/test_main.cpp -o $@

test: $(BUILD_DIR)/scenariogate_tests
	./$(BUILD_DIR)/scenariogate_tests

gen-data:
	python3 scripts/generate_synthetic_logs.py --out-dir data/synthetic --num-scenarios 50 --frames-per-scenario 20000

bench: all gen-data
	python3 scripts/benchmark_multicore.py data/synthetic

run: all gen-data
	./$(BUILD_DIR)/scenariogate --input-dir data/synthetic --output report.json --max-fpr 0.02 --min-ttc 1.5 --min-recall 0.95 || true

clean:
	rm -rf $(BUILD_DIR) data/synthetic data/synthetic_large report.json
