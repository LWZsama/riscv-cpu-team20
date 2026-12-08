`ifndef CPU_TYPES_SVH
`define CPU_TYPES_SVH

package cpu_types;
    /* verilator lint_off UNUSEDPARAM */

    // ALU operations
    localparam logic [3:0] ALU_ADD  = 4'd0;
    localparam logic [3:0] ALU_SUB  = 4'd1;
    localparam logic [3:0] ALU_AND  = 4'd2;
    localparam logic [3:0] ALU_OR   = 4'd3;
    localparam logic [3:0] ALU_XOR  = 4'd4;
    localparam logic [3:0] ALU_SLL  = 4'd5;
    localparam logic [3:0] ALU_SRL  = 4'd6;
    localparam logic [3:0] ALU_SRA  = 4'd7;
    localparam logic [3:0] ALU_SLT  = 4'd8;
    localparam logic [3:0] ALU_SLTU = 4'd9;

    // branch types
    localparam logic [3:0] BR_NONE = 4'd0;
    localparam logic [3:0] BR_BNE  = 4'd1;
    localparam logic [3:0] BR_JAL  = 4'd2;
    localparam logic [3:0] BR_JALR = 4'd3;
    localparam logic [3:0] BR_BEQ  = 4'd4;
    localparam logic [3:0] BR_BLT  = 4'd5;
    localparam logic [3:0] BR_BGE  = 4'd6;
    localparam logic [3:0] BR_BLTU = 4'd7;
    localparam logic [3:0] BR_BGEU = 4'd8;

    // writeback sources
    localparam logic [2:0] WB_NONE   = 3'd0;
    localparam logic [2:0] WB_ALU    = 3'd1;
    localparam logic [2:0] WB_IMM    = 3'd2;
    localparam logic [2:0] WB_MEM    = 3'd3;
    localparam logic [2:0] WB_LINK   = 3'd4;
    localparam logic [2:0] WB_MULDIV = 3'd5;

    // memory operations
    localparam logic [1:0] MEM_NONE  = 2'd0;
    localparam logic [1:0] MEM_LOAD  = 2'd1;
    localparam logic [1:0] MEM_STORE = 2'd2;

    // memory access sizes
    localparam logic [1:0] SIZE_BYTE = 2'd0;
    localparam logic [1:0] SIZE_HALF = 2'd1;
    localparam logic [1:0] SIZE_WORD = 2'd2;

    /* verilator lint_on UNUSEDPARAM */

    typedef struct packed {
        // register addresses, 5-bit, x0...x31
        // extracted from instruction fields regardless of whether they are used
        logic [4:0] rs1;
        logic [4:0] rs2;
        logic [4:0] rd;


        // register usage and instruction validity
        // use_rs1/use_rs2: whether the instruction reads each source register
        // write_rd: whether the instruction writes a destination register
        //           Actual writeback also requires rd != 0.
        // illegal: unsupported or invalid instruction encoding
        logic use_rs1;
        logic use_rs2;
        logic write_rd;
        logic illegal;


        // sign or zero extended 32-bit immediate value
        // its encoding depends on the instruction type (I/S/B/U/J)
        logic [31:0] imm;


        // ALU operation (ALU_*)
        // selects the arithmetic, logical, shift, or comparison operation
        logic [3:0] alu_op;


        // ALU operand selection
        // src_a_pc: 0 = rs1 value, 1 = current PC
        // src_b_imm: 0 = rs2 value, 1 = immediate
        logic src_a_pc;
        logic src_b_imm;


        // control flow type (BR_*)
        // BR_NONE: sequential execution (PC + 4)
        logic [3:0] flow;


        // register writeback data source (WB_*)
        // selects ALU result, immediate, memory load, or PC + 4
        // this does not enable writeback, which is controled by write_rd separately
        logic [2:0] wb_sel;


        // data memory operation (MEM_*) and access width (SIZE_*)
        // mem_kind: NONE = no access, LOAD = read, STORE = write
        // size: BYTE = 8-bit, HALF = 16-bit, WORD = 32-bit
        // these fields are independent, eg. MEM_LOAD + SIZE_BYTE = LB/LBU
        logic [1:0] mem_kind;
        logic [1:0] size;


        // load extension mode
        // 0 = sign-extend (LB/LH), 1 = zero-extend (LBU/LHU)
        logic unsigned_load;

    } decode_t;

endpackage

`endif
