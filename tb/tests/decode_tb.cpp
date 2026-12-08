/*
 *  Verifies the results of the decode module, exits with a 0 on success.
 */

#include "base_testbench.h"
#include <cstdint>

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

TEST_F(DecodeTestbench, BaselineInstructionControls)
{
    struct DecodeCase
    {
        const char *name;
        std::uint32_t instr;
        std::uint32_t imm;
        unsigned write_rd;
        unsigned src_b_imm;
        unsigned alu_op;
        unsigned flow;
        unsigned use_rs1;
        unsigned use_rs2;
        unsigned wb_sel;
        unsigned src_a_pc;
        unsigned mem_kind;
        unsigned size;
        unsigned unsigned_load;
    };

    const DecodeCase cases[] = {
        {"ADDI", 0xFFF30293u, 0xffffffffu, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0},
        {"BNE",  0xFE731EE3u, 0xfffffffcu, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0},
        {"ADD",  0x007302B3u, 0u,          1, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0},
        {"LUI",  0xABCDE2B7u, 0xabcde000u, 1, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0},
        {"LBU",  0x00134283u, 1u,          1, 1, 0, 0, 1, 0, 3, 0, 1, 0, 1},
        {"SB",   0xFE730FA3u, 0xffffffffu, 0, 1, 0, 0, 1, 1, 0, 0, 2, 0, 0},
        {"JAL",  0x008000EFu, 8u,          1, 0, 0, 2, 0, 0, 4, 0, 0, 0, 0},
        {"JALR", 0xFFC302E7u, 0xfffffffcu, 1, 0, 0, 3, 1, 0, 4, 0, 0, 0, 0},
        {"ANDI", 0xF8037293u, 0xffffff80u, 1, 1, 2, 0, 1, 0, 1, 0, 0, 0, 0},
        {"SRLI", 0x01F35293u, 31u,         1, 1, 6, 0, 1, 0, 1, 0, 0, 0, 0},
        {"XOR",  0x007342B3u, 0u,          1, 0, 4, 0, 1, 1, 1, 0, 0, 0, 0},
    };

    for (const auto &test : cases)
    {
        SCOPED_TRACE(test.name);
        top->instr_i = test.instr;
        top->eval();

        EXPECT_EQ(top->illegal_o, 0);
        EXPECT_EQ(top->imm_o, test.imm);
        EXPECT_EQ(top->write_rd_o, test.write_rd);
        EXPECT_EQ(top->src_b_imm_o, test.src_b_imm);
        EXPECT_EQ(top->alu_op_o, test.alu_op);
        EXPECT_EQ(top->flow_o, test.flow);
        EXPECT_EQ(top->use_rs1_o, test.use_rs1);
        EXPECT_EQ(top->use_rs2_o, test.use_rs2);
        EXPECT_EQ(top->wb_sel_o, test.wb_sel);
        EXPECT_EQ(top->src_a_pc_o, test.src_a_pc);
        EXPECT_EQ(top->mem_kind_o, test.mem_kind);
        EXPECT_EQ(top->size_o, test.size);
        EXPECT_EQ(top->unsigned_load_o, test.unsigned_load);
    }
}

TEST_F(DecodeTestbench, BaselineImmediateBoundaries)
{
    struct ImmediateCase
    {
        const char *name;
        std::uint32_t instr;
        std::uint32_t imm;
    };

    const ImmediateCase cases[] = {
        {"ADDI -2048", 0x80030293u, 0xfffff800u},
        {"ADDI +2047", 0x7FF30293u, 0x000007ffu},
        {"BNE -4",    0xFE731EE3u, 0xfffffffcu},
        {"BNE +8",    0x00731463u, 8u},
        {"SB -1",     0xFE730FA3u, 0xffffffffu},
        {"JAL -8",    0xFF9FF0EFu, 0xfffffff8u},
        {"JAL +8",    0x008000EFu, 8u},
        {"LUI high",  0x800002B7u, 0x80000000u},
    };

    for (const auto &test : cases)
    {
        SCOPED_TRACE(test.name);
        top->instr_i = test.instr;
        top->eval();
        EXPECT_EQ(top->illegal_o, 0);
        EXPECT_EQ(top->imm_o, test.imm);
    }
}

TEST_F(DecodeTestbench, RejectsInvalidBaselineEncodings)
{
#if TB_FULL_RV32I
    top->instr_i = 0x407302B3u;
    top->eval();
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->alu_op_o, 1u);

    top->instr_i = 0x41F35293u;
    top->eval();
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->alu_op_o, 7u);
    EXPECT_EQ(top->imm_o, 31u);

    const std::uint32_t invalid[] = {0xFFC312E7u, 0u};
#else
    const std::uint32_t invalid[] = {
        0x407302B3u, 0x41F35293u, 0xFFC312E7u, 0u
    };
#endif

    for (auto instr : invalid)
    {
        SCOPED_TRACE(::testing::Message() << std::hex << instr);
        top->instr_i = instr;
        top->eval();
        EXPECT_EQ(top->illegal_o, 1);
        EXPECT_EQ(top->write_rd_o, 0);
        EXPECT_EQ(top->src_b_imm_o, 0);
        EXPECT_EQ(top->imm_o, 0u);
        EXPECT_EQ(top->flow_o, 0);
        EXPECT_EQ(top->use_rs1_o, 0);
        EXPECT_EQ(top->use_rs2_o, 0);
        EXPECT_EQ(top->wb_sel_o, 0);
        EXPECT_EQ(top->mem_kind_o, 0);
    }
}

TEST_F(DecodeTestbench, ExtendedInstructionControls)
{
    struct DecodeCase
    {
        const char *name;
        std::uint32_t instr;
        std::uint32_t imm;
        unsigned alu_op;
        unsigned flow;
        unsigned write_rd;
        unsigned src_b_imm;
        unsigned src_a_pc;
        unsigned use_rs1;
        unsigned use_rs2;
        unsigned wb_sel;
        unsigned mem_kind;
        unsigned size;
        unsigned unsigned_load;
    };

    const DecodeCase cases[] = {
        {"SLL",   0x007312B3u, 0u,          5, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SLT",   0x007322B3u, 0u,          8, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SLTU",  0x007332B3u, 0u,          9, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SRL",   0x007352B3u, 0u,          6, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"OR",    0x007362B3u, 0u,          3, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"AND",   0x007372B3u, 0u,          2, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SUB",   0x407302B3u, 0u,          1, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SRA",   0x407352B3u, 0u,          7, 0, 1, 0, 0, 1, 1, 1, 0, 0, 0},
        {"SLTI",  0xFFF32293u, 0xffffffffu, 8, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"SLTIU", 0xFFF33293u, 0xffffffffu, 9, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"XORI",  0xFFF34293u, 0xffffffffu, 4, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"ORI",   0xFFF36293u, 0xffffffffu, 3, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"SLLI",  0x00131293u, 1u,          5, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"SRAI",  0x40135293u, 1u,          7, 0, 1, 1, 0, 1, 0, 1, 0, 0, 0},
        {"AUIPC", 0xFFFFE297u, 0xffffe000u, 0, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0},
        {"BEQ",   0xFE730CE3u, 0xfffffff8u, 0, 4, 0, 0, 0, 1, 1, 0, 0, 0, 0},
        {"BLT",   0xFE734CE3u, 0xfffffff8u, 0, 5, 0, 0, 0, 1, 1, 0, 0, 0, 0},
        {"BGE",   0xFE735CE3u, 0xfffffff8u, 0, 6, 0, 0, 0, 1, 1, 0, 0, 0, 0},
        {"BLTU",  0xFE736CE3u, 0xfffffff8u, 0, 7, 0, 0, 0, 1, 1, 0, 0, 0, 0},
        {"BGEU",  0xFE737CE3u, 0xfffffff8u, 0, 8, 0, 0, 0, 1, 1, 0, 0, 0, 0},
        {"LB",    0xFFF30283u, 0xffffffffu, 0, 0, 1, 1, 0, 1, 0, 3, 1, 0, 0},
        {"LH",    0xFFF31283u, 0xffffffffu, 0, 0, 1, 1, 0, 1, 0, 3, 1, 1, 0},
        {"LW",    0xFFF32283u, 0xffffffffu, 0, 0, 1, 1, 0, 1, 0, 3, 1, 2, 0},
        {"LHU",   0xFFF35283u, 0xffffffffu, 0, 0, 1, 1, 0, 1, 0, 3, 1, 1, 1},
        {"SH",    0xFE731FA3u, 0xffffffffu, 0, 0, 0, 1, 0, 1, 1, 0, 2, 1, 0},
        {"SW",    0xFE732FA3u, 0xffffffffu, 0, 0, 0, 1, 0, 1, 1, 0, 2, 2, 0},
    };

    for (const auto &test : cases)
    {
        SCOPED_TRACE(test.name);
        top->instr_i = test.instr;
        top->eval();

#if TB_FULL_RV32I
        EXPECT_EQ(top->illegal_o, 0);
        EXPECT_EQ(top->imm_o, test.imm);
        EXPECT_EQ(top->alu_op_o, test.alu_op);
        EXPECT_EQ(top->flow_o, test.flow);
        EXPECT_EQ(top->write_rd_o, test.write_rd);
        EXPECT_EQ(top->src_b_imm_o, test.src_b_imm);
        EXPECT_EQ(top->src_a_pc_o, test.src_a_pc);
        EXPECT_EQ(top->use_rs1_o, test.use_rs1);
        EXPECT_EQ(top->use_rs2_o, test.use_rs2);
        EXPECT_EQ(top->wb_sel_o, test.wb_sel);
        EXPECT_EQ(top->mem_kind_o, test.mem_kind);
        EXPECT_EQ(top->size_o, test.size);
        EXPECT_EQ(top->unsigned_load_o, test.unsigned_load);
        if (test.use_rs1) EXPECT_EQ(top->rs1_o, 6u);
        if (test.use_rs2) EXPECT_EQ(top->rs2_o, 7u);
        if (test.write_rd) EXPECT_EQ(top->rd_o, 5u);
#else
        EXPECT_EQ(top->illegal_o, 1);
        EXPECT_EQ(top->imm_o, 0u);
        EXPECT_EQ(top->alu_op_o, 0);
        EXPECT_EQ(top->flow_o, 0);
        EXPECT_EQ(top->write_rd_o, 0);
        EXPECT_EQ(top->src_b_imm_o, 0);
        EXPECT_EQ(top->src_a_pc_o, 0);
        EXPECT_EQ(top->use_rs1_o, 0);
        EXPECT_EQ(top->use_rs2_o, 0);
        EXPECT_EQ(top->wb_sel_o, 0);
        EXPECT_EQ(top->mem_kind_o, 0);
        EXPECT_EQ(top->size_o, 0);
        EXPECT_EQ(top->unsigned_load_o, 0);
#endif
    }
}

TEST_F(DecodeTestbench, OutOfScopeInstructionsStayIllegal)
{
    const std::uint32_t invalid[] = {
        0x02131293u, 0x0330000fu, 0x00000073u,
        0x00100073u, 0x30001073u
    };

    for (auto instr : invalid)
    {
        SCOPED_TRACE(::testing::Message() << std::hex << instr);
        top->instr_i = instr;
        top->eval();
        EXPECT_EQ(top->illegal_o, 1);
        EXPECT_EQ(top->write_rd_o, 0);
        EXPECT_EQ(top->src_b_imm_o, 0);
        EXPECT_EQ(top->use_rs1_o, 0);
        EXPECT_EQ(top->use_rs2_o, 0);
        EXPECT_EQ(top->imm_o, 0u);
        EXPECT_EQ(top->wb_sel_o, 0);
        EXPECT_EQ(top->mem_kind_o, 0);
    }
}

TEST_F(DecodeTestbench, ShiftBoundariesAndWriteToZero)
{
    top->instr_i = 0x00035293u;
    top->eval();
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->alu_op_o, 6u);
    EXPECT_EQ(top->imm_o, 0u);

    top->instr_i = 0x01f35293u;
    top->eval();
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->alu_op_o, 6u);
    EXPECT_EQ(top->imm_o, 31u);

#if TB_FULL_RV32I
    const std::uint32_t shifts[] = {0x00031293u, 0x01f31293u, 0x41f35293u};
    const unsigned operations[] = {5u, 5u, 7u};
    const unsigned amounts[] = {0u, 31u, 31u};
    for (unsigned i = 0; i < 3; ++i)
    {
        top->instr_i = shifts[i];
        top->eval();
        EXPECT_EQ(top->illegal_o, 0);
        EXPECT_EQ(top->alu_op_o, operations[i]);
        EXPECT_EQ(top->imm_o, amounts[i]);
    }
#endif

    top->instr_i = 0x00130013u;
    top->eval();
    EXPECT_EQ(top->illegal_o, 0);
    EXPECT_EQ(top->write_rd_o, 1);
    EXPECT_EQ(top->rd_o, 0u);
}

TEST_F(DecodeTestbench, RV32MInstructions)
{
    for (unsigned funct3 = 0; funct3 < 8; funct3++){
        top->instr_i = 0x027302b3u | (funct3 << 12);
        top->eval();

#if TB_ENABLE_M
        EXPECT_EQ(top->illegal_o, 0u);
        EXPECT_EQ(top->use_rs1_o, 1u);
        EXPECT_EQ(top->use_rs2_o, 1u);
        EXPECT_EQ(top->write_rd_o, 1u);

        EXPECT_EQ(top->rs1_o, 6u);
        EXPECT_EQ(top->rs2_o, 7u);
        EXPECT_EQ(top->rd_o, 5u);
        EXPECT_EQ(top->wb_sel_o, 5u);
#else
        EXPECT_EQ(top->illegal_o, 1u);
        EXPECT_EQ(top->use_rs1_o, 0u);
        EXPECT_EQ(top->use_rs2_o, 0u);
        EXPECT_EQ(top->write_rd_o, 0u);
        EXPECT_EQ(top->wb_sel_o, 0u);
#endif

        EXPECT_EQ(top->mem_kind_o, 0u);
        EXPECT_EQ(top->flow_o, 0u);
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
