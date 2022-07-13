#include<iostream>
#include <pthread.h>
//#include<mutex.h>
#define NUMTHREADS 8

using namespace std;
int x= 0;
pthread_mutex_t lock;
void* fun(void* in)
{
    long tid;
    tid = (long)in;
    //for (int i = 0; i < 5; ++i)
    if(tid == 4)
    {
        pthread_mutex_unlock (&lock);
    }
    else
    {
        /* code */
        pthread_mutex_lock (&lock);
        x++;
        pthread_mutex_unlock (&lock);
    }

    //pthread_mutex_unlock (&lock);
    pthread_exit((void*) 0);
}

int main()
{
    pthread_t t[NUMTHREADS];
    int error;
    printf("Point 1 >> X is: %d\n", x);

    pthread_mutex_init(&lock, NULL);
    for(int i= 0; i< NUMTHREADS; ++i){
        error = pthread_create(&t[i], NULL, fun, (void *)i);
        if(error != 0)
            printf("\nThread can't be created : [%d]", error);
    }
    //pthread_create(&t1, NULL, fun, NULL);
    //pthread_create(&t2, NULL, fun, NULL);
    for(int i= 0; i< NUMTHREADS; ++i)
        pthread_join(t[i], NULL);
    
    //pthread_join(t2, NULL);

    printf("Point 2 >> X is: %d\n", x);
    pthread_mutex_destroy(&lock);
    return 0;
}