#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>

#define PORT 9000
#define BUF_SIZE 1024

void trim_newline(char *s) {
    s[strcspn(s, "\r\n")] = 0;
}

int main() {

    int listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
               &(int){1}, sizeof(int));

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    bind(listener, (struct sockaddr*)&addr, sizeof(addr));

    listen(listener, 5);

    printf("Time server listening on port %d...\n", PORT);

    while (1) {

        int client = accept(listener, NULL, NULL);

        printf("New client connected\n");

        // multiprocessing
        if (fork() == 0) {

            close(listener);

            char buffer[BUF_SIZE];

            while (1) {

                int len = recv(client,
                               buffer,
                               sizeof(buffer)-1,
                               0);

                if (len <= 0)
                    break;

                buffer[len] = 0;

                trim_newline(buffer);

                printf("Client request: %s\n", buffer);

                char command[100];
                char format[100];

                // parse command
                int n = sscanf(buffer,
                               "%s %s",
                               command,
                               format);

                // kiểm tra cú pháp
                if (n != 2 ||
                    strcmp(command, "GET_TIME") != 0) {

                    send(client,
                         "Invalid command\n",
                         16,
                         0);

                    continue;
                }

                // lấy thời gian hiện tại
                time_t now = time(NULL);

                struct tm *t = localtime(&now);

                char result[100];

                // format hỗ trợ
                if (strcmp(format,
                           "dd/mm/yyyy") == 0) {

                    strftime(result,
                             sizeof(result),
                             "%d/%m/%Y",
                             t);

                } else if (strcmp(format,
                                  "dd/mm/yy") == 0) {

                    strftime(result,
                             sizeof(result),
                             "%d/%m/%y",
                             t);

                } else if (strcmp(format,
                                  "mm/dd/yyyy") == 0) {

                    strftime(result,
                             sizeof(result),
                             "%m/%d/%Y",
                             t);

                } else if (strcmp(format,
                                  "mm/dd/yy") == 0) {

                    strftime(result,
                             sizeof(result),
                             "%m/%d/%y",
                             t);

                } else {

                    send(client,
                         "Unsupported format\n",
                         19,
                         0);

                    continue;
                }

                strcat(result, "\n");

                send(client,
                     result,
                     strlen(result),
                     0);
            }

            close(client);
            exit(0);
        }

        close(client);

        // tránh zombie process
        while (waitpid(-1, NULL,
               WNOHANG) > 0);
    }

    close(listener);

    return 0;
}