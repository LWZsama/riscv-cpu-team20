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
        top->instr_i = 0;      
    }
};

TEST_F(DecodeTestbench, PositiveADDITest)
{
    // positive ADDI
    top->instr_i = 0x00158593;

    top->eval();

    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->src_b_imm_o, 1);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0x00000001);
    EXPECT_EQ(top->flow_o, 0);
    EXPECT_EQ(top->rs1_o, 11);
    EXPECT_EQ(top->rs2_o, 1);
    EXPECT_EQ(top->rd_o, 11);
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 1);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);
}

TEST_F(DecodeTestbench, NegativeADDITest)
{
    // negative ADDI
    top->instr_i = 0xFFF00513;

    top->eval();

    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->src_b_imm_o, 1);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0xFFFFFFFF);
    EXPECT_EQ(top->flow_o, 0); 
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 1);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);
}

TEST_F(DecodeTestbench, InvalidInstrTest)
{
    // valid ADDI instruction
    top->instr_i = 0x00158593;

    top->eval();

    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->src_b_imm_o, 1);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0x00000001);
    EXPECT_EQ(top->flow_o, 0);
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 1);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);

    // invalid instruction
    top->instr_i = 0xFFFFFFFFu;

    top->eval();

    EXPECT_EQ(top->illegal_o, 1);
    EXPECT_EQ(top->write_rd_o, 0);
    EXPECT_EQ(top->src_b_imm_o, 0);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0x00000000);
    EXPECT_EQ(top->flow_o, 0); 
    EXPECT_EQ(top->rs1_o, 0);
    EXPECT_EQ(top->rs2_o, 0);
    EXPECT_EQ(top->rd_o, 0);
    EXPECT_EQ(top->use_rs1_o, 0);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 0);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);
}

TEST_F(DecodeTestbench, UnsupportedITypeInstrTest)
{
    // supported ADDI instruction
    top->instr_i = 0x00158593;

    top->eval();

    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->src_b_imm_o, 1);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0x00000001);
    EXPECT_EQ(top->flow_o, 0);
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 1);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);

    // SLLI: supported only in full RV32I mode
    top->instr_i = 0x00101513u;
    top->eval();

#if TB_FULL_RV32I
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->src_b_imm_o, 1);
    EXPECT_EQ(top->alu_op_o, 5u);   // ALU_SLL
    EXPECT_EQ(top->wb_sel_o, 1u);   // WB_ALU
    EXPECT_EQ(top->imm_o, 1u);
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 0);
#else
    EXPECT_EQ(top->illegal_o, 1);
    EXPECT_EQ(top->write_rd_o, 0);
    EXPECT_EQ(top->src_b_imm_o, 0);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0x00000000u);
    EXPECT_EQ(top->flow_o, 0);
    EXPECT_EQ(top->use_rs1_o, 0);
    EXPECT_EQ(top->use_rs2_o, 0);
    EXPECT_EQ(top->wb_sel_o, 0);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);
#endif
}

TEST_F(DecodeTestbench, BNETest)
{
    top->instr_i = 0xFE659CE3;

    top->eval();

    EXPECT_EQ(top->write_rd_o, 0);
    EXPECT_EQ(top->src_b_imm_o, 0);
    EXPECT_EQ(top->alu_op_o, 0);
    EXPECT_EQ(top->imm_o, 0xFFFFFFF8);
    EXPECT_EQ(top->flow_o, 1);
    EXPECT_EQ(top->use_rs1_o, 1);
    EXPECT_EQ(top->use_rs2_o, 1);
    EXPECT_EQ(top->wb_sel_o, 0);
    EXPECT_EQ(top->src_a_pc_o, 0);
    EXPECT_EQ(top->mem_kind_o, 0);
    EXPECT_EQ(top->size_o, 0);
    EXPECT_EQ(top->unsigned_load_o, 0);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
