#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include "threadpool.h"

#define RFC1123FMT "%a, %d %b %Y %H:%M:%S GMT"

void client_request(void* client_socket);
int initialize_server(int port);
void accept_dispatch(int sock_fd, threadpool* thPool, int max_requests);
void send_response(int client_socket, int status, const char *status_text, const char *content_type, const char *body, size_t content_length);
void send_error_response(int client_socket, int status, const char *status_text, const char *message);
int serve_file(const char* path, char* response, size_t response_size);
int list_directory(const char* path, char* response, size_t response_size);
int handle_path(const char* path, char* response, size_t response_size);
char *get_mime_type(char *name);
/*--------------------------------------------------------------------------------------------------------------------------*/
char *get_mime_type(char *name) {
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
                              content_length);

    send(client_socket, header, header_len, 0);
    if (body && content_length > 0) {
        send(client_socket, body, content_length, 0);
    }
}

void send_error_response(int client_socket, int status, const char *status_text, const char *message) {
    char body[1024];
    snprintf(body, sizeof(body),
             "<html>\n<head>\n<title>%d %s</title>\n</head>\n"
             "<body>\n<h1>%d %s</h1>\n<p>%s</p>\n</body>\n</html>\n",
             status, status_text,
             status, status_text, message);

    send_response(client_socket, status, status_text, "text/html", body, strlen(body));
}

int initialize_server(int port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(port);

    if (bind(sock_fd, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(sock_fd, SOMAXCONN) < 0) {
        perror("Listening failed");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }
    return sock_fd;
}

void accept_dispatch(int sock_fd, threadpool* thPool, int max_requests) {
    int requests = 0;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    while (requests < max_requests) {
        int client_sock = accept(sock_fd, (struct sockaddr *)&client_addr, &addr_len);
        if (client_sock < 0) {
            if (errno == EINTR) continue;
            perror("Accept failed");
            break;
        }
        dispatch(thPool, (void*)client_request, (void *)(intptr_t)client_sock);
        requests++;
    }

    close(sock_fd);
    destroy_threadpool(thPool);
    printf("Server shut down gracefully.\n");
}

void client_request(void* client_socket) {
    int cl_socket = (int)(intptr_t)client_socket;
    char buffer[4096];
    char method[16], path[1024], protocol[16];

    ssize_t bytes_read = read(cl_socket, buffer, sizeof(buffer) - 1);
    if (bytes_read <= 0) {
        perror("Error reading request");
        close(cl_socket);
        return;
    }

    buffer[bytes_read] = '\0';
    if (sscanf(buffer, "%15s %1023s %15s", method, path, protocol) != 3) {
        send_error_response(cl_socket, 400, "Bad Request", "Malformed request line");
        close(cl_socket);
        return;
    }

    if (strcmp(method, "GET") != 0) {
        send_error_response(cl_socket, 501, "Not Implemented", "Only GET method is supported");
        close(cl_socket);
        return;
    }

    if (strcmp(protocol, "HTTP/1.0") != 0 && strcmp(protocol, "HTTP/1.1") != 0) {
        send_error_response(cl_socket, 400, "Bad Request", "Unsupported HTTP version");
        close(cl_socket);
        return;
    }

    char response[65536];
    int status = handle_path(path, response, sizeof(response));
    if (status >= 400) {
        send_error_response(cl_socket, status, "Error", "An error occurred while handling the request");
    } else {
        send(cl_socket, response, strlen(response), 0);
    }

    close(cl_socket);
}

int handle_path(const char* path, char* response, size_t response_size) {
    struct stat st;
    if (stat(path, &st) < 0) {
        return 404; // Not Found
    }

    if (S_ISDIR(st.st_mode)) {
        if (path[strlen(path) - 1] != '/') {
            snprintf(response, response_size, "HTTP/1.0 302 Found\r\n"
                                              "Location: %s/\r\n"
                                              "Connection: close\r\n\r\n",
                     path);
            return 302;
        }

        char index_path[1024];
        snprintf(index_path, sizeof(index_path), "%sindex.html", path);
        if (access(index_path, R_OK) == 0) {
            return serve_file(index_path, response, response_size);
        }
        return list_directory(path, response, response_size);
    }

    if (S_ISREG(st.st_mode) && access(path, R_OK) == 0) {
        return serve_file(path, response, response_size);
    }

    return 403; // Forbidden
}

int serve_file(const char* path, char* response, size_t response_size) {
    FILE* file = fopen(path, "r");
    if (!file) {
        return 500;
    }

    struct stat st;
    stat(path, &st);

    char date[128], last_modified[128];
    time_t now = time(NULL);
    strftime(date, sizeof(date), RFC1123FMT, gmtime(&now));
    strftime(last_modified, sizeof(last_modified), RFC1123FMT, gmtime(&st.st_mtime));

    const char* mime_type = get_mime_type((char*)path);
    snprintf(response, response_size,
             "HTTP/1.0 200 OK\r\n"
             "Server: webserver/1.0\r\n"
             "Date: %s\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %ld\r\n"
             "Last-Modified: %s\r\n"
             "Connection: close\r\n"
             "\r\n",
             date, mime_type ? mime_type : "application/octet-stream", st.st_size, last_modified);

    size_t bytes_read;
    char file_buffer[4096];
    while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), file)) > 0) {
        strncat(response, file_buffer, bytes_read);
    }

    fclose(file);
    return 200;
}

int list_directory(const char* path, char* response, size_t response_size) {
    DIR* dir = opendir(path);
    if (!dir) {
        return 500;
    }

    snprintf(response, response_size,
             "HTTP/1.0 200 OK\r\n"
             "Server: webserver/1.0\r\n"
             "Content-Type: text/html\r\n"
             "Connection: close\r\n\r\n"
             "<html><body><ul>");

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        strncat(response, "<li><a href=\"", response_size - strlen(response) - 1);
        strncat(response, entry->d_name, response_size - strlen(response) - 1);
        strncat(response, "\">", response_size - strlen(response) - 1);
        strncat(response, entry->d_name, response_size - strlen(response) - 1);
        strncat(response, "</a></li>", response_size - strlen(response) - 1);
    }

    strncat(response, "</ul></body></html>", response_size - strlen(response) - 1);
    closedir(dir);
    return 200;
}

int main(int argc, char* argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <port> <pool_size> <queue_size> <max_requests>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int port = atoi(argv[1]);
    int pool_size = atoi(argv[2]);
    int queue_size = atoi(argv[3]);
    int max_requests = atoi(argv[4]);

    int server_fd = initialize_server(port);
    threadpool* pool = create_threadpool(pool_size, queue_size);

    printf("Server is running on port %d\n", port);
    accept_dispatch(server_fd, pool, max_requests);

    return 0;
}

