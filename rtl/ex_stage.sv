`include "cpu_types.svh"

module ex_stage #(
    parameter bit ENABLE_M = 1'b0
) (
    // clock and pipeline control
    input logic clk_i,
    input logic rst_i,
    input logic mem_clear_i,
    input logic mem_hold_i,

    // ID sources and WB forwarding
    input logic        id_valid_i,
    input logic        id_use_rs1_i,
    input logic        id_use_rs2_i,
    input logic [4:0]  id_rs1_i,
    input logic [4:0]  id_rs2_i,
    input logic        wb_can_write_i,
    input logic [4:0]  wb_rd_i,
    input logic [31:0] wb_value_i,

    // ID/EX
    input logic        ex_valid_i,
    input logic        ex_fetch_err_i,
    input logic        ex_illegal_i,
    input logic        ex_write_rd_i,
    input logic        ex_src_a_pc_i,
    input logic        ex_src_b_imm_i,
    input logic        ex_unsigned_load_i,
    input logic [4:0]  ex_rs1_i,
    input logic [4:0]  ex_rs2_i,
    input logic [4:0]  ex_rd_i,
    input logic [3:0]  ex_alu_op_i,
    input logic [3:0]  ex_flow_i,
    input logic [2:0]  ex_wb_sel_i,
    input logic [1:0]  ex_mem_kind_i,
    input logic [1:0]  ex_size_i,
    input logic [31:0] ex_pc_i,
    input logic [31:0] ex_instr_i,
    input logic [31:0] ex_imm_i,
    input logic [31:0] ex_rs1_value_i,
    input logic [31:0] ex_rs2_value_i,

    // pipeline control
    output logic        ex_load_use_o,
    output logic        ex_taken_o,
    output logic [31:0] ex_target_o,
    output logic [2:0]  ex_fault_code_o,

    // registered EX/MEM
    output logic        mem_valid_o,
    output logic [31:0] mem_pc_o,
    output logic [31:0] mem_instr_o,
    output logic [2:0]  mem_fault_code_o,
    output logic [4:0]  mem_rd_o,
    output logic        mem_write_rd_o,
    output logic [31:0] mem_ex_result_o,
    output logic [1:0]  mem_kind_o,
    output logic [1:0]  mem_size_o,
    output logic        mem_unsigned_load_o,
    output logic [31:0] mem_eff_addr_o,
    output logic [31:0] mem_store_value_o
);
    typedef struct packed {
        logic        valid;
        logic [31:0] pc;
        logic [31:0] instr;
        logic [2:0]  fault_code;
        logic [4:0]  rd;
        logic        write_rd;
        logic [31:0] ex_result;
        logic [1:0]  mem_kind;
        logic [1:0]  size;
        logic        unsigned_load;
        logic [31:0] eff_addr;
        logic [31:0] store_value;
    } ex_mem_t;

    ex_mem_t ex_mem;

    logic        mem_can_write;
    logic [31:0] ex_src_a;
    logic [31:0] ex_src_b;
    logic [31:0] ex_eff_addr;
    logic [31:0] ex_result;
    logic        branch_taken;
    logic        branch_misaligned;

    logic [31:0] datapath_result;

    assign mem_can_write = ex_mem.valid && ex_mem.write_rd &&
                           (ex_mem.fault_code == 3'd0) && (ex_mem.rd != 5'd0);

    always_comb begin
        ex_src_a = ex_rs1_value_i;
        ex_src_b = ex_rs2_value_i;

        // a newer load blocks forwarding an old wb value
        if (ex_rs1_i == 5'd0)
            ex_src_a = '0;
        else if (mem_can_write && (ex_mem.rd == ex_rs1_i)) begin
            if (ex_mem.mem_kind != cpu_types::MEM_LOAD)
                ex_src_a = ex_mem.ex_result;
        end
        else if (wb_can_write_i && (wb_rd_i == ex_rs1_i))
            ex_src_a = wb_value_i;

        if (ex_rs2_i == 5'd0)
            ex_src_b = '0;
        else if (mem_can_write && (ex_mem.rd == ex_rs2_i)) begin
            if (ex_mem.mem_kind != cpu_types::MEM_LOAD)
                ex_src_b = ex_mem.ex_result;
        end
        else if (wb_can_write_i && (wb_rd_i == ex_rs2_i))
            ex_src_b = wb_value_i;
    end

    datapath my_datapath (
        .pc_i         (ex_pc_i),
        .rs1_value_i  (ex_src_a),
        .rs2_value_i  (ex_src_b),
        .imm_i        (ex_imm_i),
        .load_value_i (32'd0), // loads get their value in mem
        .src_a_pc_i   (ex_src_a_pc_i),
        .src_b_imm_i  (ex_src_b_imm_i),
        .alu_op_i     (ex_alu_op_i),
        .wb_sel_i     (ex_wb_sel_i),
        .alu_result_o (ex_eff_addr),
        .wb_value_o   (datapath_result)
    );

    generate
        if (ENABLE_M) begin : gen_muldiv
            logic [31:0] muldiv_result;

            muldiv my_muldiv (
                .a_i      (ex_src_a),
                .b_i      (ex_src_b),
                .op_i     (ex_instr_i[14:12]),
                .result_o (muldiv_result)
            );

            assign ex_result = (ex_wb_sel_i == cpu_types::WB_MULDIV)
                ? muldiv_result : datapath_result;
        end
        else begin : gen_no_muldiv
            assign ex_result = datapath_result;
        end
    endgenerate

    branch_unit my_branch_unit (
        .pc_i         (ex_pc_i),
        .rs1_value_i  (ex_src_a),
        .rs2_value_i  (ex_src_b),
        .imm_i        (ex_imm_i),
        .flow_i       (ex_flow_i),
        .target_o     (ex_target_o),
        .taken_o      (branch_taken),
        .misaligned_o (branch_misaligned)
    );

    always_comb begin
        ex_fault_code_o = 3'd0;

        if (ex_valid_i && !rst_i) begin
            if (ex_fetch_err_i)
                ex_fault_code_o = 3'd1;
            else if (ex_illegal_i)
                ex_fault_code_o = 3'd3;
            else if (branch_taken && branch_misaligned)
                ex_fault_code_o = 3'd2;
        end
    end

    assign ex_taken_o = ex_valid_i && !rst_i && branch_taken && (ex_fault_code_o == 3'd0);
    assign ex_load_use_o = id_valid_i && ex_valid_i && !rst_i && (ex_fault_code_o == 3'd0) &&
                           (ex_mem_kind_i == cpu_types::MEM_LOAD) && ex_write_rd_i &&
                           (ex_rd_i != 5'd0) && ((id_use_rs1_i && (id_rs1_i == ex_rd_i)) ||
                                                 (id_use_rs2_i && (id_rs2_i == ex_rd_i)));

    always_ff @(posedge clk_i) begin
        if (rst_i || mem_clear_i) begin
            ex_mem <= '0;
        end
        else if (!mem_hold_i) begin
            ex_mem.valid         <= ex_valid_i;
            ex_mem.pc            <= ex_pc_i;
            ex_mem.instr         <= ex_instr_i;
            ex_mem.fault_code    <= ex_fault_code_o;
            ex_mem.rd            <= ex_rd_i;
            ex_mem.write_rd      <= ex_valid_i && ex_write_rd_i && (ex_fault_code_o == 3'd0);
            ex_mem.ex_result     <= ex_result;
            ex_mem.mem_kind      <= ex_mem_kind_i;
            ex_mem.size          <= ex_size_i;
            ex_mem.unsigned_load <= ex_unsigned_load_i;
            ex_mem.eff_addr      <= ex_eff_addr;
            ex_mem.store_value   <= ex_src_b;
        end
    end

    assign mem_valid_o         = ex_mem.valid;
    assign mem_pc_o            = ex_mem.pc;
    assign mem_instr_o         = ex_mem.instr;
    assign mem_fault_code_o    = ex_mem.fault_code;
    assign mem_rd_o            = ex_mem.rd;
    assign mem_write_rd_o      = ex_mem.write_rd;
    assign mem_ex_result_o     = ex_mem.ex_result;
    assign mem_kind_o          = ex_mem.mem_kind;
    assign mem_size_o          = ex_mem.size;
    assign mem_unsigned_load_o = ex_mem.unsigned_load;
    assign mem_eff_addr_o      = ex_mem.eff_addr;
    assign mem_store_value_o   = ex_mem.store_value;
endmodule
