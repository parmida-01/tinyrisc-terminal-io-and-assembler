inc x6, x0 # 1
inc x7, x0 # str address
inc x2, x0 # working addres

add x1, x0, x0
inc x9, x0
add x9, x9, x9 # 2
add x9, x9, x9 # 4
add x9, x9, x9 # 8
inc x9, x9
inc x9, x9
# add x9, x9, x9
# add x9, x9, x9 # 16
# add x9, x9, x9 # 32

jal x31, next_letter
beq x1, x9, end_inline

next_letter:
add x10, x31, x0

jal x31, store_upper_letter

add x31, x10, x0
inc x2, x2
inc x1, x1
j x31

end_inline:
sd x0, x2
add x1, x7, x0
jal x31, print