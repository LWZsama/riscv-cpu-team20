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
    logic [31:0] pc;
    logic        illegal;
    logic        retire_valid /* verilator public_flat_rd */ ;
    logic [31:0] retire_pc /* verilator public_flat_rd */ ;
    logic [31:0] retire_instr /* verilator public_flat_rd */ ;
    logic [31:0] alu_out;
    logic        retire_write /* verilator public_flat_rd */ ;
    logic [4:0]  retire_rd /* verilator public_flat_rd */ ;
    logic [31:0] retire_value /* verilator public_flat_rd */ ;
    logic        fault /* verilator public_flat_rd */ ;
    logic [2:0]  fault_code /* verilator public_flat_rd */ ;
    logic [31:0] fault_pc /* verilator public_flat_rd */ ;
    logic        can_commit;

    // temporary compatibility adapter!!!
    assign alu_ctrl = (flow == cpu_types::BR_BNE) ? 2'b01 : 2'b00;

    fetch my_fetch (
        .clk_i    (clk),
        .rst_i    (rst),
        .pc_src_i (pc_src),
        .imm_op_i (imm_op),
        .instr_o  (instr),
        .pc_o     (pc),
        .en_i     (can_commit)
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
        .illegal_o       (illegal),
        /* verilator lint_off PINCONNECTEMPTY */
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
        .reg_write_i (reg_write && can_commit),
        .alu_src_i   (alu_src),
        .alu_ctrl_i  (alu_ctrl),
        .imm_op_i    (imm_op),
        .eq_o        (eq),
        .a0_o        (a0),
        .alu_out_o   (alu_out)
    );

    assign pc_src = (flow == cpu_types::BR_BNE) && !eq;

    always_ff @(posedge clk) begin
        if (!can_commit) begin
            retire_valid <= 1'b0;
            retire_pc    <= '0;
            retire_instr <= '0;
            retire_write <= 1'b0;
            retire_rd    <= '0;
            retire_value <= '0;
        end
        else begin
            retire_valid <= 1'b1;
            retire_pc    <= pc;
            retire_instr <= instr;

            if (reg_write && rd != 5'd0) begin
                retire_write <= 1'b1;
                retire_rd    <= rd;
                retire_value <= alu_out;
            end
            else begin
                retire_write <= 1'b0;
                retire_rd    <= '0;
                retire_value <= '0;
            end
        end
    end

    always_ff @(posedge clk) begin
        if (rst) begin
            fault      <= 1'b0;
            fault_code <= '0;
            fault_pc   <= '0;
        end
        else if (!fault && illegal) begin
            fault      <= 1'b1;
            fault_code <= 3'd3;
            fault_pc   <= pc;
        end
    end

    assign can_commit = !rst && !fault && !illegal;

endmodule
