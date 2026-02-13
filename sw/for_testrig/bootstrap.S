    .option nocapmode
    .globl _start
    .text
_start:

    la              sp, _stack_bottom
    cspecialr       ct2, ddc
    csetaddr        csp, ct2, sp
    la              t2, _stack_top
    sub             t2, t2, sp # length of the stack
    csetbounds      csp, csp, t2
    cincoffset      csp, csp, t2

    # Initialise the captable.
    la              t1, init_globals
    csetoffset      ct0, ct0, t1

    jalr.cap        cra, ct0

    cmove           ct0, cnull
    cspecialrw      cnull, ddc, ct0 # Write DDC.
    
    cspecialrw      ct0, pcc, cnull # Get PCC.

    li              t1, 1
    csetflags       ct0, ct0, t1     # set cap mode on
    
    la              t1, main
    csetoffset      ct0, ct0, t1
    jalr.cap        cra, ct0 # jump to main

    # 6. Exit
    li a7, 93
    li a0, 0
    ecall
    
