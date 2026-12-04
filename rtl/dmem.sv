module dmem (
    input  logic        clk,
    input  logic        rst,
    input  logic        req_i,
    input  logic        we_i,
    input  logic [31:0] addr_i,
    input  logic [31:0] wdata_i,
    input  logic [3:0]  wstrb_i,
    output logic        done_o,
    output logic        err_o,
    output logic [31:0] rdata_o
);
    parameter int unsigned WAIT = 0;

    localparam int unsigned RAM_BYTES = 128 * 1024;
    logic [7:0] ram [0:RAM_BYTES-1];

    initial begin
        for (int i = 0 ; i < RAM_BYTES; i++)
            ram[i] = 8'h0;

        $readmemh("data.hex", ram, 32'h0001_0000);
    end

    assign done_o = (WAIT == 0) && req_i && !rst;
    assign err_o = (done_o && (addr_i[1:0] != 2'b00 || addr_i > 32'h0001_FFFC || (we_i && (wstrb_i == 4'b0))));
    assign rdata_o = done_o && !err_o && !we_i ? {ram[addr_i+3], ram[addr_i+2], ram[addr_i+1], ram[addr_i]} : 32'h0;

    always_ff @(posedge clk) begin
        if (done_o && !err_o && we_i) begin
            for (int lane = 0; lane < 4; lane++) begin
                if (wstrb_i[lane])
                    ram[addr_i+lane] <= wdata_i[8*lane +: 8];
            end
        end
    end
endmodule
