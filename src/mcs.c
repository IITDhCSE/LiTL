/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2016 Hugo Guiroux <hugo.guiroux at gmail dot com>
 *               UPMC, 2010-2011, Jean-Pierre Lozi <jean-pierre.lozi@lip6.fr>
 *                                Gaël Thomas <gael.thomas@lip6.fr>
 *                                Florian David <florian.david@lip6.fr>
 *                                Julia Lawall <julia.lawall@lip6.fr>
 *                                Gilles Muller <gilles.muller@lip6.fr>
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
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT Wdepth_arrANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE Wdepth_arrANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 *
 * John M. Mellor-Crummey and Michael L. Scott. 1991.
 * Algorithms for scalable synchronization on shared-memory multiprocessors.
 * ACM Trans. Comput. Syst. 9, 1 (February 1991).
 *
 * Lock design summary:
 * The MCS lock is one of the most known multicore locks.
 * Its main goal is to avoid all threads spinning on the same memory address as
 * it induces contention due to the cache coherency protocol.
 * The lock is organized as a FIFO list: this ensures total fairness.
 * Each thread as its own context, which is a node that the thread will put into
 * the linked list (representing the list of threads waiting for the lock) when
 * it tries to grab the lock.
 * The lock is a linked-list composed of a pointer to the tail of the list.
 * - On lock: the thread does an atomic xchg to put itself to the end of the
 * linked list and get the previous tail of the list.
 *   If there was no other thread waiting, then the thread has the lock.
 * Otherwise, the thread spins on a memory address contained in its context.
 * - On unlock: if there is any thread, we just wake the next thread on the
 * waiting list. Otherwise we set the tail of the queue to NULL.
 */
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/mman.h>
#include <pthread.h>
#include <assert.h>
#include <mcs.h>
//#include <limits.h>


#include "waiting_policy.h"
#include "interpose.h"
#include "utils.h"

extern __thread unsigned int cur_thread_id;
int depth_arr[1024]={0}; //Array to store depth of locks acquired by the thread
int max_depth =-1;

typedef struct ctr_mtx{
    mcs_mutex_t *m;
}ctr_mtx;

__thread ctr_mtx arr[2]={0};
__thread int cur_Element=0;


// static long create_lock =0;
// static long distroy_lock =0;
// static long init_context =0;
// static long count_lock =0;
// static long count_unlock =0;
mcs_mutex_t *mcs_mutex_create(const pthread_mutexattr_t *attr) {
    mcs_mutex_t *impl = (mcs_mutex_t *)alloc_cache_align(sizeof(mcs_mutex_t));
    impl->tail        = 0;
#if COND_VAR
    REAL(pthread_mutex_init)(&impl->posix_lock, /*&errattr */ attr);
    DEBUG("Mutex init lock=%p posix_lock=%p\n", impl, &impl->posix_lock);
#endif
    // FILE *fp;
    // fp=fopen("/home/vivek/Code/Locks/LiTL/mcs_create.csv","w+");
    // fprintf(fp,"%ld\n",++create_lock);
    // fclose(fp);

    return impl;
}

static int __mcs_mutex_lock(mcs_mutex_t *impl, mcs_node_t *me) {
    mcs_node_t *tail;

    int i;
    //depth_arr[cur_thread_id]++;
    for(i = 0 ; i < 2;i++) 
        if (arr[i].m == impl) break;

    if(i == 2) {
        arr[cur_Element].m = impl;
        me->spin = 0; //initilize the context here
        cur_Element++;
    }
    
    assert(me != NULL);

    me->next = LOCKED;
 
    //me->spin = 0; //Comment used init context

    // FILE *fpl;
    // fpl=fopen("/home/vivek/Code/Locks/LiTL/mcs_lock.csv","a");
    // fprintf(fpl,"%ld\n",++count_lock);
    // fclose(fpl);
    
    // if(depth_arr[cur_thread_id]>max_depth) max_depth = depth_arr[cur_thread_id];
    // FILE *fp;
    // fp=fopen("/home/vivek/Code/Locks/LiTL/mcs_depth.csv","a");
    // fprintf(fp,"%d,%d,%p\n",cur_thread_id, depth_arr[cur_thread_id], &impl->posix_lock);
    // fclose(fp);
    //printf("[%d]-> %d Lock acquired posix=%p\n",cur_thread_id, depth_arr[cur_thread_id], &impl->posix_lock);
    


    // The atomic instruction is needed when two threads try to put themselves
    // at the tail of the list at the same time
    tail = xchg_64((void *)&impl->tail, (void *)me);
    //count_lock++; //Added Lock Counter
    /* No one there? */
    if (!tail) {
        DEBUG("[%d] (1) Locking lock=%p tail=%p me=%p\n", cur_thread_id, impl,
              impl->tail, me);
        //Set spin =INT_MAX
        me->spin = 1;
        return 0;
    }

    /* Someone there, need to link in */
    tail->next = me;
    COMPILER_BARRIER();

    waiting_policy_sleep(&me->spin);
    //me->spin = 0;
    
    DEBUG("[%d] (2) Locking lock=%p tail=%p me=%p\n", cur_thread_id, impl,
          impl->tail, me);
    return 0;
}

int mcs_mutex_lock(mcs_mutex_t *impl, mcs_node_t *me) {
    //printf("Lock is held by %ld\n",pthread_self() );
    int ret = __mcs_mutex_lock(impl, me);
    assert(ret == 0);
#if COND_VAR
    if (ret == 0) {
        DEBUG_PTHREAD("[%d] Lock posix=%p\n", cur_thread_id, &impl->posix_lock);
        assert(REAL(pthread_mutex_lock)(&impl->posix_lock) == 0);
    }
#endif
    DEBUG("[%d] Lock acquired posix=%p\n", cur_thread_id, &impl->posix_lock);
    return ret;
}

int mcs_mutex_trylock(mcs_mutex_t *impl, mcs_node_t *me) {
    mcs_node_t *tail;

    assert(me != NULL);

    me->next = 0;
    // depth_arr[cur_thread_id]++;
    // if(depth_arr[cur_thread_id] > max_depth) max_depth = depth_arr[cur_thread_id];
    // FILE *fp;
    // fp=fopen("/home/vivek/Code/Locks/LiTL/mcs_depth.csv","a");
    // fprintf(fp,"%d,%d,%p\n",cur_thread_id, depth_arr[cur_thread_id], &impl->posix_lock);
    // fclose(fp);

    // The trylock is a cmp&swap, where the thread enqueue itself to the end of
    // the list only if there are nobody at the tail
    tail = __sync_val_compare_and_swap(&impl->tail, 0, me);

    /* No one was there - can quickly return */
    if (!tail) {
        DEBUG("[%d] TryLocking lock=%p tail=%p me=%p\n", cur_thread_id, impl,
              impl->tail, me);
        me->spin = 1;
#if COND_VAR
        DEBUG_PTHREAD("[%d] Lock posix=%p\n", cur_thread_id, &impl->posix_lock);
        int ret = 0;
        while ((ret = REAL(pthread_mutex_trylock)(&impl->posix_lock)) == EBUSY)
            ;
        assert(ret == 0);
#endif
        return 0;
    }

    return EBUSY;
}

static void __mcs_mutex_unlock(mcs_mutex_t *impl, mcs_node_t *me) {
    DEBUG("[%d] Unlocking lock=%p tail=%p me=%p\n", cur_thread_id, impl,
          impl->tail, me);

    /* No successor yet? */
    if (!me->next) {
        // The atomic instruction is needed if a thread between the previous if
        // and now has enqueued itself at the tail
        if (__sync_val_compare_and_swap(&impl->tail, me, 0) == me)
            return;

        /* Wait for successor to appear */
        while (!me->next)
            CPU_PAUSE();
    }

    /* Unlock next one */
    waiting_policy_wake(&me->next->spin);
    //Reset local node spin;
    me->spin=0;
    //depth_arr[cur_thread_id]--;
}

void mcs_mutex_unlock(mcs_mutex_t *impl, mcs_node_t *me) {
    //printf("%d\n", me->locked);
    // FILE *fpu;
    // fpu=fopen("/home/vivek/Code/Locks/LiTL/mcs_unlock.csv","a");
    // fprintf(fpu,"%ld\n",++count_unlock);
    // fclose(fpu);
    if(me->spin==0){
        //printf("Unlock is called without Lock here by %ld\n", pthread_self());
        return;       
    }

#if COND_VAR
    DEBUG_PTHREAD("[%d] Unlock posix=%p\n", cur_thread_id, &impl->posix_lock);
    assert(REAL(pthread_mutex_unlock)(&impl->posix_lock) == 0);
#endif
    __mcs_mutex_unlock(impl, me);
}

int mcs_mutex_destroy(mcs_mutex_t *lock) {
#if COND_VAR
    REAL(pthread_mutex_destroy)(&lock->posix_lock);
#endif
    free(lock);
    lock = NULL;
    // FILE *fpd;
    // fpd=fopen("/home/vivek/Code/Locks/LiTL/mcs_distroy.csv","w+");
    // fprintf(fpd,"%ld\n",++distroy_lock);
    // fclose(fpd);
    // FILE *fpd;
    // fpd=fopen("/home/vivek/Code/Locks/LiTL/mcs_distroy.csv","w+");
    // fprintf(fpd,"%d\n",max_depth);
    // fclose(fpd);
    //printf("Depth :%d\n", depth);
    return 0;
}

int mcs_cond_init(mcs_cond_t *cond, const pthread_condattr_t *attr) {
#if COND_VAR
    return REAL(pthread_cond_init)(cond, attr);
#else
    fprintf(stderr, "Error cond_var not supported.");
    assert(0);
#endif
}

int mcs_cond_timedwait(mcs_cond_t *cond, mcs_mutex_t *lock, mcs_node_t *me,
                       const struct timespec *ts) {
#if COND_VAR
    int res;

    __mcs_mutex_unlock(lock, me);
    DEBUG("[%d] Sleep cond=%p lock=%p posix_lock=%p\n", cur_thread_id, cond,
          lock, &(lock->posix_lock));
    DEBUG_PTHREAD("[%d] Cond posix = %p lock = %p\n", cur_thread_id, cond,
                  &lock->posix_lock);

    if (ts)
        res = REAL(pthread_cond_timedwait)(cond, &lock->posix_lock, ts);
    else
        res = REAL(pthread_cond_wait)(cond, &lock->posix_lock);

    if (res != 0 && res != ETIMEDOUT) {
        fprintf(stderr, "Error on cond_{timed,}wait %d\n", res);
        assert(0);
    }

    int ret = 0;
    if ((ret = REAL(pthread_mutex_unlock)(&lock->posix_lock)) != 0) {
        fprintf(stderr, "Error on mutex_unlock %d\n", ret == EPERM);
        assert(0);
    }

    mcs_mutex_lock(lock, me);

    return res;
#else
    fprintf(stderr, "Error cond_var not supported.");
    assert(0);
#endif
}

int mcs_cond_wait(mcs_cond_t *cond, mcs_mutex_t *lock, mcs_node_t *me) {
    return mcs_cond_timedwait(cond, lock, me, 0);
}

int mcs_cond_signal(mcs_cond_t *cond) {
#if COND_VAR
    return REAL(pthread_cond_signal)(cond);
#else
    fprintf(stderr, "Error cond_var not supported.");
    assert(0);
#endif
}

int mcs_cond_broadcast(mcs_cond_t *cond) {
#if COND_VAR
    DEBUG("[%d] Broadcast cond=%p\n", cur_thread_id, cond);
    return REAL(pthread_cond_broadcast)(cond);
#else
    fprintf(stderr, "Error cond_var not supported.");
    assert(0);
#endif
}

int mcs_cond_destroy(mcs_cond_t *cond) {
#if COND_VAR
    return REAL(pthread_cond_destroy)(cond);
#else
    fprintf(stderr, "Error cond_var not supported.");
    assert(0);
#endif
}

void mcs_thread_start(void) {
}

void mcs_thread_exit(void) {
}

void mcs_application_init(void) {
}

void mcs_application_exit(void) {
}
/*void mcs_init_context(lock_mutex_t *impl,
                      lock_context_t *context, int number) {
    int i;
    //printf("****Hi****\n");
    // FILE *fpc;
    // fpc=fopen("/home/vivek/Code/Locks/LiTL/mcs_Context.csv","w+");
    // fprintf(fpc,"%ld\n",++init_context);
    // fclose(fpc);
    mcs_node_t *me = (mcs_node_t *) context;
    //number = 16;
    for ( i = 0; i < number; ++i)
    {
        me[i].spin = 0;
    }
}*/
void mcs_init_context(lock_mutex_t *UNUSED(impl),
                      lock_context_t *UNUSED(context), int UNUSED(number)) {
}