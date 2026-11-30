module reg_file #(
    parameter DATA_WIDTH = 32
) (
    input  logic                  clk_i,
    input  logic                  rst_i,
    input  logic                  reg_write_i,
    input  logic [4:0]            a1_i,
    input  logic [4:0]            a2_i,
    input  logic [4:0]            a3_i,
    input  logic [DATA_WIDTH-1:0] wd3_i,
    output logic [DATA_WIDTH-1:0] rd1_o,
    output logic [DATA_WIDTH-1:0] rd2_o,
    output logic [DATA_WIDTH-1:0] a0_o
);
    logic [DATA_WIDTH-1:0] registers [0:31];

    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            for (int i = 0; i < 32; i++) begin
                registers[i] <= '0;
            end
        end else if (reg_write_i && (a3_i != 5'd0)) begin
            registers[a3_i] <= wd3_i;
        end
    end

    assign rd1_o = (a1_i == 5'd0) ? '0 : registers[a1_i];
    assign rd2_o = (a2_i == 5'd0) ? '0 : registers[a2_i];
    assign a0_o = registers[10];
endmodule
