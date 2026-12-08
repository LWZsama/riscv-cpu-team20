module cache_bus (
    input  logic        clk_i,
    input  logic        rst_i,
    input  logic        req_i,
    input  logic        we_i,
    input  logic [31:0] addr_i,
    input  logic [31:0] wdata_i,
    input  logic [3:0]  wstrb_i,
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

    logic refill_active ;
    logic [31:0] line_base;
    logic [1:0] word_index;
    logic [127:0] refill_line;
    logic refill_ready;

    always_ff @(posedge clk_i) begin
        if (rst_i) begin
            refill_active <= 1'b0;
            line_base     <= '0;
            word_index <= '0;
            refill_ready <= 1'b0;
        end else if (refill_ready) begin
            // let controller accept completed line before starting another refill
            if (req_i)
                refill_ready <= 1'b0;
        end else if (!refill_active && req_i && !we_i) begin
            refill_active <= 1'b1;
            line_base     <= {addr_i[31:4], 4'b0000};
            word_index <= '0;
        end else if (ram_req_o && ram_done_i && !ram_err_i) begin
            refill_line[32 * word_index +: 32] <= ram_rdata_i;
            if (word_index == 2'd3) begin
                refill_active <= 1'b0;
                refill_ready  <= 1'b1;
            end else begin
                word_index <= word_index + 2'd1;
            end
        end
    end
    assign ram_req_o = refill_active && !rst_i;
    assign ram_addr_o = {line_base[31:4], word_index, 2'b00};
    assign done_o = refill_ready && !rst_i;
    assign err_o  = 1'b0;
    assign line_o = done_o ? refill_line : '0;
endmodule
