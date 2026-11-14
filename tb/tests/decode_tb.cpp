/*
 *  Verifies the results of the decode module, exits with a 0 on success.
 */

#include "base_testbench.h"

unsigned int ticks = 0;

class DecodeTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->instr = 0;
        top->eq = 0;
    }
};

TEST_F(DecodeTestbench, PositiveADDITest)
{
    // positive ADDI
    top->instr = 0x00158593;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 1);
    EXPECT_EQ(top->alu_src, 1);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0x00000001);
    EXPECT_EQ(top->pc_src, 0); 
}

TEST_F(DecodeTestbench, NegativeADDITest)
{
    // negative ADDI
    top->instr = 0xFFF00513;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 1);
    EXPECT_EQ(top->alu_src, 1);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0xFFFFFFFF);
    EXPECT_EQ(top->pc_src, 0); 
}

TEST_F(DecodeTestbench, InvalidInstrTest)
{
    // valid ADDI instruction
    top->instr = 0x00158593;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 1);
    EXPECT_EQ(top->alu_src, 1);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0x00000001);
    EXPECT_EQ(top->pc_src, 0); 

    // invalid instruction
    top->instr = 0x00000000;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 0);
    EXPECT_EQ(top->alu_src, 0);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0x00000000);
    EXPECT_EQ(top->pc_src, 0); 
}

TEST_F(DecodeTestbench, UnsupportedITypeInstrTest)
{
    // supported ADDI instruction
    top->instr = 0x00158593;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 1);
    EXPECT_EQ(top->alu_src, 1);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0x00000001);
    EXPECT_EQ(top->pc_src, 0); 

    // unsupported SLLI instruction
    // should be replaced by another unsupported intruction
    // if SLLI is supported in the future
    top->instr = 0x00101513;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 0);
    EXPECT_EQ(top->alu_src, 0);
    EXPECT_EQ(top->alu_ctrl, 0);
    EXPECT_EQ(top->imm_op, 0x00000000);
    EXPECT_EQ(top->pc_src, 0); 
}

TEST_F(DecodeTestbench, BneTest)
{
    // branch taken
    top->instr = 0xFE659CE3;
    top->eq = 0;

    top->eval();

    EXPECT_EQ(top->reg_write, 0);
    EXPECT_EQ(top->alu_src, 0);
    EXPECT_EQ(top->alu_ctrl, 1);
    EXPECT_EQ(top->imm_op, 0xFFFFFFF8);
    EXPECT_EQ(top->pc_src, 1); 

    // branch not taken
    top->instr = 0xFE659CE3;
    top->eq = 1;

    top->eval();

    EXPECT_EQ(top->reg_write, 0);
    EXPECT_EQ(top->alu_src, 0);
    EXPECT_EQ(top->alu_ctrl, 1);
    EXPECT_EQ(top->imm_op, 0xFFFFFFF8);
    EXPECT_EQ(top->pc_src, 0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
