# saves char of given lower case letter (x1) in given memory address (x2) 
# x1 : index of letter
# x2 : memory address to store result

store_lower_letter:
inc x21, x0     # x21 = 1
# set x22 to 97 lower case a
add x22, x21, x21   # 2
add x22, x22, x22   # 4
add x22, x22, x22   # 8
add x22, x22, x22   # 16
add x22, x22, x22   # 32
add x23, x22, x22   # 64
add x22, x23, x22   # 96
inc x22, x22        # 97 

# set char for letter
add x23, x22, x1

# store in memory
sd x23, x2

# jump back
j x31
