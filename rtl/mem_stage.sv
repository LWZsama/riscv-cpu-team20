`include "cpu_types.svh"

module mem_stage (
    // clock & pipeline control
    input logic clk_i,
    input logic rst_i,
    input logic mem_kill_i, // suppresses current MEM instruction

    // ex/mem
    input logic        mem_valid_i,
    input logic [31:0] mem_pc_i,
    input logic [31:0] mem_instr_i,
    input logic [2:0]  mem_fault_code_i,
    input logic [4:0]  mem_rd_i,
    input logic        mem_write_rd_i,
    input logic [31:0] mem_ex_result_i,
    input logic [1:0]  mem_kind_i,
    input logic [1:0]  mem_size_i,
    input logic        mem_unsigned_load_i,
    input logic [31:0] mem_eff_addr_i,
    input logic [31:0] mem_store_value_i,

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

    // pipeline control
    output logic       mem_wait_o,
    output logic [2:0] mem_final_fault_code_o,

    // registered MEM/WB
    output logic        wb_valid_o,
    output logic [31:0] wb_pc_o,
    output logic [31:0] wb_instr_o,
    output logic [2:0]  wb_fault_code_o,
    output logic [4:0]  wb_rd_o,
    output logic        wb_write_rd_o,
    output logic [31:0] wb_value_o
);
    logic        lsu_misaligned;
    logic [31:0] lsu_load_value;
    lsu u_lsu (
        .eff_addr_i      (mem_eff_addr_i),
        .word_addr_o     (d_addr_o),
        .mem_kind_i      (mem_kind_i),
        .size_i          (mem_size_i),
        .misaligned_o    (lsu_misaligned),
        .read_word_i     (d_rdata_i),
        .unsigned_load_i (mem_unsigned_load_i),
        .load_value_o    (lsu_load_value),
        .store_value_i   (mem_store_value_i),
        .wdata_o         (d_wdata_o),
        .wstrb_o         (d_wstrb_o)
    );

    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            wb_valid_o <= 1'b0;
        end else if (mem_valid_i && !mem_kill_i &&
                     ((mem_final_fault_code_o != 3'd0) ||
                         (mem_kind_i == cpu_types::MEM_NONE) ||
                         (d_req_o && d_done_i && !d_err_i))) begin
            wb_valid_o      <= 1'b1;
            wb_value_o      <= (mem_kind_i == cpu_types::MEM_LOAD) ? lsu_load_value : mem_ex_result_i;
            wb_pc_o         <= mem_pc_i;
            wb_instr_o      <= mem_instr_i;
            wb_rd_o         <= mem_rd_i;
            wb_write_rd_o   <= mem_write_rd_i && (mem_final_fault_code_o == 3'd0);
            wb_fault_code_o <= mem_final_fault_code_o;
        end else begin
            wb_valid_o <= 1'b0;
        end
    end

    assign d_req_o = mem_valid_i && !rst_i && !mem_kill_i &&
                     (mem_fault_code_i == '0) && !lsu_misaligned &&
                     ((mem_kind_i == cpu_types::MEM_LOAD) ||
                      (mem_kind_i == cpu_types::MEM_STORE));
    assign mem_wait_o = d_req_o && !d_done_i;
    assign d_we_o = (mem_kind_i == cpu_types::MEM_STORE);

    always_comb begin
        mem_final_fault_code_o = 3'd0;

        if (mem_valid_i && !rst_i && !mem_kill_i) begin
            if (mem_fault_code_i != 3'd0)
                mem_final_fault_code_o = mem_fault_code_i;
            else if (lsu_misaligned)
                mem_final_fault_code_o = 3'd4;
            else if (d_req_o && d_done_i && d_err_i)
                mem_final_fault_code_o = 3'd5;
        end
    end
endmodule
