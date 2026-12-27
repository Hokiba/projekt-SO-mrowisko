CXX = g++
CXXFLAGS = -Wall -Wextra -g -std=c++14 -Iinclude
WSPOLNE = src/ipc.cpp src/errors.cpp
PROGRAMY = mrowisko mrowka krolowa przyroda logger

all: $(PROGRAMY)

%: src/%.cpp $(WSPOLNE)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f $(PROGRAMY)
	rm -rf logs