module alu #(
    parameter DATA_WIDTH = 32
) (
    input  logic [DATA_WIDTH-1:0] src_a,
    input  logic [DATA_WIDTH-1:0] src_b,
    input  logic [1:0]            alu_ctrl,
    output logic [DATA_WIDTH-1:0] alu_out,
    output logic                  eq
);
    always_comb begin
        alu_out = '0;
        eq = 1'b0;
        case (alu_ctrl)
            2'b00:   alu_out = src_a + src_b;
            2'b01:   eq = (src_a == src_b);
            default: ;
        endcase
    end
endmodule
