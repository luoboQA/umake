#ifndef _TARGET_H_
#define _TARGET_H_

struct target_st;
typedef struct target_st target;
typedef target* target_list;

/* 创建新目标 */
target* new_target(char* name);

/* 根据名称查找目标 */
target* find_target(char* name);

/* 为目标添加依赖 */
void add_dependency_target(target* tgt, char* dep);

/* 为目标添加规则 */
void add_rule_target(target* tgt, char* rule);

/* 遍历目标的所有规则 */
void for_each_rule(target* tgt, void(*action)(char*));

/* 遍历目标的所有依赖 */
void for_each_dependency(target* tgt, void(*action)(char*));

/* 检查依赖是否比目标更新 */
int dependency_time_stamps(char* name, target* tgt);
#endif
