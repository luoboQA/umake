#include "target.h"
#include "umakeString.h"
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
/*

theTargets → [target: "main"] → [target: "main.o"] → [target: "utils.o"] → NULL
                  │                    │                    │
                  ├─ dep: main.o       ├─ dep: main.c      ├─ dep: utils.c
                  │    utils.o         │                    │
                  └─ rule: gcc...      └─ rule: gcc -c...  └─ rule: gcc -c...

*/
struct target_st {
    target* next;       // 链表中的下一个目标
    char* name;         // 目标名称
    string* dep;        // 依赖列表（链表）
    string* rule;       // 规则列表（链表）
};

static target_list theTargets = NULL;   // 全局目标链表头

/* 将目标追加到链表末尾 */
void appendTarget(target_list* list, target* t) {
    while (*list != NULL) {
        list = &((*list)->next);
    }
    *list = t;
}

/* 创建新目标并加入全局链表 */
target* new_target(char* name) {
    target* t = malloc(sizeof(target));
    if (t != NULL) {
        t->next = NULL;
        t->name = strdup(name);
        t->dep = NULL;
        t->rule = NULL;
    }
    appendTarget(&theTargets, t);
    return t;
}

/* 在全局链表中查找目标 */
target* find_target(char* name) {
    target_list l = theTargets;
    while ((l != NULL) && (strcmp(l->name, name) != 0)) {
        l = l->next;
    }
    return l;
}

/* 为目标添加依赖 */
void add_dependency_target(target* tgt, char* dep) {
    addString(&(tgt->dep), dep);
}

/* 为目标添加规则 */
void add_rule_target(target* tgt, char* rule) {
    addString(&(tgt->rule), rule);
}

/* 遍历依赖并执行动作 */
void for_each_dependency(target* tgt, void(*action)(char*)) {
    execDepRules(tgt->dep, action);
}

/* 遍历规则并执行动作 */
void for_each_rule(target* tgt, void(*action)(char*)) {
    for_each_string(tgt->rule, action);
}

/* 检查依赖的时间戳 */
int dependency_time_stamps(char* name, target* tgt) {
    return check_timestamps(name, tgt->dep);
}