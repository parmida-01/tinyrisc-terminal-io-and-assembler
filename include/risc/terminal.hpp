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
    enum State
    {
        IDLE,
        BUSY
    };
    State state;
    int32_t latency_timer;                 // counter for running time
    uint32_t latency_cycles;               // configuration parameter,set from outside
    const uint32_t TERM_ADDR = 0xFFFFFFFF; // memory mapped io adress
    uint32_t output_counter = 0;           // counter for characters
    bool terminalToStdout;                 // configuration parameter, if it should be written to file
    std::string buffer_output;             // stores output for output file

    SC_HAS_PROCESS(TERMINAL);

    SC_CTOR(TERMINAL) : latency_cycles(1), terminalToStdout(true), state(IDLE), latency_timer(0),
                        output_counter(0)
    { // constructor sc_ctor -> no extra paramters, need configure function
        SC_THREAD(behaviour);
        sensitive << clk.pos();
        dont_initialize();

        // initializing output ports
        ready.write(true);
        end.write(false);
    }

    void configure(char use_stdout, uint32_t latency)
    { // set function
        terminalToStdout = use_stdout;
        latency_cycles = latency;
    }

    const std::string &get_output() const // returns reference of output buffer
    {
        return buffer_output;
    }

    uint32_t get_output_counter() const
    {
        return output_counter;
    }

    void behaviour()
    {
        while (true)
        {
            wait();

            end.write(false);

            if (w.read() && addr.read() == TERM_ADDR)
            {                                       // checks if write to mmio adress
                uint8_t byte = wdata.read() & 0xFF; // read lower byte of wdata (little endian)
                output_counter++;
                if (byte == 0)
                { // null terminal -> flushen & set end signal
                    std::cout << std::flush;

                    end.write(true); // null terminal -> wait for next cycle
                    ready.write(true);

                    state = IDLE;
                }
                else
                {
                    if (terminalToStdout == 1) // true
                    {
                        std::cout << (char)byte; // write to stdout
                    }
                    else
                    {
                        buffer_output += (char)byte; // write to output file
                    }

                    state = BUSY;
                    latency_timer = latency_cycles;
                    ready.write(false);
                }
            }

            if (state == BUSY && --latency_timer <= 0)
            { // end of latency
                state = IDLE;
                ready.write(true);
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
