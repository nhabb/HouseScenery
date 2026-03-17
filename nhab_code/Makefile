CXX = g++
CXXFLAGS = -Wall -std=c++17
LIBS = -lGL -lGLU -lglut

TARGET = app
# SRC = TP2-Maisons-Village.cpp
SRC = main.cpp


$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)