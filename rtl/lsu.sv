`include "cpu_types.svh"

module lsu (
    input  logic [31:0] eff_addr_i,
    input  logic [31:0] store_value_i,
    input  logic [31:0] read_word_i,
    input  logic [1:0]  mem_kind_i,
    input  logic [1:0]  size_i,
    input  logic        unsigned_load_i,
    output logic [31:0] word_addr_o,
    output logic [31:0] wdata_o,
    output logic [3:0]  wstrb_o,
    output logic [31:0] load_value_o,
    output logic        misaligned_o
);
    logic [4:0]  shift_amount;
    logic [7:0]  lane_byte;
    logic [15:0] lane_half;

    assign shift_amount = {eff_addr_i[1:0], 3'b000};

    // prepare the memory address and store data
    always_comb begin
        word_addr_o  = '0;
        wdata_o      = '0;
        wstrb_o      = '0;
        misaligned_o = 1'b0;

        if (mem_kind_i == cpu_types::MEM_LOAD ||
            mem_kind_i == cpu_types::MEM_STORE) begin
            
            word_addr_o = {eff_addr_i[31:2], 2'b00};

            case (size_i)
                cpu_types::SIZE_HALF: misaligned_o = eff_addr_i[0];
                cpu_types::SIZE_WORD: misaligned_o = |eff_addr_i[1:0];
                default: ;
            endcase

            if (!misaligned_o && mem_kind_i == cpu_types::MEM_STORE) begin
                case (size_i)
                    cpu_types::SIZE_BYTE: begin
                        wstrb_o = 4'b0001 << eff_addr_i[1:0];
                        wdata_o = {24'b0, store_value_i[7:0]} << shift_amount;
                    end

                    cpu_types::SIZE_HALF: begin
                        wstrb_o = 4'b0011 << eff_addr_i[1:0];
                        wdata_o = {16'b0, store_value_i[15:0]} << shift_amount;
                    end

                    cpu_types::SIZE_WORD: begin
                        wstrb_o = 4'b1111;
                        wdata_o = store_value_i;
                    end

                    default: ;
                endcase
            end
        end
    end

    // extract and extend the loaded data
    always_comb begin
        lane_byte = read_word_i[shift_amount +: 8];
        lane_half = read_word_i[shift_amount +: 16];

        load_value_o = '0;

        if (!misaligned_o && mem_kind_i == cpu_types::MEM_LOAD) begin
            case (size_i)
                cpu_types::SIZE_BYTE: begin
                    load_value_o = unsigned_load_i
                                   ? {24'b0, lane_byte}
                                   : {{24{lane_byte[7]}}, lane_byte};
                end

                cpu_types::SIZE_HALF: begin
                    load_value_o = unsigned_load_i
                                   ? {16'b0, lane_half}
                                   : {{16{lane_half[15]}}, lane_half};
                end

                cpu_types::SIZE_WORD: load_value_o = read_word_i;

                default: ;
            endcase
        end
    end
endmodule
