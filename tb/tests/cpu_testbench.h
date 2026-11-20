#pragma once

#include "testbench.h"
#include <filesystem>

class CpuTestbench : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->trigger = 0;
    }

    void prepareFiles() override
    {
        namespace fs = std::filesystem;

        ASSERT_EQ(compile("asm/program.S"), 0)
            << "Failed to compile program.S";

        ASSERT_TRUE(fs::is_regular_file("program.hex"))
            << "Missing program.hex";

        fs::create_directories("../rtl");
        fs::copy_file(
            "program.hex",
            "../rtl/program.hex",
            fs::copy_options::overwrite_existing
        );
    }
};
