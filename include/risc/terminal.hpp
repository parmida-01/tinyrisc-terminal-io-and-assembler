#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <systemc>
#include <systemc.h>
using namespace sc_core;

SC_MODULE(TERMINAL)
{

    // inputs
    sc_in<bool> clk;
    sc_in<uint32_t> addr;
    sc_in<uint32_t> wdata;
    sc_in<bool> w;

    // outputs
    sc_out<bool> ready;
    sc_out<bool> end;

    // internal

    uint32_t latency;                      // configuration parameter,set from outside
    const uint32_t TERM_ADDR = 0xFFFFFFFF; // memory mapped io adress
    char terminalToStdout;                 // configuration parameter, if it should be written to file
    std::vector<char> buffer_output;       // stores output for output file

    SC_CTOR(TERMINAL); // constructor sc_ctor -> no extra paramters, need configure function

    TERMINAL(sc_module_name name, char terminalToStdout, uint32_t latency) : sc_module(name), terminalToStdout(terminalToStdout), latency(latency)
    {
        SC_THREAD(behaviour);
        sensitive << clk.pos();
        dont_initialize();
    }

    void behaviour()
    {
        int current_tick = 0;
        end.write(false);
        ready.write(true);
        while (true)
        {

            wait();
            end.write(false);
            current_tick++;

            // std::cout << current_tick << std::endl;
            // std::cout << "end:" << end.read() << "ready: " << ready.read() << std::endl;

            if (w.read() && addr.read() == TERM_ADDR)
            {                                       // checks if write to mmio adress
                uint8_t byte = wdata.read() & 0xFF; // read lower byte of wdata (little endian)

                if (byte == 0)
                { // null terminal -> flushen & set end signal

                    std::cout << std::flush;

                    buffer_output.push_back('\0');

                    end.write(true); // null terminal -> wait for next cycle
                    // std::cout << "set end to true" << std::endl;
                    ready.write(true);
                }
                else
                {
                    ready.write(false);

                    for (int i = 0; i < latency - 1; i++)
                    {
                        wait();

                        //std::cout << current_tick << std::endl;
                        //std::cout << "end:" << end.read() << "ready: " << ready.read() << std::endl;
                    }

                    if (terminalToStdout == 1) // true
                    {
                        std::cout << (char)byte; // write to stdout
                    }
                    else
                    {
                        //std::cout << "\t\t wrote to file" << std::endl;
                        buffer_output.push_back((char)byte); // write to output file
                    }

                    ready.write(true);
                }
            }
        }
    }

    // return copy of vector
    std::vector<char> get_output()
    {
        return buffer_output;
    }

    void output(char value)
    {
        if (value == 0)
        {
            std::cout << std::flush;
            if (terminalToStdout)
            {
                std::cout << std::flush;
            }
            return;
        }
        if (terminalToStdout)
        {
            buffer_output.push_back(value);
        }
        else
        {
            std::cout << value;
        }
    }
};
#endif
