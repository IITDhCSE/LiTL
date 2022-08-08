#ifndef __AB_H__
#define __AB_H__

#include <stdatomic.h>
#include <time.h>

#define LOCK_ALGORITHM "AB"
/*
// Use union for compare and swap
typedef union __ticket_lock {
    volatile uint64_t u;
    struct {
        volatile uint32_t grant;
        volatile uint32_t request;
        
    } s;
} ticket_lock_t __attribute__((aligned(L_CACHE_LINE_SIZE)));

typedef struct ticket_mutex {
    ticket_lock_t u __attribute__((aligned(L_CACHE_LINE_SIZE)));
    volatile uintptr_t pid __attribute__((aligned(L_CACHE_LINE_SIZE)));//Used to check misuse
#if COND_VAR
    char __pad[pad_to_cache_line(sizeof(ticket_lock_t))];
    pthread_mutex_t posix_lock;
#endif
} ticket_mutex_t __attribute__((aligned(L_CACHE_LINE_SIZE)));
*/


typedef struct ab {
	volatile uint64_t *arr;
	//struct timespec *sleep;
	volatile uint64_t queue_sz;
	atomic_int ticket;
	atomic_int dequeueCount;
}ab_mutex_t;

typedef pthread_cond_t ab_cond_t;
ab_mutex_t *ab_mutex_create(int queue_sz, struct timespec *sleep);
atomic_int ab_mutex_lock(ab_mutex_t *l);
void ab_mutex_unlock(ab_mutex_t *l, atomic_int ticket);

typedef ab_mutex_t lock_mutex_t;
//typedef ab_node_t lock_context_t;
typedef ab_cond_t lock_cond_t;

#define lock_mutex_create ab_mutex_create
#define lock_mutex_lock ab_mutex_lock
#define lock_mutex_trylock ab_mutex_trylock
#define lock_mutex_unlock ab_mutex_unlock
#define lock_mutex_destroy ab_mutex_destroy
#define lock_cond_init ab_cond_init
#define lock_cond_timedwait ab_cond_timedwait
#define lock_cond_wait ab_cond_wait
#define lock_cond_signal ab_cond_signal
#define lock_cond_broadcast ab_cond_broadcast
#define lock_cond_destroy ab_cond_destroy
#define lock_thread_start ab_thread_start
#define lock_thread_exit ab_thread_exit
#define lock_application_init ab_application_init
#define lock_application_exit ab_application_exit
#define lock_init_context ab_init_context

#endif /* ab_H */
