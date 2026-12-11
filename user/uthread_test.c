#include "kernel/types.h"
#include "user/user.h"

void
worker(void *arg)
{
  int id = *(int *)arg;
  printf("Thread %d running\n", id);
}

int
main(void)
{
  int values[8];
  int tids[8];

  thread_init();

  for (int i = 0; i < 8; i++) {
    values[i] = i;
    tids[i] = thread_create(worker, &values[i]);
    printf("Create %d: %d\n", i, tids[i]);
  }

  for (int i = 0; i < 7; i++)
    thread_join(tids[i]);

  printf("Thread limit test complete\n");

  exit(0);
}
