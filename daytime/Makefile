CXX      = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++17
TARGET   = daytime_client
SRC      = daytime_client.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
