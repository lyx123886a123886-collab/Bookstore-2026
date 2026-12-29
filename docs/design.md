# Bookstore 书店管理系统总体设计

骆雨霄

## 1. 程序功能概述

顾客可以注册、登录，按 ISBN、书名、作者或关键词查书、买书。员工还可以创建顾客账户、修改图书信息、进货。店主可以管理所有账户、查账、查看员工的工作情况和系统日志。

## 2. 主体逻辑

首次运行时建立数据文件，创建权限为 7 的 `root` 账户，初始密码为 `sjtu`。

`main` 循环调用 `run_command()`，每次读入一整行。空行跳过，读到 `EOF`、`quit` 或 `exit` 时结束循环。

1. 解析指令，非法指令输出一行 `Invalid`
2. 根据登录栈顶检查权限，再由对应模块运行指令。若执行失败，由 `run_command` 调用 `invalid()` 统一输出一行 `Invalid`。
3. **要求程序能够正常退出！** 退出时，各对象析构（为了优化常数和代码难度，我设计的 `BlockList` 不会在每一次命令后就改变全部需要改变的信息，必须正常析构，否则可能出现无法预料的错误）。重新启动时登录栈从空开始。

## 3. 文件结构与功能设计

以 `select` 为例，查书、建书都交给 `BookManager` 做。它返回这本书的 `offset`，再由 `run_command()` 调用 `AccountManager::set_select` 把它记在登录栈顶。这样账户系统只用存一个整数，不需要知道一本书有哪些属性。

```mermaid
flowchart TD
    M["main.cpp"] --> S["run_command 指令调度"]
    S --> P["Parser 语法检查"]
    S --> U["AccountManager 账户与登录栈"]
    S --> B["BookManager 图书与库存"]
    S --> L["Ledger 财务与日志"]
    U --> I["BlockList 索引"]
    B --> I
    U --> R["MemoryRiver 文件读写"]
    B --> R
    I --> R
    L --> R
```

程序入口在 `src/main.cpp`，各模块的声明和实现都放在对应的头文件里。

| 文件 | 主要类和职责 |
| --- | --- |
| `main.cpp` | `run_command()` 检查参数、权限并调用对应模块 |
| `preclude.hpp` | 数字与字符串转换，金额按分读入并格式化输出 |
| `Parser.hpp` | 检查格式，拆出指令和参数。需要保留参数有没有出现，例如 `show finance` 和 `show finance 0` 含义不同 |
| `AccountManager.hpp` | 处理 `su`、`logout`、`register`、`passwd`、`useradd`、`delete` |
| `BookManager.hpp` | 处理 `show`、`buy`、`select`、`modify`、`import`，管理书和几个 `map`。 |
| `Ledger.hpp` | 交易和操作。处理 `show finance`、`report finance`、`report employee`、`log` |
| `BlockList.hpp`、`MemoryRiver.hpp` | `BlockList` 基于块状链表实现可持久化的键值索引，`MemoryRiver` 负责文件读写 |
| `LRUCache.hpp` | 为 `BlockList` 提供数据块缓存，采用 LRU 替换策略 |

## 4. 数据库设计

| 文件名或前缀 | 内容 | 文件数 |
| --- | --- | ---: |
| `Users`、`Books` | 账户和图书主记录 | 2 |
| `ID_map`、`ISBN_map` | 用户 ID 和 ISBN 分别映射到唯一记录 | 4 |
| `name_map`、`author_map`、`keyword_map` | 书名、作者、单个关键词分别映射到若干图书 | 6 |
| `finance`、`log` | 按时间追加的交易和操作记录 | 2 |

每个 `BlockList` 用两个文件，前缀为 `data_` 的文件存数据块，前缀为 `info_` 的文件存每个块的大小、位置和最大元素。五个 `map`，加上上面四个存数据的文件，一共 14 个。平时把块目录和登录栈留在内存里，按需读取记录。`BlockList` 还用 LRU 缓存近期访问的数据块。

**记得，不能用 ISBN 给书编号**

考虑两层登录都选中了 A 这本书，内层把 ISBN 从 A 改成 B，随后 `logout`。这时外层选中的还是原来那本书。如果栈里存的是 A，就找不到它了。

### 查书和改书

这样做有一个麻烦，`BlockList::find` 查到的结果按 `offset` 排序，题目要求按 ISBN 字典序输出。

- 查书名、作者或关键词时，按匹配的偏移量读取图书，按 ISBN 排序后输出。查不到就输出空行。
- 如果要输出所有书，直接使用 ISBN 的 `map` 就好，调用 `BlockList::show_all()` 取出所有偏移量。
- 关键词按竖线拆开，分别插入 `map`。书里仍然存原来的字符串，方便按输入顺序输出。

`select` 遇到没有的 ISBN 就建一本新书，其他属性取默认值，先只插入 ISBN 索引。

`modify` 可以同时改好几个属性。例如 `modify -name="NewBook" -keyword="a|a"`，后面的关键词重复了，前面的书名也不能改。

### 交易与日志

`show finance n` 查的是最近的 `n` 笔交易，中间可能穿插了很多次登录、查书等操作。所以交易和操作分开存。

只有成功的 `buy` 和 `import` 会增加一笔交易。

分别维护收入、支出的前缀和，存在交易的结构体里面。

`report finance` 顺序读交易记录。`report employee` 将操作按员工归类。

`log` 按操作顺序输出账户、规范化后的指令及相关金额。



## 5. 类与结构体设计

| 类型 | 主要成员与约定 |
| --- | --- |
| `Parser` | 保存当前行分词结果和读取位置 |
| `User` | ID、密码、用户名各用 `char[31]`，另存权限 |
| `Session` | 用户偏移量、权限、选中图书偏移量（−1 表示无） |
| `Book` | ISBN 用 `char[21]`，书名、作者、关键词各用 `char[61]`，另存单价和库存 |
| `Transaction` | 交易类型、操作人、交易时的 ISBN、数量、金额、累计收入和支出 |
| `Operation` | 操作人、权限、指令和金额 |
| `Node`、`Blockinfo` | `Node` 存键值对，先按键的字典序排序，键相同时按值从小到大排序。`Blockinfo` 存块大小、块偏移量及块内最大元素 |
| `BlockList` | `insert`、`erase` 维护 `pair`，`find` 按键查询，`show_all` 遍历所有偏移量 |
| `MemoryRiver<T>` | `write` 追加、`read` 读取、`update` 原位覆盖，`get_info` 和 `write_info` 访问文件头的 `int`。目前未实现已删除记录的空间回收 |

同一个人可以登录两次，分别选两本不同的书。所以选中的书放在 `Session` 里，不能放在 `User` 里。

用 `vector<Session>` 存登录栈。

只有当前权限严格高于目标账户时，`su` 才能省略密码。

## 6. 补充说明与修订记录

`MemoryRiver` 按字节读写记录，所以落盘的字符串使用定长字符数组。金额用整数表示，单位为分，输出时保留两位小数。

`Parser` 负责分词和检查图书选项。`run_command()` 检查参数数量、字段长度和最低权限。涉及登录状态、库存和索引的检查由各模块完成。成功的交易会同时写入操作日志和交易记录。

| 日期 | 修订内容 |
| --- | --- |
| 2026-12-14 | 初稿，暂定文件划分 |
| 2026-12-16 | 确定头文件结构，补充 `preclude.hpp` 中的金额转换及各模块的检查分工 |
| 2026-12-29 | 补充索引文件命名和 LRU 缓存，更新错误处理及存储结构说明 |
