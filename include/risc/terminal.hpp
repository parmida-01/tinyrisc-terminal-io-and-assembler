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
    char *buffer_output;                   // stores output for output file
    size_t output_ptr;

    SC_CTOR(TERMINAL); // constructor sc_ctor -> no extra paramters, need configure function

    TERMINAL(sc_module_name name, char terminalToStdout, uint32_t latency) : sc_module(name), terminalToStdout(terminalToStdout), latency(latency), output_ptr(0)
    {
        std::cout << 123 << std::endl;
        SC_THREAD(behaviour);
        sensitive << clk.pos();
        dont_initialize();
    }

    void behaviour()
    {
        while (true)
        {
            wait();

            end.write(false);
            ready.write(true);

            if (w.read() && addr.read() == TERM_ADDR)
            {                                       // checks if write to mmio adress
                uint8_t byte = wdata.read() & 0xFF; // read lower byte of wdata (little endian)

                            if (byte == 0)
                { // null terminal -> flushen & set end signal
                    std::cout << std::flush;

                    end.write(true); // null terminal -> wait for next cycle
                    ready.write(true);
                }
                else
                {
                    if (terminalToStdout == 1) // true
                    {
                        std::cout << (char)byte; // write to stdout
                    }
                    else
                    {
                        buffer_output[output_ptr] = (char)byte; // write to output file
                        output_ptr++;
                    }

                    ready.write(false);

                    for (int i = 0; i < latency; i++)
                    {
                        wait();
                    }
                    ready.write(true);
                }
            }
        }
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
            buffer_output += value;
        }
        else
        {
            std::cout << value;
        }
    }
};
#endif
