`include "cpu_types.svh"

module datapath (
    input  logic [31:0] pc_i,
    input  logic [31:0] rs1_value_i,
    input  logic [31:0] rs2_value_i,
    input  logic [31:0] imm_i,
    input  logic [31:0] load_value_i,
    input  logic        src_a_pc_i,
    input  logic        src_b_imm_i,
    input  logic [3:0]  alu_op_i,
    input  logic [2:0]  wb_sel_i,
    output logic [31:0] alu_result_o,
    output logic [31:0] wb_value_o
);
    logic [31:0] src_a;
    logic [31:0] src_b;


    mux src_a1 (.in0_i(rs1_value_i), .in1_i(pc_i), .sel_i(src_a_pc_i), .out_o(src_a));

    mux src_b1 (.in0_i(rs2_value_i), .in1_i(imm_i), .sel_i(src_b_imm_i), .out_o(src_b));

    alu alu1   (.src_a_i(src_a), .src_b_i(src_b), .op_i(alu_op_i), .result_o(alu_result_o));

    always_comb begin
        wb_value_o = '0;

        case (wb_sel_i)
            cpu_types::WB_ALU:  wb_value_o = alu_result_o;
            cpu_types::WB_IMM:  wb_value_o = imm_i;
            cpu_types::WB_MEM:  wb_value_o = load_value_i;
            cpu_types::WB_LINK: wb_value_o = pc_i + 32'd4;
            default: ;
        endcase
    end

endmodule
