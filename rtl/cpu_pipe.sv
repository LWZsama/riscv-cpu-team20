`include "cpu_types.svh"

module cpu_pipe #(
    parameter logic [31:0] RESET_PC = 32'hBFC0_0000,
    parameter bit          ENABLE_M = 1'b0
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
    output logic [31:0] a0_o
);

    // ID register operands
    logic [31:0] id_rs1_value;
    logic [31:0] id_rs2_value;

    // WB register writeback
    logic        wb_can_write;
    logic [4:0]  wb_rd;
    logic [31:0] wb_value;
    logic        wb_valid;
    logic        wb_write_rd;
    logic [2:0]  wb_fault_code;
    logic [31:0] wb_pc;
    logic [31:0] wb_instr;
    
    // EX branch, harzard and fault control
    logic        ex_taken;
    logic [31:0] ex_target;
    logic [2:0]  ex_fault_code;
    logic        ex_load_use;
    logic        ex_fault;

    assign ex_fault = id_ex.valid && (ex_fault_code != 3'd0);

    // mem stall and fault control
    logic       mem_wait;
    logic [2:0] mem_final_fault_code;
    logic       mem_fault;

    assign mem_fault = (mem_final_fault_code != 3'd0);

    // pipeline stage control
    logic mem_clear;
    logic mem_hold;
    logic mem_kill;

    assign mem_clear = halted || mem_fault;
    assign mem_hold  = mem_wait && !mem_clear;
    assign mem_kill  = halted;

    logic [31:0] pc_next;
    logic        halted;

    // EX/MEM signals
    logic        mem_valid;
    logic [31:0] mem_pc;
    logic [31:0] mem_instr;
    logic [2:0]  mem_fault_code;
    logic [4:0]  mem_rd;
    logic        mem_write_rd;
    logic [31:0] mem_ex_result;
    logic [1:0]  mem_kind;
    logic [1:0]  mem_size;
    logic        mem_unsigned_load;
    logic [31:0] mem_eff_addr;
    logic [31:0] mem_store_value;


    // IF/ID register
    typedef struct packed {
        logic        valid;
        logic [31:0] pc;
        logic [31:0] instr;
        logic        fetch_err;
    } if_id_t;


    // ID/EX register
    typedef struct packed {
        logic        valid;
        logic [31:0] pc;
        logic [31:0] instr;
        logic        fetch_err;
        logic [31:0] rs1_value;
        logic [31:0] rs2_value;
        cpu_types::decode_t dec;
    } id_ex_t;


    if_id_t if_id;
    cpu_types::decode_t id_dec;

    id_ex_t id_ex;


    pc #(
        .RESET_PC (RESET_PC)
    ) my_pc (
        .clk_i     (clk_i),
        .rst_i     (rst_i),
        .en_i      (!halted && !mem_fault && !mem_wait &&
                   !ex_fault && (ex_taken || !ex_load_use)),
        .pc_next_i (pc_next),
        .pc_o      (i_addr_o)
    );


    decode #(
        .FULL_RV32I (1'b1),
        .ENABLE_M   (ENABLE_M)
    ) my_decode (
        .instr_i         (if_id.instr),
        .write_rd_o      (id_dec.write_rd),
        .src_b_imm_o     (id_dec.src_b_imm),
        .alu_op_o        (id_dec.alu_op),
        .imm_o           (id_dec.imm),
        .flow_o          (id_dec.flow),
        .rs1_o           (id_dec.rs1),
        .rs2_o           (id_dec.rs2),
        .rd_o            (id_dec.rd),
        .illegal_o       (id_dec.illegal),
        .use_rs1_o       (id_dec.use_rs1),
        .use_rs2_o       (id_dec.use_rs2),
        .wb_sel_o        (id_dec.wb_sel),
        .src_a_pc_o      (id_dec.src_a_pc),
        .mem_kind_o      (id_dec.mem_kind),
        .size_o          (id_dec.size),
        .unsigned_load_o (id_dec.unsigned_load)
    );


    reg_file #(
        .DATA_WIDTH (32)
    ) my_reg_file (
        .clk_i       (clk_i),
        .rst_i       (rst_i),
        .reg_write_i (wb_can_write),
        .a1_i        (id_dec.rs1),
        .a2_i        (id_dec.rs2),
        .a3_i        (wb_rd),
        .wd3_i       (wb_value),
        .rd1_o       (id_rs1_value),
        .rd2_o       (id_rs2_value),
        .a0_o        (a0_o)
    );


    ex_stage #(
        .ENABLE_M (ENABLE_M)
    ) my_ex_stage (
        // clock and pipeline control
        .clk_i       (clk_i),
        .rst_i       (rst_i),
        .mem_clear_i (mem_clear),
        .mem_hold_i  (mem_hold),

        // ID sources and WB forwarding
        .id_valid_i     (if_id.valid),
        .id_use_rs1_i   (id_dec.use_rs1),
        .id_use_rs2_i   (id_dec.use_rs2),
        .id_rs1_i       (id_dec.rs1),
        .id_rs2_i       (id_dec.rs2),
        .wb_can_write_i (wb_can_write),
        .wb_rd_i        (wb_rd),
        .wb_value_i     (wb_value),

        // ID/EX
        .ex_valid_i         (id_ex.valid),
        .ex_fetch_err_i     (id_ex.fetch_err),
        .ex_illegal_i       (id_ex.dec.illegal),
        .ex_write_rd_i      (id_ex.dec.write_rd),
        .ex_src_a_pc_i      (id_ex.dec.src_a_pc),
        .ex_src_b_imm_i     (id_ex.dec.src_b_imm),
        .ex_unsigned_load_i (id_ex.dec.unsigned_load),
        .ex_rs1_i           (id_ex.dec.rs1),
        .ex_rs2_i           (id_ex.dec.rs2),
        .ex_rd_i            (id_ex.dec.rd),
        .ex_alu_op_i        (id_ex.dec.alu_op),
        .ex_flow_i          (id_ex.dec.flow),
        .ex_wb_sel_i        (id_ex.dec.wb_sel),
        .ex_mem_kind_i      (id_ex.dec.mem_kind),
        .ex_size_i          (id_ex.dec.size),
        .ex_pc_i            (id_ex.pc),
        .ex_instr_i         (id_ex.instr),
        .ex_imm_i           (id_ex.dec.imm),
        .ex_rs1_value_i     (id_ex.rs1_value),
        .ex_rs2_value_i     (id_ex.rs2_value),

        // pipeline control
        .ex_load_use_o   (ex_load_use),
        .ex_taken_o      (ex_taken),
        .ex_target_o     (ex_target),
        .ex_fault_code_o (ex_fault_code),

        // registered EX/MEM
        .mem_valid_o         (mem_valid),
        .mem_pc_o            (mem_pc),
        .mem_instr_o         (mem_instr),
        .mem_fault_code_o    (mem_fault_code),
        .mem_rd_o            (mem_rd),
        .mem_write_rd_o      (mem_write_rd),
        .mem_ex_result_o     (mem_ex_result),
        .mem_kind_o          (mem_kind),
        .mem_size_o          (mem_size),
        .mem_unsigned_load_o (mem_unsigned_load),
        .mem_eff_addr_o      (mem_eff_addr),
        .mem_store_value_o   (mem_store_value)
    );


    mem_stage my_mem_stage (
        // clock & pipeline control
        .clk_i      (clk_i),
        .rst_i      (rst_i),
        .mem_kill_i (mem_kill),

        // EX/MEM
        .mem_valid_i         (mem_valid),
        .mem_pc_i            (mem_pc),
        .mem_instr_i         (mem_instr),
        .mem_fault_code_i    (mem_fault_code),
        .mem_rd_i            (mem_rd),
        .mem_write_rd_i      (mem_write_rd),
        .mem_ex_result_i     (mem_ex_result),
        .mem_kind_i          (mem_kind),
        .mem_size_i          (mem_size),
        .mem_unsigned_load_i (mem_unsigned_load),
        .mem_eff_addr_i      (mem_eff_addr),
        .mem_store_value_i   (mem_store_value),

        // data memory request
        .d_req_o   (d_req_o),
        .d_we_o    (d_we_o),
        .d_addr_o  (d_addr_o),
        .d_wdata_o (d_wdata_o),
        .d_wstrb_o (d_wstrb_o),

        // data memory response
        .d_done_i  (d_done_i),
        .d_err_i   (d_err_i),
        .d_rdata_i (d_rdata_i),

        // pipeline control
        .mem_wait_o             (mem_wait),
        .mem_final_fault_code_o (mem_final_fault_code),

        // registered MEM/WB
        .wb_valid_o      (wb_valid),
        .wb_pc_o         (wb_pc),
        .wb_instr_o      (wb_instr),
        .wb_fault_code_o (wb_fault_code),
        .wb_rd_o         (wb_rd),
        .wb_write_rd_o   (wb_write_rd),
        .wb_value_o      (wb_value)
    );


    assign pc_next = ex_taken ? ex_target : i_addr_o + 32'd4;

    // IF/ID register
    always_ff @(posedge clk_i) begin
        if (rst_i || halted || mem_fault) begin
            if_id <= '0;
        end
        else if (mem_wait) begin
            // hold IF/ID reg
            if_id <= if_id;
        end
        else if (ex_fault || ex_taken) begin
            if_id <= '0;
        end
        else if (!ex_load_use) begin
            if_id.valid     <= 1'b1;
            if_id.pc        <= i_addr_o;
            if_id.instr     <= i_instr_i;
            if_id.fetch_err <= i_err_i;
        end
    end


    // ID/EX register
    always_ff @(posedge clk_i) begin
        if (rst_i || halted || mem_fault) begin
            id_ex <= '0;
        end
        else if (mem_wait) begin
            // preserve WB values while EX is stalled
            if (wb_can_write && wb_rd == id_ex.dec.rs1) begin
                id_ex.rs1_value <= wb_value;
            end

            if (wb_can_write && wb_rd == id_ex.dec.rs2) begin
                id_ex.rs2_value <= wb_value;
            end
        end
        else if (ex_fault || ex_taken || ex_load_use) begin
            id_ex <= '0;
        end
        else begin
            id_ex.valid     <= if_id.valid;
            id_ex.pc        <= if_id.pc;
            id_ex.instr     <= if_id.instr;
            id_ex.fetch_err <= if_id.fetch_err;
            id_ex.dec       <= id_dec;

            // forward the WB value if it matches rs1
            // otherwise, use the value from the register file
            id_ex.rs1_value <= (wb_can_write && wb_rd == id_dec.rs1)
                ? wb_value : id_rs1_value;
            
            // smae logic for rs2
            id_ex.rs2_value <= (wb_can_write && wb_rd == id_dec.rs2)
                ? wb_value : id_rs2_value;
        end
    end


    // enable register writeback for a valid and no fault WB instruction
    assign wb_can_write = !rst_i &&
                          !fault_o &&
                          wb_valid &&
                          (wb_fault_code == 3'd0) &&
                          wb_write_rd &&
                          (wb_rd != 5'd0);


    // record the first fault at WB until reset
    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            fault_o      <= 1'b0;
            fault_code_o <= '0;
            fault_pc_o   <= '0;
        end
        else if (!fault_o && wb_valid && wb_fault_code != 3'd0) begin
            fault_o      <= 1'b1;
            fault_code_o <= wb_fault_code;
            fault_pc_o   <= wb_pc;
        end
    end


    // handle retire
    always_ff @(posedge clk_i) begin
        if (!rst_i && !fault_o && wb_valid && wb_fault_code == 3'd0) begin
            retire_valid_o <= 1'b1;
            retire_pc_o    <= wb_pc;
            retire_instr_o <= wb_instr;

            if (wb_can_write) begin
                retire_write_o <= 1'b1;
                retire_rd_o    <= wb_rd;
                retire_value_o <= wb_value;
            end
            else begin
                retire_write_o <= 1'b0;
                retire_rd_o    <= '0;
                retire_value_o <= '0;
            end
        end
        else begin
            retire_valid_o <= 1'b0;
            retire_pc_o    <= '0;
            retire_instr_o <= '0;
            retire_write_o <= 1'b0;
            retire_rd_o    <= '0;
            retire_value_o <= '0;
        end
    end


    // halt the pipeline on a recorded or pending WB fault
    assign halted = fault_o || (wb_valid && wb_fault_code != 3'd0);


endmodule
