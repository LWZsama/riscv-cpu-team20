#include "base_testbench.h"
#include <fstream>

class ImemTestbench : public BaseTestbench
{
protected:
    void SetUp() override
    {
        std::ofstream image("program.hex");
        image << "13 03 F0 0F\n13 05 00 00\n";
        for (int i = 0; i < 4084; i++)
        {
            image << "00 ";
        }
        image << "\n78 56 34 12";
        image.close();
        BaseTestbench::SetUp();
    }
    void initializeInputs() override
    {
        top->addr_i = 0xBFC00000u;
    }
};

TEST_F(ImemTestbench, ChecksValidAndInvalidAddresses)
{
    // Valid reads: first two instructions and the last word in ROM.
    top->addr_i = 0xBFC00000u;
    top->eval();
    EXPECT_EQ(top->instr_o, 0x0FF00313u);
    EXPECT_EQ(top->err_o, 0u);
    top->addr_i = 0xBFC00004u;
    top->eval();
    EXPECT_EQ(top->instr_o, 0x00000513u);
    EXPECT_EQ(top->err_o, 0u);
    top->addr_i = 0xBFC00FFC;
    top->eval();
    EXPECT_EQ(top->instr_o, 0x12345678u);
    EXPECT_EQ(top->err_o, 0u);

    // Misaligned read: the address is inside ROM but not 4-byte aligned.
    top->addr_i = 0xBFC00001u;
    top->eval();
    EXPECT_EQ(top->instr_o, 0u);
    EXPECT_EQ(top->err_o, 1u);

    // Out-of-range reads: one word below ROM and one word above it.
    top->addr_i = 0xBFBFFFFCu;
    top->eval();
    EXPECT_EQ(top->instr_o, 0u);
    EXPECT_EQ(top->err_o, 1u);
    top->addr_i = 0xBFC01000u;
    top->eval();
    EXPECT_EQ(top->instr_o, 0u);
    EXPECT_EQ(top->err_o, 1u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
