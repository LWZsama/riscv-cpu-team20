module imem (
    input  logic [31:0] addr_i,
    output logic [31:0] instr_o,
    output logic        err_o
);

    localparam int unsigned ROM_BYTES = 4096;
    logic [7:0] rom [0:ROM_BYTES-1];

    localparam logic [31:0] ROM_BASE = 32'hBFC0_0000;
    logic [31:0] byte_index;

    initial begin
        for (int i = 0 ; i < ROM_BYTES; i++)
            rom[i] = 8'h00;

        $readmemh("program.hex", rom);
    end
    assign byte_index = addr_i - ROM_BASE;

    assign err_o = (addr_i[1:0] != 2'b00 || addr_i < ROM_BASE || byte_index > ROM_BYTES-4);

    assign instr_o = err_o ? 32'h0 : {rom[byte_index+3], rom[byte_index+2], rom[byte_index+1], rom[byte_index]};
endmodule
