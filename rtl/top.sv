module top #(
    DATA_WIDTH = 32
) (
    input  logic                  clk,
    input  logic                  rst,
    output logic [DATA_WIDTH-1:0] a0
);

    logic [31:0] instr;
    logic [31:0] imm_op;
    logic        pc_src;
    logic        reg_write;
    logic        alu_src;
    logic [1:0]  alu_ctrl;
    logic        eq;

    fetch my_fetch (
        .clk_i    (clk),
        .rst_i    (rst),
        .pc_src_i (pc_src),
        .imm_op_i (imm_op),
        .instr_o  (instr),
        /* verilator lint_off PINCONNECTEMPTY */
        .pc_o     ()
        /* verilator lint_on PINCONNECTEMPTY */
    );

    decode my_decode (
        .instr_i     (instr),
        .eq_i        (eq),
        .reg_write_o (reg_write),
        .alu_src_o   (alu_src),
        .alu_ctrl_o  (alu_ctrl),
        .imm_op_o    (imm_op),
        .pc_src_o    (pc_src)
    );

    datapath my_datapath (
        .clk_i       (clk),
        .rst_i       (rst),
        .rs1_i       (instr[19:15]),
        .rs2_i       (instr[24:20]),
        .rd_i        (instr[11:7]),
        .reg_write_i (reg_write),
        .alu_src_i   (alu_src),
        .alu_ctrl_i  (alu_ctrl),
        .imm_op_i    (imm_op),
        .eq_o        (eq),
        .a0_o        (a0),
        /* verilator lint_off PINCONNECTEMPTY */
        .alu_out_o   ()
        /* verilator lint_on PINCONNECTEMPTY */
    );
endmodule
