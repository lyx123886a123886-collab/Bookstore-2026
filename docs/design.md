# Bookstore 书店管理系统总体设计

骆雨霄

## 1. 程序功能概述

顾客可以注册、登录，按 ISBN、书名、作者或关键词查书、买书。员工还可以创建顾客账户、修改图书信息、进货。店主可以管理所有账户、查账、查看员工的工作情况和系统日志。

## 2. 主体逻辑

首次运行时建立数据文件，创建权限为 7 的 `root` 账户，初始密码为 `sjtu`。

`main` 里建一个 `Bookstore` 对象，调用 `run()`，每次读入一整行。空行跳过，读到 `EOF`、`quit` 或 `exit` 时结束循环。

1. 解析指令，非法指令输出一行 `Invalid`
2. 根据登录栈顶检查权限，再由对应模块运行指令。同样的，非法指令输出一行 `Invalid`（在对应模块里面做）。
3. **要求程序能够正常退出！** 退出时，各对象析构（为了优化常数和代码难度，我设计的 `BlockList` 不会在每一次命令后就改变全部需要改变的信息，必须正常析构，否则可能出现无法预料的错误）。重新启动时登录栈从空开始。

## 3. 文件结构与功能设计

以 `select` 为例，查书、建书都交给 `BookManager` 做。它返回这本书的 `offset`，再由 `Bookstore` 把它记在登录栈顶。这样账户系统只用存一个整数，不需要知道一本书有哪些属性。

```mermaid
flowchart TD
    M["main.cpp"] --> S["Bookstore 指令循环与调度"]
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

文件暂时这样分。类的声明放在 `.hpp` 里，成员函数的实现放在对应的 `.cpp` 里。`MemoryRiver` 是模板，直接写在头文件里。

| 文件 | 主要类和职责 |
| --- | --- |
| `main.cpp` | `run` 读入指令，`execute` 根据指令类型调用下面几个模块 |
| `Parser.hpp` | 检查格式，拆出指令和参数。需要保留参数有没有出现，例如 `show finance` 和 `show finance 0` 含义不同 |
| `AccountManager.hpp` | 处理 `su`、`logout`、`register`、`passwd`、`useradd`、`delete` |
| `BookManager.hpp` | 处理 `show`、`buy`、`select`、`modify`、`import`，管理书和几个 `map`。 |
| `Ledger.hpp` | 交易和操作。处理 `show finance`、`report finance`、`report employee`、`log` |
| `BlockList.hpp` `MemoryRiver.hpp` | 就是文件读写类和 `map`。 |

## 4. 数据库设计

| 文件名或前缀 | 内容 | 文件数 |
| --- | --- | ---: |
| `users`、`books` | 账户和图书主记录 | 2 |
| `user_id_map`、`ISBN_map` | 用户 ID 和 ISBN 分别映射到唯一记录 | 4 |
| `name_map`、`author_map`、`keyword_map` | 书名、作者、单个关键词分别映射到若干图书 | 6 |
| `finance`、`log` | 按时间追加的交易和操作记录 | 2 |

每个 `BlockList` 用两个文件，一个存块，一个存每个块的大小、位置和最大元素。五个 `map`，加上上面四个存数据的文件，一共 14 个。平时只把块目录和登录栈留在内存里，用到哪条记录再读哪条。

**记得，不能用 ISBN 给书编号**

考虑两层登录都选中了 A 这本书，内层把 ISBN 从 A 改成 B，随后 `logout`。这时外层选中的还是原来那本书。如果栈里存的是 A，就找不到它了。

### 查书和改书

这样做有一个麻烦，`BlockList::show` 查到的结果按 `offset` 排序，题目要求按 ISBN 字典序输出。

- 查书名、作者或关键词时，取出匹配的 `(ISBN, offset)`，排序后依次读取并输出图书信息。查不到就输出空行。
- 如果要输出所有书，直接使用 ISBN 的 `map` 就好，需要给 `BlockList` 加一个顺序遍历的接口。
- 关键词按竖线拆开，分别插入 `map`。书里仍然存原来的字符串，方便按输入顺序输出。

`select` 遇到没有的 ISBN 就建一本新书，其他属性取默认值，先只插入 ISBN 索引。

`modify` 可以同时改好几个属性。例如 `modify -name="NewBook" -keyword="a|a"`，后面的关键词重复了，前面的书名也不能改。

### 交易与日志

`show finance n` 查的是最近的 `n` 笔交易，中间可能穿插了很多次登录、查书等操作。所以交易和操作分开存。

只有成功的 `buy` 和 `import` 会增加一笔交易。

分别维护收入、支出的前缀和，存在交易的结构体里面。

`report finance` 顺序读交易记录。`report employee` 将操作按员工归类。

暂定 `log` 直接输出原指令。

**这个先不急**

## 5. 类与结构体设计

| 类型 | 主要成员与约定 |
| --- | --- |
| `Command` | 指令类型、参数，只存在内存里 |
| `User` | ID、密码、用户名各用 `char[31]`，还要记权限和是否被删除 |
| `Session` | 用户 ID、权限、选中图书偏移量（−1 表示无） |
| `Book` | ISBN 用 `char[21]`，书名、作者、关键词各用 `char[61]`，另存单价和库存 |
| `Transaction` | 交易类型、操作人、交易时的 ISBN、数量、金额、累计收入和支出 |
| `Operation` | 操作人，指令原文 |
| `Node`、`Blockinfo` | `Node` 就是 `pair`，`Blockinfo` 存块大小、块偏移量及块内最大元素 |
| `BlockList` | `insert`、`erase` 维护 `pair`，`show` 查找同 `key` 的所有 `pair`；待会加一个顺序遍历所有 `pair` |
| `MemoryRiver<T>` | `write` 追加、`read` 读取、`update` 原位覆盖，`get_info` 和 `write_info` 访问文件头的 `int`。空间回收以后写 |

同一个人可以登录两次，分别选两本不同的书。所以选中的书放在 `Session` 里，不能放在 `User` 里。

用 `vector<Session>` 存登录栈。

只有当前权限严格高于目标账户时，`su` 才能省略密码。

## 6. 补充说明与修订记录

`MemoryRiver` 直接按字节读写，所以写入文件的字符串都用定长字符数组。**我有时间的话，可以手把 `char[]` 封装一下，但这个意义不大**

目前 `BlockList` 在析构时才把块目录写回文件，**如果需要写那个容错的 `bonus`，需要大改，但问题不大**

严格来讲，我的 `BlockList` 不是真正的 `BlockList`，而是一个只有两层的B+树。**我有时间的话，把这个多嵌套几层，复杂度就是1log 了。不会很难写的**

金额单位是分，**输出注意下**





| 日期 | 修订内容 |
| --- | --- |
| 2026-12-14 | 初稿，暂定文件划分。具体的类还没写完 |

| 2026-12-16 | 差不多完工了，多了一个preclude.hpp文件，里面是一些进制转化，经常用 |



### 关于合法性检查的约定&开发过程中的思考

invalid统一用-1表示

一般地，用户ID非空。**但注意，我的AccountManager里面，current_ID可能是空，代表游客**



各模块检查依赖当前系统状态的合法性。

Parser 检查只依赖输入的合法性。(**关键字格式正确，没有重复，也在Parser检查**)
run 检查指令所需的最低权限。



**关于select图书：这里比较麻烦。不可以存储ISBN，因为会更改！所以存储offset，需要先调用BookManager得到offset，然后把offset存储到AccountManager之中**



**日志很麻烦**



我回来开始写Ledger。我说一下我的基本框架：



show finance和report finance需要用到：每一笔交易的ISBN(当时直接存储，涉及import的时候需要在BookManager里面根据offset查出来ISBN)。



report employee和log：我这里想偷懒，只需要记录user_id和指令原文，特别地，如果是buy或者import，单独记录一下收支。前者需要根据Employee分类，后者不需要。



日志这里主要麻烦的是：和外界的接口。这里，我们要让Transaction和Operation独立！

可以这么做：

每一次run，都会更新Operation。需要传入user_id和money（=0:means 非财政,>0是buy，<0是import）

每一次run，只有import或者buy才更新transaction，传入user_id，ISBN，Type，money

**单条指令可能非常长！Parser要把它的多余空格（以及末尾的回车）去掉！后面只用Parser的结果**

**逻辑大概是这样的：Parser负责读入，切分指令，但大多数还是需要根据main来写，所以需要一边写Parser一边写main**

**注意，123.**这种数字是不是合法的？