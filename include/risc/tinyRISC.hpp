#ifndef TINYRISC_HPP
#define TINYRISC_HPP

#include <systemc>
#include <systemc.h>
#include <map>
using namespace sc_core;

#include "cu.hpp"
#include "main_memory.hpp"
#include "register_file.hpp"
#include "alu.hpp"
#include "multiplexer.hpp"
#include "pc.hpp"
#include "terminal.hpp"

SC_MODULE(TINY_RISC)
{
  sc_in<bool> reset;
  sc_clock clk;

  std::map<uint32_t, uint32_t> initialMemory;

  // variables needed in Result struct
  uint32_t cycle_counter;
  uint32_t end_counter;

  PC pc;
  REGISTER_FILE rf;
  ALU alu;
  MAIN_MEMORY mm;
  CU cu;
  TERMINAL terminal; // adds instance of terminal module

  MULTIPLEXER_I32 muxReg1;
  MULTIPLEXER_I32 muxReg2;
  MULTIPLEXER_I32 muxRegW;
  MULTIPLEXER_I32 muxMemAddr;
  MULTIPLEXER_I32 muxMemR;
  MULTIPLEXER_I32 muxAluRo;
  MULTIPLEXER_BOOLEAN muxReady; // new multiplexer for ready signal terminal and mm
  MULTIPLEXER_I8 muxCuSelectReg; // multiplexer for select signals in muxReg1 and muxReg2
  MULTIPLEXER_BOOLEAN muxWMT; 
  MULTIPLEXER_I32 muxCuAddr;
  MULTIPLEXER_I32 muxWdata;


  sc_signal<uint32_t> rf_r1_muxReg1;
  sc_signal<uint32_t> muxReg1_r1_alu;
  sc_signal<uint32_t> muxReg1_next_pc;
  sc_signal<uint32_t> rf_r2_muxReg2;
  sc_signal<uint32_t> muxReg2_r2_alu;
  sc_signal<uint32_t> muxReg2_wdata_muxWdata;
  sc_signal<uint32_t> muxRegW_wdata_rf;
  sc_signal<uint32_t> alu_ro_muxAluRo;
  sc_signal<uint32_t> muxAluRo_r0_muxRegW;
  sc_signal<uint32_t> muxAluRo_r0_cu;

  sc_signal<bool> alu_overflow_cu;
  sc_signal<sc_bv<3>> cu_op_alu;

  sc_signal<uint32_t> pc_pc_cu;
  sc_signal<bool> pc_enable_cu;
  sc_signal<sc_bv<2>> pc_j_cu;
  sc_signal<sc_bv<12>> cu_offset_pc;

  sc_signal<uint32_t> mm_rdata_muxMemR;
  sc_signal<uint32_t> muxMemR_rdata_cu;
  sc_signal<uint32_t> muxMemR_muxRegW;

  sc_signal<bool> mm_ready_cu;
  sc_signal<bool> cu_r_mm;
  sc_signal<bool> cu_w_mm;

  sc_signal<uint32_t> muxReg1_muxMemAddr;
  sc_signal<uint32_t> cu_addr_muxMemAddr;
  sc_signal<uint32_t> muxMemAddr_addr_mm;

  sc_signal<sc_bv<5>> cu_a1_rf;
  sc_signal<sc_bv<5>> cu_a2_rf;
  sc_signal<sc_bv<5>> cu_a3_rf;
  sc_signal<bool> cu_we_rf;

  sc_signal<uint8_t> muxReg1_select;
  sc_signal<uint8_t> muxReg2_select;
  sc_signal<uint8_t> muxMemR_select;
  sc_signal<uint8_t> muxAluRo_select;
  sc_signal<uint8_t> cu_select_muxRegW;
  sc_signal<uint8_t> cu_select_muxMemAddr;

  // signals for terminal:
  sc_signal<bool> terminal_ready;
  sc_signal<bool> terminal_end;
  sc_signal<bool> muxReady_to_cu;

  sc_signal<uint8_t> cu_select_muxReady; // sets if terminal or main memory

  // signals for jal
  sc_signal<uint8_t> cu_select_muxReg; // 1 : jal, 0: all other instructions
  sc_signal<uint32_t> const_four;
  sc_signal<uint8_t> muxCuSelectReg_select;

  // signal for muxWMT
  sc_signal<uint8_t> muxWMT_select;
  sc_signal<bool> muxWMT_w_mm;
  sc_signal<bool> muxWMT_w_terminal;

  // signal for muxCuAddr
  sc_signal<uint8_t> muxCuAddr_select;
  sc_signal<uint32_t> muxCuAddr_addr_muxMemAddr;
  sc_signal<uint32_t> muxCuAddr_addr_terminal;

  // signal for muxWdata
  sc_signal<uint8_t> muxWdata_select;
  sc_signal<uint32_t> muxWdata_wdata_mm;
  sc_signal<uint32_t> muxWdata_wdata_terminal;

  SC_CTOR(TINY_RISC);
  // extended constructor with two parameters needed for terminal constructor
  TINY_RISC(sc_module_name name, std::map<uint32_t, uint32_t> initialMemory, uint32_t period, char terminalToStdout, uint32_t terminalLatency) : sc_module(name), clk("clk", period, SC_NS), initialMemory(initialMemory),
                                                                                                                                                 pc("pc"), rf("rf"), alu("alu"), mm("mm"), cu("cu"),
                                                                                                                                                 muxReg1("muxReg1", 2, 3), muxReg2("muxReg2", 2, 2), muxRegW("muxRegW", 2, 1),
                                                                                                                                                 muxMemAddr("muxMemAddr", 2, 1), muxMemR("muxMemR", 1, 2), muxAluRo("muxAluRo", 1, 2),
                                                                                                                                                 terminal("terminal", terminalToStdout, terminalLatency), muxReady("muxReady", 2, 1),
                                                                                                                                                 muxCuSelectReg("muxCuSelectReg", 1, 2), muxWMT("muxWMT", 1, 2), muxCuAddr("muxCuAddr", 1, 2),
                                                                                                                                                 muxWdata("muxWdata", 1, 2)
  {
    rf.clk(clk);
    mm.clk(clk);
    cu.clk(clk);
    pc.clk(clk);
    // Set the wires
    // 1.1
    rf.r1.bind(rf_r1_muxReg1);
    muxReg1.in[0](rf_r1_muxReg1);
    alu.r1.bind(muxReg1_r1_alu);
    muxReg1.out[0](muxReg1_r1_alu);
    pc.next.bind(muxReg1_next_pc);
    muxReg1.out[1](muxReg1_next_pc);
    rf.r2.bind(rf_r2_muxReg2);
    muxReg2.in[0](rf_r2_muxReg2);
    alu.r2.bind(muxReg2_r2_alu);
    muxReg2.out[0](muxReg2_r2_alu);

    muxWdata.in[0](muxReg2_wdata_muxWdata);
    muxReg2.out[1](muxReg2_wdata_muxWdata);
    muxWdata.out[0](muxWdata_wdata_mm);
    mm.wdata.bind(muxWdata_wdata_mm);

    rf.wdata.bind(muxRegW_wdata_rf);
    muxRegW.out[0](muxRegW_wdata_rf);
    alu.ro.bind(alu_ro_muxAluRo);
    muxAluRo.in[0](alu_ro_muxAluRo);
    muxRegW.in[0](muxAluRo_r0_muxRegW);
    muxAluRo.out[0](muxAluRo_r0_muxRegW);
    // 1.2
    alu.overflow.bind(alu_overflow_cu);
    cu.overflow.bind(alu_overflow_cu);
    alu.op.bind(cu_op_alu);
    cu.op.bind(cu_op_alu);
    muxAluRo.out[1](muxAluRo_r0_cu);
    cu.ro.bind(muxAluRo_r0_cu);
    // 1.3
    pc.pc.bind(pc_pc_cu);
    cu.pcin.bind(pc_pc_cu);
    pc.enable.bind(pc_enable_cu);
    cu.pcenable.bind(pc_enable_cu);
    pc.j.bind(pc_j_cu);
    cu.pcj.bind(pc_j_cu);
    pc.offset.bind(cu_offset_pc);
    cu.pcoffset.bind(cu_offset_pc);
    // 1.4
    mm.rdata.bind(mm_rdata_muxMemR);
    muxMemR.in[0](mm_rdata_muxMemR);
    cu.datain.bind(muxMemR_rdata_cu);
    muxMemR.out[0](muxMemR_rdata_cu);
    muxRegW.in[1](muxMemR_muxRegW);
    muxMemR.out[1](muxMemR_muxRegW);
    // 1.5
    mm.ready.bind(mm_ready_cu);
    // cu.memready.bind(mm_ready_cu); (old signals from mm to cu)
    mm.r.bind(cu_r_mm);
    cu.rmem.bind(cu_r_mm);
    
    cu.wmem.bind(cu_w_mm);
    muxWMT.in[0](cu_w_mm);
    muxWMT.out[0](muxWMT_w_mm);
    mm.w.bind(muxWMT_w_mm);
    // 1.6
    muxMemAddr.in[0](muxReg1_muxMemAddr);
    muxReg1.out[2](muxReg1_muxMemAddr);

    muxCuAddr.out[0](muxCuAddr_addr_muxMemAddr);
    muxMemAddr.in[1](muxCuAddr_addr_muxMemAddr);
    cu.addr.bind(cu_addr_muxMemAddr);
    muxCuAddr.in[0](cu_addr_muxMemAddr);
    
    mm.addr.bind(muxMemAddr_addr_mm);
    muxMemAddr.out[0](muxMemAddr_addr_mm);
    // 1.7
    rf.a1.bind(cu_a1_rf);
    rf.a2.bind(cu_a2_rf);
    rf.a3.bind(cu_a3_rf);
    rf.we.bind(cu_we_rf);
    cu.a1.bind(cu_a1_rf);
    cu.a2.bind(cu_a2_rf);
    cu.a3.bind(cu_a3_rf);
    cu.we.bind(cu_we_rf);
    // 1.8
    muxReg1.select.bind(muxReg1_select);
    muxReg2.select.bind(muxReg2_select);
    muxMemR.select.bind(muxMemR_select);
    muxAluRo.select.bind(muxAluRo_select);
    muxMemR_select.write(0);
    muxAluRo_select.write(0);
    cu.rsource.bind(cu_select_muxRegW);
    muxRegW.select.bind(cu_select_muxRegW);
    cu.msource.bind(cu_select_muxMemAddr);
    muxMemAddr.select.bind(cu_select_muxMemAddr);

    // terminal signals:
    terminal.clk(clk);
    muxCuAddr.out[1](muxCuAddr_addr_terminal);
    terminal.addr(muxCuAddr_addr_terminal);
    muxWdata.out[1](muxWdata_wdata_terminal);
    terminal.wdata(muxWdata_wdata_terminal);
    muxWMT.out[1](muxWMT_w_terminal);
    terminal.w(muxWMT_w_terminal);
    terminal.ready(terminal_ready);
    terminal.end(terminal_end);

    muxWMT_select.write(0);
    muxWMT.select(muxWMT_select);

    muxCuAddr_select.write(0);
    muxCuAddr.select(muxCuAddr_select);

    muxWdata_select.write(0);
    muxWdata.select(muxWdata_select);

    muxReady.in[0](mm_ready_cu);
    muxReady.in[1](terminal_ready);
    muxReady.out[0](muxReady_to_cu);
    cu.memready.bind(muxReady_to_cu);
    muxReady.select.bind(cu_select_muxReady);
    cu.select.bind(cu_select_muxReady);

    // mux for cu selecting reg
    muxCuSelectReg.in[0](cu_select_muxReg);
    muxCuSelectReg.out[0](muxReg2_select);
    muxCuSelectReg.out[1]( muxReg1_select);
    muxCuSelectReg_select.write(0);
    muxCuSelectReg.select(muxCuSelectReg_select);
    // jal extension
    // ALU needs to be able to calculate pc + 4
    //  + 4
    const_four.write(4);
    muxReg2.in[1](const_four);
    // pcin
    muxReg1.in[1](pc_pc_cu);
    cu.selectReg.bind(cu_select_muxReg);
    

    doReset();
    SC_THREAD(behaviour);
    sensitive << clk.posedge_event();

    cycle_counter = 0;
    end_counter = 0;
  }

  void behaviour()
  {
    while (true)
    {
      wait();
      cycle_counter++;

      if (terminal_end.read() == true)
      {
        end_counter++;
      }
      if (reset.read())
      {
        doReset();
      }
    }
  }

  void doReset()
  {
    pc.pcValue = 0x00001000;
    for (int i = 0; i < 32; i++)
    {
      rf.registers_data[i] = 0;
    }
    mm.memory.clear();
    for (auto it = initialMemory.begin(); it != initialMemory.end(); it++)
    {
      mm.set(it->first, it->second);
    }
  }

  std::vector<char> get_output()
  {
    return terminal.get_output(); // get_output from terminal.hpp
  }

  uint32_t get_cycle_counter()
  {
    return cycle_counter;
  }

  uint32_t get_end_counter()
  {
    return end_counter;
  }

  uint32_t getMemoryValue(uint32_t address)
  {
    return mm.get(address);
  }

  // get value from register
  uint32_t getRegisterValue(uint32_t reg) {
    return rf.registers_data[reg];
  }
};

#endif // TINYRISC_HPP