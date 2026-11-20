/*
 *  Verifies the results of the mux, exits with a 0 on success.
 */

#include "base_testbench.h"

unsigned int ticks = 0;

class MuxTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->sel_i = 0;
        top->in0_i = 0;
        top->in1_i = 0;
        // output: out
    }
};

TEST_F(MuxTestbench, Mux0WorksTest)
{
    top->sel_i = 0;
    top->in0_i = 1;
    top->in1_i = 0;

    top->eval();

    EXPECT_EQ(top->out_o, 1);
}

TEST_F(MuxTestbench, Mux1WorksTest)
{
    top->sel_i = 1;
    top->in0_i = 0;
    top->in1_i = 1;

    top->eval();

    EXPECT_EQ(top->out_o, 1);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
