#include "base_testbench.h"

#include <cstdint>

unsigned int ticks = 0;

class DatapathTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 0;
        top->rs1_i = 0;
        top->rs2_i = 0;
        top->rd_i = 0;
        top->reg_write_i = 0;
        top->alu_src_i = 0;
        top->alu_ctrl_i = 0;
        top->imm_op_i = 0;
        top->eval();
    }

    void tick()
    {
        top->clk_i = 0;
        top->eval();
        top->clk_i = 1;
        top->eval();
        top->clk_i = 0;
        top->eval();
    }

    void reset()
    {
        top->rst_i = 1;
        tick();
        top->rst_i = 0;
        top->reg_write_i = 0;
        top->eval();
    }

    void write(unsigned address, std::uint32_t value)
    {
        top->rs1_i = 0;
        top->rd_i = address;
        top->alu_src_i = 1;
        top->imm_op_i = value;
        top->alu_ctrl_i = 0;
        top->reg_write_i = 1;
        tick();
        top->reg_write_i = 0;
        top->eval();
    }

    std::uint32_t read(unsigned address, bool second_port = false)
    {
        top->reg_write_i = 0;
        top->alu_src_i = 0;
        top->alu_ctrl_i = 0;
        top->rs1_i = second_port ? 0 : address;
        top->rs2_i = second_port ? address : 0;
        top->eval();
        return top->alu_out_o;
    }
};

TEST_F(DatapathTestbench, RegisterReadsAndWrites)
{
    reset();
    for (unsigned i = 0; i < 32; ++i)
    {
        EXPECT_EQ(read(i), 0u) << "First read port, x" << i;
        EXPECT_EQ(read(i, true), 0u) << "Second read port, x" << i;
    }
    EXPECT_EQ(top->a0_o, 0u);

    for (unsigned i = 1; i < 32; ++i)
        write(i, 0x12340000u + i);
    for (unsigned i = 1; i < 32; ++i)
    {
        EXPECT_EQ(read(i), 0x12340000u + i) << "First read port, x" << i;
        EXPECT_EQ(read(i, true), 0x12340000u + i) << "Second read port, x" << i;
    }
    EXPECT_EQ(top->a0_o, 0x1234000au) << "a0 must expose x10";

    top->rs1_i = 0;
    top->rd_i = 10;
    top->alu_src_i = 1;
    top->imm_op_i = 0xffffffffu;
    top->reg_write_i = 0;
    tick();
    EXPECT_EQ(top->a0_o, 0x1234000au) << "Disabled write changed a0";
    top->reg_write_i = 1;
    top->eval();
    EXPECT_EQ(top->a0_o, 0x1234000au) << "ADDI write must wait for a rising edge";
    EXPECT_EQ(top->alu_out_o, 0xffffffffu);
    tick();
    EXPECT_EQ(top->a0_o, 0xffffffffu) << "ADDI a0, x0, -1 write-back failed";
    top->reg_write_i = 0;

    write(0, 0xffffffffu);
    EXPECT_EQ(read(0), 0u) << "Writing x0 was not ignored";
    EXPECT_EQ(read(0, true), 0u) << "Writing x0 was not ignored";
}

TEST_F(DatapathTestbench, AluAndOperandSelection)
{
    reset();
    write(10, 0xffffffffu);
    struct AluCase
    {
        std::uint32_t a, b;
        unsigned control;
        std::uint32_t result;
        bool eq;
    };
    const AluCase cases[] = {
        {5, 7, 0, 12, false},
        {5, 0xffffffffu, 0, 4, false},
        {0xffffffffu, 1, 0, 0, false},
        {0x7fffffffu, 1, 0, 0x80000000u, false},
        {9, 4, 1, 0, false},
        {0, 1, 1, 0, false},
        {0x80000000u, 1, 1, 0, false},
        {7, 7, 1, 0, true},
        {7, 7, 0, 14, false},
        {5, 7, 2, 0, false},
        {5, 7, 3, 0, false},
        {7, 7, 2, 0, false},
        {7, 7, 3, 0, false},
    };
    for (const auto &test : cases)
    {
        SCOPED_TRACE(::testing::Message() << "a=" << test.a << " b=" << test.b
                                        << " control=" << test.control);
        write(1, test.a);
        write(2, test.b);
        top->rs1_i = 1;
        top->rs2_i = 2;
        top->alu_src_i = 0;
        top->alu_ctrl_i = test.control;
        top->eval();
        EXPECT_EQ(top->alu_out_o, test.result);
        EXPECT_EQ(top->eq_o, test.eq);
        tick();
        EXPECT_EQ(read(1), test.a);
        EXPECT_EQ(read(2), test.b);
        EXPECT_EQ(top->a0_o, 0xffffffffu);

        top->rs1_i = 1;
        top->rs2_i = 0;
        top->alu_src_i = 1;
        top->imm_op_i = test.b;
        top->alu_ctrl_i = test.control;
        top->eval();
        EXPECT_EQ(top->alu_out_o, test.result) << "Immediate operand selection";
        EXPECT_EQ(top->eq_o, test.eq) << "Immediate operand selection";
    }
}

TEST_F(DatapathTestbench, SynchronousResetOverridesWrite)
{
    reset();
    for (unsigned i = 1; i < 32; ++i)
        write(i, 0xffffffffu);
    top->rs1_i = 0;
    top->rd_i = 10;
    top->imm_op_i = 123;
    top->alu_ctrl_i = 0;
    top->reg_write_i = 1;
    top->rst_i = 1;
    top->eval();
    EXPECT_EQ(top->a0_o, 0xffffffffu) << "Reset was asynchronous";
    tick();
    EXPECT_EQ(top->a0_o, 0u) << "Reset did not override write-back";
    top->rst_i = 0;
    top->reg_write_i = 0;
    for (unsigned i = 0; i < 32; ++i)
    {
        EXPECT_EQ(read(i), 0u) << "First read port, x" << i;
        EXPECT_EQ(read(i, true), 0u) << "Second read port, x" << i;
    }
}

int main(int argc, char **argv)
{
    Verilated::commandArgs(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
