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
        .clk    (clk),
        .rst    (rst),
        .pc_src (pc_src),
        .imm_op (imm_op),
        .instr  (instr),
        /* verilator lint_off PINCONNECTEMPTY */
        .pc     ()
        /* verilator lint_on PINCONNECTEMPTY */
    );

    decode my_decode (
        .instr     (instr),
        .eq        (eq),
        .reg_write (reg_write),
        .alu_src   (alu_src),
        .alu_ctrl  (alu_ctrl),
        .imm_op    (imm_op),
        .pc_src    (pc_src)
    );

    datapath my_datapath (
        .clk       (clk),
        .rst       (rst),
        .rs1       (instr[19:15]),
        .rs2       (instr[24:20]),
        .rd        (instr[11:7]),
        .reg_write (reg_write),
        .alu_src   (alu_src),
        .alu_ctrl  (alu_ctrl),
        .imm_op    (imm_op),
        .eq        (eq),
        .a0        (a0),
        /* verilator lint_off PINCONNECTEMPTY */
        .alu_out   ()
        /* verilator lint_on PINCONNECTEMPTY */
    );
endmodule
