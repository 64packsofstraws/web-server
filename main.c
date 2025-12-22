#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>

#define PORT 8080

void handle_http_request(char* buffer, int client_fd) {
    char* filename = buffer + 5;
    *strchr(filename, ' ') = '\0';

    int fd;

    if (!strlen(filename)) fd = open("index.html", O_RDONLY);
    else fd = open(filename, O_RDONLY);

    if (fd == -1) {
        char *not_found = "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\n\r\nError 404 Not Found";
        send(client_fd, not_found, strlen(not_found), 0);

        shutdown(client_fd, SHUT_RDWR);
        close(client_fd);

        return;
    }

    struct stat st;
    fstat(fd, &st);

    char* http_message = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n";

    char* file_buffer = malloc(st.st_size * sizeof(char));

    read(fd, file_buffer, st.st_size * sizeof(char));

    send(client_fd, http_message, strlen(http_message), 0);
    send(client_fd, file_buffer, st.st_size * sizeof(char), 0);

    shutdown(client_fd, SHUT_RDWR);
    close(client_fd);
    free(file_buffer);
}

int main()
{
    int server_fd;
    struct sockaddr_in server;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("socket error\n");
        return 1;
    };
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd, (struct sockaddr*)&server, sizeof(server)) < 0) {
        printf("bind error\n");
        return 1;
    }

    if (listen(server_fd, 10) < 0) {
        printf("listen error\n");
        return 1;
    }

    int client_fd;
    
    while (1) {
        struct sockaddr_in client;
        socklen_t client_len;
        
        char buffer[512] = {0};
        
        if ((client_fd = accept(server_fd, (struct sockaddr*)&client, &client_len)) < 0) {
            printf("accept error\n");
            return 1;
        }
        
        recv(client_fd, buffer, sizeof(buffer), 0);    
        buffer[511] = '\0';
        printf("%s\n", buffer);
        
        handle_http_request(buffer, client_fd);
    }
    return 0;
}
