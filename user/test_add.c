#include "kernel/types.h"
#include "user/user.h"

int main(void)
{
    int a = 5;
    int b = 7;

    int result = add(a, b);
    printf("add(%d, %d) = %d\n", a, b, result);
    exit(0);
}
