# Provides print function for TinyRISC CPU
# Convention:
# call via jal x31, print
# parameters: x1 = address of string in memory (null-terminated)
# afterwards: reset pc to return address with j x31 (return to caller)

print: 
    add x2, x1, x0    # save memory address of string 
    li x4, -1    # x4 stores 0xFFFFFFFF (address for terminal)

loop_print:
    ld x3, x2    # load current character
    beq x3, x0, end_print    # checks if it reached nullterminal 

    sd x3, x4    # writes character to terminal


wait_for_ready: 
    # wait for ready = 1 to ensure that previous operation is completed
    ld x5, x4    # get ready flag from 0xFFFFFFFF
    beq x5, x0, wait_for_ready   

    inc x2, x2
    j loop_print

end_print:
    li x3, 0
    sd x3, x4    #write nullterminal

wait_for_ready_end:
    ld x5, x4 
    beq x5, x0, wait_for_ready_end

    j x31 

