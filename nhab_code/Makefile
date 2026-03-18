CXX      = g++
CXXFLAGS = -Wall -std=c++17
LIBS     = -lGL -lGLU -lglut

TARGET = app
SRC    = main.cpp

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)
