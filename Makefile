CXX = g++
CXXFLAGS = -std=c++98 -Wall -Wextra -pedantic -O2
TARGET = roguelike
SRC = main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
