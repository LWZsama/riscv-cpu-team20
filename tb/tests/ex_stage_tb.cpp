#include "base_testbench.h"

class ExStageTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->clk_i = 0;
        top->rst_i = 1;
        top->mem_clear_i = 0;
        top->mem_hold_i = 0;
        top->id_valid_i = 0;
        top->id_use_rs1_i = 0;
        top->id_use_rs2_i = 0;
        top->id_rs1_i = 0;
        top->id_rs2_i = 0;
        top->wb_can_write_i = 0;
        top->wb_rd_i = 0;
        top->wb_value_i = 0;
        top->ex_valid_i = 0;
        top->ex_fetch_err_i = 0;
        top->ex_illegal_i = 0;
        top->ex_write_rd_i = 0;
        top->ex_src_a_pc_i = 0;
        top->ex_src_b_imm_i = 0;
        top->ex_unsigned_load_i = 0;
        top->ex_rs1_i = 0;
        top->ex_rs2_i = 0;
        top->ex_rd_i = 0;
        top->ex_alu_op_i = 0;
        top->ex_flow_i = 0;
        top->ex_wb_sel_i = 0;
        top->ex_mem_kind_i = 0;
        top->ex_size_i = 0;
        top->ex_pc_i = 0;
        top->ex_instr_i = 0;
        top->ex_imm_i = 0;
        top->ex_rs1_value_i = 0;
        top->ex_rs2_value_i = 0;
        clockCycle();
        top->rst_i = 0;
    }

    void clockCycle()
    {
        top->clk_i = 0;
        top->eval();
        top->clk_i = 1;
        top->eval();
        top->clk_i = 0;
        top->eval();
    }
};

TEST_F(ExStageTestbench, ForwardsNewerValueToBothSources)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_wb_sel_i = 1;
    top->ex_rd_i = 5;
    top->ex_src_b_imm_i = 1;
    top->ex_imm_i = 12;
    clockCycle();

    top->wb_can_write_i = 1;
    top->wb_rd_i = 5;
    top->wb_value_i = 8;
    top->ex_src_b_imm_i = 0;
    top->ex_rd_i = 6;
    top->ex_rs1_i = 5;
    top->ex_rs2_i = 5;
    top->ex_rs1_value_i = 3;
    top->ex_rs2_value_i = 3;
    clockCycle();

    EXPECT_EQ(top->mem_rd_o, 6u);
    EXPECT_EQ(top->mem_ex_result_o, 24u);
}

TEST_F(ExStageTestbench, ForwardsStoreAddressAndDataIndependently)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_wb_sel_i = 2;
    top->ex_rd_i = 5;
    top->ex_imm_i = 0x10000u;
    clockCycle();

    top->wb_can_write_i = 1;
    top->wb_rd_i = 6;
    top->wb_value_i = 0x80u;
    top->ex_write_rd_i = 0;
    top->ex_wb_sel_i = 0;
    top->ex_mem_kind_i = 2;
    top->ex_rs1_i = 5;
    top->ex_rs2_i = 6;
    top->ex_src_b_imm_i = 1;
    top->ex_imm_i = 2;
    clockCycle();

    EXPECT_EQ(top->mem_kind_o, 2u);
    EXPECT_EQ(top->mem_eff_addr_o, 0x10002u);
    EXPECT_EQ(top->mem_store_value_o, 0x80u);
    EXPECT_EQ(top->mem_write_rd_o, 0u);
}

TEST_F(ExStageTestbench, NewerLoadBlocksOlderWriteback)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_mem_kind_i = 1;
    top->ex_wb_sel_i = 3;
    top->ex_rd_i = 5;
    clockCycle();

    top->wb_can_write_i = 1;
    top->wb_rd_i = 5;
    top->wb_value_i = 99;
    top->ex_mem_kind_i = 0;
    top->ex_wb_sel_i = 1;
    top->ex_rd_i = 6;
    top->ex_rs1_i = 5;
    top->ex_rs1_value_i = 7;
    top->ex_rs2_value_i = 50; // x0 still reads zero
    clockCycle();

    EXPECT_EQ(top->mem_ex_result_o, 7u);
}

TEST_F(ExStageTestbench, DetectsOnlyUsedLoadDependencies)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_mem_kind_i = 1;
    top->ex_rd_i = 5;
    top->id_valid_i = 1;
    top->id_rs1_i = 5;
    top->id_rs2_i = 5;
    top->id_use_rs1_i = 1;
    top->eval();
    EXPECT_EQ(top->ex_load_use_o, 1);

    top->id_use_rs1_i = 0;
    top->eval();
    EXPECT_EQ(top->ex_load_use_o, 0);

    top->id_use_rs2_i = 1;
    top->eval();
    EXPECT_EQ(top->ex_load_use_o, 1);

    top->ex_rd_i = 0;
    top->id_rs2_i = 0;
    top->eval();
    EXPECT_EQ(top->ex_load_use_o, 0);
}

TEST_F(ExStageTestbench, RedirectsForwardedJumpAndCapturesLink)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_rd_i = 1;
    top->ex_rs1_i = 5;
    top->ex_flow_i = 3;
    top->ex_wb_sel_i = 4;
    top->ex_pc_i = 0xBFC00004u;
    top->wb_can_write_i = 1;
    top->wb_rd_i = 5;
    top->wb_value_i = 0xBFC00021u;
    top->eval();

    EXPECT_EQ(top->ex_taken_o, 1u);
    EXPECT_EQ(top->ex_target_o, 0xBFC00020u);
    EXPECT_EQ(top->ex_fault_code_o, 0u);
    EXPECT_EQ(top->mem_valid_o, 0u);
    clockCycle();
    EXPECT_EQ(top->mem_valid_o, 1u);
    EXPECT_EQ(top->mem_rd_o, 1u);
    EXPECT_EQ(top->mem_write_rd_o, 1u);
    EXPECT_EQ(top->mem_ex_result_o, 0xBFC00008u);
}

TEST_F(ExStageTestbench, ReportsFaultBeforeRedirect)
{
    top->ex_valid_i = 1;
    top->ex_write_rd_i = 1;
    top->ex_flow_i = 2;
    top->ex_imm_i = 2;
    top->ex_pc_i = 0xBFC00004u;
    top->ex_fetch_err_i = 1;
    top->ex_illegal_i = 1;
    top->eval();
    EXPECT_EQ(top->ex_fault_code_o, 1u);

    top->ex_fetch_err_i = 0;
    top->eval();
    EXPECT_EQ(top->ex_fault_code_o, 3u);

    top->ex_illegal_i = 0;
    top->eval();
    EXPECT_EQ(top->ex_fault_code_o, 2u);
    EXPECT_EQ(top->ex_taken_o, 0u);
    clockCycle();
    EXPECT_EQ(top->mem_valid_o, 1u);
    EXPECT_EQ(top->mem_fault_code_o, 2u);
    EXPECT_EQ(top->mem_pc_o, 0xBFC00004u);
    EXPECT_EQ(top->mem_write_rd_o, 0u);
}

TEST_F(ExStageTestbench, HoldsAndClearsMemPacket)
{
    top->ex_valid_i = 1;
    top->ex_instr_i = 0x0012C303u;
    top->ex_mem_kind_i = 1;
    top->ex_unsigned_load_i = 1;
    clockCycle();
    ASSERT_EQ(top->mem_valid_o, 1u);
    EXPECT_EQ(top->mem_kind_o, 1u);
    EXPECT_EQ(top->mem_unsigned_load_o, 1u);

    top->mem_hold_i = 1;
    top->ex_instr_i = 0;
    top->ex_mem_kind_i = 0;
    top->ex_unsigned_load_i = 0;
    clockCycle();
    EXPECT_EQ(top->mem_valid_o, 1u);
    EXPECT_EQ(top->mem_instr_o, 0x0012C303u);
    EXPECT_EQ(top->mem_kind_o, 1u);

    top->mem_clear_i = 1;
    clockCycle();
    EXPECT_EQ(top->mem_valid_o, 0u);

    top->mem_clear_i = 0;
    top->mem_hold_i = 0;
    clockCycle();
    ASSERT_EQ(top->mem_valid_o, 1u);

    top->rst_i = 1;
    top->mem_hold_i = 1;
    clockCycle();
    EXPECT_EQ(top->mem_valid_o, 0u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
