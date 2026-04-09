# ============================================================
# Calculator Project Makefile with Google Test Integration
# C++11 兼容版本
# ============================================================

CXX          := g++
CXXFLAGS     := -std=c++11 -Wall -Wextra -Werror -O2
DEBUG_FLAGS  := -g -O0 -DDEBUG

# 目录
GTEST_DIR    := googletest/googletest
GMOCK_DIR    := googletest/googlemock
SRC_DIR      := src
TEST_DIR     := tests
BUILD_DIR    := build
OBJ_DIR      := $(BUILD_DIR)/obj
TEST_OBJ_DIR := $(BUILD_DIR)/test_obj

# 头文件路径
INCLUDES     := -I$(SRC_DIR) -I$(GTEST_DIR)/include -I$(GMOCK_DIR)/include

# 源文件
SRCS         := $(filter-out $(SRC_DIR)/main.cpp, $(wildcard $(SRC_DIR)/*.cpp))
OBJS         := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))
TEST_SRCS    := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS    := $(patsubst $(TEST_DIR)/%.cpp, $(TEST_OBJ_DIR)/%.o, $(TEST_SRCS))

# GTest/GMock 对象
GTEST_OBJS   := $(OBJ_DIR)/gtest-all.o $(OBJ_DIR)/gmock-all.o

# 链接选项
LDFLAGS      := -lpthread

# 目标
TEST_BIN     := $(BUILD_DIR)/run_tests

# ============================================================

.PHONY: all test check clean help

all: test

test: $(TEST_BIN)
	@echo "\n=========================================="
	@echo " Running Tests..."
	@echo "=========================================="
	@./$(TEST_BIN) --gtest_output=xml:$(BUILD_DIR)/test_results.xml --gtest_color=yes

check: test

$(TEST_BIN): $(OBJS) $(TEST_OBJS) $(GTEST_OBJS) | $(BUILD_DIR)
	@echo "Linking test executable..."
	$(CXX) $(DEBUG_FLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@echo "Compiling: $<"
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

$(TEST_OBJ_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TEST_OBJ_DIR)
	@echo "Compiling test: $<"
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/gtest-all.o: $(GTEST_DIR)/src/gtest-all.cc | $(OBJ_DIR)
	@echo "Compiling Google Test..."
	$(CXX) $(CXXFLAGS) -I$(GTEST_DIR) -I$(GTEST_DIR)/include -pthread -c $< -o $@

$(OBJ_DIR)/gmock-all.o: $(GMOCK_DIR)/src/gmock-all.cc | $(OBJ_DIR)
	@echo "Compiling Google Mock..."
	$(CXX) $(CXXFLAGS) -I$(GMOCK_DIR) -I$(GMOCK_DIR)/include \
	        -I$(GTEST_DIR)/include -pthread -c $< -o $@

$(BUILD_DIR) $(OBJ_DIR) $(TEST_OBJ_DIR):
	mkdir -p $@

clean:
	@echo "Cleaning..."
	rm -rf $(BUILD_DIR)

help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all       - Build and run tests (default)"
	@echo "  test      - Run tests with XML output"
	@echo "  check     - Alias for test"
	@echo "  clean     - Remove build artifacts"
	@echo "  help      - Show this help message"