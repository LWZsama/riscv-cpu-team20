#pragma once

#include "base_testbench.h"
#include <cstdlib>
#include <filesystem>
#include <string>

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

                if (tfp){
                    tfp->dump(2 * ticks + clk);
                }
                
                clock = !clock;
            }
            ticks++;

            if (context->gotFinish())
            {
                FAIL() << "Simulation ended before the test completed";
            }
        }
    }

    int compile(const std::string &program)
    {
        namespace fs = std::filesystem;

        const fs::path tb_dir =
            fs::path(__FILE__).parent_path().parent_path();

        const fs::path script = tb_dir / "compile.sh";
        const fs::path source = tb_dir / program;

        const std::string command =
            "\"" + script.string() + "\" \"" +
            source.string() + "\" program.hex";

        return std::system(command.c_str());
    }
};