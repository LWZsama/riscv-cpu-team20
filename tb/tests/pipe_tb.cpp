#include "cpu_testbench.h"
#include <cstdlib>
#include <array>

#define CYCLES 10000

unsigned int ticks = 0;

class PipeWaitTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/pipe_wait.S";
    }

    std::string dataSource() const override
    {
        return "asm/rv32i_mem.mem";
    }
};

class PipeDepTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/pipe_load_use.S";
    }

    std::string dataSource() const override
    {
        return "asm/rv32i_mem.mem";
    }
};

class CachePerfTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/cache_perf.S";
    }

    std::string dataSource() const override
    {
        return "asm/pdf_mini.mem";
    }
};


TEST_F(PipeWaitTestbench, FlushesWrongPath)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto wrongStorePC = symbolPC("wrong_path_store");
    const auto wrongAddiPC = symbolPC("wrong_path_addi");
    const auto donePC = symbolPC("done");

    unsigned writes = 0;
    bool reachedDone = false;

    const uint64_t max_cycles = CYCLES * (1ull + TB_WAIT);

    for (uint64_t cycle = 0; cycle < max_cycles; cycle++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid()){
            writes++;
            ASSERT_EQ(writes, 1u);

            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), 0x1u);
            EXPECT_EQ(busWriteData(), 0x0000005Au);
        }

        if (retireValid()){
            const auto pc = retirePC();

            EXPECT_NE(pc, wrongStorePC);
            EXPECT_NE(pc, wrongAddiPC);

            if (pc == donePC){
                reachedDone = true;
                break;
            }
        }
    }

    EXPECT_TRUE(reachedDone) << "done did not retire";
    EXPECT_EQ(writes, 1u);
    EXPECT_EQ(top->a0, 90u);
}

TEST_F(CachePerfTestbench, RepeatedLoads)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto donePC = symbolPC("done");

    unsigned retired = 0;
    uint64_t cycles = 0;
    unsigned reads = 0;
    unsigned writes = 0;
    bool reachedDone = false;

    const uint64_t max_cycles = CYCLES * (1ull + TB_WAIT);

    for (uint64_t cycle = 0; cycle < max_cycles; cycle++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        cycles++;

        ASSERT_FALSE(fault());

        if (busReadValid()){
            reads++;
        }

        if (busWriteValid()){
            writes++;
        }

        if (retireValid()){
            retired++;

            if (retirePC() == donePC){
                reachedDone = true;
                break;
            }
        }
    }

    ASSERT_TRUE(reachedDone) << "done did not retire";
    EXPECT_EQ(retired, 68u);
    EXPECT_EQ(top->a0, 112u);
    EXPECT_EQ(writes, 0u);

#if TB_ENABLE_CACHE
    EXPECT_EQ(reads, 4u);
    EXPECT_EQ(cacheHits(), 15u);
    EXPECT_EQ(cacheMisses(), 1u);
#else
    EXPECT_EQ(reads, 16u);
    EXPECT_EQ(cacheHits(), 0u);
    EXPECT_EQ(cacheMisses(), 0u);
#endif

    std::cout   << "\033[36m\nWAIT=" << TB_WAIT
                << " | Cycles=" << cycles
                << " | Retired=" << retired
                << " | RAM reads=" << reads
                << " | RAM writes=" << writes
                << " | Cache hits=" << cacheHits()
                << " | Cache misses=" << cacheMisses()
                << "\033[0m\n" << std::endl;
}

// migrate Joey's work from pipe_dep_tb
TEST_F(PipeDepTestbench, ForwardsLoadResultAfterStall)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const uint32_t load_pc = symbolPC("load_byte");
    const uint32_t consumer_pc = symbolPC("consume_byte");
    const uint32_t read_back_pc = symbolPC("read_back");
    const uint32_t expected_pc[] = {
        symbolPC("_start"), load_pc, consumer_pc,
        symbolPC("store_byte"), read_back_pc, symbolPC("done")
    };

    const unsigned count = sizeof(expected_pc) / sizeof(expected_pc[0]);
    unsigned retired = 0;
    unsigned writes = 0;
    unsigned reads = 0;
    uint64_t load_cycle = 0;
    const uint64_t max_cycles = CYCLES * (1ull + TB_WAIT);

    for (uint64_t cycle = 0; cycle < max_cycles && retired < count; cycle++){
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busReadValid()){
        #if TB_ENABLE_CACHE
            ASSERT_LT(reads, 4u);
            EXPECT_EQ(writes, 0u);
        #else
            ASSERT_LT(reads, 2u);
            EXPECT_EQ(writes, reads);
        #endif
            reads++;
        }
        
        if (busWriteValid()){
            ASSERT_EQ(writes, 0u);
        #if TB_ENABLE_CACHE
            EXPECT_EQ(reads, 4u);
        #else
            EXPECT_EQ(reads, 1u);
        #endif
            EXPECT_EQ(busWriteAddr(), 0x10000u);
            EXPECT_EQ(busWriteStrb(), 0x4u);
            EXPECT_EQ(busWriteData(), 0x00800000u);
            writes++;
        }

        if (retireValid()){
            const uint32_t pc = retirePC();
            ASSERT_EQ(pc, expected_pc[retired]);
            retired++;

            if (pc == load_pc){
                load_cycle = cycle;
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 6u);
                EXPECT_EQ(retireValue(), 0x7Fu);
            }
            else if (pc == consumer_pc){
                if (TB_PIPELINED && !TB_ENABLE_CACHE && TB_WAIT == 0){
                    EXPECT_EQ(cycle - load_cycle, 2u);
                }
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 7u);
                EXPECT_EQ(retireValue(), 128u);
            }
            else if (pc == read_back_pc){
                EXPECT_TRUE(retireWrite());
                EXPECT_EQ(retireRD(), 10u);
                EXPECT_EQ(retireValue(), 128u);
            }
        }
    }

    EXPECT_EQ(retired, count) << "done did not retire";
    EXPECT_EQ(writes, 1u);
    EXPECT_EQ(top->a0, 128u);

    #if TB_ENABLE_CACHE
    EXPECT_EQ(reads, 4u);
    EXPECT_EQ(cacheHits(), 2u);
    EXPECT_EQ(cacheMisses(), 1u);
    #else
    EXPECT_EQ(reads, 2u);
    EXPECT_EQ(cacheHits(), 0u);
    EXPECT_EQ(cacheMisses(), 0u);
    #endif
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
