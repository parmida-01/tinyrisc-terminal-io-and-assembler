# [0x1] = 0
# [0x1] = 'A'
# [0x1] = 0
# -> nothing should be printed because nullterminal at the beginning

add x1, x0, x0
inc x1, x1           # x1 = 0x1 
sd x0, x1            # store nullterminal at position 1

add x2, x1, x1       
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
inc x2, x2           # x2 = 65
inc x1, x1
sd x2, x1            # store 'A'

inc x1, x1
sd x0, x1

jal x31, print