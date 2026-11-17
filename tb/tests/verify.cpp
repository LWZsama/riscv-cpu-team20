#include "testbench.h"
#include <cstdlib>

#define CYCLES 10000

unsigned int ticks = 0;

class CpuTestbench : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
    }
};

TEST_F(CpuTestbench, BaseProgramTest)
{
    // terminates immediately if compilation fails
    ASSERT_EQ(system("./compile.sh asm/program.S"), 0);

    runSimulation(1);
    ASSERT_EQ(top->a0, 0);
    top->rst = 0;

    bool reseted = false;
    uint32_t previous = 0;
    bool success = false;

    for (int i = 0; i < CYCLES; i++)
    {
        runSimulation(1);
        uint32_t current = top->a0;

        if (current == previous){
            continue;
        }

        uint32_t expected = (previous == 254) ? 0 : previous + 1;

        ASSERT_EQ(current, expected) << "Unexpected counter value at cycle " << i;

        if (previous == 254){
            reseted = true;
        }

        if (reseted && previous == 0 && current == 1){
            success = true;
            break;
        }
        previous = current;
    }
    
    if (!success)
    {
        FAIL() << "Counter failed 0 -> 254 -> 0 ->1";
    }
}

// Note this is how we are going to test your CPU. Do not worry about this for
// now, as it requires a lot more instructions to function
// TEST_F(CpuTestbench, Return5Test)
// {
//     system("./compile.sh c/return_5.c");
//     runSimulation(100);
//     EXPECT_EQ(top->a0, 5);
// }

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}
