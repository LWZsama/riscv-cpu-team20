module dcache (
    // clock and reset
    input logic clk_i,
    input logic rst_i,

    // CPU request
    input logic        d_req_i,
    input logic        d_we_i,
    input logic [31:0] d_addr_i,
    input logic [31:0] d_wdata_i,
    input logic [3:0]  d_wstrb_i,

    // CPU response
    output logic        d_done_o,
    output logic        d_err_o,
    output logic [31:0] d_rdata_o,

    // backing RAM request
    output logic        ram_req_o,
    output logic        ram_we_o,
    output logic [31:0] ram_addr_o,
    output logic [31:0] ram_wdata_o,
    output logic [3:0]  ram_wstrb_o,

    // backing RAM response
    input logic        ram_done_i,
    input logic        ram_err_i,
    input logic [31:0] ram_rdata_i,

    // cache stats
    output logic [63:0] cache_hits_o,
    output logic [63:0] cache_misses_o
);

    // cache array
    logic        array_hit;
    logic [31:0] array_rdata;
    logic        array_touch;
    logic        array_install;
    logic        array_store;

    // cache bus control and response
    logic         bus_req;
    logic         bus_done;
    logic         bus_err;
    logic [127:0] bus_line;


    cache_array my_cache_array (
        .clk_i (clk_i),
        .rst_i (rst_i),

        .addr_i    (d_addr_i),
        .touch_i   (array_touch),
        .store_i   (array_store),
        .install_i (array_install),

        .wdata_i (d_wdata_i),
        .wstrb_i (d_wstrb_i),
        .line_i  (bus_line),

        .hit_o  (array_hit),
        .word_o (array_rdata)
    );


    cache_bus my_cache_bus (
        .clk_i (clk_i),
        .rst_i (rst_i),

        .req_i   (bus_req),
        .we_i    (d_we_i),
        .addr_i  (d_addr_i),
        .wdata_i (d_wdata_i),
        .wstrb_i (d_wstrb_i),

        .done_o (bus_done),
        .err_o  (bus_err),
        .line_o (bus_line),

        .ram_req_o   (ram_req_o),
        .ram_we_o    (ram_we_o),
        .ram_addr_o  (ram_addr_o),
        .ram_wdata_o (ram_wdata_o),
        .ram_wstrb_o (ram_wstrb_o),

        .ram_done_i  (ram_done_i),
        .ram_err_i   (ram_err_i),
        .ram_rdata_i (ram_rdata_i)
    );


    // handle cache read requests
    always_comb begin
        d_done_o      = 1'b0;
        d_err_o       = 1'b0;
        d_rdata_o     = '0;
        array_touch   = 1'b0;
        array_install = 1'b0;
        array_store   = 1'b0;
        bus_req       = 1'b0;

        if (!rst_i && d_req_i && !d_we_i) begin
            if (array_hit) begin
                // read hit
                d_done_o    = 1'b1;
                d_rdata_o   = array_rdata;
                array_touch = 1'b1;
            end
            else begin
                // read miss
                bus_req = 1'b1;

                if (bus_done) begin
                    d_done_o = 1'b1;
                    d_err_o  = bus_err;

                    if (!bus_err) begin
                        // extract the 32-bit word from the cache line
                        // using address bits [3:2]
                        d_rdata_o     = bus_line[d_addr_i[3:2] * 32 +: 32];
                        array_install = 1'b1;
                    end
                end
            end
        end
        else if (!rst_i && d_req_i && d_we_i) begin
            // write-through
            bus_req = 1'b1;

            if (bus_done) begin
                d_done_o = 1'b1;
                d_err_o  = bus_err;

                if (!bus_err && array_hit) begin
                    array_store = 1'b1;
                end
            end
        end
    end

    // count cache hits and misses
    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            cache_hits_o   <= '0;
            cache_misses_o <= '0;
        end
        else if (d_req_i && d_done_o && !d_err_o) begin
            if (array_hit) begin
                cache_hits_o <= cache_hits_o + 64'd1;
            end
            else begin
                cache_misses_o <= cache_misses_o + 64'd1;
            end
        end
    end

endmodule
