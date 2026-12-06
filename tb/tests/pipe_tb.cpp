#include "cpu_testbench.h"
#include <cstdlib>
#include <array>

#define CYCLES 10000

unsigned int ticks = 0;

class PipeWaitTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/pipe_wait.S";
    }

    std::string dataSource() const override
    {
        return "asm/rv32i_mem.mem";
    }
};

TEST_F(PipeWaitTestbench, FlushesWrongPath)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto wrongStorePC = symbolPC("wrong_path_store");
    const auto wrongAddiPC = symbolPC("wrong_path_addi");
    const auto donePC = symbolPC("done");

    unsigned writes = 0;
    bool reachedDone = false;

    const uint64_t max_cycles = CYCLES * (1ull + TB_WAIT);

    for (uint64_t cycle = 0; cycle < max_cycles; cycle++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid()){
            writes++;
            ASSERT_EQ(writes, 1u);

            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), 0x1u);
            EXPECT_EQ(busWriteData(), 0x0000005Au);
        }

        if (retireValid()){
            const auto pc = retirePC();

            EXPECT_NE(pc, wrongStorePC);
            EXPECT_NE(pc, wrongAddiPC);

            if (pc == donePC){
                reachedDone = true;
                break;
            }
        }
    }

    EXPECT_TRUE(reachedDone) << "done did not retire";
    EXPECT_EQ(writes, 1u);
    EXPECT_EQ(top->a0, 90u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
