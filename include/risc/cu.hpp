#ifndef CU_HPP
#define CU_HPP

#include <systemc>
#include <systemc.h>
using namespace sc_core;

SC_MODULE(CU)
{
  sc_in<bool> clk;
  sc_in<uint32_t> pcin;
  sc_in<uint32_t> datain;
  sc_in<bool> memready;
  sc_in<uint32_t> ro;
  sc_in<bool> overflow;
  sc_in<bool> termready; // new input for ready sig from terminal

  sc_out<bool> pcenable;
  sc_out<sc_bv<2>> pcj;
  sc_out<sc_bv<12>> pcoffset;
  sc_out<uint32_t> addr;
  sc_out<bool> rmem;
  sc_out<bool> wmem;
  sc_out<sc_bv<3>> op;
  sc_out<sc_bv<5>> a1;
  sc_out<sc_bv<5>> a2;
  sc_out<sc_bv<5>> a3;
  sc_out<bool> we;
  sc_out<uint8_t> rsource;
  sc_out<uint8_t> msource;
  // sc_out<uint8_t> select;    // decides if choose terminal or main memory
  sc_out<uint8_t> selectReg; // used for both muxReg2 and muxReg1, in case of jal is one otherwise 0

  uint8_t lead;
  uint8_t rs1;
  uint8_t rs2;
  uint8_t rd;
  uint8_t funct;
  uint8_t opcode;
  // for jal
  uint16_t offset;

  bool lastOverflow;

  // number of cycles blocked by memory or terminal
  uint32_t io_blocking = 0;

  SC_CTOR(CU)
  {
    SC_THREAD(behaviour);
    sensitive << clk.pos();
  }

  void behaviour()
  {
    while (true)
    {
      wait();
      wait(SC_ZERO_TIME);
      we.write(false);
      pcenable.write(false);
      pcj.write(false);
      selectReg.write(0);
      rmem.write(0);

      instructionFetch();
      instructionDecode();
      execution();
      memoryAccess();
      writeBack();
    }
  }

  void instructionFetch()
  {
    uint32_t address = pcin.read();
    addr.write(address);
    rmem.write(1);
    msource.write(1);

    // set rmem back to false after one cycle
    wait();
    wait(SC_ZERO_TIME);
    rmem.write(0);
    io_blocking++;
    do
    {
      wait();
      wait(SC_ZERO_TIME);
      io_blocking++;
    } while (!memready.read());
  }

  void instructionDecode()
  {
    wait(SC_ZERO_TIME);
    uint32_t instruction = datain.read();

    opcode = instruction & 0b1111111;
    rd = (instruction >> 7) & 0b11111;
    funct = (instruction >> 12) & 0b111;
    rs1 = (instruction >> 15) & 0b11111;
    rs2 = (instruction >> 20) & 0b11111;
    lead = (instruction >> 25) & 0b1111111;
    offset = (instruction >> 20) & 0xFFF;

    // ebreak recognition check
    if (instruction == 0x73)
    {
      SC_REPORT_INFO("CPU", "EBREAK: End of program.");
      sc_stop();
    } else if (opcode != 0b0100011 && opcode != 0b0110011 && opcode != 0b1100011 && opcode != 0b1101111) {
      SC_REPORT_INFO("ERROR", "Illegal Instruction!");
      sc_stop();
    }

    a1.write(rs1);
    a2.write(rs2);
    if (opcode == 0b1100011 && funct == 0)
    {
      a1.write(rd);
    }

    wait();
  }

  void execution()
  {
    if (opcode == 0b110011)
    {
      op.write(funct);
    }
    else if (opcode == 0b1100011)
    {
      op.write(5);
    }
    else if (opcode == 0b1101111)
    {
      // jal needs to calculate pc + 4
      selectReg.write(1);
      op.write(4);
    }

    wait();
  }

  void memoryAccess()
  {
    if (opcode == 0b100011)
    {
      msource.write(0);
      rmem.write(funct == 0);
      wmem.write(funct == 1);

      // set rmem and wmem after one cycle to 0
      wait();
      wait(SC_ZERO_TIME);
      io_blocking++;
      rmem.write(0);
      wmem.write(0);
      do
      {
        wait();
        wait(SC_ZERO_TIME);
        io_blocking++;
      } while (!memready.read() || !termready.read());
    }
  }

  void writeBack()
  {
    if (opcode == 0b1101111)
    {
      we.write(true);
      a3.write(rd);
      // source is ALU pc + 4
      rsource.write(0);
      // relative jump
      pcj.write(2);
      pcoffset.write(offset);
    }
    else if (opcode == 0b110011)
    {
      we.write(true);
      a3.write(rd);
      rsource.write(0);
      lastOverflow = overflow.read();
    }
    else if (opcode == 0b1100011)
    {
      uint32_t result = ro.read();
      if (funct == 0)
      {
        pcoffset.write(0);
        pcj.write(1);
      }
      else if ((funct == 1 && result == 0) ||
               (funct == 2 && result != 0) ||
               (funct == 3 && result > 0x80000000) ||
               (funct == 4 && result < 0x80000000))
      {
        pcoffset.write(rd | (lead << 5));
        pcj.write(2);
      }
      else
      {
        pcoffset.write(0);
        pcj.write(0);
      }
    }
    else if (opcode == 0b100011 && funct == 0)
    {
      we.write(true);
      a3.write(rd);
      rsource.write(1);
    }
    pcenable.write(true);
    // wait happens in while loop.
  }
};

#endif // CU_HPP