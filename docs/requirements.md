# Bookstore 需求分析

## 业务流图

![书店管理系统业务流图](./diagrams/business-flow.png)

顾客输入 ISBN 和购买数量。系统查询图书并检查库存。库存足够时,系统扣减库存、记录销售并返回购书结果；否则提示购买失败。

## 数据流图

![书店管理系统数据流图](./diagrams/data-flow.png)

## 数据词典

### 书本
Book_ID : int,给书本编号(1-index)

Book_ISBN : string,书本的ISBN
Book_Name : string,书名
Book_Author : string,作者
Book_Keyword : string,关键词

Book_Price : int,单价(单位是分)
Book_Remain : int,余量

### 用户
User_ID : int,给用户编号(1-index)

User_Type : string("tourist"/"customer"/"employee"/"owner")
User_Name : string,用户名
User_Password : string,密码

### 财务（卖出/购入）信息
Sale_ID : int,给财务记录编号(1-index)

Saler_ID: int,表示这次交易的操作者ID
Sale_Type: string,表示书店卖出("Sale")或进货("Buy")

Book_ID: int,表示买入/卖出书本的ID
Book_ISBN: string,记录交易时的ISBN
Book_Num: int,表示买入/卖出书本数目
Unit_Price: int,记录交易单价(单位是分)
Money: int,表示收支情况。收入用+，支出用-(单位是分)

### 日志信息
Log_ID: int,表示这条日志的编号
Operator_ID: int,表示操作者ID
Log_Type: string,表示操作类型(如"register"、"login"、"create_user"、"insert_book"、"update_book_info"、"sales")

出现在"insert_book"或"update_book_info"的时候:
Book_ID: int,表示被操作的那个书

出现在"register"、"login"或"create_user"的时候:
Object_User: int,表示被操作者ID

出现在"sales"的时候:
Sale_ID:对应财务信息的ID

Operator_Content: string,把具体操作记录下来
Operator_Time: int,以s为单位，记录这一操作发生的时间

## 功能说明

### 日志系统
财务信息存储在日志系统里面，不独立存在
日志和财务信息按操作顺序实时写入外存，查询时读取所需记录。账户和馆藏主体数据也实时读写外存，程序运行中创建的文件总数最多为20个。

update_log: 命令行每一次调用命令之后都会更新系统日志（涉及财务的，会同时更新财务信息）。输入所有需要的(operator_ID,Info)

### 书本系统
insert_book: 读入ISBN、书名、作者、关键词、单价和初始库存，新建一种书
update_book_info：读入ID,更改信息
buy_in: 进货,按照ISBN查书，读入数量和进货单价，增加库存并记录支出
sell_out: 卖出,按照ISBN查书，检查库存后扣减库存并记录收入，返回总价
search_by_..: 按ISBN、书名、作者、关键词的任意组合查询，返回匹配书本的ID
print_info: 读入ID,返回书本的相关信息

### 账号系统
系统首次运行时创建最高权限的店主账户。

login: 输入username,password登录。允许嵌套登录和同一账号多次登录，命令按当前最后登录的账号权限执行。

register: 游客输入username,password自行注册顾客账户。

create_user: 店员可以创建顾客账户，店长还可以创建店员账户。

### 工作报告
工作报告根据员工的操作日志生成。每条记录包含编号、时间、操作类型和对象，店长可按员工查看其操作顺序。

### 用户
顾客登录后可以查书和购书
buy_book,query_book只是调用接口
特别地，buy_book失败会返回失败信息

### 店员
拥有顾客权限，另外可以录入、修改图书、进货和创建顾客账户
new_a_book,new_a_customer,update_a_book,input_book只是调用接口

### 店长
拥有店员权限，另外可以创建店员账户和查看财务、日志及工作报告
new_a_book,new_a_customer,update_a_book,new_a_employee只是调用接口
list_report: 输入员工ID，按操作顺序列出其工作记录的编号和时间
read_report: 读入编号,输出该条操作的类型和对象
list_log: 列出所有日志的编号和时间
read_log: 读入编号,输出对应日志的内容
observe_finance: 读入起止时间，按操作顺序输出该时段的采购和销售明细，并汇总收入、支出和利润。时间取自关联日志的Operator_Time。

## 用户交互设计

未单独说明成功输出的命令默认输出 `success!`，失败时输出 `error: <原因>`。输入或输出中的书名、作者或关键词含空格时用双引号括起，关键词之间用竖线分隔。金额的输入和输出均以分为单位。

- `register <username> <password>`
- `login <username> <password>`
- `buy_book <Book_ISBN> <BookNum>` 成功时输出 `success! you've cost <Total_Price> fen.`，库存不足时输出 `Sorry, we do not have enough copies.`。
- `query_book [<字段> <值>]...`。字段可以是 `Book_ISBN`、`Book_Name`、`Book_Author` 或 `Book_Keyword`。每种满足条件的书输出一行 `<Book_ISBN> <Book_Name> <Book_Author> <Book_Keyword> <Book_Price> <Book_Remain>`。
- `input_book <Book_ISBN> <BookNum> <Unit_Price>`。输入进货数量和进货单价。
- `new_a_book <Book_ISBN> <Book_Name> <Book_Author> <Book_Keyword> <Book_Price> <Book_Remain>`
- `update_a_book <Book_ISBN> <字段> <新值> [<字段> <新值>]...`。可修改ISBN、书名、作者、关键词或单价。
- `new_a_customer <username> <password>`
- `new_a_employee <username> <password>`
- `list_log` 在一行中依次输出所有日志的 `<Log_ID> <Operator_Time>`，以空格分隔。
- `read_log <Log_ID>` 输出一行 `<Log_ID> <Operator_ID> <Log_Type> <Operator_Time> <Operator_Content>`。
- `list_report <Employee_ID>` 在一行中按操作顺序输出该员工工作记录的 `<Log_ID> <Operator_Time>`，以空格分隔。
- `read_report <Log_ID>` 输出一行 `<Log_Type> <操作对象>`。
- `observe_finance <Start_Time> <End_Time>`。起止时间均以秒为单位并包含端点。先输出采购记录，再输出销售记录，两组各按操作顺序排列，每条一行 `<Sale_Type> <Book_ISBN> <Book_Num> <Unit_Price> <Money>`，最后输出一行 `<Income> <Expense> <Profit>`。支出汇总为正数，利润为收入减支出。
