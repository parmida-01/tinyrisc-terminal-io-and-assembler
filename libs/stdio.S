# Provides print function for TinyRISC CPU
# Convention:
# call via jal x31, print
# parameters: x1 = address of string in memory (null-terminated)
# afterwards: reset pc to return address with j x31 (return to caller)

print: 
    add x2, x1, x0           # save memory address of string      
    not x4, x0               # x4 stores 0xFFFFFFFF (address for terminal)

    jal x5, loop_print       # save return adress for loop
loop_print:
    ld x3, x2                # load current character
    beq x3, x0, end_print    # checks if it reached nullterminal 

    sd x3, x4                # writes character to terminal

    inc x2, x2
    j x5


end_print:
    sd x3, x4               #write nullterminal

    j x31 



# print_num function (extra function)
# convention: 
# call via jal x31, print_num
# parameters: x1 contains the number to print
# prints number 

print_num:
    add x2, x1, x0       # copy number to x2


