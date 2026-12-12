#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "proc.h"
#include "fs.h"
#include "file.h"

struct file*
mutexalloc(void)
{
  struct file *f;
  struct sleeplock *lk;

  if((f = filealloc()) == 0)
    return 0;
  if((lk = (struct sleeplock *)kalloc()) == 0){
    fileclose(f);
    return 0;
  }
  initsleeplock(lk, "mutex");
  f->type     = FD_MUTEX;
  f->mutex    = lk;
  f->readable = 0;
  f->writable = 0;

  printk("[mutex] alloc file=%p mutex=%p pid=%d\n", f, lk, myproc()->pid);
  return f;
}

// Аналог pipeclose: освобождает sleeplock.
void
mutexclose(struct sleeplock *lk)
{
  printk("[mutex] close mutex=%p pid=%d\n", lk, myproc()->pid);
  kfree((void *)lk);
}
