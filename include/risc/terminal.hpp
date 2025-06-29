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
    int32_t latency_timer; // Laufzeitzähler
    uint8_t output_byte;
    uint32_t latency_cycles;             // konfigurationsparameter, wird von außen gesetzt
    const uint32_t address = 0xFFFFFFFF; // memory mapped io adresse
    uint32_t output_counter;             // Anzahl der zeichen
    char terminalToStdout;               // Konfigurationsparameter, ob in Datei geschrieben werden soll
    std::string buffer_output;           // speichert output für output file

    TERMINAL(sc_module_name name, int latency, char terminalToStdout) : sc_module(name), latency_cycles(latency), terminalToStdout(terminalToStdout)
    {
        SC_THREAD(behaviour);
        sensitive << clk.pos();
        dont_initialize();

        // initialisieren
        state = IDLE;
        latency_timer = 0;
        ready.write(true);
        end.write(false);
    }

    void set_latency_cycles(uint32_t latency)
    {
        latency_cycles = latency;
    }

    const std::string &get_output() const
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

            if (w.read() && addr.read() == address)
            {                                       // prüft ob Schreibzugriff auf mmio adresse
                uint8_t byte = wdata.read() & 0xFF; // unteren byte aus wdata lesen (little endian)

                if (byte == 0)
                { // null terminal -> flushen und end signal setzen
                    std::cout << std::flush;
                    if (terminalToStdout)
                    {
                        std::cout << std::flush;
                    }

                    end.write(true); // bis nächsten Clockzyklus auf 1 weil Zeichenende
                    ready.write(true);

                    state = IDLE;
                }
                else
                {
                    if (terminalToStdout == 1)
                    {
                        std::cout << (char)byte; // auf stdout schreiben
                    }
                    else
                    {
                        output_buffer += (char)byte; // byte in output schreiben
                    }

                    state = BUSY;
                    latency_timer = latency_cycles;
                    ready.write(false);
                    end.write(false);
                }
            }

            if (state == BUSY)
            {
                if (latency_timer > 0)
                {
                    latency_timer--;
                }
                else
                { // latency zeit abgelaufen, wieder bereit
                    state = IDLE;
                    ready.write(true);
                }
            }
            else
            {
                end.write(false); // end nur für einen zyklus aktiv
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
            output_buffer += value;
        }
        else
        {
            std::cout << value;
        }
    }
}

// output file entfernt