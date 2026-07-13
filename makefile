# 编译器设置
CXX = g++
CXXFLAGS = -Wall -O2 -std=c++17 -DUNICODE -D_UNICODE  -lole32 -luuid

# 链接器设置
# -mwindows: 编译为 Windows GUI 程序，不显示控制台窗口
# -lole32: 用于 CoInitialize 等 COM 基础操作
# -lpropsys: 用于 IPropertyStore 相关操作
# -luuid: 提供 __uuidof 所需的 GUID 定义
LDFLAGS = -mwindows -lole32 -lpropsys -luuid

# 目标文件和可执行文件名称
TARGET = SoundManager.exe
SRCS = main.cpp SoundOutputFormat.cpp TrayManager.cpp
OBJS = $(SRCS:.cpp=.o)

# 默认构建目标
all: $(TARGET)

# 链接目标文件生成可执行文件
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

# 编译源文件生成目标文件
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理编译生成的文件
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean