# # Bookstore 需求分析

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
Sale_ID : int,给工作编号(1-index)

Saler_ID: int,表示这一次工作由哪个店员(店长)完成
Sale_Type: string,表示这一次工作的类型("Sale"/"Buy")

Book_ID: int,表示买入/卖出书本的ID
Book_Num: int,表示买入/卖出书本数目
Money: int,表示收支情况。收入用+，支出用-(单位是分)

### 日志信息
Log_ID: int,表示这条日志的编号
Operator_ID: int,表示操作者ID
Log_Type: string,表示操作类型(1:"register/login" 2:"update_book_info"书本信息被修改 3:"sales")

出现在"update_book_info"的时候:
Book_ID: int,表示被操作的那个书

出现在"register/login"的时候:
Object_User: int,表示被操作者ID

出现在"sales"的时候:
Sale_ID:对应财务信息的ID

Operator_Content: string,把具体操作记录下来
Operator_Time: int,以s为单位，记录这一操作发生的时间

## 功能说明

### 日志系统
财务信息存储在日志系统里面，不独立存在
用vector把所有日志按时间升序存储

update_log: 命令行每一次调用命令之后都会更新系统日志（涉及财务的，会同时更新财务信息）。输入所有需要的(operator_ID,Info)

### 书本系统
insert_book: 读入信息(ISBN,书名等等)，新建一种书
update_book_info：读入ID,更改信息
buy_in: 进货,读入ID和操作本数,更改书本库存
sell_out: 卖出,读入ID和操作本数，更改书本库存
serach_by_..: 读入一部分信息，输出书本的ID
print_info: 读入ID,返回书本的相关信息

### 账号系统
login: 输入username,pasword,登录。更新权限
register: 输入username,password,新建。要求有一定权限才能操作成功

### 工作报告
一堆文本，用vector存,每个有编号和时间

### 用户
需要权限
buy_book,query_book只是调用接口
特别地，buy_book失败会返回失败信息

### 店员
需要权限
new_a_book,new_a_customer,update_a_book,input_book只是调用接口
report: 写工作报告,输入就是一段文本,新增一篇文本

### 店长
需要权限
new_a_book,new_a_customer,update_a_book,new_a_employee只是调用接口
list_report: 列出所有工作报告的编号和时间
read_report: 读入编号,输出报告内容
list_log: 列出所有日志的编号和时间
read_log: 读入编号,输出对应日志的内容
observe_finance: 读入长度，输出最近几次的收支

## 用户交互设计
register <username> <password>
login <username> <password>

buy_book <BookID> <BookNum> : 
成功: success! you've cost <Price> fen.
失败: sorry, our remained books are not enough.

query_book <F1> <F2> ... 其中每个Fn由<info_type>(="Book_Author",...) <info>组成:
返回若干行,每行对应满足条件的一种书,格式是 <Book_ISBN> <Book_Name> ...

input_book <BookID> <BookNum>
new_a_book <Book_ISBN> <Book_Name> ...
new_a_customer <username> <password>
report <content>

new_a_emloyee <username> <password>

list_log : 
返回一行,对应所有日志的编号和时间,空格分开

read_log <Log_ID> :
返回一行,<Operator_Type> , <Log_ID> , ...空格分开

list_report和read_report同理

observe_finance <Length> : 
返回一行,<Monney_1> ... 空格分开 