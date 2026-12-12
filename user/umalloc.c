#include "kernel/types.h"
#include "kernel/riscv.h"
#include "user/user.h"

#ifndef DEBUG_MALLOC
#define DEBUG_MALLOC 1
#endif

#define ALIGN     16
#define HSIZE     16      // sizeof(block_t) == 2 * 8
#define NBUCKETS  8
#define MIN_BLK   (HSIZE + ALIGN)

typedef struct block {
  uint64 size;
  struct block *next;
} block_t;

static block_t *free_lists[NBUCKETS];
static char *initial_brk;
static char *cur_brk;

static uint64
align_up(uint64 n, uint64 a)
{
  return (n + a - 1) & ~(a - 1);
}

static int
bucket_of(uint64 size)
{
  if(size <= 32)   return 0;
  if(size <= 64)   return 1;
  if(size <= 128)  return 2;
  if(size <= 256)  return 3;
  if(size <= 512)  return 4;
  if(size <= 1024) return 5;
  if(size <= 2048) return 6;
  return 7;
}

#if DEBUG_MALLOC
static void
dump(const char *op, int arg, void *ret)
{
  uint64 total_bytes = (uint64)(cur_brk - initial_brk);
  uint64 free_bytes = 0;
  int    free_blocks = 0;

  printf("[malloc] %s(%d) = %p\n", op, arg, ret);

  for(int i = 0; i < NBUCKETS; i++){
    int cnt = 0;
    uint64 sz = 0;
    for(block_t *b = free_lists[i]; b; b = b->next){
      cnt++;
      sz += b->size;
    }
    free_bytes += sz;
    free_blocks += cnt;
    printf("  bucket[%d]: blocks=%d bytes=%d\n", i, cnt, (int)sz);
  }

  uint64 used = total_bytes - free_bytes;
  int pct = total_bytes ? (int)(used * 100 / total_bytes) : 0;
  printf("  heap: initial=%p cur_brk=%p sbrk=%d used=%d free=%d blocks=%d (%d%% used)\n",
         initial_brk, cur_brk, (int)total_bytes,
         (int)used, (int)free_bytes, free_blocks, pct);
}
#else
static void dump(const char *o, int a, void *r){ (void)o; (void)a; (void)r; }
#endif

void *
malloc(uint n)
{
  if(n == 0)
    return 0;

  uint64 need = align_up((uint64)n + HSIZE, ALIGN);
  if(need < MIN_BLK)
    need = MIN_BLK;

  int start = bucket_of(need);
  for(int c = start; c < NBUCKETS; c++){
    block_t **pp = &free_lists[c];
    while(*pp){
      block_t *b = *pp;
      if(b->size >= need){
        *pp = b->next;
        b->next = 0;

        if(b->size >= need + MIN_BLK){
          block_t *rem = (block_t*)((char*)b + need);
          rem->size = b->size - need;
          rem->next = 0;
          int rc = bucket_of(rem->size);
          rem->next = free_lists[rc];
          free_lists[rc] = rem;
          b->size = need;
        }

        dump("malloc", n, (char*)b + HSIZE);
        return (char*)b + HSIZE;
      }
      pp = &b->next;
    }
  }

  uint64 chunk = align_up(need, PGSIZE);
  char *prev = sbrk((int)chunk);
  if(prev == (char*)-1)
    return 0;

  if(initial_brk == 0)
    initial_brk = prev;
  cur_brk = prev + chunk;

  block_t *b = (block_t*)prev;
  b->size = chunk;
  b->next = 0;

  if(b->size >= need + MIN_BLK){
    block_t *rem = (block_t*)((char*)b + need);
    rem->size = b->size - need;
    rem->next = 0;
    int rc = bucket_of(rem->size);
    rem->next = free_lists[rc];
    free_lists[rc] = rem;
    b->size = need;
  }

  dump("malloc", n, (char*)b + HSIZE);
  return (char*)b + HSIZE;
}

void
free(void *ap)
{
  if(ap == 0)
    return;

  block_t *b = (block_t*)((char*)ap - HSIZE);
  int c = bucket_of(b->size);
  b->next = free_lists[c];
  free_lists[c] = b;

  dump("free", (int)b->size, ap);
}
