module decode (
    /* verilator lint_off UNUSEDSIGNAL */
    input logic [31:0] instr,
    /* verilator lint_on UNUSEDSIGNAL */
    input  logic        eq,
    output logic        reg_write,
    output logic        alu_src,
    output logic [ 1:0] alu_ctrl,
    output logic [31:0] imm_op,
    output logic        pc_src
);

    logic [6:0] opcode;
    logic [2:0] funct3;
    assign opcode = instr[6:0];
    assign funct3 = instr[14:12];

    //localparam logic [6:0] OP_R_TYPE = 7'b0110011;
    localparam logic [6:0] OP_I_TYPE = 7'b0010011;
    localparam logic [6:0] OP_B_TYPE = 7'b1100011;

    logic imm_src;
    logic is_valid_instr;
    logic branch_ne;    // to identify bne

    // control
    always_comb begin
        // default values
        reg_write = 1'b0;
        alu_src = 1'b0;
        alu_ctrl = 2'b0;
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
                        reg_write = 1'b1;
                        alu_src = 1'b1;
                        alu_ctrl = 2'b00;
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
                        reg_write = 1'b0;
                        alu_src = 1'b0;
                        alu_ctrl = 2'b01;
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
        imm_op = 32'b0;

        if (is_valid_instr == 1'b1) begin
            case (imm_src)
                // I-type
                1'b0: begin
                    imm_op = {{20{instr[31]}}, instr[31:20]};
                end

                // B-type
                1'b1: begin
                    imm_op = {
                        {19{instr[31]}},
                        instr[31],
                        instr[7],
                        instr[30:25],
                        instr[11:8],
                        1'b0
                    };
                end
            endcase
        end
    end

    assign pc_src = branch_ne && !eq;

endmodule
