module fetch (
    input  logic        clk_i,
    input  logic        rst_i,
    input  logic        pc_src_i,
    input  logic [31:0] imm_op_i,
    output logic [31:0] instr_o,
    output logic [31:0] pc_o
);

    localparam logic [31:0] RESET_PC = 32'hBFC0_0000;

    always_ff @(posedge clk_i) begin
        if (rst_i)
            pc_o <= RESET_PC;
        else if (pc_src_i)
            pc_o <= pc_o + imm_op_i;
        else
            pc_o <= pc_o + 32'd4;
    end

    localparam int unsigned ROM_BYTES = 4096;
    logic [7:0] rom [0:ROM_BYTES-1];

    initial begin
        $readmemh("../rtl/program.hex", rom);
    end

    logic [31:0] byte_index;
    assign byte_index = pc_o - RESET_PC;
    assign instr_o = {
        rom[byte_index + 32'd3],
        rom[byte_index + 32'd2],
        rom[byte_index + 32'd1],
        rom[byte_index]
    };
endmodule
