#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

struct node {
  int val;
  struct node *next;
};

int
main(void)
{
  printf("=== build list of 8 nodes ===\n");
  struct node *head = 0;
  for(int i = 0; i < 8; i++){
    struct node *n = (struct node*)malloc(sizeof(struct node));
    if(n == 0){ printf("FAIL: malloc\n"); exit(1); }
    n->val = i;
    n->next = head;
    head = n;
  }

  printf("list: ");
  for(struct node *n = head; n; n = n->next)
    printf("%d ", n->val);
  printf("\n");

  printf("=== free every other node ===\n");
  int idx = 0;
  struct node **pp = &head;
  while(*pp){
    if(idx++ % 2){
      struct node *dead = *pp;
      *pp = dead->next;
      free(dead);
    } else {
      pp = &(*pp)->next;
    }
  }

  printf("list after free: ");
  for(struct node *n = head; n; n = n->next)
    printf("%d ", n->val);
  printf("\n");

  printf("=== build another list (should reuse freed blocks) ===\n");
  struct node *h2 = 0;
  for(int i = 0; i < 4; i++){
    struct node *n = (struct node*)malloc(sizeof(struct node));
    if(n == 0){ printf("FAIL: malloc\n"); exit(1); }
    n->val = 100 + i;
    n->next = h2;
    h2 = n;
  }
  printf("list2: ");
  for(struct node *n = h2; n; n = n->next)
    printf("%d ", n->val);
  printf("\n");

  printf("=== free everything ===\n");
  while(head){ struct node *t = head->next; free(head); head = t; }
  while(h2)  { struct node *t = h2->next;   free(h2);   h2 = t;   }

  printf("done\n");
  exit(0);
}
