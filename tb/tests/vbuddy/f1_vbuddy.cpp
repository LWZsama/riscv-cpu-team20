#include <cstdio>
#include <string>
#include <unistd.h>
#include "Vdut.h"
#include "vbuddy.cpp"

int main(){
    Vdut cpu;
    cpu.rst = 1;
    cpu.trigger = 0;

    // two clocks in reset, then 32 clocks for f1.S to reach wait_press
    for (int i = 0; i < 34; i++){
        if (i == 2){
            cpu.rst = 0;
        }
        cpu.clk = 0;
        cpu.eval();
        cpu.clk = 1;
        cpu.eval();
    }

    if (vbdOpen() != 1){
        return 1;
    }

    int previous = cpu.a0;

    vbdBar(previous);
    vbdSetMode(1);
    vbdFlag();
    printf("Please press the Vbuddy knob\n");
    
    while (vbdFlag() == 0){
        usleep(20000);
    }

    cpu.trigger = 1;

    int cycle;
    for (cycle = 0; cycle < 1000; cycle++){
        cpu.clk = 0;
        cpu.eval();
        cpu.clk = 1;
        cpu.eval();

        int lights = cpu.a0;

        if (lights != previous){
            vbdBar(lights);
            cpu.trigger = 0;

            if (previous == 255 && lights == 0){
                break;
            }

            previous = lights;
        }
        usleep(10000);  // slow down the CPU to see the lights
    }

    vbdClose();
    cpu.final();

    if (cycle == 1000){
        printf("Time out\n");
        return 1;
    }
    return 0;
}
