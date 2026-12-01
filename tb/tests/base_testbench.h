#pragma once

#include <memory>

#include "Vdut.h"
#include "verilated.h"
#include "verilated_vcd_c.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <string>

#define MAX_SIM_CYCLES 10000

extern unsigned int ticks;

class BaseTestbench : public ::testing::Test
{
public:
    void SetUp() override
    {
        ASSERT_NO_FATAL_FAILURE(prepareFiles());

        const char* trace_env = std::getenv("TRACE");

        const bool trace_enabled =
            trace_env != nullptr && std::string(trace_env) == "1";

        context = std::make_unique<VerilatedContext>();

        if (trace_enabled){
            context->traceEverOn(true);
        }

        top = std::make_unique<Vdut>(context.get());

        if (trace_enabled){
            tfp = std::make_unique<VerilatedVcdC>();
            top->trace(tfp.get(), 99);

            const auto* test_info =
                testing::UnitTest::GetInstance()->current_test_info();

            std::string filename =
                std::string(test_info->test_suite_name()) +
                "." + test_info->name() + ".vcd";

            tfp->open(filename.c_str());
        }

        initializeInputs();
    }

    void TearDown() override
    {   
        if (!top){
            return;
        }

        top->final();

        if (tfp){
            tfp->close();
        }
        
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