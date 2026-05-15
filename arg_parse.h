#ifndef _ARG_PARSE_H_
#define _ARG_PARSE_H_

/* Arg_Parse
 * line  - 要解析的字符串
 * argcp - 用于返回解析出的参数数量
 * 返回值：从 line 中解析出的字符串数组（以 NULL 结尾）
*/
char** arg_parse(char *line, int *argcp);

#endif

