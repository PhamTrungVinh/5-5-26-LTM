#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define PORT 9000
#define BUF_SIZE 1024

int check_login(char *user, char *pass) {
    FILE *f = fopen("users.txt", "r");

    if (f == NULL) {
        perror("fopen");
        return 0;
    }

    char db_user[100], db_pass[100];

    while (fscanf(f, "%s %s", db_user, db_pass) != EOF) {

        if (strcmp(user, db_user) == 0 &&
            strcmp(pass, db_pass) == 0) {

            fclose(f);
            return 1;
        }
    }

    fclose(f);
    return 0;
}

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

    printf("Telnet server listening on port %d...\n", PORT);

    while (1) {

        int client = accept(listener, NULL, NULL);

        printf("New client connected\n");

        // multiprocessing
        if (fork() == 0) {

            close(listener);

            char user[100];
            char pass[100];
            char cmd[256];
            char buffer[BUF_SIZE];

            // USER
            send(client, "Username: ", 10, 0);

            int len = recv(client, user,
                           sizeof(user)-1, 0);

            if (len <= 0) {
                close(client);
                exit(0);
            }

            user[len] = 0;
            trim_newline(user);

            // PASS
            send(client, "Password: ", 10, 0);

            len = recv(client, pass,
                       sizeof(pass)-1, 0);

            if (len <= 0) {
                close(client);
                exit(0);
            }

            pass[len] = 0;
            trim_newline(pass);

            // CHECK LOGIN
            if (!check_login(user, pass)) {

                send(client,
                     "Login failed!\n",
                     14,
                     0);

                close(client);
                exit(0);
            }

            send(client,
                 "Login successful!\n",
                 19,
                 0);

            // COMMAND LOOP
            while (1) {

                send(client, "\ncmd> ", 6, 0);

                len = recv(client,
                           cmd,
                           sizeof(cmd)-1,
                           0);

                if (len <= 0)
                    break;

                cmd[len] = 0;

                trim_newline(cmd);

                if (strcmp(cmd, "exit") == 0)
                    break;

                // tạo command
                char fullcmd[512];

                sprintf(fullcmd,
                        "%s > out.txt",
                        cmd);

                // execute command
                system(fullcmd);

                // đọc file out.txt
                FILE *f = fopen("out.txt", "r");

                if (f == NULL) {

                    send(client,
                         "Cannot open out.txt\n",
                         21,
                         0);

                    continue;
                }

                while (fgets(buffer,
                             sizeof(buffer),
                             f) != NULL) {

                    send(client,
                         buffer,
                         strlen(buffer),
                         0);
                }

                fclose(f);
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