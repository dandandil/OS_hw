#ifndef SEMAPHORES_H
#define SEMAPHORES_H

int semaphores_create(int count);
void semaphore_set(int set, int number, int value);
void semaphore_wait(int set, int number);
void semaphore_post(int set, int number);
void semaphores_remove(int set);

#endif
