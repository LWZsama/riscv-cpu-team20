module datapath #(
    parameter DATA_WIDTH = 32
) (
    input  logic                  clk,
    input  logic                  rst,
    input  logic [4:0]            rs1,
    input  logic [4:0]            rs2,
    input  logic [4:0]            rd,
    input  logic                  reg_write,
    input  logic                  alu_src,
    input  logic [1:0]            alu_ctrl,
    input  logic [DATA_WIDTH-1:0] imm_op,
    output logic                  eq,
    output logic [DATA_WIDTH-1:0] a0,
    output logic [DATA_WIDTH-1:0] alu_out
);
    logic [DATA_WIDTH-1:0] read_data1, read_data2;
    logic [DATA_WIDTH-1:0] src_b;

    reg_file #(.DATA_WIDTH(DATA_WIDTH)) u_reg_file (
        .clk       (clk),
        .rst       (rst),
        .reg_write (reg_write),
        .a1        (rs1),
        .a2        (rs2),
        .a3        (rd),
        .wd3       (alu_out),
        .rd1       (read_data1),
        .rd2       (read_data2),
        .a0        (a0)
    );

    mux #(.DATA_WIDTH(DATA_WIDTH)) u_mux (
        .in0 (read_data2),
        .in1 (imm_op),
        .sel (alu_src),
        .out (src_b)
    );

    alu #(.DATA_WIDTH(DATA_WIDTH)) u_alu (
        .src_a    (read_data1),
        .src_b    (src_b),
        .alu_ctrl (alu_ctrl),
        .alu_out  (alu_out),
        .eq       (eq)
    );
endmodule
