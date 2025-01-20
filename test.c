#include "threadpool.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <string.h>

int sum=0;

int printMe(void *arg) {
	printf("%d enters function\n", (int)pthread_self());


	sum++;
    printf("%d finish function, sum = %d\n", (int)pthread_self(), sum);
    sleep(15);
	return 0;
}

int parseCommand(int argc, char* argv[], int* port, int* poolSize, int*queueSize, int* maxRequests){

    if(argc != 5){
        fprintf(stderr, "Usage: server <port> <pool-size> <queue-size> <max-number-of-requests>\n");
        return -1;
    }
    *port = atoi(argv[1]);
    *poolSize = atoi(argv[2]);
    *queueSize = atoi(argv[3]);
    *maxRequests = atoi(argv[4]);

    if(*port <= 0 || *port > 65535){
        fprintf(stderr, "Invalid port number. Must be between 1 and 65535.\n");
        return -1;
    }
    if(*poolSize <= 0 || *maxRequests <=0 || queueSize <=0){
        fprintf(stderr, "Pool size, queue size, and max requests must be positive integers.\n");
        return -1;
    }
    return 0;
}

int serverSocket(int port){
    int socket_fd;
    struct sockaddr_in server_addr;


    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(socket_fd < 0){
        perror("socket");
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if(bind(socket_fd, (struct sockaddr*)&server_addr, sizeof (server_addr)) < 0){
        perror("bind");
        close(socket_fd);
        return -1;
    }

    if(listen(socket_fd, 10) < 0){
        perror("listen");
        close(socket_fd);
        return -1;
    }
    return socket_fd;

}

void send_response(int client_fd, int status, const char* phrase) {
    char response[1024];
    snprintf(response, sizeof(response),
             "HTTP/1.0 %d %s\r\n"
             "Server: webserver/1.0\r\n"
             "Connection: close\r\n"
             "\r\n",
             status, phrase);

    write(client_fd, response, strlen(response));
}


void process_http_requests(void* arg){
    int client_sock = (int)(intptr_t)client_socket;

    char buffer[4096];
    ssize_t bytesToRead = read(client_sock, buffer, sizeof(buffer) -1);
    if (bytesToRead < 0) {
        perror("read");
        close(client_sock);
        return;
    }
    buffer[bytesToRead] = '\0';

    char method[16], path[1024], protocol[16];
    if(sscanf(buffer, "%15s %1023s %15s", method, path, protocol) != 3){
        send_response(client_sock, 400, "Bad Request");
        close(client_sock);
        return;
    }

    if(strcmp(method, "GET") != 0){
        send_response(client_sock, 501, "Not Supported");
        close(client_sock);
        return;
    }


    send_response(client_sock, 200, "OK");

    close(client_sock);
}



void* destroy(void* p) {
	threadpool* tp = (threadpool*)p;
	//printf("start destroying tp\n");
//    printf("%d\n", (int)pthread_self());
	destroy_threadpool(tp);
	printf("tp was destroyed\n");
	return 0;
}

int main(int argc, char* argv[]){
    int port, poolSize, queueSize, maxRequests;
    int socket_fd;

    if(parseCommand(argc, argv, &port, &poolSize, &queueSize, &maxRequests) < 0){
        exit(1);
    }

    socket_fd = serverSocket(port);
    if(socket_fd < 0){
        exit(1);
    }

    threadpool* thPool = create_threadpool(poolSize, maxRequests);
    if(thPool == NULL){
        fprintf(stderr, "Failed to create thread pool.\n");
        close(socket_fd);
        exit(1);
    }

    int requests = 0;
    while(requests < maxRequests){
        struct sockaddr_in client_adds;
        socklen_t addr_length = sizeof client_adds;

        int client_sock = accept(socket_fd, (struct sockaddr*)&client_adds, &addr_length);
        if(client_sock < 0){
            perror("accept");
            continue;
        }

        dispatch(thPool, (void *) process_http_requests, (void*)(intptr_t)client_sock);

        requests++;

    }

    destroy(thPool);
    close(socket_fd);
    printf("Server shut down gracefully.\n");
    return 0;

}


//int main(int argc,char* args[]) {
//	if(argc != 4) {
//		printf("Usage: tester <number of thread> <max queue size> <num jobs>\n");
//		exit(1);
//	}
//	int numThreads = atoi(args[1]);
//	int qMaxSize = atoi(args[2]);
//	int numJobs = atoi(args[3]);
//	pthread_t destroyer;
//	threadpool* tp =  create_threadpool(numThreads,qMaxSize);
//
//    int x = 0;
//	for(int i=0; i<numJobs; i++) {
//        dispatch(tp, printMe, NULL);
//    }
//
//	pthread_create(&destroyer, NULL, destroy, tp);
//
//	pthread_join(destroyer,NULL);
//}
