#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define WORKERS 4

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

    printf("Server listening on port %d...\n", PORT);

    // PREFORK
    for (int i = 0; i < WORKERS; i++) {

        if (fork() == 0) {

            // worker process
            while (1) {

                int client = accept(listener, NULL, NULL);

                printf("Worker %d accepted client\n", getpid());

                char buf[1024];

                // recv()
                int len = recv(client, buf,
                               sizeof(buf) - 1, 0);

                if (len > 0) {

                    buf[len] = 0;

                    printf("%s\n", buf);

                    // xử lý + send()
                    char response[] =
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Type: text/html\r\n"
                        "\r\n"
                        "<h1>Hello Prefork</h1>";

                    send(client,
                         response,
                         strlen(response),
                         0);
                }

                // close()
                close(client);
            }
        }
    }

    // parent process ngủ
    while (1)
        pause();

    close(listener);

    return 0;
}