module alu #(
    parameter DATA_WIDTH = 32
) (
    input  logic [DATA_WIDTH-1:0] src_a_i,
    input  logic [DATA_WIDTH-1:0] src_b_i,
    input  logic [1:0]            alu_ctrl_i,
    output logic [DATA_WIDTH-1:0] alu_out_o,
    output logic                  eq_o
);
    always_comb begin
        alu_out_o = '0;
        eq_o = 1'b0;
        case (alu_ctrl_i)
            2'b00:   alu_out_o = src_a_i + src_b_i;
            2'b01:   eq_o = (src_a_i == src_b_i);
            default: ;
        endcase
    end
endmodule
