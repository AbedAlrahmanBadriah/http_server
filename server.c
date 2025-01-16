#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include "threadpool.h"

#define RFC1123FMT "%a, %d %b %Y %H:%M:%S GMT"



void client_request(void* client_socket);
char *get_mime_type(char *name)
{
    char *ext = strrchr(name, '.');
    if (!ext) return NULL;
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) return "text/html";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".gif") == 0) return "image/gif";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".au") == 0) return "audio/basic";
    if (strcmp(ext, ".wav") == 0) return "audio/wav";
    if (strcmp(ext, ".avi") == 0) return "video/x-msvideo";
    if (strcmp(ext, ".mpeg") == 0 || strcmp(ext, ".mpg") == 0) return "video/mpeg";
    if (strcmp(ext, ".mp3") == 0) return "audio/mpeg";
    return NULL;
}

void send_response(int client_socket, int status, const char *status_text, const char *content_type, const char *body, size_t content_length) {
    char header[1024];
    char date[128];
    time_t now = time(NULL);
    strftime(date, sizeof(date), RFC1123FMT, gmtime(&now));

    int header_len = snprintf(header, sizeof(header),
                              "HTTP/1.0 %d %s\r\n"
                              "Server: webserver/1.0\r\n"
                              "Date: %s\r\n"
                              "Connection: close\r\n"
                              "%s%s\r\n"
                              "Content-Length: %zu\r\n"
                              "\r\n",
                              status, status_text,
                              date,
                              content_type ? "Content-Type: " : "", content_type ? content_type : "",
                              content_length
    );


    send(client_socket, header, header_len, 0);

    if (body && content_length > 0) {
        send(client_socket, body, content_length, 0);
    }
}

void send_error_response(int client_socket, int status, const char *status_text, const char *message) {
    char body[1024];
    snprintf(body, sizeof(body),
             "<html><head><title>%d %s</title></head>"
             "<body><h1>%d %s</h1><p>%s</p></body></html>",
             status, status_text,
             status, status_text, message
    );

    send_response(client_socket, status, status_text, "text/html", body, strlen(body));
}


int initialize_server(int port){
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(sock_fd < 0){
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof server);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(port);

    if (bind(sock_fd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }
    if(listen(sock_fd, SOMAXCONN) < 0){
        perror("listening failed");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }
    return sock_fd;
}

void accept_dispatch(int sock_fd, threadpool* thPool, int max_requests) {
    int requests = 0;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof client_addr;

    while (1) {
        int client_sock = accept(sock_fd, (struct sockaddr *) &client_addr, &addr_len);
        if (client_sock < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("accepts failed");
            break;
        }
        dispatch(thPool, client_request, (void *) (intptr_t) client_sock);

        requests++;
        if (requests > max_requests) {
            fprintf(stdout, "maximum request limit reached");
            break;
        }

    }
    fprintf(stdout, "shutting down server");
    close(sock_fd);
    destroy_threadpool(thPool);
}


void client_request(void* client_socket){
    int cl_socket = (int) (intptr_t *) client_socket;
    char buffer[4096];
    char method[16];
    char path[1024];
    char protocol[16];

    ssize_t bytes_read = recv(cl_socket, buffer, sizeof(buffer) - 1, 0);

    if(bytes_read <= 0){
        perror("error reading request");
        close(cl_socket);
        return;
    }

    buffer[bytes_read] = '\0';

    //parsing request line
    if (sscanf(buffer, "%15s %1023s %15s", method, path, protocol) != 3) {
        send_error_response(cl_socket, 400, "Bad Request", "Malformed request line");
        close(cl_socket);
        return;
    }
    //checking the method
    if (strcmp(method, "GET") != 0) {
        send_error_response(cl_socket, 501, "Not Implemented", "Only GET method is supported");
        close(cl_socket);
        return;
    }
    //checking the protocol
    if (strcmp(protocol, "HTTP/1.0") != 0 && strcmp(protocol, "HTTP/1.1") != 0) {
        send_error_response(cl_socket, 400, "Bad Request", "Unsupported HTTP version");
        close(cl_socket);
        return;
    }



}

