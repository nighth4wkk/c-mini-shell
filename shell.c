#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <pwd.h>
#include <limits.h>
#include <wchar.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>

#define PATH_MAX 4096
#define HOSTNAME_MAX 64
#define GREEN "\033[32;1m"
#define RED "\033[31;1m"
#define CLOSE_COLOR "\033[0m"
#define WHITE "\033[37m"    

void logs(char* command, struct tm* now) { /* надо добавить проверку, чтоб файл огромным не был и очищался иногда */
    char* home = getenv("HOME");
    char log_path[PATH_MAX];
    if (home) {
        snprintf(log_path, sizeof(log_path), "%s/.myshell_logs", home);
    } else {
        snprintf(log_path, sizeof(log_path), "./.myshell.logs");
    }
    int fd = open(log_path, O_CREAT | O_WRONLY | O_APPEND, 0600);
    if (fd!=-1) {
        dprintf(fd, "date %.2d.%.2d.%.2d, time %.2d:%.2d:%.2d, command: %s", now->tm_mday, now->tm_mon, (now->tm_year)-100, now->tm_hour, now->tm_min, now->tm_sec, command); 
    }
    close(fd);
}

int find_id(char** input) {
    int id = -1;
    for (int i=0; input[i]!=NULL; ++i) {
        if (!strcmp(input[i], ">") || !strcmp(input[i], ">>")) {
            id = i;
            break;
        }
    }
    return id;
}

int find_id_pipe(char** input) {
    int id = -1;
    for (int i=0; input[i]!=NULL; ++i) {
        if (!strcmp(input[i], "|")) {
            id = i;
            break;
        }
    }
    return id;
}

void split_input(char** cmd1, char** cmd2, char** input, int idx) {
    int i;
    for (i=0; i<idx; ++i) {
        cmd1[i] = input[i];
    }

    int j;
    for (j=idx+1; input[j]!=NULL; ++j) {
        cmd2[j-idx-1] = input[j];
    }
    
}

void color(char** command) {
    char* color = "--color";
    int count = 0;
    for (int i=0; command[i]!=NULL; ++i) {
        count += 1;
    }
    if (!strcmp(command[0], "ls") || !strcmp(command[0], "grep")) {
        command[count] = color; 
        command[count+1] = NULL;
    }
}

void clear_screen() {
    printf("\e[1J\e[H");
}

void hello() {
    printf("%sДобро пожаловать в шелл внутри шелла чооо %s\n", WHITE, CLOSE_COLOR);
    printf("%s (недо)Функционал:\n -Смена каталогов\n -Работа с файлами\n и т.д...%s\n\n", WHITE, CLOSE_COLOR);
    printf("%s Чобы выйти, нужно написать команду%s %sexit%s\n\n", WHITE, CLOSE_COLOR, RED, CLOSE_COLOR);
}


int main() {
    char prev_path[PATH_MAX] = {0};
    signal(SIGINT, SIG_IGN);
    clear_screen();
    /*hello()*/;
    while (1) {
        char pathNew[PATH_MAX+1] = "~\0";
        char hostname[HOSTNAME_MAX+1] = {0};
        char path[PATH_MAX+1] = {0};
        char command[512]={0};
        char** cmd1 = (char**)calloc(64, sizeof(char*));
        char** cmd2 = (char**)calloc(64, sizeof(char*));

        gethostname(hostname, sizeof(hostname));
        uid_t uid = geteuid();
        struct passwd *pw = getpwuid(uid);
        getcwd(path, sizeof(path));

        if (!strncmp(path, "/home", 5)) {
            if (!strncmp(path+6, pw->pw_name, strlen(pw->pw_name))) {
                strcat(pathNew, path+6+strlen(pw->pw_name));
            } else {
                strcpy(pathNew, path);
            }
        } else {
            strcpy(pathNew, path);
        }

        char** input = (char**)calloc(64, sizeof(char*));
        
        printf("%s%s@%s%s:%s%s%s$ ", GREEN, pw->pw_name, hostname, CLOSE_COLOR, RED, pathNew, CLOSE_COLOR);
        fgets(command, sizeof(command), stdin);
        /* logs */
        time_t mytime = time(NULL);
        struct tm* now = localtime(&mytime);
        logs(command, now);
        /*  */
        char* token = strtok(command, " \n");
        input[0] = token;
        int idx = 1;   
        while (token!=NULL) {
            token = strtok(NULL, " \n");
            input[idx++] = token; 
        }
    
        if (input[0] == NULL) {
            free(input);
            continue;  
        }

        if (!strcmp(*input, "exit")) {
            free(input);
            return 0;
        }

        if (!strcmp(*input, "pwd")) {
            printf("%s\n", path);
        } 
        else if (!strcmp(*input, "cd")) {
            if (input[1]==NULL) {
                char* home = getenv("HOME");
                if (home != NULL) {
                    memset(prev_path, 0, sizeof(prev_path));
                    strcpy(prev_path, path);
                    chdir(home);
                } else {
                    chdir("/");
                }
                free(input);
                continue;
            } else if (!strcmp(input[1], "-")) {
                printf("%s\n", prev_path);
                chdir(prev_path);
                memset(prev_path, 0, sizeof(prev_path));
                strcpy(prev_path, path);
                free(input);
                continue;
            } else if (!strcmp(input[1], "~")) {
                char* home = getenv("HOME");
                memset(prev_path, 0, sizeof(prev_path));
                strcpy(prev_path, path);
                chdir(home);
                free(input);
                continue;
            }
            
            if (chdir(input[1]) == 0) {
                memset(prev_path, 0, sizeof(prev_path));
                strcpy(prev_path, path);
            } else {
                fprintf(stderr, "mini-shell: cd: %s: ", input[1]);
                perror("");
            }
        } else if (find_id_pipe(input)!=-1) {
            int fd[2];
            pipe(fd);

            int idx = find_id_pipe(input);
            split_input(cmd1, cmd2, input, idx);

            pid_t pid1 = fork();
            if (pid1 == 0) {
                signal(SIGINT, SIG_DFL);
                dup2(fd[1], STDOUT_FILENO);
                close(fd[0]);
                execvp(cmd1[0], cmd1);
                exit(1);
            }
            pid_t pid2 = fork();
            if (pid2 == 0) {
                signal(SIGINT, SIG_DFL);
                dup2(fd[0], STDIN_FILENO);
                close(fd[1]);
                color(cmd2);
                execvp(cmd2[0], cmd2);
                exit(1);
            }
            close(fd[0]);
            close(fd[1]);
            waitpid(pid1, NULL, 0);
            waitpid(pid2, NULL, 0);
            free(cmd1);
            free(cmd2);  
        } else {
            pid_t pid = fork();

            if (pid<0) {
                perror("fork failed");
            }
            else if (pid == 0) { /* Код (pid = 0) созданного дочернего процесса (ребенка) */
                signal(SIGINT, SIG_DFL); /* Действует только для дочернего процесса */

                /* Первый случай с > и >> */
                int idx = find_id(input);
                if (idx!=-1 && input[1]!=NULL && (!strcmp(input[idx], ">") || !strcmp(input[idx], ">>"))) {
                    if (input[idx+1] == NULL) {
                        fprintf(stderr, "mini-shell: syntax error near unexpected token `newline'\n");
                        free(input);
                        exit(1);
                    }
                    int fd;
                    if (!strcmp(input[idx], ">")) {
                        fd = open(input[idx+1], O_CREAT | O_TRUNC | O_WRONLY, 0644);
                    } else {
                        fd = open(input[idx+1], O_CREAT | O_APPEND | O_WRONLY, 0644);
                    }
                    dup2(fd, STDOUT_FILENO); /* Заменяет stdout на fd в рамках дочернего процесса */
                    close(fd);
                    input[idx] = NULL; /* Т.к execvp парсит до NULL, обрезаем специально */
                }
                color(input);
                execvp(input[0], input);
                printf("%s: command not found\n", input[0]);
                free(input);
                exit(1);
                }
                else { /* Реальный   (pid = 4567, условно) для родительского процесса (настоящего шелла) */
                    int status;
                    waitpid(pid, &status, 0); /* Ждет, пока дочерний процесс выполнится */
                }
            }
        free(input);
    };

    return 0;
}