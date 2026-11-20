module decode (
    /* verilator lint_off UNUSEDSIGNAL */
    input logic [31:0] instr_i,
    /* verilator lint_on UNUSEDSIGNAL */
    input  logic        eq_i,
    output logic        reg_write_o,
    output logic        alu_src_o,
    output logic [ 1:0] alu_ctrl_o,
    output logic [31:0] imm_op_o,
    output logic        pc_src_o
);

    logic [6:0] opcode;
    logic [2:0] funct3;
    assign opcode = instr_i[6:0];
    assign funct3 = instr_i[14:12];

    //localparam logic [6:0] OP_R_TYPE = 7'b0110011;
    localparam logic [6:0] OP_I_TYPE = 7'b0010011;
    localparam logic [6:0] OP_B_TYPE = 7'b1100011;

    logic imm_src;
    logic is_valid_instr;
    logic branch_ne;    // to identify bne

    // control
    always_comb begin
        // default values
        reg_write_o = 1'b0;
        alu_src_o = 1'b0;
        alu_ctrl_o = 2'b0;
        imm_src = 1'b0;
        is_valid_instr = 1'b0;
        branch_ne = 1'b0;

        case (opcode)
            /*
            OP_R_TYPE: begin
                case ({funct3, funct7})
                    {3'b000, 7'b0000000}: begin
                        // ADD
                    end

                    {3'b000, 7'b0100000}: begin
                        // SUB
                    end
                    // and more

                    default: ;
                endcase 
            end
            */

            OP_I_TYPE: begin
                case (funct3)
                    3'b000: begin
                        // ADDI
                        reg_write_o = 1'b1;
                        alu_src_o = 1'b1;
                        alu_ctrl_o = 2'b00;
                        imm_src = 1'b0;
                        is_valid_instr = 1'b1;
                    end

                    3'b010: begin
                        // SLTI
                    end
                    // and more

                    default: ;
                endcase
            end

            OP_B_TYPE: begin
                case (funct3)
                    3'b001: begin
                        branch_ne = 1'b1;
                        reg_write_o = 1'b0;
                        alu_src_o = 1'b0;
                        alu_ctrl_o = 2'b01;
                        imm_src = 1'b1;
                        is_valid_instr = 1'b1;
                    end

                    default: ;
                endcase
            end

            default: ;
        endcase

    end

    // sign extension
    always_comb begin
        // default value
        imm_op_o = 32'b0;

        if (is_valid_instr == 1'b1) begin
            case (imm_src)
                // I-type
                1'b0: begin
                    imm_op_o = {{20{instr_i[31]}}, instr_i[31:20]};
                end

                // B-type
                1'b1: begin
                    imm_op_o = {
                        {19{instr_i[31]}},
                        instr_i[31],
                        instr_i[7],
                        instr_i[30:25],
                        instr_i[11:8],
                        1'b0
                    };
                end
            endcase
        end
    end

    assign pc_src_o = branch_ne && !eq_i;

endmodule
