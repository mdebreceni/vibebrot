.thumb
.section .boot,"ax",%progbits
.global Custom
.thumb_func
Custom:
    ldr r0, =0x40000024
    ldr r2, [r0]
    cmp r2, #0
    bmi 1f
    add r2, #1
    str r2, [r0]
    cmp r2, #1
    bne 1f
    mov r0, #0
    ldr r1, =_ebss
    ldr r2, =_sbss
    sub r1, r1, r2
2:  sub r1, #4
    bmi 3f
    str r0, [r2, r1]
    bne 2b
3:  ldr r0, =_etext
    ldr r1, =_edata
    ldr r2, =_sdata
    sub r1, r1, r2
4:  sub r1, #4
    bmi 1f
    ldr r3, [r0, r1]
    str r3, [r2, r1]
    bne 4b
1:  push {lr}
    ldr r0, =5f+1
    mov lr, r0
    ldr r0, =main
    bx r0
5:  pop {r0}
    bx r0
