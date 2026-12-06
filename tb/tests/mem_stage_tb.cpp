#include "base_testbench.h"

class MemStageTestbench : public BaseTestbench
{
protected:
    void initializeInputs() override
    {
        top->mem_eff_addr_i = 0;
        top->mem_store_value_i = 0;
        top->d_rdata_i = 0;
        top->mem_kind_i = 0;
        top->mem_size_i = 0;
        top->mem_unsigned_load_i = 0;
        top->clk_i = 0;
        top->rst_i = 0;
        top->mem_kill_i = 0;
        top->d_done_i = 0;
        top->d_err_i = 0;
        top->mem_valid_i = 0;
        top->mem_pc_i = 0;
        top->mem_instr_i = 0;
        top->mem_fault_code_i = 0;
        top->mem_rd_i = 0;
        top->mem_write_rd_i = 0;
        top->mem_ex_result_i = 0;
    }
    void clockCycle(int cycles = 1)
    {
        for (int i = 0; i < cycles; i++)
        {
            top->clk_i = 0;
            top->eval();

            top->clk_i = 1;
            top->eval();

            top->clk_i = 0;
            top->eval();
        }
    }
};

TEST_F(MemStageTestbench, PassesNonMemoryInstruction)
{
    // check ADDI reaches MEM/WB on rising edge without RAM request
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->mem_valid_i = 1;
    top->mem_pc_i = 0xBFC00000u;
    top->mem_ex_result_i = 0x100u;
    top->mem_write_rd_i = 1;
    top->mem_rd_i = 10;
    top->mem_instr_i = 0x10000513u;
    top->eval();
    EXPECT_EQ(top->d_req_o, 0);
    EXPECT_EQ(top->mem_wait_o, 0);
    EXPECT_EQ(top->wb_valid_o, 0);
    clockCycle();
    EXPECT_EQ(top->d_req_o, 0);
    EXPECT_EQ(top->wb_valid_o, 1);
    EXPECT_EQ(top->wb_pc_o, 0xBFC00000u) << "pc matches inputs";
    EXPECT_EQ(top->wb_value_o, 0x100u) << "value matches inputs";
    EXPECT_EQ(top->wb_instr_o, 0x10000513u);
    EXPECT_EQ(top->wb_rd_o, 10u);
    EXPECT_EQ(top->wb_write_rd_o, 1u);
}

TEST_F(MemStageTestbench, WaitsForLoadCompletion)
{
    // check WB stays invalid while word load waits for RAM
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->mem_valid_i = 1;
    top->mem_kind_i = 1;
    top->mem_size_i = 2;
    top->mem_eff_addr_i = 0x10000u;
    top->eval();
    EXPECT_EQ(top->d_req_o, 1);
    EXPECT_EQ(top->d_addr_o, 0x10000u);
    EXPECT_EQ(top->mem_wait_o, 1);
    clockCycle();
    EXPECT_EQ(top->wb_valid_o, 0);

    // return RAM response & check WB updates on next rising edge
    top->d_rdata_i = 0x11223344u;
    top->d_done_i = 1;
    top->eval();
    EXPECT_EQ(top->mem_wait_o, 0u);
    EXPECT_EQ(top->wb_valid_o, 0u);
    clockCycle();
    EXPECT_EQ(top->wb_valid_o, 1u);
    EXPECT_EQ(top->wb_value_o, 0x11223344u);
    top->mem_valid_i = 0;
    top->d_done_i = 0;
    clockCycle();
    EXPECT_EQ(top->wb_valid_o, 0u);
}

TEST_F(MemStageTestbench, IssuesByteStore)
{
    // check a store at byte offset 1 drives lane 1 of the aligned word
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->mem_valid_i = 1;
    top->mem_kind_i = 2;
    top->mem_size_i = 0;
    top->mem_eff_addr_i = 0x10001u;
    top->mem_store_value_i = 0x5Au;
    top->eval();
    EXPECT_EQ(top->d_req_o, 1);
    EXPECT_EQ(top->d_we_o, 1);
    EXPECT_EQ(top->d_addr_o, 0x10000u);
    EXPECT_EQ(top->d_wstrb_o, 0x2u);
    EXPECT_EQ(top->d_wdata_o, 0x00005A00u);
}

TEST_F(MemStageTestbench, MisalignedWordStore)
{
    // check a misaligned word store reports fault 4 without issuing a request
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->mem_valid_i = 1;
    top->mem_kind_i = 2;
    top->mem_size_i = 2;
    top->mem_eff_addr_i = 0x10001u;
    top->mem_pc_i = 0xBFC00004u;
    top->mem_write_rd_i = 1;
    top->eval();
    EXPECT_EQ(top->d_req_o, 0u);
    EXPECT_EQ(top->mem_final_fault_code_o, 4u);
    clockCycle();
    EXPECT_EQ(top->wb_valid_o, 1);
    EXPECT_EQ(top->wb_pc_o, 0xBFC00004u);
    EXPECT_EQ(top->wb_fault_code_o, 4u);
    EXPECT_EQ(top->wb_write_rd_o, 0u);
}

TEST_F(MemStageTestbench, ReportsRamError)
{
    // check a downstream RAM error reaches WB with the load's PC
    top->rst_i = 1;
    clockCycle();
    top->rst_i = 0;
    top->mem_valid_i = 1;
    top->mem_kind_i = 1;
    top->mem_size_i = 2;
    top->mem_eff_addr_i = 0x10000u;
    top->mem_pc_i = 0xBFC00008u;
    top->mem_rd_i = 10;
    top->mem_write_rd_i = 1;
    top->eval();
    ASSERT_EQ(top->d_req_o, 1u);
    EXPECT_EQ(top->mem_wait_o, 1u);
    EXPECT_EQ(top->mem_final_fault_code_o, 0u);

    // RAM completes the request with an error
    top->d_done_i = 1;
    top->d_err_i = 1;
    top->eval();
    EXPECT_EQ(top->mem_wait_o, 0u);
    EXPECT_EQ(top->mem_final_fault_code_o, 5u);
    clockCycle();
    EXPECT_EQ(top->wb_valid_o, 1u);
    EXPECT_EQ(top->wb_pc_o, 0xBFC00008u);
    EXPECT_EQ(top->wb_fault_code_o, 5u);
    EXPECT_EQ(top->wb_write_rd_o, 0u);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
