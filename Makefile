CXX      = g++
CXXFLAGS = -std=c++17 -Iinclude -O2
SRCS     = src/Graph.cpp src/UnionFind.cpp src/main.cpp
TARGET   = social_network
LDLIBS   = -lws2_32

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LDLIBS)

clean:
	rm -f $(TARGET)
