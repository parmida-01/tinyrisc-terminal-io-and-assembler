inc x21, x0     # x21 = 1
# set x22 to 65 upper case A
add x22, x21, x21   # 2
add x22, x22, x22   # 4
add x22, x22, x22   # 8
add x22, x22, x22   # 16
add x22, x22, x22   # 32
add x22, x22, x22   # 64
add x22, x22, x21   # 65

not x30, x0

sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30
inc x22, x22
sd x22, x30

sd x0, x30