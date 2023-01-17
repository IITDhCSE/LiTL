/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2016 Hugo Guiroux <hugo.guiroux at gmail dot com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of his software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#ifndef __vmcs_H__
#define __vmcs_H__

#include "padding.h"
#define LOCK_ALGORITHM "vmcs"
#define NEED_CONTEXT 1
#define SUPPORT_WAITING 1

typedef struct vmcs_node {
    struct vmcs_node *volatile next;
    char __pad[pad_to_cache_line(sizeof(struct vmcs_node *))];
    volatile int spin __attribute__((aligned(L_CACHE_LINE_SIZE)));
} vmcs_node_t __attribute__((aligned(L_CACHE_LINE_SIZE)));

typedef struct vmcs_mutex {
#if COND_VAR
    pthread_mutex_t posix_lock;
    char __pad[pad_to_cache_line(sizeof(pthread_mutex_t))];
#endif
    struct vmcs_node *volatile tail __attribute__((aligned(L_CACHE_LINE_SIZE)));
    volatile uintptr_t pid __attribute__((aligned(L_CACHE_LINE_SIZE))); /*Checking misbehaving thread*/
} vmcs_mutex_t __attribute__((aligned(L_CACHE_LINE_SIZE)));


typedef struct depth{
    vmcs_mutex_t *impl; 
    vmcs_node_t *me;
}depth_t;

typedef pthread_cond_t vmcs_cond_t;
vmcs_mutex_t *vmcs_mutex_create(const pthread_mutexattr_t *attr);
int vmcs_mutex_lock(vmcs_mutex_t *impl, vmcs_node_t *me);
int vmcs_mutex_trylock(vmcs_mutex_t *impl, vmcs_node_t *me);
void vmcs_mutex_unlock(vmcs_mutex_t *impl, vmcs_node_t *me);
int vmcs_mutex_destroy(vmcs_mutex_t *lock);
int vmcs_cond_init(vmcs_cond_t *cond, const pthread_condattr_t *attr);
int vmcs_cond_timedwait(vmcs_cond_t *cond, vmcs_mutex_t *lock, vmcs_node_t *me,
                       const struct timespec *ts);
int vmcs_cond_wait(vmcs_cond_t *cond, vmcs_mutex_t *lock, vmcs_node_t *me);
int vmcs_cond_signal(vmcs_cond_t *cond);
int vmcs_cond_broadcast(vmcs_cond_t *cond);
int vmcs_cond_destroy(vmcs_cond_t *cond);
void vmcs_thread_start(void);
void vmcs_thread_exit(void);
void vmcs_application_init(void);
void vmcs_application_exit(void);
void vmcs_init_context(vmcs_mutex_t *impl, vmcs_node_t *context, int number);

typedef vmcs_mutex_t lock_mutex_t;
typedef vmcs_node_t lock_context_t;
typedef vmcs_cond_t lock_cond_t;

#define lock_mutex_create vmcs_mutex_create
#define lock_mutex_lock vmcs_mutex_lock
#define lock_mutex_trylock vmcs_mutex_trylock
#define lock_mutex_unlock vmcs_mutex_unlock
#define lock_mutex_destroy vmcs_mutex_destroy
#define lock_cond_init vmcs_cond_init
#define lock_cond_timedwait vmcs_cond_timedwait
#define lock_cond_wait vmcs_cond_wait
#define lock_cond_signal vmcs_cond_signal
#define lock_cond_broadcast vmcs_cond_broadcast
#define lock_cond_destroy vmcs_cond_destroy
#define lock_thread_start vmcs_thread_start
#define lock_thread_exit vmcs_thread_exit
#define lock_application_init vmcs_application_init
#define lock_application_exit vmcs_application_exit
#define lock_init_context vmcs_init_context

#endif // __vmcs_H__