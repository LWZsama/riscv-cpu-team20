`include "cpu_types.svh"

module branch_unit (
    input logic [31:0] pc_i,
    input logic [31:0] rs1_value_i,
    input logic [31:0] rs2_value_i,
    input logic [31:0] imm_i,
    input logic [3:0]  flow_i,

    output logic [31:0] target_o,
    output logic        taken_o,
    output logic        misaligned_o
);

    always_comb begin
        // default values
        taken_o  = 1'b0;
        target_o = pc_i + 32'd4;

        case (flow_i)
            cpu_types::BR_BNE: begin
                if (rs1_value_i != rs2_value_i) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end

            cpu_types::BR_JAL: begin
                taken_o  = 1'b1;
                target_o = pc_i + imm_i;
            end

            cpu_types::BR_JALR: begin
                taken_o  = 1'b1;
                target_o = (rs1_value_i + imm_i) &
                           {{31{1'b1}}, 1'b0};
            end

            cpu_types::BR_BEQ: begin
                if (rs1_value_i == rs2_value_i) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end

            cpu_types::BR_BLT: begin
                if ($signed(rs1_value_i) < $signed(rs2_value_i)) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end

            cpu_types::BR_BGE: begin
                if ($signed(rs1_value_i) >= $signed(rs2_value_i)) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end

            cpu_types::BR_BLTU: begin
                if (rs1_value_i < rs2_value_i) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end

            cpu_types::BR_BGEU: begin
                if (rs1_value_i >= rs2_value_i) begin
                    taken_o  = 1'b1;
                    target_o = pc_i + imm_i;
                end
            end


            default: ;
        endcase

        // check selected target alignment
        misaligned_o = (target_o[1:0] != 2'b00);
    end

endmodule
