static void thread0_signal_handler(int signal)
{
    if (pUserHandle[0] != NULL){
        pUserHandle[0](0);
    }
}
static void * thread0_handler(void *arg)
{
    signal(SIGUSR1, thread0_signal_handler);
    while(!thread_exit[0]){
		sleep(1);
    }
    printf("thread0_handler exit\n");
    return NULL;
}


static void thread1_signal_handler(int signal)
{
    if (pUserHandle[1] != NULL){
        pUserHandle[1](1);
    }
}
static void * thread1_handler(void *arg)
{
    signal(SIGUSR1, thread1_signal_handler);
    while(!thread_exit[1]){
		sleep(1);
    }
    printf("thread1_handler exit\n");
    return NULL;
}


static void thread2_signal_handler(int signal)
{
    if (pUserHandle[2] != NULL){
        pUserHandle[2](2);
    }
}
static void * thread2_handler(void *arg)
{
    signal(SIGUSR1, thread2_signal_handler);
    while(!thread_exit[2]){
		sleep(1);
    }
    printf("thread2_handler exit\n");
    return NULL;
}


static void thread3_signal_handler(int signal)
{
    if (pUserHandle[3] != NULL){
        pUserHandle[3](3);
    }
}
static void * thread3_handler(void *arg)
{
    signal(SIGUSR1, thread3_signal_handler);
    while(!thread_exit[3]){
		sleep(1);
    }
    printf("thread3_handler exit\n");
    return NULL;
}


static void thread4_signal_handler(int signal)
{
    if (pUserHandle[4] != NULL){
        pUserHandle[4](4);
    }
}
static void * thread4_handler(void *arg)
{
    signal(SIGUSR1, thread4_signal_handler);
    while(!thread_exit[4]){
		sleep(1);
    }
    printf("thread4_handler exit\n");
    return NULL;
}


static void thread5_signal_handler(int signal)
{
    if (pUserHandle[5] != NULL){
        pUserHandle[5](5);
    }
}
static void * thread5_handler(void *arg)
{
    signal(SIGUSR1, thread5_signal_handler);
    while(!thread_exit[5]){
		sleep(1);
    }
    printf("thread5_handler exit\n");
    return NULL;
}


static void thread6_signal_handler(int signal)
{
    if (pUserHandle[6] != NULL){
        pUserHandle[6](6);
    }
}
static void * thread6_handler(void *arg)
{
    signal(SIGUSR1, thread6_signal_handler);
    while(!thread_exit[6]){
		sleep(1);
    }
    printf("thread6_handler exit\n");
    return NULL;
}


static void thread7_signal_handler(int signal)
{
    if (pUserHandle[7] != NULL){
        pUserHandle[7](7);
    }
}
static void * thread7_handler(void *arg)
{
    signal(SIGUSR1, thread7_signal_handler);
    while(!thread_exit[7]){
		sleep(1);
    }
    printf("thread7_handler exit\n");
    return NULL;
}
