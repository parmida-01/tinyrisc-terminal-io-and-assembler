# Provides print function for TinyRISC CPU
# Convention:
# call via jal x31, print
# parameters: x1 = address of string in memory (null-terminated)
# afterwards: reset pc to return address with j x31 (return to caller)

print: 
    add x2, x1, x0           # save memory address of string 
    add x4, x0, x0           
    not x4, x4               # x4 stores 0xFFFFFFFF (address for terminal)

loop_print:
    ld x3, x2                # load current character
    beq x3, x0, end_print    # checks if it reached nullterminal 

    sd x3, x4                # writes character to terminal


wait_for_ready:              # wait for ready = 1 to ensure that previous operation is completed
   
    # ld x5, x4              # get ready flag from 0xFFFFFFFF -> need alternative bc li is not supported
    add x4, x0,x0            # -> x4 = 0
    not x4, x4               # not(0b0) = 0b11111... = 0xFF

    beq x5, x0, wait_for_ready    #können wir damit das ready Signal bekommen????

    inc x2, x2
    jal x5, loop_print

end_print:
    add x3, x0, x0
    sd x3, x4               #write nullterminal

wait_for_ready_end:
    ld x5, x4 
    beq x5, x0, wait_for_ready_end

    j x31 




# print_num function (extra function)
# convention: 
# call via jal x31, print_num
# parameters: x1 contains the number to print
# prints number 

print_num:
    add x2, x1, x0       # copy number to x2
    l

