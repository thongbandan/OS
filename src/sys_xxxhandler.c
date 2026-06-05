#include "common.h"
#include "syscall.h"
#include "queue.h"
#include "stdio.h"

int __sys_xxxhandler(struct krnl_t *krnl, uint32_t pid, struct sc_regs *regs)
{
    struct pcb_t *caller = NULL;
    struct queue_t *rl = krnl->running_list;
    if (rl != NULL) {
        for (int i = 0; i < rl->size; i++) {
            if (rl->proc[i] != NULL && rl->proc[i]->pid == pid) {
                caller = rl->proc[i];
                break;
            }
        }
    }
    (void)caller;

    /* TODO: implement syscall job */
    printf("The first system call parameter %d\n", (int)regs->a1);
    return 0;
}