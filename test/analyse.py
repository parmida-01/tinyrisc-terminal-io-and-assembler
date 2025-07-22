import os
import subprocess

class Assembler:
    def __init__(self):
        self.asm_in = ""
        self.asm_out = 'a.out'
        self.libs = []

    def set_vals(self, asm_in, asm_out, libs):
        self.asm_in = asm_in
        self.asm_out = asm_out
        self.libs = libs

    def input_vals(self):
        self.asm_in = input("Main assembler file: ")
        self.libs = []
        while True:
            add_lib = input("Do you want to add libs [y/n]: ")
            if add_lib == 'y':
                lib = input("Link lib: ")
                self.libs.append(lib)
            else:
                break
        self.asm_out = input("Output file name: ")

    def compile(self):
        os.system("make all")
        result = subprocess.run(["./assembler", "-o", self.asm_out, self.asm_in] + self.libs)
        if result.returncode != 0:
            print("Assembler failed")
            print(result.stderr)
            return 1
        else:
            print("Assembler successful")
            return 0

    def hard_run(self,  asm_in, asm_out, libs):
        self.set_vals(asm_in, asm_out, libs)
        result = self.compile()
        if result == 1:
            raise Exception("Exit 1")


class Project:
    def __init__(self):
        self.terminal_file = "test/terminal.txt"
        self.trace_file = "test/tracefile.vcd"
        self.cycles = 10000
        self.latency = 100
        self.asm_out = "a.out"
        self.stdout = False
        self.run_cycles = 0
        self.run_outputs = 0

    def input_vals(self):
        default = input("Do you want set parameters by hand or default [y/d]: ")
        if default == 'y':
            self.cycles = int(input("How many cycles: "))
            self.latency = int(input("How long latency: "))
            stdout = input("Do you want to print to terminal or file [t/f]: ")
            if stdout == 't':
                self.stdout = True
            else:
                self.stdout = False

    def compile(self):
        # os.system("make project")
        cmd = ["./project", "--tf", self.trace_file, "--cycles", str(self.cycles), "--latency", str(self.latency)]
        if not self.stdout:
            cmd.append("--terminal-file")
            cmd.append(self.terminal_file)
        cmd.append(self.asm_out)
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            print("Simulation failed")
            print(result.stderr)
            return 1
        else:
            print("Simulation successful")
            output_lines = result.stdout.strip().splitlines()
            last_two_lines = output_lines[-2:]  # get last two lines
            self.run_outputs = int(last_two_lines[0].split()[-1])
            self.run_cycles = int(last_two_lines[1].split()[-1])
            return 0

    def print_results(self):
        print("Outputs: " + str(self.run_outputs))
        print("Cycles used: " + str(self.run_cycles))

    def hard_run(self, asm_out, cycles, latency, stdout):
        self.asm_out = asm_out
        self.cycles = cycles
        self.latency = latency
        self.stdout = stdout
        result = self.compile()
        if result == 1:
            raise Exception("Exit 1")
        else:
            return self.run_cycles, self.run_outputs


def main(asm_in, asm_out, libs, latency, cycles, stdout):
    assembler = Assembler()
    project = Project()
    points = input("Number of points: ")
    step = int(input("How big a step between latencies: "))
    # before running this program set values by hand
    assembler.hard_run(asm_in, asm_out, libs)
    x = []
    y = []
    for i in range(int(points)):
        c, l = project.hard_run(asm_out, cycles, latency + i * step, stdout)
        x.append(latency + i * step)
        y.append(c)

    print("\nValues for graph: ")
    print("\tLatency: " + str(x))
    print("\tCycles: " + str(y))

# to make graph copy to separate project and install matplotlib
# import matplotlib.pyplot as plt
#
# x -> latency array; y -> cycles array
# x = [] 
# y = []
# 
# plt.plot(x, y)
# plt.title("cycle-to-latency ratio")
# plt.xlabel("latency")
# plt.ylabel("cycles")
# plt.grid(True)
# plt.show()

main("libs/print_hello_world.S", "a.out", ["libs/stdio.S", "libs/store_upper_letter.S", "libs/store_lower_letter.S"], 10, 1000000, False)