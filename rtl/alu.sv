`include "cpu_types.svh"

module alu #(
    parameter int DATA_WIDTH = 32
)(
    input  logic [DATA_WIDTH-1:0] src_a_i,
    input  logic [DATA_WIDTH-1:0] src_b_i,
    input  logic [3:0]            op_i,
    output logic [DATA_WIDTH-1:0] result_o
);
    always_comb begin
        result_o = '0;

        case (op_i)
            cpu_types::ALU_SUB: result_o = src_a_i - src_b_i;
            cpu_types::ALU_ADD: result_o = src_a_i + src_b_i;
            cpu_types::ALU_AND: result_o = src_a_i & src_b_i;
            cpu_types::ALU_OR:  result_o = src_a_i | src_b_i;
            cpu_types::ALU_XOR: result_o = src_a_i ^ src_b_i;
            cpu_types::ALU_SLL: result_o = src_a_i << src_b_i[4:0];
            cpu_types::ALU_SRL: result_o = src_a_i >> src_b_i[4:0];
            cpu_types::ALU_SRA: result_o = $signed(src_a_i) >>> src_b_i[4:0];
            cpu_types::ALU_SLT: result_o = ($signed(src_a_i) < $signed(src_b_i)) ? 1 : 0;
            cpu_types::ALU_SLTU: result_o = (src_a_i < src_b_i) ? 1 : 0;
            default: ;
        endcase
    end
endmodule
