module cache_bus (
    input logic        clk_i,
    input logic        rst_i,
    input logic        req_i,
    input logic        we_i,
    input logic [31:0] addr_i,
    input logic [31:0] wdata_i,
    input logic [3:0]  wstrb_i,
    input logic        ram_done_i,
    input logic        ram_err_i,
    input logic [31:0] ram_rdata_i,

    output logic         done_o,
    output logic         err_o,
    output logic [127:0] line_o,

    output logic        ram_req_o,
    output logic        ram_we_o,
    output logic [31:0] ram_addr_o,
    output logic [31:0] ram_wdata_o,
    output logic [3:0]  ram_wstrb_o
);

    logic         refill_active ;
    logic [27:0]  line_base;
    logic [1:0]   word_index;
    logic [127:0] refill_line;
    logic         refill_ready;
    logic         refill_error;
    logic         store_req;

    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            refill_active <= 1'b0;
            line_base     <= '0;
            word_index    <= '0;
            refill_ready  <= 1'b0;
            refill_error  <= 1'b0;
        end else if (refill_ready) begin
            if (req_i)
                refill_ready <= 1'b0;
        end else if (!refill_active && req_i && !we_i) begin
            refill_active <= 1'b1;
            line_base     <= addr_i[31:4];
            word_index    <= '0;
            refill_error  <= 1'b0;
        end else if (refill_active && ram_done_i) begin
            if (ram_err_i) begin
                refill_active <= 1'b0;
                refill_ready  <= 1'b1;
                refill_error  <= 1'b1;
            end else begin
                refill_line[32 * word_index +: 32] <= ram_rdata_i;
                if (word_index == 2'd3) begin
                    refill_active <= 1'b0;
                    refill_ready  <= 1'b1;
                end else begin
                    word_index <= word_index + 2'd1;
                end
            end
        end
    end
    assign done_o      = (refill_ready && !rst_i) || (store_req && ram_done_i);
    assign err_o       = (refill_ready && !rst_i && refill_error) || (store_req && ram_done_i && ram_err_i);
    assign line_o      = (refill_ready && !rst_i && !refill_error) ? refill_line : '0;
    assign store_req   = req_i && we_i && !rst_i && !refill_active && !refill_ready;
    assign ram_req_o   = (refill_active && !rst_i) || store_req;
    assign ram_we_o    = store_req;
    assign ram_addr_o = store_req ? addr_i : {line_base, word_index, 2'b00};
    assign ram_wdata_o = store_req ? wdata_i : '0;
    assign ram_wstrb_o = store_req ? wstrb_i : '0;
endmodule
