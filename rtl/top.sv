`include "cpu_types.svh"

module top #(
    DATA_WIDTH = 32
) (
    input  logic                  clk,
    input  logic                  rst,
    /* verilator lint_off UNUSEDSIGNAL */
    input  logic                  trigger,
    /* verilator lint_on UNUSEDSIGNAL */
    output logic [DATA_WIDTH-1:0] a0
);

    logic [31:0] instr;
    logic [31:0] imm_op;
    logic        pc_src;
    logic        reg_write;
    logic        alu_src;
    logic [1:0]  alu_ctrl;
    logic        eq;
    logic [3:0]  flow;
    logic [4:0]  rs1;
    logic [4:0]  rs2;
    logic [4:0]  rd;

    // temporary compatibility adapter!!!
    assign alu_ctrl = (flow == cpu_types::BR_BNE) ? 2'b01 : 2'b00;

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
        .instr_i         (instr),
        .write_rd_o      (reg_write),
        .src_b_imm_o     (alu_src),
        .imm_o           (imm_op),
        .flow_o          (flow),
        .rs1_o           (rs1),
        .rs2_o           (rs2),
        .rd_o            (rd),
        /* verilator lint_off PINCONNECTEMPTY */
        .illegal_o       (),
        .use_rs1_o       (),
        .use_rs2_o       (),
        .wb_sel_o        (),
        .alu_op_o        (),
        .src_a_pc_o      (),
        .mem_kind_o      (),
        .size_o          (),
        .unsigned_load_o ()
        /* verilator lint_on PINCONNECTEMPTY */
    );

    datapath my_datapath (
        .clk_i       (clk),
        .rst_i       (rst),
        .rs1_i       (rs1),
        .rs2_i       (rs2),
        .rd_i        (rd),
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

    assign pc_src = (flow == cpu_types::BR_BNE) && !eq;

endmodule
