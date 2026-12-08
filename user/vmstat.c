#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/vmstat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  struct vmstat stats;

  if (vmstat(&stats) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("Size: %ld bytes\n", stats.sz);
  printf("Resident pages: %ld\n", stats.resident);
  printf("Lazy pages: %ld\n", stats.lazy);
  printf("Page table pages: %ld\n", stats.ptpages);
  printf("Free pages: %ld\n", stats.freepages);

  exit(0);
}
