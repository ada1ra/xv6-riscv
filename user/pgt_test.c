#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "user/user.h"

#define HEAP_PAGES 3

int global_var = 42;
char global_arr[200];

int
main(void)
{
  printf("\n===== initial page table =====\n");
  pgtprint();

  int heap_size = HEAP_PAGES * PGSIZE;
  printf("\n===== malloc %d bytes (heap) =====\n", heap_size);
  char *heap = malloc(heap_size);
  if(!heap){ printf("malloc failed\n"); exit(1); }

  // make dirty
  for(int i = 0; i < heap_size; i += PGSIZE)
    heap[i] = (char)i;

  printf("\n===== page table after malloc + touch =====\n");
  pgtprint();

  printf("\n===== clear A|D on heap =====\n");
  if(pgclearflags(heap, heap_size, PTE_A | PTE_D) < 0)
    printf("pgclearflags FAILED\n");
  pgtprint();

  printf("\n===== read one byte from heap (A should appear) =====\n");
  volatile char c = heap[0];
  (void)c;
  pgtprint();

  printf("\n===== write one byte into heap (D should appear) =====\n");
  heap[0] = 'X';
  pgtprint();

  printf("\n===== pgcheckflags(heap, HEAP_SIZE, A|D) = %d (ожидаем 1)\n",
         pgcheckflags(heap, heap_size, PTE_A | PTE_D));

  printf("\n===== non-page-aligned buffer: heap+100, len=200 =====\n");
  pgclearflags(heap + 100, 200, PTE_A | PTE_D);
  printf("pgcheckflags(heap+100,200,A|D) = %d\n",
         pgcheckflags(heap + 100, 200, PTE_A | PTE_D));

  volatile int stack_var = 7;
  printf("\n===== stack_var @ %p =====\n", &stack_var);
  printf("pgcheckflags(&stack_var,4,A|D) = %d\n",
         pgcheckflags((void*)&stack_var, 4, PTE_A | PTE_D));

  printf("\n===== global_var @ %p =====\n", &global_var);
  printf("pgcheckflags(&global_var,4,A|D) = %d\n",
         pgcheckflags((void*)&global_var, 4, PTE_A | PTE_D));

  printf("\n===== invalid flags mask (0x100) =====\n");
  printf("pgclearflags(...,0x100) = %d (ожидаем -1)\n",
         pgclearflags(heap, 4, 0x100));
  printf("pgcheckflags(...,0x100) = %d (ожидаем -1)\n",
         pgcheckflags(heap, 4, 0x100));

  printf("\n===== free heap =====\n");
  free(heap);
  printf("(free не уменьшает p->sz в xv6 — таблица не меняется)\n");
  pgtprint();

  exit(0);
}
