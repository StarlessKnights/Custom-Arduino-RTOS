.syntax unified
.cpu cortex-m4
.thumb

.text

@ void start_first_task(uint32_t* psp, void (*entry)(), void (*task_exit)());
@ r0 = psp (top of task stack)
@ r1 = func ptr to entry
@ r2 = func ptr to task exit
.global start_first_task
.type start_first_task, %function
.thumb_func
start_first_task:
    msr psp, r0
    mrs r3, control
    orr r3, r3, #0x02
    bic r3, r3, #0x04
    msr control, r3
    isb
    mov lr, r2
    bx r1

.size start_first_task, . - start_first_task

.global SVC_Handler
.type SVC_Handler, %function
.thumb_func
SVC_Handler:
    mrs r0, psp
    stmdb r0!, {r4-r11}

    @ push lr to keep EXC_RETURN value safe to exit the exception handler
    push {r12, lr}
    bl os_switch_context
    pop {r12, lr}

    ldmia r0!, {r4-r11}
    msr psp, r0
    isb
    bx lr

.size SVC_Handler, . - SVC_Handler