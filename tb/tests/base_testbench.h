#pragma once

#include <memory>

#include "Vdut.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "gtest/gtest.h"

#define MAX_SIM_CYCLES 10000

extern unsigned int ticks;

class BaseTestbench : public ::testing::Test
{
public:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(prepareFiles());

        context = std::make_unique<VerilatedContext>();
        context->traceEverOn(true);
        top = std::make_unique<Vdut>(context.get());
        tfp = std::make_unique<VerilatedVcdC>();
        top->trace(tfp.get(), 99);
        tfp->open("waveform.vcd");
        initializeInputs();
    }

    void TearDown() override
    {   
        if (!top){
            return;
        }

        top->final();
        tfp->close();
        tfp.reset();
        top.reset();
        context.reset();
        // Older Verilator releases retain the destroyed thread-local context.
        Verilated::threadContextp(nullptr);
    }

    virtual void initializeInputs() = 0;
    virtual void prepareFiles() {}

protected:
    std::unique_ptr<VerilatedContext> context;
    std::unique_ptr<Vdut> top;
    std::unique_ptr<VerilatedVcdC> tfp;
};