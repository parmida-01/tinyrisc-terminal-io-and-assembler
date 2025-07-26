# saves char of given digit (x1) in given memory address (x2) 
# x1 : digit
# x2 : memory address to store result

store_digit:
inc x21, x0     # x21 = 1
# set x22 to 48 (char for '0')
add x22, x21, x21   # 2
add x22, x22, x22   # 4
add x22, x22, x22   # 8
add x22, x22, x22   # 16
add x23, x22, x22   # 32
add x22, x23, x22   # 48

# set char for digit
add x23, x22, x1

# store in memory
sd x23, x2

# jump back
j x31