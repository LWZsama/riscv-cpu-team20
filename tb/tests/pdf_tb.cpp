#include "cpu_testbench.h"
#include <array>
#include <fstream>

unsigned int ticks = 0;

class PdfMiniTestbench : public CpuTestbench
{
protected:
    std::string programSource() const override
    {
        return "asm/pdf_mini.S";
    }

    std::string dataSource() const override
    {
        return "asm/pdf_mini.mem";
    }
};

class OfficialPdfTestbench : public CpuTestbench
{
    protected:
    std::string programSource() const override
    {
        return "asm/5_pdf.s";
    }

    std::string dataSource() const override
    {
        return "reference/gaussian.mem";
    }
};

class ReferencePdfTestbench : public CpuTestbench
{
    protected:
    std::string programSource() const override
    {
        return "reference/pdf.s";
    }

    std::string dataSource() const override
    {
        return "reference/gaussian.mem";
    }
};

TEST_F(PdfMiniTestbench, BuildsMiniHistogram)
{
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    
    const auto donePC = symbolPC("done");
    bool reachedDone = false;
    std::array<unsigned, 256> bins{};

    for (int cycle = 0; cycle < 2000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (busWriteValid())
        {
            const auto addr = busWriteAddr();
            ASSERT_GE(addr, 0x100u);
            ASSERT_LE(addr, 0x1FCu);

            for (unsigned lane = 0; lane < 4; ++lane)
            {
                if ((busWriteStrb() & (1u << lane)) != 0)
                {
                    bins[addr - 0x100u + lane] = busWriteData() >> (lane * 8) & 0xFFu;
                }
            }
        }
        if (retireValid() && retirePC() == donePC)
        {
            reachedDone = true;
            break;
        }
    }
    ASSERT_TRUE(reachedDone) << "did not reach done symbol within 2000 cycles";
    EXPECT_EQ(top->a0, 5u) << "expected 5 samples to be processed";
    std::array<unsigned, 256> expected{};
    expected[7] = 3;
    expected[1] = 2;
    EXPECT_EQ(bins, expected) << "mini histogram does not match expected";
}

TEST_F(OfficialPdfTestbench, ReadsFirstSamples)
{
    top->rst = 1;
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;
    
    const auto samplePC = symbolPC("_loop2") + 4u;
    const std::array<uint32_t, 4> expected{0x55u, 0x42u, 0x4Fu, 0x3Cu};

    std::size_t sampleSeen = 0;
    for (int cycle = 0; cycle < 2000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == samplePC)
        {
            EXPECT_TRUE(retireWrite());
            EXPECT_EQ(retireRD(), 5u);
            EXPECT_EQ(retireValue(), expected[sampleSeen]) << "Sample index: " << sampleSeen;
            
            ++sampleSeen;
            if(sampleSeen == expected.size())
            {
                break;
            }
        }
    }
    EXPECT_EQ(sampleSeen, expected.size());
}

TEST_F(OfficialPdfTestbench, ReturnsFinalTotal)
{
    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    for (int cycle = 0; cycle < 1000000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());
    }
    EXPECT_EQ(top->a0, 15363u);
}

TEST_F(ReferencePdfTestbench, MatchesReferenceHistogram)
{
    std::ifstream input("data.hex");
    ASSERT_TRUE(input.is_open()) << "could not open data.hex";
    
    std::array<unsigned, 256> expected{};
    unsigned sample = 0;
    bool reachedThreshold = false;

    while (input >> std::hex >> sample)
    {
        ASSERT_LT(sample, expected.size());

        if (++expected[sample] == 200u)
        {
            reachedThreshold = true;
            break;
        }
    }

    ASSERT_TRUE(reachedThreshold) << "no histogram bin reached 200";

    std::ofstream csv("reference_pdf.csv");
    ASSERT_TRUE(csv.is_open()) << "could not open reference_pdf.csv";

    ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 2));
    top->rst = 0;

    const auto displayPC = symbolPC("_loop3");
    constexpr std::size_t displayBins = 255;
    std::size_t binIndex = 0;

    for (int cycle = 0; cycle < 1000000; ++cycle)
    {
        ASSERT_NO_FATAL_FAILURE(runSimulation(top->clk, 1));
        ASSERT_FALSE(fault());

        if (retireValid() && retirePC() == displayPC)
        {
            ASSERT_TRUE(retireWrite());
            ASSERT_EQ(retireRD(), 10u);
            EXPECT_EQ(retireValue(), expected[binIndex]) << "histogram bin" << binIndex;

            csv << binIndex << "," << retireValue() << "\n";
            ++binIndex;
            if (binIndex == displayBins)
            {
                break;
            }
        }
    }
    csv.close();
    EXPECT_FALSE(csv.fail()) << "could not finish writing reference_pdf.csv";
    EXPECT_EQ(binIndex, displayBins) << "reference PDF did not display all 255 bins";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    auto res = RUN_ALL_TESTS();
    return res;
}