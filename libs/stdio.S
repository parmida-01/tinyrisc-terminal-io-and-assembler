# Provides print function for TinyRISC CPU
# Convention:
# call via jal x31, print
# parameters: x1 = address of string in memory (null-terminated)
# afterwards: reset pc to return address with j x31 (return to caller)

print: 
    add x22, x1, x0           # save memory address of string      
    not x24, x0               # x4 stores 0xFFFFFFFF (address for terminal)

    add x30, x31, x0
    jal x31, loop_print       # save return adress for loop
loop_print:
    ld x23, x22                # load current character
    beq x23, x0, end_print    # checks if it reached nullterminal 

    sd x23, x24                # writes character to terminal

    inc x22, x22
    j x31


end_print:
    sd x23, x24               #write nullterminal

    add x31, x30, x0
    j x31 



# print_num function (extra function)
# convention: 
# call via jal x31, print_num
# parameters: x1 contains the number to print
# prints number 

print_num:
    add x2, x1, x0       # copy number to x2


