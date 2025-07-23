# assembler setup
MAIN_A := src/assembler/main_assembler.c

ASSIGNMENT_A := src/assembler/assembler.c

INCLUDE_A := include/assembler

SOURCES_A := $(MAIN_A) $(ASSIGNMENT_A)

TARGET_A := assembler

# project setup
C_SRCS := src/risc/project.c

CPP_SRCS := src/risc/run_simulation.cpp

INCLUDE_P := include/risc

C_OBJS = $(C_SRCS:.c=.o)
CPP_OBJS = $(CPP_SRCS:.cpp=.o)

TARGET_P := project

# Path to your systemc installation
SCPATH = $(SYSTEMC_HOME)

# Additional flags for the compiler
CFLAGS := -std=c17 -I$(INCLUDE_A) -I$(INCLUDE_P)

CXXFLAGS := -std=c++14  -I$(SCPATH)/include -L$(SCPATH)/lib -lsystemc -lm

CXXFLAGS += -I$(INCLUDE_P)

# Determine if clang or gcc is available
CXX := $(shell command -v g++ || command -v clang++)
ifeq ($(strip $(CXX)),)
    $(error Neither clang++ nor g++ is available. Exiting.)
endif

CC := $(shell command -v gcc || command -v clang)
ifeq ($(strip $(CC)),)
    $(error Neither clang nor g is available. Exiting.)
endif

# Add rpath except for MacOS
UNAME_S := $(shell uname -s)

ifneq ($(UNAME_S), Darwin)
    CXXFLAGS += -Wl,-rpath="$(SCPATH)/lib"
endif

# default build
all: clean debug

# Debug build
debug: CFLAGS += -g
debug: CXXFLAGS += -g
debug: $(TARGET_A) $(TARGET_P)

# Release build
release: CFLAGS += -O2
release: CXXFLAGS += -O2
release: $(TARGET_A) $(TARGET_P)

# recepie for building assembler
$(TARGET_A): $(SOURCES_A)
	$(CC) $(CFLAGS) -o $@ $(SOURCES_A)


# building project
# Rule to compile .c files to .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Rule to compile .cpp files to .o files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule to link object files to executable for project
$(TARGET_P): $(C_OBJS) $(CPP_OBJS)
	$(CXX) $(CXXFLAGS) $(C_OBJS) $(CPP_OBJS) $(LDFLAGS) -o $(TARGET_P)


# temp for testing
asan: CFLAGS += -fsanitize=address -g
asan: CXXFLAGS += -fsanitize=address -g
asan: clean $(TARGET_A) $(TARGET_P)

#temp fo testing
test: CXXFLAGS += -g
test: test/cu.o test/pc.o test/mm.o test/terminal.o

test/cu.o: test/test_cu.cpp
	$(CXX) $(LDFLAGS) -o $@ test/test_cu.cpp $(CXXFLAGS) -g

test/pc.o: test/test_pc.cpp
	$(CXX) $(LDFLAGS) -o $@ test/test_pc.cpp $(CXXFLAGS) -g

test/mm.o: test/test_mm.cpp
	$(CXX) $(LDFLAGS) -o $@ test/test_mm.cpp $(CXXFLAGS) -g

test/terminal.o: test/test_terminal.cpp
	$(CXX) $(LDFLAGS) -o $@ test/test_terminal.cpp $(CXXFLAGS) -g

# clean up
clean:
	rm -f $(TARGET_A)
	rm -f $(TARGET_P)
	rm -rf src/risc/*.o
	rm -rf test/*.o

.PHONY: all debug release clean