`include "cpu_types.svh"

module decode (
    /* verilator lint_off UNUSEDSIGNAL */
    input  logic [31:0] instr_i,
    /* verilator lint_on UNUSEDSIGNAL */
    output logic        write_rd_o,
    output logic        src_b_imm_o,
    output logic [3:0]  alu_op_o,
    output logic [31:0] imm_o,
    output logic [3:0]  flow_o,
    output logic [4:0]  rs1_o,
    output logic [4:0]  rs2_o,
    output logic [4:0]  rd_o,
    output logic        illegal_o,
    output logic        use_rs1_o,
    output logic        use_rs2_o,
    output logic [2:0]  wb_sel_o,
    output logic        src_a_pc_o,
    output logic [1:0]  mem_kind_o,
    output logic [1:0]  size_o,
    output logic        unsigned_load_o
);

    logic [6:0] opcode;
    logic [2:0] funct3;
    logic [6:0] funct7;
    assign opcode = instr_i[6:0];
    assign funct3 = instr_i[14:12];
    assign funct7 = instr_i[31:25];

    // opcode groups
    localparam logic [6:0] OP_REG    = 7'b0110011;
    localparam logic [6:0] OP_IMM    = 7'b0010011;
    localparam logic [6:0] OP_BRANCH = 7'b1100011;
    localparam logic [6:0] OP_LUI    = 7'b0110111;
    localparam logic [6:0] OP_JAL    = 7'b1101111;
    localparam logic [6:0] OP_JALR   = 7'b1100111;
    localparam logic [6:0] OP_LOAD   = 7'b0000011;
    localparam logic [6:0] OP_STORE  = 7'b0100011;


    // control with sign extension
    always_comb begin
        // default values
        write_rd_o      = 1'b0;
        src_b_imm_o     = 1'b0;
        imm_o           = '0;
        flow_o          = cpu_types::BR_NONE;
        illegal_o       = 1'b1; // illegal by default
        rs1_o           = '0;
        rs2_o           = '0;
        rd_o            = '0;
        use_rs1_o       = 1'b0;
        use_rs2_o       = 1'b0;
        wb_sel_o        = cpu_types::WB_NONE;
        alu_op_o        = '0;
        src_a_pc_o      = 1'b0;
        mem_kind_o      = cpu_types::MEM_NONE;
        size_o          = '0;
        unsigned_load_o = 1'b0;

        case (opcode)
            OP_REG: begin
                case ({funct3, funct7})
                    {3'b000, 7'b0000000}: begin
                        // ADD
                        illegal_o  = 1'b0;
                        write_rd_o = 1'b1;
                        use_rs1_o  = 1'b1;
                        use_rs2_o  = 1'b1;
                        alu_op_o   = cpu_types::ALU_ADD;
                        wb_sel_o   = cpu_types::WB_ALU;
                    end

                    {3'b100, 7'b0000000}: begin
                        // XOR
                        illegal_o  = 1'b0;
                        write_rd_o = 1'b1;
                        use_rs1_o  = 1'b1;
                        use_rs2_o  = 1'b1;
                        alu_op_o   = cpu_types::ALU_XOR;
                        wb_sel_o   = cpu_types::WB_ALU;
                    end

                    default: ;
                endcase
            end


            OP_IMM: begin
                case (funct3)
                    3'b000: begin
                        // ADDI
                        write_rd_o  = 1'b1;
                        src_b_imm_o = 1'b1;
                        imm_o       = {{20{instr_i[31]}}, instr_i[31:20]};
                        illegal_o   = 1'b0;
                        use_rs1_o   = 1'b1;
                        use_rs2_o   = 1'b0;
                        wb_sel_o    = cpu_types::WB_ALU;
                        alu_op_o    = cpu_types::ALU_ADD;
                    end

                    3'b111: begin
                        // ANDI
                        write_rd_o  = 1'b1;
                        src_b_imm_o = 1'b1;
                        imm_o       = {{20{instr_i[31]}}, instr_i[31:20]};
                        illegal_o   = 1'b0;
                        use_rs1_o   = 1'b1;
                        use_rs2_o   = 1'b0;
                        wb_sel_o    = cpu_types::WB_ALU;
                        alu_op_o    = cpu_types::ALU_AND;
                    end

                    3'b101: begin
                        if (funct7 == 7'b0000000) begin
                            // SRLI
                            write_rd_o  = 1'b1;
                            src_b_imm_o = 1'b1;
                            imm_o       = {27'b0, instr_i[24:20]};
                            illegal_o   = 1'b0;
                            use_rs1_o   = 1'b1;
                            use_rs2_o   = 1'b0;
                            wb_sel_o    = cpu_types::WB_ALU;
                            alu_op_o    = cpu_types::ALU_SRL;
                        end
                    end

                    3'b010: begin
                        // SLTI
                    end
                    // and more

                    default: ;
                endcase
            end


            OP_BRANCH: begin
                case (funct3)
                    3'b001: begin
                        // BNE
                        flow_o      = cpu_types::BR_BNE;
                        write_rd_o  = 1'b0;
                        src_b_imm_o = 1'b0;
                        imm_o = {
                            {19{instr_i[31]}},
                            instr_i[31],
                            instr_i[7],
                            instr_i[30:25],
                            instr_i[11:8],
                            1'b0
                        };
                        illegal_o = 1'b0;
                        use_rs1_o = 1'b1;
                        use_rs2_o = 1'b1;
                        wb_sel_o  = cpu_types::WB_NONE;
                    end

                    default: ;
                endcase
            end


            OP_LUI: begin
                // LUI
                write_rd_o = 1'b1;
                imm_o      = {instr_i[31:12], 12'b0};
                illegal_o  = 1'b0;
                wb_sel_o   = cpu_types::WB_IMM;
            end


            OP_JAL: begin
                // JAL
                write_rd_o = 1'b1;
                illegal_o  = 1'b0;
                flow_o     = cpu_types::BR_JAL;
                wb_sel_o   = cpu_types::WB_LINK;

                imm_o = {
                    {11{instr_i[31]}},
                    instr_i[31],
                    instr_i[19:12],
                    instr_i[20],
                    instr_i[30:21],
                    1'b0
                };
            end

            OP_JALR: begin
                if (funct3 == 3'b000) begin
                    // JALR
                    write_rd_o = 1'b1;
                    illegal_o  = 1'b0;
                    use_rs1_o  = 1'b1;
                    flow_o     = cpu_types::BR_JALR;
                    wb_sel_o   = cpu_types::WB_LINK;
                    imm_o      = {{20{instr_i[31]}}, instr_i[31:20]};
                end
            end

            OP_LOAD: begin
                case (funct3)
                    3'b100: begin
                        // LBU
                        write_rd_o      = 1'b1;
                        src_b_imm_o     = 1'b1;
                        imm_o           = {{20{instr_i[31]}}, instr_i[31:20]};
                        illegal_o       = 1'b0;
                        use_rs1_o       = 1'b1;
                        wb_sel_o        = cpu_types::WB_MEM;
                        alu_op_o        = cpu_types::ALU_ADD;
                        mem_kind_o      = cpu_types::MEM_LOAD;
                        size_o          = cpu_types::SIZE_BYTE;
                        unsigned_load_o = 1'b1;
                    end

                    default: ;
                endcase
            end

            OP_STORE: begin
                case (funct3)
                    3'b000: begin
                        // SB
                        src_b_imm_o = 1'b1;
                        imm_o = {
                            {20{instr_i[31]}},
                            instr_i[31:25],
                            instr_i[11:7]
                        };
                        illegal_o  = 1'b0;
                        use_rs1_o  = 1'b1;
                        use_rs2_o  = 1'b1;
                        alu_op_o   = cpu_types::ALU_ADD;
                        mem_kind_o = cpu_types::MEM_STORE;
                        size_o     = cpu_types::SIZE_BYTE;
                    end

                    default: ;
                endcase
            end


            default: ;
        endcase

        if (!illegal_o) begin
            rs1_o = instr_i[19:15];
            rs2_o = instr_i[24:20];
            rd_o  = instr_i[11:7];
        end

    end

endmodule
