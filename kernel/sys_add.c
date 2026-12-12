#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "syscall.h"

uint64 sys_add(void)
{
    int a, b;
    argint(0, &a);
    argint(1, &b);

    int sum = a + b;
    printk("sys_add: a=%d, b=%d, sum=%d\n", a, b, sum);
    return sum;
}
