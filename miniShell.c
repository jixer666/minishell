#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_COMMAND_LENGTH 100
#define MAX_ARGUMENTS 10
#define MAX_HISTORY 20
#define CONFIG_FILE_PATH "miniShell.conf"

typedef struct {
    char promote[10];       // 存储提示符类型（"long" 或 "short"）
    char background[20];    // 存储背景颜色
    char font[20];          // 存储字体样式
    int fontsize;           // 存储字体大小
    char fontcolor[20];     // 存储字体颜色
} Config;

// 加载配置文件
void loadConfig(Config* config) {
    FILE* file = fopen(CONFIG_FILE_PATH, "r");
    if (file != NULL) {
        char line[100];
        while (fgets(line, sizeof(line), file) != NULL) {
            char key[20];
            char value[50];
            sscanf(line, "%[^=]=%s", key, value);
            if (strcmp(key, "promote") == 0) {
                strcpy(config->promote, value);
            } else if (strcmp(key, "background") == 0) {
                strcpy(config->background, value);
            } else if (strcmp(key, "font") == 0) {
                strcpy(config->font, value);
            } else if (strcmp(key, "fontsize") == 0) {
                config->fontsize = atoi(value);
            } else if (strcmp(key, "fontcolor") == 0) {
                strcpy(config->fontcolor, value);
            }
        }
        fclose(file);
    }
}

// 打印提示符
void printPromote(Config* config) {
    if (strcmp(config->promote, "long") == 0) {
        char username[20];
        getlogin_r(username, sizeof(username));
        char hostname[20];
        gethostname(hostname, sizeof(hostname));
        printf("%s@%s$ ", username, hostname);
    } else if (strcmp(config->promote, "short") == 0) {
        printf("$ ");
    }
}

// 解析命令为参数数组
void parseCommand(char* command, char* arguments[]) {
    int argc = 0;
    char* token = strtok(command, " ");
    while (token != NULL && argc < MAX_ARGUMENTS) {
        arguments[argc++] = token;
        token = strtok(NULL, " ");
    }
    arguments[argc] = NULL;
}

// 执行命令
int executeCommand(char* arguments[]) {
    if (strcmp(arguments[0], "cd") == 0) {
        if (arguments[1] == NULL) {
            fprintf(stderr, "cd: missing operand\n");
            return -1;
        }
        if (chdir(arguments[1]) != 0) {
            perror("cd");
            return -1;
        }
        return 0;
    }

    pid_t pid = fork();
    if (pid == 0) {
        execvp(arguments[0], arguments);
        exit(EXIT_FAILURE);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        return status;
    } else {
        printf("Failed to fork\n");
        return -1;
    }
}

// 打印历史记录
void printHistory(char* history[], int historyCount) {
    for (int i = 0; i < historyCount; i++) {
        printf("%d: %s\n", i + 1, history[i]);
    }
}

int main() {
    Config config;
    loadConfig(&config);

    char command[MAX_COMMAND_LENGTH];
    char* arguments[MAX_ARGUMENTS + 1];
    char* history[MAX_HISTORY];
    int historyCount = 0;

    while (1) {
        printPromote(&config);

        if (fgets(command, sizeof(command), stdin) == NULL) {
            break;
        }

        if (strlen(command) > 0 && command[strlen(command) - 1] == '\n') {
            command[strlen(command) - 1] = '\0';
        }

        if (strcmp(command, "exit") == 0) {
            break;
        }

        if (strcmp(command, "history") == 0) {
            printHistory(history, historyCount);
            continue;
        }

        parseCommand(command, arguments);
        int status = executeCommand(arguments);
        if (status == -1) {
            printf("Failed to execute command\n");
        }

        if (historyCount < MAX_HISTORY) {
            history[historyCount] = strdup(command);
            historyCount++;
        } else {
            free(history[0]);
            for (int i = 0; i < MAX_HISTORY - 1; i++) {
                history[i] = history[i + 1];
            }
            history[MAX_HISTORY - 1] = strdup(command);
        }
    }

    for (int i = 0; i < historyCount; i++) {
        free(history[i]);
    }

    return 0;
}

