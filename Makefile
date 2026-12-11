CC = gcc
CFLAGS = -std=gnu11 -Wall -Wextra -O2

DISHES = task2/dishes
DISHES_COMMON = $(DISHES)/common.c $(DISHES)/semaphores.c
DISHES_HEADERS = $(DISHES)/common.h $(DISHES)/semaphores.h
DISHES_PROGRAMS = $(DISHES)/table_file $(DISHES)/table_pipe $(DISHES)/table_messages \
                  $(DISHES)/table_shared_memory $(DISHES)/table_sockets

PROGRAMS = task1/useless task1/backup task2/runsim $(DISHES_PROGRAMS)

all: $(PROGRAMS)

task1/%: task1/%.c
	$(CC) $(CFLAGS) -o $@ $<

task2/runsim: task2/runsim.c
	$(CC) $(CFLAGS) -o $@ $<

$(DISHES)/table_%: $(DISHES)/table_%.c $(DISHES_COMMON) $(DISHES_HEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(DISHES_COMMON)

clean:
	rm -f $(PROGRAMS)

.PHONY: all clean
