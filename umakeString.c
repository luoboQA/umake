#include "umakeString.h"
#include "target.h"
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

// 核心数据结构
struct string_st {
    string* next;   // 指向下一个节点
    char* name;     // 存储的字符串
};

/* 在链表末尾添加新字符串 */
void addString(string_list* s, char* name) {
    while (*s != NULL) {
        s = &((*s)->next);
    }
    *s = new_string(name);
}

/* 创建新字符串节点 */
string* new_string(char* name) {
    string* s = malloc(sizeof(string));
    if (s != NULL) {
        s->next = NULL;
        s->name = strdup(name);
    }
    return s;
}

/* 遍历字符串链表并执行动作 */
void for_each_string(string_list list, void(*action)(char*)) {
    while (list != NULL) {
        action(list->name);
        list = list->next;
    }
}

char* getStringName(string* str) {
    return str->name;
}

/* 递归处理依赖链：对每个依赖，若其自身为目标则先处理其依赖和规则 */
void execDepRules(string_list list, void(*action)(char*)) {
    while (list != NULL) {
        target* currTarget = find_target(list->name);
        // 如果当前依赖也是一个目标，则先处理它的依赖和规则
        if (currTarget != NULL) {
            for_each_dependency(currTarget, action);
            // 检查依赖文件是否比目标文件更新，如果是则执行规则
            FILE* file = fopen(list->name, "r");
            int timestamp = dependency_time_stamps(list->name, currTarget);
            // 如果目标文件不存在或依赖文件更新于目标文件，则执行规则
            if ((file == NULL) || (timestamp == 1)) {
                for_each_rule(currTarget, action);
            }
        }
        list = list->next;
    }
}

/* 检查依赖中是否有比目标文件更新的 */
int check_timestamps(char* name, string_list list) {
    struct stat targetTime;  // 用于存储目标文件的状态信息
    struct stat times;       // 用于存储依赖文件的状态信息
    /**
     * stat() 系统调用：获取文件的状态信息
     * 参数1：文件路径
     * 参数2：指向 struct stat 的指针，用于接收文件信息
     */
    if (stat(name, &targetTime) != 0) {
        // stat() 返回非0，说明文件不存在或无法访问
        // 目标文件不存在，需要创建/重建它
        return 0;  // 返回0表示"需要重建"
    }
    
    // 提取目标文件的修改时间，用于后续比较
    long targetMod = targetTime.st_mtime;
    
    // 遍历字符串链表，list 指向当前节点
    while (list != NULL) {

        if (stat(list->name, &times) == 0) {
            // stat() 成功，文件存在，获取到修改时间
            
            /**
             * 比较时间戳：
             * 如果依赖文件的修改时间 > 目标文件的修改时间
             * 说明依赖文件比目标文件"新"，目标需要重新构建
             * 
             * 例子：
             *   main.c 修改时间 10:05
             *   main.o 修改时间 10:00
             *   10:05 > 10:00 → 需要重新编译
             */
            if (times.st_mtime > targetMod) {
                return 1;  // 有依赖更新于目标，需要重建
            }
        }
        // 注意：如果 stat() 失败（依赖文件不存在），忽略它
        // 这可能导致问题，但原代码选择继续检查其他依赖
        
        // 移动到链表的下一个节点
        list = list->next;
    }
    return 0;
}