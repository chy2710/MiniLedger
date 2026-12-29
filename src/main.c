/*
 * 小账本 MiniLedger — 第 1 周版本
 * 功能：记一笔账 + 查看全部（数据只在内存中，退出不保存）
 * 编译：gcc -std=c99 src/main.c -o miniledger.exe
 */
#include <stdio.h>
#define DATA_FILE "../data/records.dat"  /* Dev-C++ 运行时工作目录是 src/ */
#define MAX_RECORDS 100

/* 一笔账的结构体 */
typedef struct {
    int    id;                  /* 编号，从 1 开始 */
    char   date[11];            /* 日期 "2026-12-17"，10 个字符 + '\0' */
    int    type;                /* 0 = 支出，1 = 收入 */
    char   category[20];        /* 分类，如 "餐饮" */
    double amount;              /* 金额，大于 0 */
    char   note[50];            /* 备注 */
} Record;
/* 全局状态：所有功能都围着这个数组读写 */
Record records[MAX_RECORDS];
int count = 0;                  /* 已有笔数，也是新记录的插入位置 */
int next_id = 1;                /* 下一笔的编号 */

/* 函数声明（写在 main 前面，C 语言要求先声明后使用） */
void showMenu(void);
int  readInt(int *out);
void saveToFile(const char *filename);
void loadFromFile(const char *filename);
void showStats(void);
void addRecord(void);
void listAll(void);

int main(void)
{
    int choice;
    loadFromFile(DATA_FILE);

    while (1) {
        showMenu();

        if (!readInt(&choice)) {
            printf("输入无效，请输入数字！\n");
            continue;
        }

        if (choice == 1) {
            addRecord();
        } else if (choice == 2) {
            listAll();
        } else if (choice == 3) {
            showStats();

        } else if (choice == 0) {
        	saveToFile(DATA_FILE);
            printf("再见！\n");
            break;
        } else {
            printf("没有这个选项，请重新选择。\n");
        }
    }

    return 0;
}

/* 打印菜单 */
void showMenu(void)
{
    printf("\n========== 小账本 ==========\n");
    printf("1. 记一笔\n");
    printf("2. 查看全部\n");
    printf("3. 收支统计\n");
    printf("0. 退出\n");
    printf("请选择：");
}

/*
 * 安全读取整数：成功返回 1，失败返回 0
 * 输入字母时 scanf 读不到数字，字母会留在缓冲区，
 * 必须用 getchar 清掉，否则下一次 scanf 还会读到它，造成死循环。
 */
int readInt(int *out)
{
    if (scanf("%d", out) == 1) {
        return 1;
    }
    while (getchar() != '\n') {
        /* 空循环体：把错误输入全部丢掉 */
    }
    return 0;
}

/* 记一笔账（FR-01、FR-02、FR-03） */
void addRecord(void)
{
    Record r;                   /* 先写进临时结构体，校验通过再放入数组 */
    int t;

    if (count >= MAX_RECORDS) {
        printf("账本已满，最多 %d 笔。\n", MAX_RECORDS);
        return;
    }

    printf("日期（YYYY-MM-DD）：");
    scanf("%10s", r.date);      /* %10s 限制最多读 10 字符，防止溢出 */

    printf("类型（0=支出，1=收入）：");
    if (!readInt(&t) || (t != 0 && t != 1)) {
        printf("类型无效，取消本次记录。\n");
        while (getchar() != '\n') {
        }
        return;
    }
    r.type = t;

    printf("分类（如 餐饮）：");
    scanf("%19s", r.category);

    printf("金额：");
    if (scanf("%lf", &r.amount) != 1 || r.amount <= 0) {
        printf("金额必须大于 0，取消本次记录。\n");
        while (getchar() != '\n') {
        }
        return;
    }

    printf("备注（单个词）：");
    scanf("%49s", r.note);

    /* 校验全部通过，写入数组 */
    r.id = next_id++;
    records[count] = r;         /* 结构体可以整体赋值，不用逐个字段复制 */
    count++;                    /* 关键：先写在 records[count]，再 count++ */

    printf("记录成功！第 %d 笔。\n", r.id);
}

/* 查看全部账单（FR-04） */
void listAll(void)
{
    int i;

    if (count == 0) {
        printf("暂无数据，先记一笔吧。\n");
        return;
    }

    printf("\n编号  日期        类型   分类      金额      备注\n");
    for (i = 0; i < count; i++) {
        printf("%-5d %-11s %-5s  %-9s %8.2f  %s\n",
               records[i].id,
               records[i].date,
               records[i].type == 1 ? "收入" : "支出",
               records[i].category,
               records[i].amount,
               records[i].note);
    }
}

/* 退出时把数组写入文件（FR-11） */
void saveToFile(const char *filename)
{
	FILE*fp;
	int i;
	fp=fopen(filename,"w");
	if(fp==NULL){
		printf("保存失败");
		return; 
	} 
	for(i=0;i<count;i++){
		fprintf(fp,"%d %s %d %s %.2f %s\n",
		records[i].id,        /* 编号 */
        records[i].date,      /* 日期 */
        records[i].type,      /* 类型 0/1 */
        records[i].category,  /* 分类 */
        records[i].amount,    /* 金额 */
        records[i].note);     /* 备注 */
	}
	fclose(fp);
	printf("数据已保存（共 %d 笔）。\n", count);
}


/* 启动时把文件读回数组（FR-12） */
void loadFromFile(const char *filename)
{
	FILE *fp;
    Record r;                       /* 临时变量：先读到这里，合格再放进数组 */

    fp = fopen(filename, "r");      /* "r" = read，读模式 */
    if (fp == NULL) {
        return;                     /* 第一次运行还没文件，正常，直接退出 */
    }

    while (count < MAX_RECORDS) {   /* 别读爆数组 */
        /* 读满 6 个字段才算一条完整记录，读到文件末尾会返回 EOF，跳出循环 */
        if (fscanf(fp, "%d %10s %d %19s %lf %49s",
                   &r.id, r.date, &r.type, r.category, &r.amount, r.note) != 6) {
            break;
        }
        records[count] = r;         /* 和 addRecord 一样：先放 records[count] */
        count++;                    /* 再 count++ */

        if (r.id >= next_id) {      /* 维护编号，避免重启后新账撞号 */
            next_id = r.id + 1;
        }
    }

    fclose(fp);
    printf("已读取 %d 条记录。\n", count);
}
/* 收支统计（FR-08） */
void showStats(void)
{
    double totalIncome = 0.0;
    double totalExpense = 0.0;
    int i;

    if (count == 0) {
        printf("暂无数据，先记一笔吧。\n");
        return;
    }

    for (i = 0; i < count; i++) {
        if (records[i].type == 1) {
            totalIncome += records[i].amount;   /* += 就是"在原来的基础上加" */
        } else {
            totalExpense += records[i].amount;   /* 支出累加 */
        }
    }

    printf("总收入：%.2f\n", totalIncome);
    printf("总支出：%.2f\n", totalExpense);
    printf("结余：%.2f\n", totalIncome - totalExpense);
}

