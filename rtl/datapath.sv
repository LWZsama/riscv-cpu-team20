module datapath #(
    parameter DATA_WIDTH = 32
) (
    input  logic                  clk_i,
    input  logic                  rst_i,
    input  logic [4:0]            rs1_i,
    input  logic [4:0]            rs2_i,
    input  logic [4:0]            rd_i,
    input  logic                  reg_write_i,
    input  logic                  alu_src_i,
    input  logic [1:0]            alu_ctrl_i,
    input  logic [DATA_WIDTH-1:0] imm_op_i,
    output logic                  eq_o,
    output logic [DATA_WIDTH-1:0] a0_o,
    output logic [DATA_WIDTH-1:0] alu_out_o
);
    logic [DATA_WIDTH-1:0] read_data1, read_data2;
    logic [DATA_WIDTH-1:0] src_b;

    reg_file #(.DATA_WIDTH(DATA_WIDTH)) u_reg_file (
        .clk_i       (clk_i),
        .rst_i       (rst_i),
        .reg_write_i (reg_write_i),
        .a1_i        (rs1_i),
        .a2_i        (rs2_i),
        .a3_i        (rd_i),
        .wd3_i       (alu_out_o),
        .rd1_o       (read_data1),
        .rd2_o       (read_data2),
        .a0_o        (a0_o)
    );

    mux #(.DATA_WIDTH(DATA_WIDTH)) u_mux (
        .in0_i (read_data2),
        .in1_i (imm_op_i),
        .sel_i (alu_src_i),
        .out_o (src_b)
    );

    alu #(.DATA_WIDTH(DATA_WIDTH)) u_alu (
        .src_a_i    (read_data1),
        .src_b_i    (src_b),
        .alu_ctrl_i (alu_ctrl_i),
        .alu_out_o  (alu_out_o),
        .eq_o       (eq_o)
    );
endmodule
