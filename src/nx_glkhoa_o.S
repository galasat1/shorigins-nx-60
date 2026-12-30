// Moi loi goi GL: khoa -> ham goc -> mo khoa (Mesa nouveau 20.1 dung chung pushbuf giua cac context, khong an toan da luong)
.text
.align 4
.global nx_gl_o
nx_gl_o:
.set i, 0
.rept 2600
    mov x17, #i
    b nx_gl_chung
.set i, i+1
.endr
.align 4
nx_gl_chung:
    sub sp, sp, #224
    stp x0, x1, [sp]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp x8, x30, [sp, #64]
    stp q0, q1, [sp, #80]
    stp q2, q3, [sp, #112]
    stp q4, q5, [sp, #144]
    stp q6, q7, [sp, #176]
    mov x0, x17
    mov x1, x30
    bl nx_gl_vao
    mov x16, x0
    ldp x0, x1, [sp]
    ldp x2, x3, [sp, #16]
    ldp x4, x5, [sp, #32]
    ldp x6, x7, [sp, #48]
    ldp x8, x30, [sp, #64]
    ldp q0, q1, [sp, #80]
    ldp q2, q3, [sp, #112]
    ldp q4, q5, [sp, #144]
    ldp q6, q7, [sp, #176]
    add sp, sp, #224
    adr x30, nx_gl_ve
    br x16
.align 4
nx_gl_ve:
    sub sp, sp, #32
    str x0, [sp]
    str q0, [sp, #16]
    bl nx_gl_ra
    mov x16, x0
    ldr x0, [sp]
    ldr q0, [sp, #16]
    add sp, sp, #32
    ret x16
