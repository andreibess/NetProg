CXX      = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++17
TARGET   = echo_client
SRC      = echo_client.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
