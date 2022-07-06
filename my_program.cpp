#include<iostream>
#include <pthread.h>
//#include<mutex.h>

int x= 0;
pthread_mutex_t lock;
void* fun(void* in)
{
    int i;
    for ( i = 0; i < 10000000; i++ )
    {
        pthread_mutex_lock (&lock);
        x++;
        pthread_mutex_unlock (&lock);
    }
    pthread_exit((void*) 0);
}

int main()
{
    pthread_t t1, t2;
    printf("Point 1 >> X is: %d\n", x);

    pthread_mutex_init(&lock, NULL);
    pthread_create(&t1, NULL, fun, NULL);
    pthread_create(&t2, NULL, fun, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Point 2 >> X is: %d\n", x);
    pthread_mutex_destroy(&lock);
    return 0;
}