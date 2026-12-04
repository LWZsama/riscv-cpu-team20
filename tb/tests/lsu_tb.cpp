#include "base_testbench.h"

unsigned int ticks = 0;

class LsuTestbench : public BaseTestbench
{
public:
    void initializeInputs() override
    {
        top->eff_addr_i = 0;
        top->store_value_i = 0;
        top->read_word_i = 0;
        top->mem_kind_i = 0;
        top->size_i = 0;
        top->unsigned_load_i = 0;
    }
};

TEST_F(LsuTestbench, ByteStoreUsesAddressedLane)
{
    top->eff_addr_i = 0x10001u;
    top->store_value_i = 0xdeadb0a5u;
    top->read_word_i = 0x11223344u;
    top->mem_kind_i = 2;
    top->size_i = 0;
    top->eval();

    EXPECT_EQ(top->word_addr_o, 0x10000u);
    EXPECT_EQ(top->wstrb_o, 0x2u);
    EXPECT_EQ(top->wdata_o, 0x0000a500u);
    EXPECT_EQ(top->load_value_o, 0u);
    EXPECT_EQ(top->misaligned_o, 0u);

    top->read_word_i = 0xffffffffu;
    top->eval();
    EXPECT_EQ(top->wstrb_o, 0x2u);
    EXPECT_EQ(top->wdata_o, 0x0000a500u);
}

TEST_F(LsuTestbench, ByteStoreMasksAllFourLanes)
{
    top->mem_kind_i = 2;
    top->size_i = 0;
    top->store_value_i = 0xa5u;

    for (unsigned lane = 0; lane < 4; ++lane)
    {
        top->eff_addr_i = 0x10000u + lane;
        top->eval();
        EXPECT_EQ(top->word_addr_o, 0x10000u);
        EXPECT_EQ(top->wstrb_o, 1u << lane);
        EXPECT_EQ(top->wdata_o, 0xa5u << (8 * lane));
        EXPECT_EQ(top->misaligned_o, 0u);
    }
}

TEST_F(LsuTestbench, UnsignedByteLoadReadsAllFourLanes)
{
    top->read_word_i = 0x80443322u;
    top->mem_kind_i = 1;
    top->size_i = 0;
    top->unsigned_load_i = 1;

    const unsigned expected[] = {0x22u, 0x33u, 0x44u, 0x80u};
    for (unsigned lane = 0; lane < 4; ++lane)
    {
        top->eff_addr_i = 0x10000u + lane;
        top->eval();
        EXPECT_EQ(top->word_addr_o, 0x10000u);
        EXPECT_EQ(top->load_value_o, expected[lane]);
        EXPECT_EQ(top->wstrb_o, 0u);
        EXPECT_EQ(top->wdata_o, 0u);
        EXPECT_EQ(top->misaligned_o, 0u);
    }
}

TEST_F(LsuTestbench, ByteLoadCanSignExtend)
{
    top->eff_addr_i = 0x10003u;
    top->read_word_i = 0x80443322u;
    top->mem_kind_i = 1;
    top->size_i = 0;
    top->unsigned_load_i = 0;
    top->eval();

    EXPECT_EQ(top->load_value_o, 0xffffff80u);
    EXPECT_EQ(top->wstrb_o, 0u);
    EXPECT_EQ(top->wdata_o, 0u);
}

TEST_F(LsuTestbench, NoMemoryRequestProducesZero)
{
    top->eff_addr_i = 0x10003u;
    top->store_value_i = 0xffffffffu;
    top->read_word_i = 0xffffffffu;
    top->mem_kind_i = 0;
    top->eval();

    EXPECT_EQ(top->word_addr_o, 0u);
    EXPECT_EQ(top->wstrb_o, 0u);
    EXPECT_EQ(top->wdata_o, 0u);
    EXPECT_EQ(top->load_value_o, 0u);
    EXPECT_EQ(top->misaligned_o, 0u);
}

TEST_F(LsuTestbench, LoadsByteHalfwordAndWord)
{
    top->read_word_i = 0x80ff7f01u;
    top->mem_kind_i = 1;

    top->eff_addr_i = 0x10003u;
    top->size_i = 0;
    top->unsigned_load_i = 0;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0xffffff80u);

    top->unsigned_load_i = 1;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0x80u);

    top->eff_addr_i = 0x10002u;
    top->size_i = 1;
    top->unsigned_load_i = 0;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0xffff80ffu);

    top->unsigned_load_i = 1;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0x80ffu);

    top->eff_addr_i = 0x10000u;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0x7f01u);

    top->size_i = 2;
    top->eval();
    EXPECT_EQ(top->load_value_o, 0x80ff7f01u);
    EXPECT_EQ(top->wstrb_o, 0u);
    EXPECT_EQ(top->wdata_o, 0u);
}

TEST_F(LsuTestbench, StoresHalfwordAndWord)
{
    top->mem_kind_i = 2;
    top->eff_addr_i = 0x10002u;
    top->size_i = 1;
    top->store_value_i = 0xdeadA5B6u;
    top->eval();
    EXPECT_EQ(top->word_addr_o, 0x10000u);
    EXPECT_EQ(top->wstrb_o, 0xcu);
    EXPECT_EQ(top->wdata_o, 0xa5b60000u);
    EXPECT_EQ(top->misaligned_o, 0u);

    top->eff_addr_i = 0x10000u;
    top->eval();
    EXPECT_EQ(top->wstrb_o, 0x3u);
    EXPECT_EQ(top->wdata_o, 0x0000a5b6u);

    top->size_i = 2;
    top->store_value_i = 0x11223344u;
    top->eval();
    EXPECT_EQ(top->wstrb_o, 0xfu);
    EXPECT_EQ(top->wdata_o, 0x11223344u);
    EXPECT_EQ(top->load_value_o, 0u);
}

TEST_F(LsuTestbench, RejectsMisalignedHalfwordAndWord)
{
    top->read_word_i = 0x80ff7f01u;
    top->store_value_i = 0xa5b6u;

    for (unsigned kind = 1; kind <= 2; ++kind)
    {
        top->mem_kind_i = kind;

        top->size_i = 1;
        for (unsigned offset : {1u, 3u})
        {
            top->eff_addr_i = 0x10000u + offset;
            top->eval();
            EXPECT_EQ(top->misaligned_o, 1u);
            EXPECT_EQ(top->wstrb_o, 0u);
            EXPECT_EQ(top->wdata_o, 0u);
            EXPECT_EQ(top->load_value_o, 0u);
        }

        top->size_i = 2;
        for (unsigned offset : {1u, 2u, 3u})
        {
            top->eff_addr_i = 0x10000u + offset;
            top->eval();
            EXPECT_EQ(top->misaligned_o, 1u);
            EXPECT_EQ(top->wstrb_o, 0u);
            EXPECT_EQ(top->wdata_o, 0u);
            EXPECT_EQ(top->load_value_o, 0u);
        }
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
