module reg_file #(
    parameter DATA_WIDTH = 32
) (
    input  logic                  clk,
    input  logic                  rst,
    input  logic                  reg_write,
    input  logic [4:0]            a1,
    input  logic [4:0]            a2,
    input  logic [4:0]            a3,
    input  logic [DATA_WIDTH-1:0] wd3,
    output logic [DATA_WIDTH-1:0] rd1,
    output logic [DATA_WIDTH-1:0] rd2,
    output logic [DATA_WIDTH-1:0] a0
);
    logic [DATA_WIDTH-1:0] registers [0:31];

    always_ff @(posedge clk) begin
        if (rst) begin
            for (int i = 0; i < 32; i++) begin
                registers[i] <= '0;
            end
        end else if (reg_write && (a3 != 5'd0)) begin
            registers[a3] <= wd3;
        end
    end

    assign rd1 = (a1 == 5'd0) ? '0 : registers[a1];
    assign rd2 = (a2 == 5'd0) ? '0 : registers[a2];
    assign a0 = registers[10];
endmodule
