echo "Test script start!"

make all

./assembler test/print_hello_world.S libs/stdio.S libs/store_upper_letter.S libs/store_lower_letter.S

./project --cycles 100000 --latency 100 a.out