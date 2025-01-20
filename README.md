HTTP Server with Thread Pool

Overview

This project implements a multithreaded HTTP server that handles client requests using a thread pool. The server is capable of serving static files, directory listings, and handling common HTTP errors. It ensures efficient resource management by leveraging a thread pool for concurrent request handling.

Features
Handles HTTP GET requests.
Serves static files directly to the client.
Lists directory contents in an HTML format.
Responds with appropriate HTTP error messages:
400 Bad Request
403 Forbidden
404 Not Found
500 Internal Server Error
302 Found (for directory redirects)
Multithreaded request handling using a thread pool.
Code Structure
Functions
process_http_requests(void* client_socket)

Processes incoming HTTP requests from clients.
Parses the request, validates it, and delegates the response handling.
initialize_server(int port)

Sets up the server socket and binds it to the specified port.
Starts listening for incoming connections.
accept_and_dispatch_requests(int sock_fd, threadpool* thPool, int max_requests)

Accepts client connections and dispatches them to the thread pool for processing.
send_response(int client_socket, int status, const char *status_text, const char *content_type, const char *body, size_t content_length)

Constructs and sends HTTP responses to the client.
send_error_response(int client_socket, int status, const char *status_text, const char *message)

Sends an error response with a custom HTML message.
process_request_path(const char* path, char* response, size_t response_size, int cl_socket)

Processes the requested path, resolving it to either a file or a directory.
Handles directory redirects and errors.
deliver_file_content(const char* path, char* response, size_t response_size, int cl_socket)

Streams the content of a file directly to the client.
directory_listing(const char* path, char* response, size_t response_size)

Generates an HTML response listing the contents of a directory.
get_mime_type(char *name)

Determines the MIME type of a file based on its extension.
How to Compile
Prerequisites
GCC compiler
POSIX-compliant operating system (e.g., Linux)
Compilation Command
bash
نسخ
تحرير
gcc -Wall -o http_server http_server.c threadpool.c -lpthread
How to Run
Command Syntax
bash
نسخ
تحرير
./http_server <port> <pool_size> <queue_size> <max_requests>
Parameters
<port>: The port number to bind the server (e.g., 8080).
<pool_size>: The number of threads in the thread pool.
<queue_size>: The maximum number of queued requests.
<max_requests>: The maximum number of client requests to handle before shutting down.
Example
bash
نسخ
تحرير
./http_server 8080 4 10 100
This starts the server on port 8080, with a thread pool of 4 threads, a queue size of 10, and handles up to 100 requests.

Error Handling
400 Bad Request: Sent when the request is malformed.
403 Forbidden: Sent when access to a file or directory is denied.
404 Not Found: Sent when the requested resource does not exist.
500 Internal Server Error: Sent when an unexpected server error occurs.
302 Found: Sent when a directory does not end with a trailing slash.
Code Highlights
Thread Pool Integration: The server utilizes a thread pool to handle multiple client requests concurrently, improving efficiency and scalability.
Streaming Large Files: The deliver_file_content function streams file content directly to the client, avoiding memory limitations.
Dynamic Directory Listings: The directory_listing function generates HTML responses for directory contents.
Limitations
Only supports the HTTP GET method.
Does not support HTTPS or advanced HTTP features like POST or PUT.
Limited to serving static files and directories.
Future Improvements
Add support for HTTPS using SSL/TLS.
Handle additional HTTP methods (e.g., POST, PUT).
Implement a logging system for requests and errors.
Optimize the directory listing HTML generation.
