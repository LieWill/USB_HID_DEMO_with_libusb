COMPILE = aarch64-linux-gnu

CC = $(COMPILE)-gcc
CXX = $(COMPILE)-g++
AR = $(COMPILE)-ar

LIBS = /opt/aarch64-libs/lib -lusb-1.0 -lpthread -luvc

# C源文件目录
SRC = Src
# CPP源文件目录
SRCPP = Srcpp
# 项目头文件目录
INCLUDES = Inc -I Incpp
# C编译条件
CFLAGS = -O2
# CPP编译条件
CPPFLAGS = -O2 -std=c++20
# 链接条件 -static 全静态链接（需要库支持静态库），体积会变大
LINK_FLAGS = -static
# 输出目标
TARGET = usb_demo
# 二进制文件输出目录
OBJC_DIR = Obj/C
OBJCPP_DIR = Obj/CPP
OBJ_LIB = Obj/LIB


# 添加搜索路径
vpath %.c $(SRC)
vpath %.cpp $(SRCPP)
BIN = $(foreach each,$(SRC),$(patsubst $(each)/%.c,$(OBJC_DIR)/%.o,$(wildcard $(each)/*.c))) \
$(foreach each,$(SRCPP),$(patsubst $(each)/%.cpp,$(OBJCPP_DIR)/%.o,$(wildcard $(each)/*.cpp))) 
.PHONY: clean

# 链接.o生成可执行文件
$(TARGET): $(BIN) | $(OBJC_DIR) $(OBJCPP_DIR)
	$(CXX) -o $@ $^ -L$(LIBS) $(LINK_FLAGS)
	@echo "叮～🔔 工程宝宝构建成功啦！"
	@echo "接下来就带着这份甜甜的成功，去开启新的开发冒险吧！✨"

# 编译.c生成.o
$(OBJC_DIR)/%.o: %.c | $(OBJC_DIR)
	$(CC) $(CFLAGS) -c $< -o $@ -I $(INCLUDES)

# 编译.cpp生成.o
$(OBJCPP_DIR)/%.o: %.cpp | $(OBJCPP_DIR)
	$(CXX) $(CPPFLAGS) -c $< -o $@ -I $(INCLUDES)

$(OBJC_DIR):
	mkdir -p $(OBJC_DIR)

$(OBJCPP_DIR):
	mkdir -p $(OBJCPP_DIR)

$(OBJ_LIB):
	mkdir -p $(OBJ_LIB)

clean:
	rm -f $(OBJC_DIR)/*.o $(OBJCPP_DIR)/*.o $(TARGET)

# 自动远程传输脚本
include remote.mk