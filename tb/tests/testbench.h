#pragma once

#include "base_testbench.h"

class Testbench : public BaseTestbench
{
public:
    // Runs the simulation for a clock cycle, evaluates the DUT, dumps waveform.
    void runSimulation(CData& clock, int cycles = 1)
    {
        for (int i = 0; i < cycles; i++)
        {
            for (int clk = 0; clk < 2; clk++)
            {
                top->eval();
                tfp->dump(2 * ticks + clk);
                clock = !clock;
            }
            ticks++;

            if (context->gotFinish())
            {
                FAIL() << "Simulation ended before the test completed";
            }
        }
    }

    void compile(const std::string &program)
    {
        // Compile
        system(("./compile.sh " + program).c_str());
    }
};