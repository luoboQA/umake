#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <ctype.h>
#include "arg_parse.h"

/* 单词计数器
 * line : 要处理的字符串
 * 返回值：字符串中由空白字符分隔的单词数量
 * 副作用：将原字符串中的空白字符替换为 '\0'，从而原地分割单词
*/
static int wordCounter(char* line) {
    int numWords = 0;           // 单词计数器
    bool onWord = false;        // 当前是否在单词内部
    char lastChar = '\0';       // 记录最后一个字符，用于边界处理
    
    // 遍历字符串的每个字符
    for (int i = 0; line[i] != '\0'; i++) {
        lastChar = line[i];     // 保存当前字符作为最后一个字符
        
        if (onWord) {
            // 状态：当前在单词内部
            if (isspace(line[i])) {
                // 遇到空白 → 单词结束
                numWords++;         // 单词计数加1
                onWord = false;     // 状态切换为"不在单词中"
                line[i] = '\0';     // 将空白替换为字符串结束符，分割单词
            }
        } else {
            if (!(isspace(line[i]))) {
                // 遇到非空白 → 单词开始
                onWord = true;      // 状态切换为"在单词中"
                // 注意：这里不替换，保留单词的第一个字符
            } else {
                // 是空白，将其替换为结束符
                line[i] = '\0';
            }
        }
    }
    
    // 处理边界情况：如果最后一个字符不是空白，说明最后一个单词还没计数
    // 例如：字符串以单词结尾，没有后续空白触发单词结束
    if (!isspace(lastChar)) {
        numWords++;
    }
    
    return numWords;
}

/* 单词解析
 * line : 原始字符串（已被 wordCounter 修改过）
 * len  : 单词的数量
 * 返回值：指向单词起始位置的指针数组，最后一个元素为 NULL
*/
static char** wordParse(char* line, int len) {
    // 分配指针数组：len 个单词指针 + 1 个 NULL 结束符
    char** args = malloc((len + 1) * (sizeof(char*)));
    if (args == NULL) {
        return NULL;  // 内存分配失败
    }
    args[len] = NULL;  // 设置数组末尾为 NULL
    
    bool onWord = false;    // 当前是否在单词中
    int lineIndex = 0;      // 遍历 line 的索引
    int argsIndex = 0;      // 填充 args 的索引
    
    // 遍历整个字符串，直到收集完所有单词
    while (argsIndex != len) {
        if (onWord) {
            // 在单词中：寻找单词结束
            if (line[lineIndex] == '\0') {
                onWord = false;  // 遇到结束符，单词结束
            }
        } else {
            // 不在单词中：寻找单词开始
            if (line[lineIndex] != '\0') {
                // 找到单词起点，记录地址
                args[argsIndex] = &line[lineIndex];
                argsIndex++;        // 移动到下一个数组槽位
                onWord = true;      // 进入单词内部状态
            }
        }
        lineIndex++;  // 移动到下一个字符
    }
    
    return args;
}

/* 参数解析入口
 * line  : 原始命令字符串
 * argcp : 输出参数，存储单词数量
 * 返回值：字符串数组，每个元素指向一个单词
*/
char** arg_parse(char* line, int *argcp) {
    // 第一步：统计单词数量并分割字符串
    int numWords = wordCounter(line);
    *argcp = numWords;  // 通过输出参数返回单词数量
    
    // 第二步：构建指针数组
    return wordParse(line, numWords);
}
/*

原始字符串 line (被修改后):
┌────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┬────┐
│ g  │ c  │ c  │ \0 │ -  │ o  │ \0 │ m  │ a  │ i  │ n  │ \0 │ m  │ a  │ i  │ n  │ .  │ c  │ \0 │
└────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┴────┘
  ↑              ↑         ↑                   ↑
  │              │         │                   │
args[0] ─────────┘         │                   │
args[1] ───────────────────┘                   │
args[2] ───────────────────────────────────────┘
args[3] ───────────────────────────────────────────────────────────────────────────┘

args 数组:
┌─────────┬─────────┬─────────┬─────────┬──────┐
│ args[0] │ args[1] │ args[2] │ args[3] │NULL  │
└─────────┴─────────┴─────────┴─────────┴──────┘
    ↓         ↓         ↓         ↓
   "gcc"     "-o"     "main"   "main.c"
*/