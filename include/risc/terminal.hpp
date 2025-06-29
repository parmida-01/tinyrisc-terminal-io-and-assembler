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
    int32_t latency_timer;                 // Laufzeitzähler
    uint32_t latency_cycles;               // konfigurationsparameter, wird von außen gesetzt
    const uint32_t TERM_ADDR = 0xFFFFFFFF; // memory mapped io adresse
    uint32_t output_counter = 0;           // Anzahl der zeichen
    bool terminalToStdout;                 // Konfigurationsparameter, ob in Datei geschrieben werden soll
    std::string buffer_output;             // speichert output für output file

    SC_HAS_PROCESS(TERMINAL);

    TERMINAL(sc_module_name name, int latency = 1, bool initial_terminalToStdout = true)
        : sc_module(name), latency_cycles(latency),
          terminalToStdout(initial_terminalToStdout), state(IDLE), latency_timer(0),
          output_counter(0)
    {
        SC_THREAD(behaviour);
        sensitive << clk.pos();
        dont_initialize();

        // output ports initialisieren
        ready.write(true);
        end.write(false);
    }

    void configure(char use_stdout, uint32_t latency)
    { // set methode
        terminalToStdout = use_stdout;
        latency_cycles = latency;
    }

    const std::string &get_output() const // gibt Referenz des output buffers zurück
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
            {                                       // prüft ob Schreibzugriff auf mmio adresse
                uint8_t byte = wdata.read() & 0xFF; // unteren byte aus wdata lesen (little endian)
                output_counter++;
                if (byte == 0)
                { // null terminal -> flushen und end signal setzen
                    std::cout << std::flush;

                    end.write(true); // bis nächsten Clockzyklus auf 1 weil Zeichenende
                    ready.write(true);

                    state = IDLE;
                }
                else
                {
                    if (terminalToStdout == 1) // true
                    {
                        std::cout << (char)byte; // auf stdout schreiben
                    }
                    else
                    {
                        buffer_output += (char)byte; // byte in output schreiben
                    }

                    state = BUSY;
                    latency_timer = latency_cycles;
                    ready.write(false);
                }
            }

            if (state == BUSY && --latency_timer <= 0)
            { // latency zeit abgelaufen, wieder bereit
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
