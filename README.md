# Bookstore 书店管理系统

上海交通大学 ACM 班 2026 级程序设计课程大作业。程序从标准输入逐行读取命令，支持账户管理、图书查询与进销存、财务统计和操作日志。

## 编译与运行

在仓库根目录使用 GCC 和 CMake 3.16 或更高版本。项目使用 C++17。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cd build
./code
```

数据文件保存在运行时的工作目录中。在同一目录再次启动会沿用已有数据，换到空目录运行即可从头测试。输入 `quit` 或 `exit` 正常退出，让索引写回磁盘。

## 示例

在空目录中启动后，输入以下指令。

```text
su root sjtu
select A
modify -name="Algorithms" -price=2.50
import 3 6.00
buy A 2
show finance
quit
```

预期输出为

```text
5.00
+ 5.00 - 6.00
```

## 文件与文档

- [main.cpp](src/main.cpp) 负责指令分发。各模块的实现在同目录的头文件中，详见[总体设计](docs/design.md)。
- [需求分析](docs/requirements.md) 包含业务流程图和数据流图。
- [指令速查](src/command_list.md) 和[标准要求](docs/标准要求.md) 列出指令格式与权限。
- [课程说明](docs/课程说明.md) 和 [Bonus 要求](docs/Bonus.md) 保留课程提供的说明。
