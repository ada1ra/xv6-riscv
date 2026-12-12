#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

static void
print_hex_padded(uint64 v, int width)
{
  char buf[20];
  if(width > (int)sizeof(buf)) width = sizeof(buf);
  for(int i = width - 1; i >= 0; i--){
    buf[i] = "0123456789abcdef"[v & 0xf];
    v >>= 4;
  }
  for(int i = 0; i < width; i++)
    printk("%c", buf[i]);
}

static void
print_flags(pte_t pte)
{
  printk("%c%c%c%c%c%c%c",
    (pte & PTE_R) ? 'R' : '_',
    (pte & PTE_W) ? 'W' : '_',
    (pte & PTE_X) ? 'X' : '_',
    (pte & PTE_U) ? 'U' : '_',
    (pte & PTE_G) ? 'G' : '_',
    (pte & PTE_A) ? 'A' : '_',
    (pte & PTE_D) ? 'D' : '_');
}

static void
dump_pagetable(pagetable_t pt, int level, int depth)
{
  for(int i = 0; i < 512; i++){
    pte_t pte = pt[i];
    if(!(pte & PTE_V))
      continue;

    for(int j = 0; j < depth; j++)
      printk(".........");
    if(depth > 0)
      printk(" ");

    printk("0x");
    print_hex_padded(i, 3);
    printk(" -> 0x");
    print_hex_padded(PTE2PA(pte), 16);
    printk(" ");
    print_flags(pte);
    printk("\n");

    // leaf если R|W|X != 0 / уже нижний уровень
    int leaf = (pte & (PTE_R | PTE_W | PTE_X)) != 0;
    if(level > 0 && !leaf)
      dump_pagetable((pagetable_t)PTE2PA(pte), level - 1, depth + 1);
  }
}

uint64
sys_pgtprint(void)
{
  struct proc *p = myproc();
  printk("PAGETABLE 0x");
  print_hex_padded((uint64)p->pagetable, 16);
  printk("\n");
  dump_pagetable(p->pagetable, 2, 0);
  return 0;
}

// проверка аргументов + обход страниц ([buf, buf+len))
static int
validate_buf(uint64 buf, int len, int flags, int *out_npages,
             uint64 *out_start, uint64 *out_end)
{
  if(len < 0)  
    return -1;
  if(flags & ~(PTE_A | PTE_D))
    return -1;
  if(flags == 0)
    return -1;
  
  uint64 end = buf + len;
  if(end < buf)
    return -1;
  if(buf >= MAXVA || end > MAXVA)
    return -1;

  struct proc *p = myproc();

  // каждая страница в буфере действительно user-mapped
  uint64 va = buf;
  while(va < end){
    pte_t *pte = walk(p->pagetable, va, 0);
    if(pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0)
      return -1;
    va = (va & ~(uint64)(PGSIZE - 1)) + PGSIZE;
  }

  *out_start = buf;
  *out_end   = end;
  return 0;
}

uint64
sys_pgclearflags(void)
{
  uint64 buf, start, end;
  int len, flags;

  argaddr(0, &buf);
  argint(1, &len);
  argint(2, &flags);

  if(validate_buf(buf, len, flags, 0, &start, &end) < 0)
    return -1;

  struct proc *p = myproc();
  uint64 va = start;
  while(va < end){
    pte_t *pte = walk(p->pagetable, va, 0);
    *pte &= ~(uint64)flags;
    va = (va & ~(uint64)(PGSIZE - 1)) + PGSIZE;
  }
  return 0;
}

uint64
sys_pgcheckflags(void)
{
  uint64 buf, start, end;
  int len, flags;

  argaddr(0, &buf);
  argint(1, &len);
  argint(2, &flags);

  if(validate_buf(buf, len, flags, 0, &start, &end) < 0)
    return -1;

  struct proc *p = myproc();
  uint64 va = start;
  while(va < end){
    pte_t *pte = walk(p->pagetable, va, 0);
    if(*pte & (uint64)flags)
      return 1;
    va = (va & ~(uint64)(PGSIZE - 1)) + PGSIZE;
  }
  return 0;
}
