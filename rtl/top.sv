`include "cpu_types.svh"

module top #(
    DATA_WIDTH = 32,
    parameter bit FULL_RV32I = 1'b1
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
    logic [3:0]  flow;
    logic [4:0]  rs1;
    logic [4:0]  rs2;
    logic [4:0]  rd;
    logic [31:0] pc;
    logic        illegal;
    logic        retire_valid    /* verilator public_flat_rd */ ;
    logic [31:0] retire_pc       /* verilator public_flat_rd */ ;
    logic [31:0] retire_instr    /* verilator public_flat_rd */ ;
    logic        retire_write    /* verilator public_flat_rd */ ;
    logic [4:0]  retire_rd       /* verilator public_flat_rd */ ;
    logic [31:0] retire_value    /* verilator public_flat_rd */ ;
    logic        fault           /* verilator public_flat_rd */ ;
    logic        bus_read_valid  /* verilator public_flat_rd */ ;
    logic        bus_write_valid /* verilator public_flat_rd */ ;
    logic [31:0] bus_write_addr  /* verilator public_flat_rd */ ;
    logic [3:0]  bus_write_strb  /* verilator public_flat_rd */ ;
    logic [31:0] bus_write_data  /* verilator public_flat_rd */ ;
    

    // fault code = 1: instruction fetch error
    //              2: branch target misaligned
    //              3: illegal Instruction
    //              4: data address misaligned
    //              5: data memory access error

    logic [2:0]  fault_code /* verilator public_flat_rd */ ;
    logic [31:0] fault_pc   /* verilator public_flat_rd */ ;
    
    logic        can_commit;
    logic [31:0] rs1_value;
    logic [31:0] rs2_value;
    logic        branch_misaligned;
    logic        branch_fault;

    logic [3:0]  alu_op;
    logic [2:0]  wb_sel;
    logic        src_a_pc;
    logic [31:0] wb_value;

    logic [31:0] next_pc;
    logic        fetch_err;

    /* verilator lint_off UNUSEDSIGNAL */
    /* verilator lint_off UNDRIVEN */

    // memory operation control
    logic [1:0] mem_kind;
    logic [1:0] size;
    logic       unsigned_load;

    // LSU
    logic [31:0] eff_addr;
    logic [31:0] load_value;
    logic        lsu_misaligned;

    // data memory request
    logic        d_req;
    logic        d_we;
    logic [31:0] d_addr;
    logic [31:0] d_wdata;
    logic [3:0]  d_wstrb;

    // data memory response
    logic        d_done;
    logic        d_err;
    logic [31:0] d_rdata;

    /* verilator lint_on UNUSEDSIGNAL */

    // address decoding
    logic trigger_sel;
    logic ram_sel;
    logic ram_req;

    // backing RAM response
    logic        ram_done;
    logic        ram_err;
    logic [31:0] ram_rdata;

    logic is_mem_instr;

/* verilator lint_on UNDRIVEN */

    pc my_pc (
        .clk_i     (clk),
        .rst_i     (rst),
        .en_i      (can_commit),
        .pc_next_i (next_pc),
        .pc_o      (pc)
    );

    imem my_imem (
        .addr_i  (pc),
        .instr_o (instr),
        .err_o   (fetch_err)
    );

    dmem u_dmem (
        .clk     (clk),
        .rst     (rst),
        .req_i   (ram_req),
        .we_i    (d_we),
        .addr_i  (d_addr),
        .wdata_i (d_wdata),
        .wstrb_i (d_wstrb),
        .done_o  (ram_done),
        .err_o   (ram_err),
        .rdata_o (ram_rdata)
    );

    decode #(
        .FULL_RV32I (FULL_RV32I)
    ) my_decode (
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
        /* verilator lint_on PINCONNECTEMPTY */
        .wb_sel_o        (wb_sel),
        .alu_op_o        (alu_op),
        .src_a_pc_o      (src_a_pc),
        .mem_kind_o      (mem_kind),
        .size_o          (size),
        .unsigned_load_o (unsigned_load)
    );

    branch_unit my_branch_unit (
        .pc_i         (pc),
        .rs1_value_i  (rs1_value),
        .rs2_value_i  (rs2_value),
        .imm_i        (imm_op),
        .flow_i       (flow),
        .taken_o      (pc_src),
        .target_o     (next_pc),
        .misaligned_o (branch_misaligned)
    );

    reg_file #(.DATA_WIDTH(DATA_WIDTH)) my_reg_file (
        .clk_i       (clk),
        .rst_i       (rst),
        .reg_write_i (reg_write && can_commit),
        .a1_i        (rs1),
        .a2_i        (rs2),
        .a3_i        (rd),
        .wd3_i       (wb_value),
        .rd1_o       (rs1_value),
        .rd2_o       (rs2_value),
        .a0_o        (a0)
    );

    datapath my_datapath (
        .pc_i         (pc),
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
        .eff_addr_i     (eff_addr),
        .store_value_i  (rs2_value),
        .read_word_i    (d_rdata),
        .mem_kind_i     (mem_kind),
        .size_i         (size),
        .unsigned_load_i(unsigned_load),
        .word_addr_o    (d_addr),
        .wdata_o        (d_wdata),
        .wstrb_o        (d_wstrb),
        .load_value_o   (load_value),
        .misaligned_o   (lsu_misaligned)
    );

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
                retire_value <= wb_value;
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
        else if (!fault) begin
            if (fetch_err) begin
                fault      <= 1'b1;
                fault_code <= 3'd1;
                fault_pc   <= pc;
            end
            else if (branch_fault) begin
                fault      <= 1'b1;
                fault_code <= 3'd2;
                fault_pc   <= pc;
            end
            else if (illegal) begin
                fault      <= 1'b1;
                fault_code <= 3'd3;
                fault_pc   <= pc;
            end
            else if (is_mem_instr && lsu_misaligned) begin
                fault      <= 1'b1;
                fault_code <= 3'd4;
                fault_pc   <= pc;
            end
            else if (d_req && d_done && d_err) begin
                fault      <= 1'b1;
                fault_code <= 3'd5;
                fault_pc   <= pc;
            end
        end
    end

    assign is_mem_instr = (mem_kind == cpu_types::MEM_LOAD ||
                           mem_kind == cpu_types::MEM_STORE);

    assign can_commit = !rst &&
                        !fault &&
                        !illegal &&
                        !branch_fault &&
                        !fetch_err &&
                        (!is_mem_instr || (d_req && d_done && !d_err));
    
    assign branch_fault = pc_src && branch_misaligned;

    // select the write direction for store instructions
    assign d_we = (mem_kind == cpu_types::MEM_STORE);

    // issue a data memory request only for a valid load or store
    assign d_req = (mem_kind == cpu_types::MEM_LOAD ||
                    mem_kind == cpu_types::MEM_STORE) &&
                    !rst &&
                    !fault &&
                    !fetch_err &&
                    !illegal &&
                    !branch_fault &&
                    !lsu_misaligned;

    // decode the data memory address
    assign trigger_sel = (d_addr == 32'h00000000);

    assign ram_sel = (d_addr >= 32'h00000100) &&
                     (d_addr <= 32'h0001FFFC);

    // forward valid RAM requests to the backing memory
    assign ram_req = d_req && ram_sel;


    // select the response from the addressed device
    always_comb begin
        d_done  = 1'b0;
        d_err   = 1'b0;
        d_rdata = '0;

        if (d_req) begin
            if (trigger_sel) begin
                d_done = 1'b1;

                if (d_we)
                    d_err = 1'b1;
                else
                    d_rdata = {31'b0, trigger};
            end
            else if (ram_sel) begin
                // forward the backing RAM response
                d_done  = ram_done;
                d_err   = ram_err;
                d_rdata = ram_rdata;
            end
            else begin
                // reject reserved or out-of-range addresses
                d_done = 1'b1;
                d_err  = 1'b1;
            end
        end
    end

    // record successful RAM accesses
    always_ff @(posedge clk) begin
        if (rst) begin
            bus_read_valid  <= 1'b0;
            bus_write_valid <= 1'b0;
            bus_write_addr  <= '0;
            bus_write_strb  <= '0;
            bus_write_data  <= '0;
        end
        else begin
            bus_read_valid  <= ram_req && ram_done && !ram_err && !d_we;
            bus_write_valid <= ram_req && ram_done && !ram_err && d_we;

            if (ram_req && ram_done && !ram_err && d_we) begin
                bus_write_addr <= d_addr;
                bus_write_strb <= d_wstrb;
                bus_write_data <= d_wdata;
            end
        end
    end

endmodule
