#pragma once

#include "testbench.h"
#include <filesystem>
#include "Vdut___024root.h"

class CpuTestbench : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->trigger = 0;
    }

    virtual std::string programSource() const
    {
        return "asm/program.S";
    }

    void prepareFiles() override
    {
        namespace fs = std::filesystem;

        ASSERT_EQ(compile(programSource()), 0)
            << "Failed to compile " << programSource();

        ASSERT_TRUE(fs::is_regular_file("program.hex"))
            << "Missing program.hex";

        fs::create_directories("../rtl");
        fs::copy_file(
            "program.hex",
            "../rtl/program.hex",
            fs::copy_options::overwrite_existing
        );
    }

public:
    bool retireValid() const
    {
        return top->rootp->top__DOT__retire_valid;
    }

    uint32_t retirePC() const
    {
        return top->rootp->top__DOT__retire_pc;
    }

    uint32_t retireInstr() const
    {
        return top->rootp->top__DOT__retire_instr;
    }

    bool retireWrite() const
    {
        return top->rootp->top__DOT__retire_write;
    }

    uint32_t retireRD() const
    {
        return top->rootp->top__DOT__retire_rd;
    }

    uint32_t retireValue() const
    {
        return top->rootp->top__DOT__retire_value;
    }

    bool fault() const
    {
        return top->rootp->top__DOT__fault;
    }

    uint32_t faultCode() const
    {
        return top->rootp->top__DOT__fault_code;
    }

    uint32_t faultPC() const
    {
        return top->rootp->top__DOT__fault_pc;
    }
};
