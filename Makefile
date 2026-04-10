CXX = g++
CXXFLAGS = -static -Wall -Wextra -std=c++17 -mwindows -DUNICODE -D_UNICODE
LIBS = -lgdi32 -lgdiplus -luser32
TARGET = githubloader.exe
SOURCE = main.cpp

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE) $(LIBS)

clean:
	rm $(TARGET)
