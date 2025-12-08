CXX     = g++
CXXFLAGS = -Wall -ggdb3 -std=c++11

LDFLAGS = -lcurl -lpthread

SRCS = main.cpp data.cpp stock.cpp group.cpp bootstrap.cpp
OBJS = $(SRCS:.cpp=.o)

TARGET = test_app

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

main.o: main.cpp stock.h data.h group.h bootstrap.h
	$(CXX) $(CXXFLAGS) -c main.cpp

data.o: data.cpp data.h stock.h
	$(CXX) $(CXXFLAGS) -c data.cpp

stock.o: stock.cpp stock.h
	$(CXX) $(CXXFLAGS) -c stock.cpp

group.o: group.cpp group.h stock.h data.h
	$(CXX) $(CXXFLAGS) -c group.cpp

bootstrap.o: bootstrap.cpp bootstrap.h
	$(CXX) $(CXXFLAGS) -c bootstrap.cpp

clean:
	rm -f $(OBJS) $(TARGET)
