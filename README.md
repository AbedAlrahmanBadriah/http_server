HTTP Server Program
This program is a multithreaded HTTP server that handles HTTP GET requests, serves files and directories from the current working directory, and supports HTTP error handling. The server uses a thread pool to efficiently manage multiple concurrent client connections.

Functions and Their Purposes
initialize_server()
Purpose:

Sets up the server socket, binds it to the specified port, and starts listening for incoming connections.
Parameters:
int port: The port number the server will listen on.
Returns:
A socket file descriptor for the server.
accept_dispatch()
Purpose:

Accepts incoming client connections and dispatches their requests to the thread pool. Stops after a maximum number of requests are handled.
Parameters:
int sock_fd: The server socket file descriptor.
threadpool* thPool: Pointer to the thread pool.
int max_requests: The maximum number of client requests the server will process.
client_request()
Purpose:

Handles a single client request by reading the HTTP request, validating it, and responding with the requested file or directory contents.
Parameters:
void* client_socket: A pointer to the client's socket file descriptor.
handle_path()
Purpose:

Resolves the requested path, determines if it’s a file or directory, and generates the appropriate response.
Parameters:
const char* path: The requested path.
char* response: Buffer to store the response.
size_t response_size: Size of the response buffer.
Returns:
HTTP status codes (200, 404, 403, etc.).
serve_file()
Purpose:

Serves the contents of a file in the HTTP response.
Parameters:
const char* path: Path to the file.
char* response: Buffer to store the response.
size_t response_size: Size of the response buffer.
Returns:
200 on success, 500 on internal error.
list_directory()
Purpose:

Generates an HTML listing of a directory’s contents.
Parameters:
const char* path: Path to the directory.
char* response: Buffer to store the response.
size_t response_size: Size of the response buffer.
Returns:
200 on success, 500 on internal error.
send_response()
Purpose:

Constructs and sends an HTTP response header and body to the client.
Parameters:
int client_socket: The client socket file descriptor.
int status: HTTP status code.
const char* status_text: Text corresponding to the HTTP status code.
const char* content_type: The MIME type of the response body.
const char* body: The response body content.
size_t content_length: Length of the response body.
send_error_response()
Purpose:

Sends an HTTP error response to the client.
Parameters:
int client_socket: The client socket file descriptor.
int status: HTTP status code.
const char* status_text: Text corresponding to the HTTP status code.
const char* message: A custom error message to include in the response.
Thread Pool Management Functions

create_threadpool(): Initializes the thread pool with the specified number of threads and maximum queue size.
dispatch(): Adds a new job to the thread pool's queue.
do_work(): Executes jobs from the queue.
destroy_threadpool(): Shuts down the thread pool and cleans up resources.
How to Run the Code
Compile the Server
Use the following command to compile the server:

bash
نسخ
تحرير
gcc -o server server.c threadpool.c -lpthread
Run the Server
Start the server using the following syntax:

bash
نسخ
تحرير
./server <port> <pool_size> <queue_size> <max_requests>
Example:

bash
نسخ
تحرير
./server 8080 4 10 100
port: The port number the server listens on (e.g., 8080).
pool_size: Number of threads in the thread pool.
queue_size: Maximum number of queued requests.
max_requests: Maximum requests the server will handle before shutting down.
Example Requests
Access a File:

Place an index.html file in the server's working directory.
Access it with:
bash
نسخ
تحرير
curl http://localhost:8080/index.html
List a Directory:

Create a directory testdir with some files.
Access it with:
bash
نسخ
تحرير
curl http://localhost:8080/testdir/
Test Errors:

Non-existent file:
bash
نسخ
تحرير
curl http://localhost:8080/nonexistent.html
Unsupported HTTP method:
bash
نسخ
تحرير
curl -X POST http://localhost:8080/
Notes
The server serves files relative to the current working directory.
Only the GET method is supported.
Ensure sufficient permissions for files and directories served by the server.
Handles errors like 404 Not Found, 403 Forbidden, and 500 Internal Server Error.
