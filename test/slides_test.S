inc x1, x0         # x1 = 1
add x2, x1, x1     # x2 = 2
sd x2, x0       # memory[0] = 2
ld x3, x0       # x3 = memory[0]
not x4, x0
bne x2, x3, error  # should NOT branch
jal x31, print     # print x3 to terminal
jal x31, end              # done

error:
sd x0, x4         # output (0)
jal x31, end

print:
sd x3, x4         # print value (char = 2)
sd x0, x4
j x31              # return

end:
ebreak




