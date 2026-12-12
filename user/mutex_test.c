#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void
print_args(int argc, char *argv[], int use_mutex, int mfd)
{
  int pid = getpid();
  for(int i = 1; i < argc; i++){
    for(char *p = argv[i]; *p; p++){
      if(use_mutex) mutex_lock(mfd);
      // Одна "строка" на символ — printf в xv6 делает write() per char,
      // поэтому без мьютекса строки перемешиваются на уровне символов.
      printf("%d: arg %d, char '%c'\n", pid, i, *p);
      if(use_mutex) mutex_unlock(mfd);
    }
  }
}

int
main(int argc, char *argv[])
{
  if(argc < 2){
    printf("usage: mutex_test arg1 [arg2 ...]\n");
    exit(1);
  }

  // --- без мьютекса ---
  printf("=== without mutex ===\n");
  int p1 = fork();
  if(p1 == 0){ print_args(argc, argv, 0, -1); exit(0); }
  int p2 = fork();
  if(p2 == 0){ print_args(argc, argv, 0, -1); exit(0); }
  wait(0);
  wait(0);

  // --- с мьютексом ---
  printf("=== with mutex ===\n");
  int mfd = mutex();
  if(mfd < 0){
    printf("mutex() failed\n");
    exit(1);
  }

  p1 = fork();
  if(p1 == 0){ print_args(argc, argv, 1, mfd); exit(0); }
  p2 = fork();
  if(p2 == 0){ print_args(argc, argv, 1, mfd); exit(0); }
  wait(0);
  wait(0);

  close(mfd);
  exit(0);
}
