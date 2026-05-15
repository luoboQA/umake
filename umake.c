/* CSCI 347 micro-make */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <ctype.h>
#include <string.h>
#include "arg_parse.h"
#include "target.h"
#include "umakeString.h"
#include <fcntl.h>


/* Process Line
 * line   The command line to execute.
 * This function interprets line as a command line.  It creates a new child
 * process to execute the line and waits for that process to complete. 
 * 
 * 功能：将一行命令解释为命令行，创建子进程执行该命令，并等待子进程完成。
 * 支持输入/输出重定向（<、>、>>）。
 */
void processline(char* line);

/* Assign Var
 * line	  The string containing the environment variable assignment
 * This function assigns an environment variable from a given string
 * 
 * 功能：从给定字符串中解析环境变量赋值（格式：VAR=value），并设置到环境中。
 */
void assignVar(char* line);

/* Expand
 * orig    The input string that may contain variables to be expanded
 * new     An output buffer that will contain a copy of orig with all
 *         variables expanded
 * newsize The size of the buffer pointed to by new
 * returns 1 upon success or 0 upon failure.
 * 
 * Example: "Hello, ${PLACE}" will expand to "Hello, World" when the environment
 * variable PLACE="World".
 * 
 * 功能：将 orig 中的 ${VAR} 形式的环境变量替换为实际值，结果存入 new 缓冲区。
 * 返回值：成功返回 1，失败返回 0。
 */
int expand(char* orig, char* new, int newsize);

/* Process Target
 * line The name of the target with its dependencies
 * This function creates a new target and links its dependencies to itself
 * It then assigns the target as the global target
 * 
 * 功能：解析目标行（格式：target: dependency1 dependency2 ...），创建新目标，
 * 并将依赖添加到该目标中。返回创建的目标指针。
 */
target* processTarget(char* line);

/* Process Rules
 * line The rule for the global target
 * This function links the rule to the global target
 * 
 * 功能：将规则行（以制表符开头）添加到当前目标中。
 */
void processRules(target* target, char* line);

/* Main entry point.
 * argc    A count of command-line arguments 
 * argv    The command-line argument values
 *
 * Micro-make (umake) reads from the uMakefile in the current working
 * directory.  The file is read one line at a time.  Lines are processed
 * as targets with their dependencies list, and links said dependencies
 * to the target. Lines leading with the character ('\t') are interpreted
 * as a rule and linked to the target listed directly before the rule
 * minus the leading tab. After the file is processed, umake finds each
 * listed target from the command-line arguments and sends each of its
 * rules to processline.
 * 
 * 程序主入口：
 * 1. 打开当前目录下的 uMakefile 文件；
 * 2. 逐行解析文件：处理目标行、规则行和环境变量赋值；
 * 3. 对于命令行中指定的每个目标，先处理其依赖，再检查是否需要执行规则。
 */
int main(int argc, const char* argv[]) {
  // 打开 uMakefile 文件
  FILE* makefile = fopen("./uMakefile", "r");
  if (makefile == NULL) {
    fprintf(stderr, "%s\n", "No uMakefile found. Exitting...");
    exit(1);
  }
  
  size_t  bufsize = 0;
  char*   line    = NULL;
  ssize_t linelen = getline(&line, &bufsize, makefile);  // 读取第一行
  target* currTarget = NULL;  // 当前正在处理的目标
  
  // 逐行解析 uMakefile
  while(-1 != linelen) {
    // 去除行尾的换行符
    if(line[linelen-1]=='\n') {
      linelen -= 1;
      line[linelen] = '\0';
    }

    // 以制表符开头的行是规则
    if(line[0] == '\t') {
      processRules(currTarget, &line[1]);  // 跳过制表符，将规则添加到当前目标
    } else {
      // 包含 '=' 的是环境变量赋值
      if (strchr(line, '=')) {
        assignVar(line);
      } 
      // 包含 ':' 的是目标定义行
      else if (strchr(line, ':')) {
        currTarget = processTarget(&line[0]);  // 解析目标及依赖，更新当前目标
      }
    }

    linelen = getline(&line, &bufsize, makefile);  // 读取下一行
  }
  
  // 处理命令行中指定的每个目标
  for(int i = 1; argv[i] != NULL; i++) {
    target* foundTarget = find_target((char*)argv[i]);  // 查找目标
    
    if (foundTarget != NULL) {
      // 先处理所有依赖（递归地执行依赖的规则）
      for_each_dependency(foundTarget, processline);
      
      // 检查目标文件是否存在，以及依赖是否比目标更新
      FILE* currFile = fopen((char*)argv[i], "r");
      int timestamps = dependency_time_stamps((char*)argv[i], foundTarget);
      
      // 如果目标文件不存在，或者有依赖比目标新，则执行规则
      if ((currFile == NULL) || (timestamps == 1)) {
        for_each_rule(foundTarget, processline);
      }
    }
  }
  
  free(line);  // 释放行缓冲区
  return EXIT_SUCCESS;
}

/* Process Targets
 * 功能：解析目标行，例如 "main: main.c util.c"
 * 步骤：
 * 1. 找到 ':' 分隔符，将其替换为空格以便解析；
 * 2. 使用 arg_parse 分割出目标名和依赖列表；
 * 3. 创建新的 target 结构；
 * 4. 将依赖依次添加到目标中；
 * 5. 返回创建的目标指针。
 */
target* processTarget(char* line) {
  int i = 0;
  // 找到 ':' 的位置
  while(line[i] != ':') {
    i++;
  }
  line[i] = ' ';  // 将 ':' 替换为空格，便于参数解析
  
  int numArgs = 0;
  char** parsed_args = arg_parse(line, &numArgs);  // 分割出所有单词
  if (numArgs == 0) {
    free(parsed_args);
    return NULL;
  }
  
  char* newTarget = parsed_args[0];  // 第一个单词是目标名
  target* target = new_target(newTarget);  // 创建新目标
  
  // 剩余的单词都是依赖
  int index = 1;
  for (; parsed_args[index] != NULL; index++) {
    add_dependency_target(target, parsed_args[index]);
  }
  
  free(parsed_args);
  return target;
}

/* Process Rules
 * 功能：将规则行添加到当前目标中
 * 参数：target - 当前目标，line - 规则内容（不含开头的制表符）
 */
void processRules(target* target, char* line) {
  add_rule_target(target, line);
}

/* Assign Var
 * 功能：设置环境变量
 * 格式：VAR=value，支持行内注释（#）
 * 步骤：
 * 1. 找到 '=' 的位置，替换为空格；
 * 2. 处理注释：将 '#' 及其之后的内容截断；
 * 3. 使用 arg_parse 分割出变量名和值；
 * 4. 调用 setenv 设置环境变量。
 */
void assignVar(char* line) {
  int i = 0;
  // 找到 '=' 的位置
  while(line[i] != '=') {
    i++;
  }
  line[i] = ' ';  // 将 '=' 替换为空格
  
  // 处理注释：将 '#' 替换为字符串结束符
  for (int j = 0; j < strlen(line); j++) {
    if (line[j] == '#') {
      line[j] = '\0';
    }
  }
  
  int splitLen = 0;
  char** split = arg_parse(line, &splitLen);  // 分割出变量名和值
  int status = setenv(split[0], split[1], 1);  // 设置环境变量，覆盖已有值
  if (status == -1) {
    printf("Setting environment variable failed... Moving on\n");
  }
  free(split);
}

/* Expand
 * 功能：展开字符串中的环境变量
 * 语法：${VAR_NAME}
 * 处理规则：
 * - 遇到 '#' 表示注释开始，后面的内容被忽略；
 * - 遇到 '>' 符号会被替换为空格（处理某种特殊语法）；
 * - 遇到 ${VAR} 时，查找环境变量并替换为实际值；
 * - 其他字符原样复制。
 * 返回值：成功返回 1，失败返回 0（缓冲区太小或语法错误）。
 */
int expand(char* orig, char* new, int newsize) {
  int newIndex = 0;
  int varIndex = 0;
  for (int i = 0; i < strlen(orig); i++) {
    // 遇到注释开始符，停止处理
    if (orig[i] == '#') {
      break;
    }
    
    // 处理 '>' 符号（可能用于重定向解析前的预处理）
    // 当 '>' 单独出现时（前面不是 '>'），替换为空格
    if ((i != 0) && (orig[i] == '>') && (orig[i-1] != '>')) {
      new[newIndex] = ' ';
      newIndex++;
      if (newIndex == newsize) return 0;
    }
    // 当 '>' 消失时（前面是 '>' 但当前不是 '>'），也添加空格
    if ((i != 0) && (orig[i] != '>') && (orig[i-1] == '>')) {
      new[newIndex] = ' ';
      newIndex++;
      if (newIndex == newsize) return 0;
    }

    // 处理环境变量：${VAR}
    if ((orig[i] == '$') && (i < strlen(orig)-1) && (orig[i+1] == '{')) {
      int varLen = 0;
      varIndex = i;
      i += 2;  // 跳过 '${'
      
      // 查找变量名结束位置 '}'
      while (orig[i] != '}') {
        if ((i == strlen(orig)) || (isspace(orig[i]))) {
          return 0;  // 语法错误：未找到 '}' 或遇到空白
        }
        varLen++;
        i++;
        if (varLen > strlen(orig)) return 0;  // 防止无限循环
      }
      
      if (varLen == 0) return 0;  // 空变量名
      
      // 提取变量名
      char* envVar = strndup(&orig[varIndex+2], varLen);
      char* expandedVar = getenv(envVar);  // 获取环境变量的值
      free(envVar);
      
      // 如果环境变量存在，将其值复制到输出缓冲区
      if (expandedVar != NULL) {
        for (int j = 0; j < strlen(expandedVar); j++) {
          new[newIndex] = expandedVar[j];
          newIndex++;
          if (newIndex == newsize) {
            printf("Buffer is too full\n");  
            return 0;
          }
        }
      }
    } else {
      // 普通字符直接复制
      new[newIndex] = orig[i];
      newIndex++;
      if (newIndex == newsize) return 0;
    }
  }
  new[newIndex] = '\0';  // 添加字符串结束符
  return 1;
}


/* Process Line
 * 功能：执行一条命令，支持输入/输出重定向
 * 
 * 处理步骤：
 * 1. 使用 expand 展开命令中的环境变量；
 * 2. 使用 arg_parse 将命令分割为参数数组；
 * 3. 检测重定向符号（<、>、>>）的位置；
 * 4. fork 子进程；
 * 5. 在子进程中根据重定向类型设置标准输入/输出；
 * 6. 调用 execvp 执行命令；
 * 7. 在父进程中等待子进程结束。
 * 
 * 重定向支持：
 * - > file   : 输出重定向（覆盖模式）
 * - >> file  : 输出重定向（追加模式）
 * - < file   : 输入重定向
 * - 同时支持 < 和 > 组合
 */
void processline (char* line) {
  char newBuf[1024];
  int status = expand(line, newBuf, 1024);  // 展开环境变量
  if (status != 1) {
    printf("Failed to parse line. Processing next line...\n");
    return;
  }
  
  int numArgs = 0;
  char* buff_copy = strdup(newBuf);
  char** parsed_args = arg_parse(buff_copy, &numArgs);  // 分割命令和参数

  if (numArgs == 0) {
    free(buff_copy);
    free(parsed_args);
    return;
  }
  
  // 检测重定向符号的位置
  int redirectIndex = 0;   // 输入重定向 '<' 的索引
  int appendIndex = 0;     // 追加重定向 '>>' 的索引
  int truncateIndex = 0;   // 覆盖重定向 '>' 的索引
  
  for (int i = 0; parsed_args[i] != NULL; i++) {
    char* curr = parsed_args[i];
    if ((strlen(curr) == 2) && (curr[0] == '>') && (curr[1] == '>')) {
      appendIndex = i;           // 找到 '>>'
    } else if (curr[0] == '>') {
      truncateIndex = i;         // 找到 '>'
    } else if (curr[0] == '<') {
      redirectIndex = i;         // 找到 '<'
    }
  }
  
  const pid_t cpid = fork();  // 创建子进程
  switch(cpid) {
    case -1: {
      perror("fork");
      break;
    }
    
    case 0: {  // 子进程
      // 同时处理输入重定向和输出重定向（覆盖模式）
      if ((truncateIndex > 0) && (redirectIndex > 0)) { 
        close(0);  // 关闭标准输入
        open(parsed_args[redirectIndex+1], O_RDONLY|O_CREAT);  // 打开输入文件
        close(1);  // 关闭标准输出
        open(parsed_args[truncateIndex+1], O_WRONLY|O_CREAT|O_TRUNC, 0666);  // 打开输出文件
        parsed_args[redirectIndex] = NULL;  // 移除重定向符号
        execvp(parsed_args[0], parsed_args);  // 执行命令
        exit(EXIT_FAILURE);
      } 
      // 处理追加重定向 '>>'
      else if ((appendIndex > 0) && (parsed_args[appendIndex+1] != NULL)) { 
        close(1);
        open(parsed_args[appendIndex+1], O_WRONLY|O_CREAT|O_APPEND, 0666);
        parsed_args[appendIndex] = NULL;
        execvp(parsed_args[appendIndex-1], parsed_args);
        exit(EXIT_FAILURE);
      } 
      // 仅处理覆盖重定向 '>'
      else if (truncateIndex > 0) {
        close(1);
        open(parsed_args[truncateIndex+1], O_WRONLY|O_CREAT|O_TRUNC, 0666);
        parsed_args[truncateIndex] = NULL;
        execvp(parsed_args[0], parsed_args);
        exit(EXIT_FAILURE);
      } 
      // 仅处理输入重定向 '<'
      else if (redirectIndex > 0) {
        close(0);
        open(parsed_args[redirectIndex+1], O_RDONLY|O_CREAT);
        parsed_args[redirectIndex] = NULL;
        execvp(parsed_args[0], parsed_args);
      } 
      // 无重定向，直接执行命令
      else {
        execvp(parsed_args[0], parsed_args);
        perror("execlp");
        exit(EXIT_FAILURE);
      }
      break;
    }
    
    default: {  // 父进程
      int status;
      const pid_t pid = wait(&status);  // 等待子进程结束
      if(-1 == pid) {
        perror("wait");
      }
      else if (pid != cpid) {
        fprintf(stderr, "wait: expected process %d, but waited for process %d",
                cpid, pid);
      }
      break;
    }
  }
  
  free(buff_copy);
  free(parsed_args);
}
