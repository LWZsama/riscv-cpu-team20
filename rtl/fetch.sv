module fetch (
    input  logic        clk,
    input  logic        rst,
    input  logic        pc_src,
    input  logic [31:0] imm_op,
    output logic [31:0] instr,
    output logic [31:0] pc
);

    localparam logic [31:0] RESET_PC = 32'hBFC0_0000;

    always_ff @(posedge clk) begin
        if (rst)
            pc <= RESET_PC;
        else if (pc_src)
            pc <= pc + imm_op;
        else
            pc <= pc + 32'd4;
    end

    localparam int unsigned ROM_BYTES = 4096;
    logic [7:0] rom [0:ROM_BYTES-1];

    initial begin
        $readmemh("../rtl/program.hex", rom);
    end

    logic [31:0] byte_index;
    assign byte_index = pc - RESET_PC;
    assign instr = {
        rom[byte_index + 32'd3],
        rom[byte_index + 32'd2],
        rom[byte_index + 32'd1],
        rom[byte_index]
    };
endmodule
