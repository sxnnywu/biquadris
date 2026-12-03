# compiler and compilation flags
CXX = /usr/local/bin/g++-15.2.0
CXXFLAGS = -std=c++20 -fmodules-ts -Wall -g
LDLIBS = -lX11

# name of the final executable
TARGET = biquadris

# allow > instead of tabs for makefile commands
.RECIPEPREFIX := >

# production files in module dependency order
SOURCES = \
    types.cc \
    cell.cc \
    blockrecord.cc \
    block.cc \
    board.cc \
    boardview.cc \
    blocksequence.cc \
    gameview.cc \
    playerinterface.cc \
    specialeffect.cc \
    blind.cc \
    heavy.cc \
    level.cc \
    level0.cc \
    level1.cc \
    level2.cc \
    level3.cc \
    level4.cc \
    player.cc \
    observer.cc \
    commandinterpreter.cc \
    game.cc \
    textdisplay.cc \
    window.cc \
    graphicsdisplay.cc \
    programoptions.cc \
    block-impl.cc \
    board-impl.cc \
    blocksequence-impl.cc \
    blind-impl.cc \
    heavy-impl.cc \
    level-impl.cc \
    level0-impl.cc \
    level1-impl.cc \
    level2-impl.cc \
    level3-impl.cc \
    level4-impl.cc \
    levelfactory.cc \
    player-impl.cc \
    observer-impl.cc \
    commandinterpreter-impl.cc \
    game-impl.cc \
    textdisplay-impl.cc \
    window-impl.cc \
    graphicsdisplay-impl.cc \
    programoptions-impl.cc \
    main.cc

# convert source file names to object file names
OBJECTS = $(SOURCES:.cc=.o)

# find the standard library headers imported by our source files
HEADERS := $(sort $(shell sed -nE 's/^[[:space:]]*(export[[:space:]]+)?import[[:space:]]+<([^>]+)>[[:space:]]*;.*/\2/p' $(SOURCES)))

.PHONY: all clean

# default build target
all: $(TARGET)

# rebuild the game when a source file changes
$(TARGET): $(SOURCES) Makefile
>rm -rf gcm.cache
>rm -f $(OBJECTS) $(TARGET)
>$(CXX) $(CXXFLAGS) -c -x c++-system-header $(HEADERS)
>set -e; for source in $(SOURCES); do \
    echo "compiling $$source"; \
    $(CXX) $(CXXFLAGS) -c "$$source"; \
done
>$(CXX) $(CXXFLAGS) $(OBJECTS) $(LDLIBS) -o $(TARGET)
>@echo "biquadris build complete"

# remove generated build files
clean:
>rm -f *.o $(TARGET)
>rm -rf gcm.cache