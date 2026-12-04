CXX ?= g++
CPPFLAGS += -Iinclude
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -MMD -MP
SFML_CFLAGS := $(shell pkg-config --cflags sfml-graphics 2>/dev/null)
SFML_LIBS := $(shell pkg-config --libs sfml-graphics 2>/dev/null || echo '-lsfml-graphics -lsfml-window -lsfml-system')
OBJECTS = main.o Hospital.o DataLoader.o Patient.o Doctor.o Simulation.o Visualizer.o

hospital: $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(SFML_LIBS) -o $@

main.o Visualizer.o: CPPFLAGS += $(SFML_CFLAGS)

-include $(OBJECTS:.o=.d)

.PHONY: clean
clean:
	rm -f hospital $(OBJECTS) $(OBJECTS:.o=.d)
