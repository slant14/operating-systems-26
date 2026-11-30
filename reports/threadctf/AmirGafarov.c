#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <dlfcn.h>
void* meeting(void* arg) {
    // Retrieve the global 'retrieval' thread ID from the main executable
    pthread_t* retrieval_ptr = (pthread_t*)dlsym(RTLD_DEFAULT, "retrieval");
    if (!retrieval_ptr) {
        fprintf(stderr, "Failed to find retrieval thread\n");
        return NULL;
    }
    void* flag_ptr = NULL;
    // Join the retrieval thread ourselves to get the flag
    // Main will also try to join it later, but we exit before that
    pthread_join(*retrieval_ptr, &flag_ptr);
    if (flag_ptr) {
        printf("Stolen Fabric: %s", (char*)flag_ptr);
    } else {
        printf("Failed to steal fabric.\n");
    }
    // Exit immediately to avoid giving up name or seeing the bad ending
    exit(0);
    return NULL;
}
// Run with gcc -shared -fPIC -o libmeeting.so AmirGafarov.c -lpthread