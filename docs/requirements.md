# # Bookstore 需求分析

## 业务流图

![书店管理系统业务流图](./diagrams/business-flow.png)

顾客输入 ISBN 和购买数量。系统查询图书并检查库存。库存足够时，系统扣减库存、记录销售并返回购书结果；否则提示购买失败。

## 数据流图

![书店管理系统数据流图](./diagrams/data-flow.png)

## 数据词典

### 书本
Book_Id : int,给书本编号(1-index)

Book_ISBN : string,书本的ISBN
Book_Name : string,书名
Book_Author : string,作者
Book_Keyword : string,关键词

Book_Price : int,单价
Book_Remain : int,余量

### 用户
User_ID : int,给用户编号(1-index)

User_Type : string("tourist"/"customer"/"employee"/"owner")
User_Name : string,用户名
User_Password : string,密码

### 工作报告
Work_ID : int,给工作编号(1-index)

Work_Employee: int,表示这一次工作由哪个店员完成
Work_Type: string,表示这一次工作的类型("Sale"/"Buy")
Work_Customer: int,如果work_Type是"Buy"那么为0,否则表示买书顾客的ID 

Book_ID: int,表示买入/卖出书本的ID
Book_Num: int,表示买入/卖出书本数目
Money: int,表示收支情况。收入用+，支出用-

### 系统日志
Operator: int,表示操作者ID(只能是员工或者老板)
Info_Type: string,表示操作类型(1:"register"新开一个账户（老板权限下，新开员工/员工权限下，新开顾客） 2:"update_book_info"馆藏被修改)

Book_ID: int,在"update_book_info"的时候，表示被操作的那个书
Book_Num: int,表示被操作书的数目变化量(buy时>0,sale时<0)

Object_user: int,表示被操作者ID(在"register"的时候)

Operator_Content: string,记录其余需要记录的信息(待定)