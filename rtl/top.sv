module top #(
    DATA_WIDTH = 32,
    parameter bit          FULL_RV32I   = 1'b1,
    parameter bit          PIPELINED    = 1'b1,
    parameter bit          ENABLE_CACHE = 1'b1,
    parameter int unsigned RAM_WAIT     = 0,
    parameter bit          ENABLE_M     = 1'b0
) (
    input  logic                  clk,
    input  logic                  rst,
    input  logic                  trigger,
    output logic [DATA_WIDTH-1:0] a0
);

    logic [31:0] instr;
    logic [31:0] pc;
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
    logic        fetch_err;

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

    // address decoding
    logic trigger_sel;
    logic ram_sel;
    logic histogram_sel;
    logic cacheable_sel;

    // backing RAM request
    logic        ram_req;
    logic        ram_we;
    logic [31:0] ram_addr;
    logic [31:0] ram_wdata;
    logic [3:0]  ram_wstrb;

    // backing RAM response
    logic        ram_done;
    logic        ram_err;
    logic [31:0] ram_rdata;

    // cache to CPU response
    logic        cache_done;
    logic        cache_err;
    logic [31:0] cache_rdata;

    // cache stats
    logic [63:0] cache_hits   /* verilator public_flat_rd */ ;
    logic [63:0] cache_misses /* verilator public_flat_rd */ ;


    imem my_imem (
        .addr_i  (pc),
        .instr_o (instr),
        .err_o   (fetch_err)
    );

    dmem #(
        .WAIT (RAM_WAIT)
    ) u_dmem (
        .clk     (clk),
        .rst     (rst),
        .req_i   (ram_req),
        .we_i    (ram_we),
        .addr_i  (ram_addr),
        .wdata_i (ram_wdata),
        .wstrb_i (ram_wstrb),
        .done_o  (ram_done),
        .err_o   (ram_err),
        .rdata_o (ram_rdata)
    );

    generate
        if (PIPELINED) begin : gen_pipe
            cpu_pipe #(
                .ENABLE_M (ENABLE_M)
            ) my_cpu_pipe (
                .clk_i (clk),
                .rst_i (rst),

                .i_instr_i (instr),
                .i_err_i   (fetch_err),
                .i_addr_o  (pc),

                .d_req_o   (d_req),
                .d_we_o    (d_we),
                .d_addr_o  (d_addr),
                .d_wdata_o (d_wdata),
                .d_wstrb_o (d_wstrb),

                .d_done_i  (d_done),
                .d_err_i   (d_err),
                .d_rdata_i (d_rdata),

                .retire_valid_o (retire_valid),
                .retire_pc_o    (retire_pc),
                .retire_instr_o (retire_instr),
                .retire_write_o (retire_write),
                .retire_rd_o    (retire_rd),
                .retire_value_o (retire_value),

                .fault_o      (fault),
                .fault_code_o (fault_code),
                .fault_pc_o   (fault_pc),

                .a0_o (a0)
            );
        end
        else begin : gen_single    
            cpu_single #(
                .DATA_WIDTH (DATA_WIDTH),
                .FULL_RV32I (FULL_RV32I)
            ) my_cpu_single (
                .clk_i (clk),
                .rst_i (rst),

                .i_instr_i (instr),
                .i_err_i   (fetch_err),
                .i_addr_o  (pc),

                .d_req_o   (d_req),
                .d_we_o    (d_we),
                .d_addr_o  (d_addr),
                .d_wdata_o (d_wdata),
                .d_wstrb_o (d_wstrb),

                .d_done_i  (d_done),
                .d_err_i   (d_err),
                .d_rdata_i (d_rdata),

                .retire_valid_o (retire_valid),
                .retire_pc_o    (retire_pc),
                .retire_instr_o (retire_instr),
                .retire_write_o (retire_write),
                .retire_rd_o    (retire_rd),
                .retire_value_o (retire_value),

                .fault_o      (fault),
                .fault_code_o (fault_code),
                .fault_pc_o   (fault_pc),

                .a0_o (a0)
            );
        end
    endgenerate

    // decode the data memory address
    assign trigger_sel = (d_addr == 32'h00000000);

    assign histogram_sel = (d_addr >= 32'h00000100) &&
                           (d_addr <= 32'h000001FC);

    assign cacheable_sel = (d_addr >= 32'h00000200) &&
                           (d_addr <= 32'h0001FFFC);

    assign ram_sel = histogram_sel || cacheable_sel;


    generate
        if (PIPELINED && ENABLE_CACHE) begin : gen_cache
            // cache to RAM request
            logic        cache_ram_req;
            logic        cache_ram_we;
            logic [31:0] cache_ram_addr;
            logic [31:0] cache_ram_wdata;
            logic [3:0]  cache_ram_wstrb;
            
            dcache my_dcache (
                .clk_i (clk),
                .rst_i (rst),

                .d_req_i   (d_req && cacheable_sel),
                .d_we_i    (d_we),
                .d_addr_i  (d_addr),
                .d_wdata_i (d_wdata),
                .d_wstrb_i (d_wstrb),

                .d_done_o  (cache_done),
                .d_err_o   (cache_err),
                .d_rdata_o (cache_rdata),

                .ram_req_o   (cache_ram_req),
                .ram_we_o    (cache_ram_we),
                .ram_addr_o  (cache_ram_addr),
                .ram_wdata_o (cache_ram_wdata),
                .ram_wstrb_o (cache_ram_wstrb),

                .ram_done_i  (ram_done),
                .ram_err_i   (ram_err),
                .ram_rdata_i (ram_rdata),

                .cache_hits_o   (cache_hits),
                .cache_misses_o (cache_misses)
            );

            // select the RAM request source
            assign ram_req   = histogram_sel ? d_req   : cache_ram_req;
            assign ram_we    = histogram_sel ? d_we    : cache_ram_we;
            assign ram_addr  = histogram_sel ? d_addr  : cache_ram_addr;
            assign ram_wdata = histogram_sel ? d_wdata : cache_ram_wdata;
            assign ram_wstrb = histogram_sel ? d_wstrb : cache_ram_wstrb;
        end
        else begin : gen_no_cache
            // forward CPU requests directly to RAM
            assign ram_req   = d_req && ram_sel;
            assign ram_we    = d_we;
            assign ram_addr  = d_addr;
            assign ram_wdata = d_wdata;
            assign ram_wstrb = d_wstrb;

            assign cache_done   = 1'b0;
            assign cache_err    = 1'b0;
            assign cache_rdata  = '0;
            assign cache_hits   = '0;
            assign cache_misses = '0;
        end
    endgenerate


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
            else if (PIPELINED && ENABLE_CACHE && cacheable_sel) begin
                // forward the cache response
                d_done  = cache_done;
                d_err   = cache_err;
                d_rdata = cache_rdata;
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
            bus_read_valid  <= ram_req && ram_done && !ram_err && !ram_we;
            bus_write_valid <= ram_req && ram_done && !ram_err && ram_we;

            if (ram_req && ram_done && !ram_err && ram_we) begin
                bus_write_addr <= ram_addr;
                bus_write_strb <= ram_wstrb;
                bus_write_data <= ram_wdata;
            end
        end
    end

endmodule
