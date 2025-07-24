# print "ABC" twice
# [0x1] = 'A'
# [0x2] = 'B'
# [0x3] = 'C'
# [0x4] = '0'
# -> two output operations expected

add x1, x0, x0
inc x1, x1           # x1 = 0x1 (startaddress of string)

add x2, x1, x1       
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
inc x2, x2           # x2 = 65
sd x2, x1            # store 'A'

inc x3, x1 # address of second char

inc x2, x2 
sd x2, x3            # store 'B'

inc x2, x2 
inc x3, x3
sd x2, x3            # store 'C'

inc x3, x3
sd x0, x3            # store nullterminal

jal x31, print

add x1, x0, x0
inc x1, x1           # x1 = 0x1 (startaddress of string)

add x2, x1, x1       
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
add x2, x2, x2
inc x2, x2           # x2 = 65
sd x2, x1            # store 'A'

inc x3, x1 # address of second char

inc x2, x2 
sd x2, x3            # store 'B'

inc x2, x2 
inc x3, x3
sd x2, x3            # store 'C'

inc x3, x3
sd x0, x3            # store nullterminal

jal x31, print