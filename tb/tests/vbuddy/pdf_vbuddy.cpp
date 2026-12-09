#include <cstdio>
#include <string>
#include "Vdut.h"
#include "Vdut___024root.h"
#include "../vbuddy/vbuddy.cpp"

int main(){
    const int bins = 255;       // number of values output by the display loop
    const int columns = 240;    // width of the vbuddy display
    int heights[columns] = {};
    int bin = 0;

    Vdut cpu;
    cpu.trigger = 0;
    for (int cycle = 0; cycle < 1000000 && bin < bins; cycle++){
        cpu.rst = (cycle < 2);
        cpu.clk = 0;
        cpu.eval();
        cpu.clk = 1;
        cpu.eval();

        if (cpu.rootp->top__DOT__fault){
            std::fprintf(stderr, "CPU fault at cycle %d\n", cycle);
            cpu.final();
            return 1;
        }

        if (cpu.rootp->top__DOT__retire_valid &&
            cpu.rootp->top__DOT__retire_write &&
            cpu.rootp->top__DOT__retire_rd == 10){
            int x = bin * columns / bins;
            int count = cpu.a0;
            
            if (count > heights[x]) {
                heights[x] = count;
            }
            bin++;
        }
    }
    cpu.final();

    if (bin != bins){
        std::fprintf(stderr, "Received only %d of %d histogram bins\n", bin, bins);
        return 1;
    }

    if (vbdOpen() != 1){
        return 1;
    }

    vbdHeader("Gaussian PDF");
    for (int x = 0; x < columns; x++){
        vbdPlot(heights[x], 0, 200);
    }

    vbdClose();
    std::puts("Gaussian PDF displayed on Vbuddy");
    return 0;
}
