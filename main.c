#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // For sleep
#include "threadpool.h"

// Sample task function
void test_task(void *arg) {
    int *num = (int *)arg;
    printf("Thread is processing task: %d\n", *num);
    sleep(1); // Simulate work
    free(num);
}
//
//int main() {
//    // Create a threadpool
//    int num_threads = 4;
//    int max_queue_size = 10;
//    threadpool *pool = create_threadpool(num_threads, max_queue_size);
//    if (!pool) {
//        fprintf(stderr, "Failed to create threadpool.\n");
//        return EXIT_FAILURE;
//    }
//    printf("Threadpool created successfully.\n");
//
//    // Test 1: Dispatch tasks and destroy when the queue is empty
//    for (int i = 0; i < 5; i++) {
//        int *num = malloc(sizeof(int));
//        if (!num) {
//            perror("malloc");
//            destroy_threadpool(pool);
//            return EXIT_FAILURE;
//        }
//        *num = i + 1;
//        dispatch(pool, (void*)test_task, num);
//    }
//    printf("Dispatched 5 tasks.\n");
//
//    // Wait for all tasks to complete
//     // Enough time for threads to process tasks
//
//    printf("Destroying threadpool.\n");
//    destroy_threadpool(pool);
//    printf("Threadpool destroyed successfully.\n");
//
//    return EXIT_SUCCESS;
//}
