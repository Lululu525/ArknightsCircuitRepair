CXX = g++
CXXFLAGS = -std=c++20 -O2 -pthread
TARGET = dist/ArknightsCircuitRepair_Linux
SRC = main.cpp

all:
	mkdir -p dist
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

run: all
	./$(TARGET) 8080

clean:
	rm -rf dist/ArknightsCircuitRepair_Linux
