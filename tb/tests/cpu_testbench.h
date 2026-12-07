#pragma once

#include "testbench.h"
#include <filesystem>
#include "Vdut___024root.h"
#include <cstdio>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cstdint>
#include <fstream>
#include <system_error>

class CpuTestbench : public Testbench
{
protected:
    void initializeInputs() override
    {
        top->clk = 0;
        top->rst = 1;
        top->trigger = 0;
    }

    // return the initial program source path
    // default is program.S
    // can be overrided
    virtual std::string programSource() const
    {
        return "asm/program.S";
    }


    // return the initial data image path relative to tb/
    // an empty string means no initial data
    // can be overrided
    virtual std::string dataSource() const
    {
        return "";
    }


    void prepareFiles() override
    {
        namespace fs = std::filesystem;

        ASSERT_EQ(compile(programSource()), 0)
            << "Failed to compile " << programSource();

        ASSERT_TRUE(fs::is_regular_file("program.hex"))
            << "Missing program.hex";
        
        ASSERT_TRUE(fs::is_regular_file("program.elf"))
            << "Missing program.elf";
        
        const std::string source = dataSource();

        if (source.empty()){
            // create or truncate the data image
            std::ofstream file("data.hex", std::ios::trunc);

            ASSERT_TRUE(file.is_open())
                << "Failed to create data.hex";

            file.close();

            ASSERT_FALSE(file.fail())
                << "Failed to close data.hex";
        }
        else{
            // copy the specified data image
            const fs::path tb_dir =
                fs::path(__FILE__).parent_path().parent_path();

            const fs::path source_path = tb_dir / source;
            
            ASSERT_TRUE(fs::is_regular_file(source_path))
                << "Missing data image: " << source_path;

            std::error_code ec;

            fs::copy_file(
                source_path,
                "data.hex",
                fs::copy_options::overwrite_existing,
                ec
            );

            ASSERT_FALSE(ec)
                << "Failed to copy " << source_path
                << " to data.hex: " << ec.message();
        }
    }

public:
    // return whether an instruction retired this cycle
    bool retireValid() const
    {
        return top->rootp->top__DOT__retire_valid;
    }


    // return the PC of the retired instruction
    uint32_t retirePC() const
    {
        return top->rootp->top__DOT__retire_pc;
    }


    // return the PC address of a symbol in program.elf
    // throw std::runtime_error if the lookup fails
    // or the symbol is not unique
    uint32_t symbolPC(const std::string& name) const
    {
        if (!std::filesystem::is_regular_file("program.elf")){
            throw std::runtime_error(
                "Cannot find program.elf while looking up symbol: "
                + name
            );
        }
        
        FILE* pipe = popen(
            "riscv64-unknown-elf-nm -n program.elf",
            "r"
        );

        if (pipe == nullptr){
            throw std::runtime_error(
                "Failed to start nm for program.elf: " + name
            );
        }

        uint32_t result = 0;
        int matches = 0;
        char buffer[1024];
        std::string line;

        while (fgets(buffer, sizeof(buffer), pipe) != nullptr){
            line += buffer;

            if (line.back() != '\n'){
                continue;
            }

            uint32_t address;
            char type;
            std::string symbol;
            std::istringstream stream(line);
            line.clear();

            if (!(stream >> std::hex >> address >> type >> symbol)){
                continue;
            }

            if (symbol == name){
                matches++;
                result = address;
            }
        }

        bool read_error = ferror(pipe) != 0;
        int status = pclose(pipe);

        if (read_error || status != 0){
            throw std::runtime_error(
                "Failed to read symbol " + name + " from program.elf"
            );
        }

        if (matches == 0){
            throw std::runtime_error(
                "Symbol " + name + " not found in program.elf"
            );
        }

        if (matches > 1){
            throw std::runtime_error(
                "Duplicate symbol " + name + " in program.elf"
            );
        }

        return result;
    }


    // return the encoding of the retired instruction
    uint32_t retireInstr() const
    {
        return top->rootp->top__DOT__retire_instr;
    }


    // return whether the retired instruction wrote to a register
    bool retireWrite() const
    {
        return top->rootp->top__DOT__retire_write;
    }


    // return the destination register index of the writeback
    uint32_t retireRD() const
    {
        return top->rootp->top__DOT__retire_rd;
    }


    // return the value written back to the destination register
    uint32_t retireValue() const
    {
        return top->rootp->top__DOT__retire_value;
    }


    // return whether the CPU is in a fault state
    bool fault() const
    {
        return top->rootp->top__DOT__fault;
    }


    // return the recorded fault code
    uint32_t faultCode() const
    {
        return top->rootp->top__DOT__fault_code;
    }


    // return the PC when the fault occurred
    uint32_t faultPC() const
    {
        return top->rootp->top__DOT__fault_pc;
    }


    // return whether a RAM read completed successfully
    // on the last rising edge
    bool busReadValid() const
    {
        return top->rootp->top__DOT__bus_read_valid;
    }


    // return whether a RAM write completed successfully
    // on the last rising edge
    bool busWriteValid() const
    {
        return top->rootp->top__DOT__bus_write_valid;
    }


    // return the destination address of the bus write
    uint32_t busWriteAddr() const
    {
        return top->rootp->top__DOT__bus_write_addr;
    }


    // return the byte write strobe of the bus write
    uint8_t busWriteStrb() const
    {
        return top->rootp->top__DOT__bus_write_strb;
    }


    // return the data of the bus write
    uint32_t busWriteData() const
    {
        return top->rootp->top__DOT__bus_write_data;
    }

    // return the cache stats
    uint64_t cacheHits() const
    {
        return top->rootp->top__DOT__cache_hits;
    }

    uint64_t cacheMisses() const
    {
        return top->rootp->top__DOT__cache_misses;
    }

};
