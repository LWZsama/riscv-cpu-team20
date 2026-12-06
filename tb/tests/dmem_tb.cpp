#include "base_testbench.h"
#include <fstream>
#include <cstdint>

#ifndef TB_WAIT
#define TB_WAIT 0
#endif

class DmemTestbench : public BaseTestbench
{
protected:
    void SetUp() override
    {
        std::ofstream image("data.hex");
        image << "\n44 33 22 11";
        image.close();
        BaseTestbench::SetUp();
        top->rst = 1;
        clockCycle();
        top->rst = 0;
    }
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 0;
        top->req_i = 0;
        top->we_i = 0;
        top->wstrb_i = 0;
        top->wdata_i = 0;
        top->addr_i = 0x10000u;
    }

    void clockCycle()
    {
        top->clk = 0;
        top->eval();
        top->clk = 1;
        top->eval();
        top->clk = 0;
        top->eval();
    }

    void waitForCompletion()
    {
        top->eval();
        for (std::uint64_t cycle = 0; cycle < TB_WAIT; ++cycle)
        {
            ASSERT_EQ(top->done_o, 0u);
            EXPECT_EQ(top->err_o, 0u);
            EXPECT_EQ(top->rdata_o, 0u);
            clockCycle();
        }
        ASSERT_EQ(top->done_o, 1u);
    }
};

TEST_F(DmemTestbench, ReadsFirstImageWord)
{
    top->req_i = 1;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x11223344u);
}

TEST_F(DmemTestbench, WritesOneByteLane)
{
    top->clk = 0;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x2;
    top->wdata_i = 0x0000CD00;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1);
    EXPECT_EQ(top->err_o, 0);

    top->rst = 0;
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x1122CD44u);
    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->done_o, 0u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0u);
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->rst = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x1122CD44u);
}

TEST_F(DmemTestbench, LastValidRam)
{
    top->addr_i = 0x1FFFCu;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0xFu;
    top->wdata_i = 0x89ABCDEFu;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    top->rst = 0;
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x89ABCDEFu);
    clockCycle();
    top->addr_i = 0x20000u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 1u);
    EXPECT_EQ(top->rdata_o, 0u);
    clockCycle();
    top->addr_i = 0x10001u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 1u);
    EXPECT_EQ(top->rdata_o, 0u);
}

TEST_F(DmemTestbench, RejectsZeroMaskWrite)
{
    top->addr_i = 0x10000u;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x0;
    top->wdata_i = 0xFFFFFFFFu;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 1u);
    EXPECT_EQ(top->rdata_o, 0u);
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0);
    EXPECT_EQ(top->rdata_o, 0x11223344u);
}

TEST_F(DmemTestbench, SingleByteMaskCoverage)
{
    top->clk = 0;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x1;
    top->wdata_i = 0x000000AA;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1);
    EXPECT_EQ(top->err_o, 0);
    top->clk = 1;
    top->eval(); // commit the write on the rising edge.
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion()); // read the same address.
    EXPECT_EQ(top->rdata_o, 0x112233AAu);

    clockCycle();
    top->clk = 0;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x4;
    top->wdata_i = 0x00BB0000;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1);
    EXPECT_EQ(top->err_o, 0);
    top->clk = 1;
    top->eval(); // commit the write on the rising edge.
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion()); // read the same address.
    EXPECT_EQ(top->rdata_o, 0x11BB33AAu);

    clockCycle();
    top->clk = 0;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x8;
    top->wdata_i = 0xCC000000;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1);
    EXPECT_EQ(top->err_o, 0);
    top->clk = 1;
    top->eval(); // commit the write on the rising edge.
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion()); // read the same address.
    EXPECT_EQ(top->rdata_o, 0xCCBB33AAu);
}

TEST_F(DmemTestbench, WritesLowRamAddresses)
{
    top->addr_i = 0x00000u;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0xFu;
    top->wdata_i = 0x12345678u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x12345678u);
    clockCycle();
    top->addr_i = 0x00100u;
    top->we_i = 1;
    top->wstrb_i = 0xFu;
    top->wdata_i = 0xA5B6C7D8u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0xA5B6C7D8u);
    clockCycle();
    top->addr_i = 0x00000u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    EXPECT_EQ(top->rdata_o, 0x12345678u);
}

TEST_F(DmemTestbench, WritesMixedMasks)
{
    top->addr_i = 0x10000u;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x2u;
    top->wdata_i = 0x0000CD00u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);

    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->rdata_o, 0x1122CD44u);

    clockCycle();
    top->we_i = 1;
    top->wstrb_i = 0xCu;
    top->wdata_i = 0xA5B60000u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);

    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->rdata_o, 0xA5B6CD44u);

    clockCycle();
    top->we_i = 1;
    top->wstrb_i = 0xFu;
    top->wdata_i = 0x11223344u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);

    top->clk = 1;
    top->eval();
    top->clk = 0;
    top->we_i = 0;
    top->wstrb_i = 0;
    top->wdata_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->rdata_o, 0x11223344u);
}

TEST_F(DmemTestbench, CompletesRepeatedRequests)
{
    top->addr_i = 0x10000u;
    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0x2u;
    top->wdata_i = 0x0000CD00u;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);

    top->clk = 1;
    top->eval();
    top->clk = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->done_o, 1u);
    EXPECT_EQ(top->err_o, 0u);
    top->clk = 1;
    top->eval();
}

TEST_F(DmemTestbench, ResetCancelsPendingWrite)
{
    if (TB_WAIT == 0)
        GTEST_SKIP() << "Zero-wait RAM has no pending cycle";

    top->req_i = 1;
    top->we_i = 1;
    top->wstrb_i = 0xFu;
    top->wdata_i = 0xFFFFFFFFu;
    top->eval();
    ASSERT_EQ(top->done_o, 0u);
    clockCycle();

    top->rst = 1;
    top->eval();
    EXPECT_EQ(top->done_o, 0u);
    clockCycle();

    top->rst = 0;
    top->we_i = 0;
    ASSERT_NO_FATAL_FAILURE(waitForCompletion());
    EXPECT_EQ(top->rdata_o, 0x11223344u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
