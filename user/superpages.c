#include "kernel/types.h"
#include "kernel/riscv.h"
#include "user/user.h"

int
main(void)
{
  char *start = sbrk(2 * SUPERPGSIZE);
  if (start == SBRK_ERROR) {
    printf("superpages: could not grow heap\n");
    exit(1);
  }
  char *page = (char *)SUPERPGROUNDDOWN((uint64)start + SUPERPGSIZE - 1);
  page[0] = 'a';
  page[SUPERPGSIZE - 1] = 'z';

  int fd[2];
  char *boundary = page + 2 * PGSIZE - 1;
  char copy[2];
  if (pipe(fd) < 0 || write(fd[1], "xy", 2) != 2 ||
      read(fd[0], boundary, 2) != 2 || write(fd[1], boundary, 2) != 2 ||
      read(fd[0], copy, 2) != 2 || copy[0] != 'x' || copy[1] != 'y') {
    printf("superpages: pipe copy across a page boundary failed\n");
    exit(1);
  }
  close(fd[0]);
  close(fd[1]);

  int pid = fork();
  if (pid == 0) {
    if (page[0] != 'a' || page[SUPERPGSIZE - 1] != 'z')
      exit(1);
    page[0] = 'b';
    exit(0);
  }
  int status;
  if (pid < 0 || wait(&status) != pid || status != 0 || page[0] != 'a') {
    printf("superpages: fork did not copy the superpage\n");
    exit(1);
  }

  char *end = sbrk(0);
  int released = end - (page + PGSIZE);
  if (sbrk(-released) != end || sbrk(0) != page + PGSIZE || page[0] != 'a' ||
      sbrk(released) != page + PGSIZE || page[SUPERPGSIZE - 1] != 0 ||
      sbrk(-2 * SUPERPGSIZE) != end || sbrk(0) != start) {
    printf("superpages: shrinking and regrowing the heap failed\n");
    exit(1);
  }

  printf("superpages: OK\n");
  exit(0);
}
