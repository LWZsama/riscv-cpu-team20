module cache_array (
    input  logic         clk_i,
    input  logic         rst_i,
    input  logic [31:0]  addr_i,
    input  logic         touch_i,
    input  logic         store_i,
    input  logic         install_i,
    input  logic [31:0]  wdata_i,
    input  logic [3:0]   wstrb_i,
    input  logic [127:0] line_i,
    output logic         hit_o,
    output logic [31:0]  word_o
);
    localparam int SETS = 128;

    logic [20:0] tags [0:1][0:SETS-1];
    logic [3:0][31:0] lines [0:1][0:SETS-1];
    logic [1:0][SETS-1:0] valid;
    logic [SETS-1:0] next_way;

    logic [20:0] tag;
    logic [6:0]  set_idx;
    logic [1:0]  word_idx;
    logic        aligned;
    logic        hit0;
    logic        hit1;
    logic        hit_way;
    logic        install_way;

    assign tag = addr_i[31:11];
    assign set_idx = addr_i[10:4];
    assign word_idx = addr_i[3:2];
    assign aligned = (addr_i[1:0] == 2'b00);

    assign hit0 = aligned && valid[0][set_idx] && (tags[0][set_idx] == tag);
    assign hit1 = aligned && valid[1][set_idx] && (tags[1][set_idx] == tag);
    assign hit_o = hit0 || hit1;
    assign hit_way = !hit0;
    assign word_o = hit_o ? lines[hit_way][set_idx][word_idx] : 32'd0;

    always_comb begin
        if (!valid[0][set_idx])
            install_way = 1'b0;
        else if (!valid[1][set_idx])
            install_way = 1'b1;
        else
            install_way = next_way[set_idx];
    end

    always_ff @(posedge clk_i) begin 
        if (rst_i) begin
            valid <= '0;
            next_way <= '0;
        end
        else if (install_i && aligned) begin
            tags[install_way][set_idx] <= tag;
            lines[install_way][set_idx] <= line_i;
            valid[install_way][set_idx] <= 1'b1;
            next_way[set_idx] <= !install_way;
        end
        else if (store_i && hit_o) begin
            for (int lane = 0; lane < 4; lane++)
                if (wstrb_i[lane])
                    lines[hit_way][set_idx][word_idx][8 * lane +: 8] <= wdata_i[8 * lane +: 8];
            next_way[set_idx] <= !hit_way;
        end
        else if (touch_i && hit_o) 
            next_way[set_idx] <= !hit_way;
    end
endmodule
