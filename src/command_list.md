# Bookstore 指令速查

[标准要求](../docs/标准要求.md) · [参数限制](#参数限制) · [输出与边界](#输出与边界)

## 指令与权限

权限为最低要求。参数数不含完整指令名，先识别 `show finance`、`report finance`、`report employee`。问号表示可省略，加号表示至少一次。

| 完整文法 | 权限 | 参数数 |
| --- | ---: | ---: |
| `quit` | 0 | 0 |
| `exit` | 0 | 0 |
| `su [UserID] ([Password])?` | 0 | 1–2 |
| `logout` | 1 | 0 |
| `register [UserID] [Password] [Username]` | 0 | 3 |
| `passwd [UserID] ([CurrentPassword])? [NewPassword]` | 1 | 2–3 |
| `useradd [UserID] [Password] [Privilege] [Username]` | 3 | 4 |
| `delete [UserID]` | 7 | 1 |
| `show (-ISBN=[ISBN] \| -name="[BookName]" \| -author="[Author]" \| -keyword="[Keyword]")?` | 1 | 0–1 |
| `buy [ISBN] [Quantity]` | 1 | 2 |
| `select [ISBN]` | 3 | 1 |
| `modify (-ISBN=[ISBN] \| -name="[BookName]" \| -author="[Author]" \| -keyword="[Keyword]" \| -price=[Price])+` | 3 | 1–5 |
| `import [Quantity] [TotalCost]` | 3 | 2 |
| `show finance ([Count])?` | 7 | 0–1 |
| `log` | 7 | 0 |
| `report finance` | 7 | 0 |
| `report employee` | 7 | 0 |

## 参数限制

| 字段 | 最大长度 | 规则 |
| --- | ---: | --- |
| UserID、所有密码 | 30 | ASCII 字母、数字、下划线 |
| Username | 30 | 可见 ASCII 字符 |
| Privilege | 1 | 1、3、7，创建时严格低于当前权限 |
| ISBN | 20 | 可见 ASCII 字符，修改时不能与自身或其他书重复 |
| BookName、Author | 60 | 可见 ASCII 字符，排除双引号 |
| Keyword | 60 | 同上，含竖线的总长度，各段非空且不重复，查询只允许一段 |
| Quantity | 10 | 纯数字，1 至 2147483647 |
| Count | 10 | 纯数字，0 至 2147483647 |
| Price、TotalCost | 13 | 数字和小数点组成的合法数值，售价可为零，总成本必须为正 |

## 输出与边界

- 保留原文，只按普通空格分词，忽略首尾空格，连续空格视为一个。空行或纯空格无输出。Tab 非法。
- 保留大小写、引号和选项顺序，按第一个等号切分。`show -name="A=B"` 合法。选项值不可为空，modify 同一选项不可重复。
- su 仅严格高权限可免密，passwd 仅店主可省略原密码，主动提供的密码必须正确。删除账户前检查整个登录栈。
- select 可创建新书。modify、import 需已选书。buy 直接指定 ISBN，扣减库存并输出总价。import 输入总成本。
- 指令非法或操作失败输出 `Invalid\n`。合法退出指令不能带参数。EOF 正常退出。
- show 按 ISBN 字典序升序，无结果输出空行。每本书输出 `ISBN\tBookName\tAuthor\tKeyword\tPrice\tQuantity\n`。
- show finance 输出 `+ 1.23 - 4.56\n`。无交易查全部输出 `+ 0.00 - 0.00\n`，显式查 0 笔输出空行，超过交易数则失败。用户输入 -1 非法。
- 金额固定输出两位小数。log、report finance、report employee 格式自定，需手动展示。
