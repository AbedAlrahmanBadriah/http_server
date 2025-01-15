#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "threadpool.h"

threadpool* create_threadpool(int num_threads_in_pool, int max_queue_size){
    if(num_threads_in_pool <= 0 || max_queue_size <= 0){
        return NULL;
    }

    threadpool* thPool = (threadpool*) malloc(sizeof(threadpool));
    if(thPool == NULL){
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    thPool->num_threads = num_threads_in_pool;
    thPool->max_qsize = max_queue_size;
    thPool->qsize = 0;
    thPool->qhead = thPool->qtail = NULL;
    thPool->shutdown = thPool->dont_accept = 0;

    thPool->threads = (pthread_t*) malloc(sizeof (pthread_t) * num_threads_in_pool);
    if(thPool->threads == NULL){
        perror("malloc");
        free(thPool);
        exit(EXIT_FAILURE);
    }



    if(pthread_mutex_init(&thPool->qlock, NULL) != 0){
        perror("pthread_mutix_init");
        free(thPool->threads);
        free(thPool);
        exit(EXIT_FAILURE);
    }

    if(pthread_cond_init(&thPool->q_empty, NULL) != 0){
        perror("pthread_cond_");
        pthread_mutex_destroy(&thPool->qlock);
        free(thPool->threads);
        free(thPool);
        exit(EXIT_FAILURE);
    }
    if(pthread_cond_init(&thPool->q_not_full, NULL) != 0){
        perror("pthread_cond_");
        pthread_mutex_destroy(&thPool->qlock);
        free(thPool->threads);
        free(thPool);
        exit(EXIT_FAILURE);
    }
    if(pthread_cond_init(&thPool->q_not_empty, NULL) != 0){
        perror("pthread_cond_");
        pthread_mutex_destroy(&thPool->qlock);
        free(thPool->threads);
        free(thPool);
        exit(EXIT_FAILURE);
    }

    for(int i=0; i< num_threads_in_pool; i++){
       if( pthread_create(&thPool->threads[i], NULL, do_work, (void*)thPool) != 0){
           perror("pthread_create");
           thPool->shutdown = 1;
           for(int k=0; k< i; k++){
               pthread_join(thPool->threads[k], NULL);
           }

           pthread_cond_destroy(&thPool->q_empty);
           pthread_cond_destroy(&thPool->q_not_empty);
           pthread_cond_destroy(&thPool->q_not_full);
           pthread_mutex_destroy(&thPool->qlock);
           free(thPool->threads);
           free(thPool);
           exit(EXIT_FAILURE);
       }
    }
    return thPool;
}

void dispatch(threadpool* from_me, dispatch_fn dispatch_to_here, void *arg){
    if(from_me == NULL || dispatch_to_here == NULL){
        fprintf(stderr, "dispatch: Invalid arguments.\n");
        return;
    }
    pthread_mutex_lock(&from_me->qlock);
    if(from_me->dont_accept == 1){
        pthread_mutex_unlock(&from_me->qlock);
        return;
    }
    while(from_me->qsize == from_me->max_qsize){
        pthread_cond_wait(&from_me->q_not_full, &from_me->qlock);
    }
    work_t* work = (work_t*) malloc(sizeof (work_t));
    if(work == NULL){
        pthread_mutex_unlock(&from_me->qlock);
        perror("malloc");
        return;
    }
    work->routine = dispatch_to_here;
    work->arg = arg;
    work->next = NULL;
    if(from_me->qhead == NULL){
        from_me->qhead = work;
        from_me->qtail = work;
    } else{
        from_me->qtail->next = work;
        from_me->qtail = work;
    }
    from_me->qsize++;
    pthread_cond_signal(&from_me->q_not_empty);
    pthread_mutex_unlock(&from_me->qlock);

    }

void* do_work(void* p){
    threadpool* thPool = (threadpool*)p;
    while(1){
        pthread_mutex_lock(&thPool->qlock);

        while(thPool->qsize == 0){
            if(thPool->shutdown == 1){
                pthread_mutex_unlock(&thPool->qlock);
                pthread_exit(NULL);
            }
            pthread_cond_wait(&thPool->q_not_empty, &thPool->qlock);
        }

        work_t* work = thPool->qhead;

            thPool->qhead = work->next;
            thPool->qsize--;


            if (thPool->qsize == 0 && thPool->dont_accept == 1) {
                pthread_cond_signal(&thPool->q_empty);
            }
            if (thPool->dont_accept == 0) {
                pthread_cond_signal(&thPool->q_not_full);
            }

        pthread_mutex_unlock(&thPool->qlock);

            work->routine(work->arg);
            free(work);


    }
}
void destroy_threadpool(threadpool* destroyme){
    destroyme->dont_accept = 1;

    pthread_mutex_lock(&destroyme->qlock);
    destroyme->shutdown = 1;
    while(destroyme->qsize != 0) {
        pthread_cond_wait(&destroyme->q_empty, &destroyme->qlock);
    }

    pthread_cond_broadcast(&destroyme->q_not_empty);
    pthread_mutex_unlock(&destroyme->qlock);

    for (int i = 0; i < destroyme->num_threads; i++) {
        pthread_join(destroyme->threads[i], NULL);
    }

    pthread_mutex_destroy(&destroyme->qlock);
    pthread_cond_destroy(&destroyme->q_not_empty);
    pthread_cond_destroy(&destroyme->q_empty);
    pthread_cond_destroy(&destroyme->q_not_full);

    while(destroyme->qhead != NULL){
        work_t* tmp = destroyme->qhead;
        destroyme->qhead = destroyme->qhead->next;
        free(tmp);
    }
    free(destroyme->threads);
    free(destroyme);

}





