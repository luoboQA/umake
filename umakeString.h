#ifndef _UMAKESTRING_
#define _UMAKESTRING_

struct string_st; 
typedef struct string_st string;
typedef string* string_list;

string* new_string(char* name); // 创建新字符串节点
void addString(string_list* s, char* name); // 在链表末尾添加新字符串
void for_each_string(string_list list, void(*action)(char*)); // 遍历字符串链表并执行动作
char* getStringName(string* str); // 获取字符串内容
void execDepRules(string_list list, void(*action)(char*)); // 递归处理依赖链：对每个依赖，若其自身为目标则先处理其依赖和规则
int check_timestamps(char* name, string_list list); // 检查依赖中是否有比目标文件更新的
#endif