CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2 -pthread
TARGET = main
SOURCE = main.cpp

# 默认目标：编译程序
$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE)

# 运行程序
run: $(TARGET)
	./$(TARGET)

# 清理生成的文件
clean:
	rm -f $(TARGET)

# 重新编译
rebuild: clean $(TARGET)

# 调试版本
debug: CXXFLAGS = -std=c++11 -Wall -Wextra -g -pthread -DDEBUG
debug: $(TARGET)

.PHONY: run clean rebuild debug
