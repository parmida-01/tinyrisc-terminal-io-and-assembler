inc x6, x0 # 1
inc x7, x0 # str address
inc x2, x0 # working addres

add x1, x6, x6 # 2
add, x1, x1, x1 # 4
add x1, x1, x1 # 8
sub x1, x1, x6 # 7 H
jal x31, store_upper_letter

add x1, x6, x6 # 2
add, x1, x1, x1 # 4 e
inc x2, x2
jal x31, store_lower_letter

add x1, x1, x1 # 8
add x8, x6, x6
add x1, x1, x8 # 10
inc x1, x1 # 11 l 
add x12, x1, x0
inc x2, x2
jal x31, store_lower_letter

inc x2, x2
jal x31, store_lower_letter

add x1, x1, x8 #13
inc x1, x1 # 14 o
inc x2, x2
jal x31, store_lower_letter

# program only prints word hello as of yet 
# TODO : finish

inc x9, x0
add x9, x9, x9 # 2
add x9, x9, x9 # 4
add x9, x9, x9 # 8
add x9, x9, x9 # 16
add x9, x9, x9 # 32

inc x2, x2
sd x9, x2

add x8, x6, x6
add x11, x1, x0
sub x1, x1, x8 # 12
add x1, x1, x1 # 24
sub x1, x1, x8 # 22 W
inc x2, x2
jal x31, store_upper_letter

add x1, x11, x10 # 14 o
inc x2, x2
jal x31, store_lower_letter

add x1, x1, x8 # 16
add x1, x1, x6 # 17 r
inc x2, x2
jal x31, store_lower_letter

add x1, x12, x0 # 11 l
inc x2, x2
jal x31, store_lower_letter

add x1, x8, x6 # 3 d
inc x2, x2
jal x31, store_lower_letter

inc x2, x2
sd x0, x2

add x1, x7, x0
jal x31, print

# compile line ./assembler test/print_hello_world.S libs/stdio.S libs/store_upper_letter.S libs/store_lower_letter.S