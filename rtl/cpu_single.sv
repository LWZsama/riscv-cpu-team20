`include "cpu_types.svh"

module cpu_single #(
    parameter int          DATA_WIDTH = 32,
    parameter bit          FULL_RV32I = 1'b1,
    parameter logic [31:0] RESET_PC   = 32'hBFC0_0000
) (
    // clock and reset
    input logic clk_i,
    input logic rst_i,

    // instruction memory
    input  logic [31:0] i_instr_i,
    input  logic        i_err_i,
    output logic [31:0] i_addr_o,

    // data memory request
    output logic        d_req_o,
    output logic        d_we_o,
    output logic [31:0] d_addr_o,
    output logic [31:0] d_wdata_o,
    output logic [3:0]  d_wstrb_o,

    // data memory response
    input logic        d_done_i,
    input logic        d_err_i,
    input logic [31:0] d_rdata_i,

    // retirement
    output logic        retire_valid_o,
    output logic [31:0] retire_pc_o,
    output logic [31:0] retire_instr_o,
    output logic        retire_write_o,
    output logic [4:0]  retire_rd_o,
    output logic [31:0] retire_value_o,

    // fault
    output logic        fault_o,
    output logic [2:0]  fault_code_o,
    output logic [31:0] fault_pc_o,

    // register x10, ie. a0
    output logic [DATA_WIDTH-1:0] a0_o
);

    // decoder signals
    logic        reg_write;
    logic        alu_src;
    logic [31:0] imm_op;
    logic [3:0]  flow;
    logic [4:0]  rs1;
    logic [4:0]  rs2;
    logic [4:0]  rd;
    logic        illegal;
    logic [2:0]  wb_sel;
    logic [3:0]  alu_op;
    logic        src_a_pc;
    logic [1:0]  mem_kind;
    logic [1:0]  size;
    logic        unsigned_load;

    // PC and branch control
    logic [31:0] next_pc;
    logic        can_commit;
    logic        pc_src;
    logic        branch_misaligned;
    logic        is_mem_instr;
    logic        branch_fault;

    // register operands
    logic [31:0] rs1_value;
    logic [31:0] rs2_value;
    
    // datapath and memory values
    logic [31:0] wb_value;
    logic [31:0] eff_addr;
    logic [31:0] load_value;
    logic        lsu_misaligned;


    decode #(
        .FULL_RV32I (FULL_RV32I)
    ) my_decode (
        .instr_i         (i_instr_i),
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
        /* verilator lint_on PINCONNECTEMPTY */
        .wb_sel_o        (wb_sel),
        .alu_op_o        (alu_op),
        .src_a_pc_o      (src_a_pc),
        .mem_kind_o      (mem_kind),
        .size_o          (size),
        .unsigned_load_o (unsigned_load)
    );


    pc #(
        .RESET_PC (RESET_PC)
    ) my_pc (
        .clk_i     (clk_i),
        .rst_i     (rst_i),
        .en_i      (can_commit),
        .pc_next_i (next_pc),
        .pc_o      (i_addr_o)
    );


    branch_unit my_branch_unit (
        .pc_i         (i_addr_o),
        .rs1_value_i  (rs1_value),
        .rs2_value_i  (rs2_value),
        .imm_i        (imm_op),
        .flow_i       (flow),
        .taken_o      (pc_src),
        .target_o     (next_pc),
        .misaligned_o (branch_misaligned)
    );


    reg_file #(
        .DATA_WIDTH (DATA_WIDTH)
    ) my_reg_file (
        .clk_i       (clk_i),
        .rst_i       (rst_i),
        .reg_write_i (reg_write && can_commit),
        .a1_i        (rs1),
        .a2_i        (rs2),
        .a3_i        (rd),
        .wd3_i       (wb_value),
        .rd1_o       (rs1_value),
        .rd2_o       (rs2_value),
        .a0_o        (a0_o)
    );


    datapath my_datapath (
        .pc_i         (i_addr_o),
        .rs1_value_i  (rs1_value),
        .rs2_value_i  (rs2_value),
        .imm_i        (imm_op),
        .load_value_i (load_value),
        .src_a_pc_i   (src_a_pc),
        .src_b_imm_i  (alu_src),
        .alu_op_i     (alu_op),
        .wb_sel_i     (wb_sel),
        .alu_result_o (eff_addr),
        .wb_value_o   (wb_value)
    );


    lsu my_lsu (
        .eff_addr_i      (eff_addr),
        .store_value_i   (rs2_value),
        .read_word_i     (d_rdata_i),
        .mem_kind_i      (mem_kind),
        .size_i          (size),
        .unsigned_load_i (unsigned_load),
        .word_addr_o     (d_addr_o),
        .wdata_o         (d_wdata_o),
        .wstrb_o         (d_wstrb_o),
        .load_value_o    (load_value),
        .misaligned_o    (lsu_misaligned)
    );


    assign is_mem_instr = (mem_kind == cpu_types::MEM_LOAD ||
                           mem_kind == cpu_types::MEM_STORE);

    assign can_commit = !rst_i &&
                        !fault_o &&
                        !illegal &&
                        !branch_fault &&
                        !i_err_i &&
                        (!is_mem_instr || (d_req_o && d_done_i && !d_err_i));
    
    assign branch_fault = pc_src && branch_misaligned;

    // select the write direction for store instructions
    assign d_we_o = (mem_kind == cpu_types::MEM_STORE);

    // issue a data memory request only for a valid load or store
    assign d_req_o = (mem_kind == cpu_types::MEM_LOAD ||
                      mem_kind == cpu_types::MEM_STORE) &&
                      !rst_i &&
                      !fault_o &&
                      !i_err_i &&
                      !illegal &&
                      !branch_fault &&
                      !lsu_misaligned;

    // handle fault
    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            fault_o      <= 1'b0;
            fault_code_o <= '0;
            fault_pc_o   <= '0;
        end
        else if (!fault_o) begin
            if (i_err_i) begin
                fault_o      <= 1'b1;
                fault_code_o <= 3'd1;
                fault_pc_o   <= i_addr_o;
            end
            else if (branch_fault) begin
                fault_o      <= 1'b1;
                fault_code_o <= 3'd2;
                fault_pc_o   <= i_addr_o;
            end
            else if (illegal) begin
                fault_o      <= 1'b1;
                fault_code_o <= 3'd3;
                fault_pc_o   <= i_addr_o;
            end
            else if (is_mem_instr && lsu_misaligned) begin
                fault_o      <= 1'b1;
                fault_code_o <= 3'd4;
                fault_pc_o   <= i_addr_o;
            end
            else if (d_req_o && d_done_i && d_err_i) begin
                fault_o      <= 1'b1;
                fault_code_o <= 3'd5;
                fault_pc_o   <= i_addr_o;
            end
        end
    end

    // handle retire
    always_ff @(posedge clk_i) begin
        if (!can_commit) begin
            retire_valid_o <= 1'b0;
            retire_pc_o    <= '0;
            retire_instr_o <= '0;
            retire_write_o <= 1'b0;
            retire_rd_o    <= '0;
            retire_value_o <= '0;
        end
        else begin
            retire_valid_o <= 1'b1;
            retire_pc_o    <= i_addr_o;
            retire_instr_o <= i_instr_i;

            if (reg_write && rd != 5'd0) begin
                retire_write_o <= 1'b1;
                retire_rd_o    <= rd;
                retire_value_o <= wb_value;
            end
            else begin
                retire_write_o <= 1'b0;
                retire_rd_o    <= '0;
                retire_value_o <= '0;
            end
        end
    end

endmodule
