module pc #(
    parameter logic [31:0] RESET_PC = 32'hBFC0_0000
) (
    input  logic        clk_i,
    input  logic        rst_i,
    input  logic        en_i,
    input  logic [31:0] pc_next_i,
    output logic [31:0] pc_o
);

    always_ff @(posedge clk_i) begin
        if (rst_i)
            pc_o <= RESET_PC;
        else if (en_i)
            pc_o <= pc_next_i;
    end

endmodule
