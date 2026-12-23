.syntax unified
.cpu cortex-m4
.thumb

.text

@ void start_first_task(uint32_t* psp, void (*entry)(), void (*task_exit)());
@ r0 = psp (top of task stack)
@ r1 = func ptr to entry
@ r2 = func ptr to task exit
@ this reenables interrupts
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
    cpsie i
    mov lr, r2
    bx r1

.size start_first_task, . - start_first_task

.global SVC_Handler
.type SVC_Handler, %function
.thumb_func
SVC_Handler:
    ldr r0, =0xE000ED04       @ Address of ICSR register
    ldr r1, =(1 << 28)        @ PENDSVSET bit (bit 28)

    @ trigger pendsv
    str r1, [r0]

    @ flush
    dsb
    isb
    bx  lr

.size SVC_Handler, . - SVC_Handler

.global PendSV_Handler
.type PendSV_Handler, %function
.thumb_func
PendSV_Handler:
    mrs r0, psp

    tst lr, #0x10
    it eq
    vstmdbeq r0!, {s16-s31}

    stmdb r0!, {r4-r11, lr}

    push {r12, lr}
    bl os_switch_context
    pop {r12, lr}

    ldmia r0!, {r4-r11, lr}

    tst lr, #0x10
    it eq
    vldmiaeq r0!, {s16-s31}

    msr psp, r0
    isb
    bx lr

.size PendSV_Handler, . - PendSV_Handler
