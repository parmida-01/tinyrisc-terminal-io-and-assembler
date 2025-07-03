#ifndef TRACEFILE_HPP
#define TRACEFILE_HPP

#include <systemc>
using namespace sc_core;

SC_MODULE(SIEVE) {

  sc_in<bool> clk;
  sc_out<int> prime;
  sc_out<bool> done;

  bool numbers[100] = {0};
  int last_prime = 2;
  int current_number = 2;

  SC_CTOR(SIEVE) {
    SC_THREAD(update);
    sensitive << clk.pos();
  }

  void update() {
    done->write(false);
    prime->write(2);

    while (true) {
      wait();
      if (last_prime >= 100) {
        done->write(true);
        continue;
      }

      current_number += last_prime;
      if (current_number < 100) {
        numbers[current_number] = true;
      } else {
        do {
          last_prime++;
        } while (last_prime < 100 && numbers[last_prime]);
        if(last_prime < 100 && !numbers[last_prime]) {
          prime->write(last_prime);
          current_number = last_prime;
        }
      }
    } 
  }
};

SC_MODULE(ADDER) {

  sc_in<int> value;
  sc_out<int> sum;

  int current_sum = 0;

  SC_CTOR(ADDER) {
    SC_THREAD(update);
    sensitive << value;
  }

  void update() {
    while (true) {
      wait();
      current_sum += value->read();
      sum->write(current_sum);
    }
  }

};



#endif