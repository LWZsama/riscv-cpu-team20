module muldiv (
    input  logic [31:0] a_i,
    input  logic [31:0] b_i,
    input  logic [2:0]  op_i,
    output logic [31:0] result_o
);

    logic [63:0] unsigned_product;
    
    // MULH and MULHSU only use the upper half of each product
    // which will cause UNUSEDSIGNAL
    /* verilator lint_off UNUSEDSIGNAL */
    logic [63:0] signed_product;
    logic [63:0] mixed_product;
    /* verilator lint_on UNUSEDSIGNAL */

    assign unsigned_product = a_i * b_i;
    assign signed_product   = $signed(a_i) * $signed(b_i);
    assign mixed_product    = $signed(a_i) * $signed({1'b0, b_i});

    always_comb begin
        case (op_i)
            // MUL
            3'b000: begin
                result_o = unsigned_product[31:0];
            end
            
            // MULH
            3'b001: begin
                result_o = signed_product[63:32];
            end
            
            // MULHSU
            3'b010: begin
                result_o = mixed_product[63:32];
            end

            // MULHU
            3'b011: begin
                result_o = unsigned_product[63:32];
            end
            
            // DIV
            3'b100: begin
                if (b_i == 32'b0)
                    result_o = 32'hFFFFFFFF;
                else if (a_i == 32'h80000000 && b_i == 32'hFFFFFFFF)
                    result_o = 32'h80000000;
                else
                    result_o = $signed(a_i) / $signed(b_i);
            end

            // DIVU
            3'b101: begin
                if (b_i == 32'b0)
                    result_o = 32'hFFFFFFFF;
                else
                    result_o = a_i / b_i;
            end

            // REM
            3'b110: begin
                if (b_i == 32'b0)
                    result_o = a_i;
                else if (a_i == 32'h80000000 && b_i == 32'hFFFFFFFF)
                    result_o = 32'b0;
                else
                    result_o = $signed(a_i) % $signed(b_i);
            end

            // REMU
            3'b111: begin
                if (b_i == 32'b0)
                    result_o = a_i;
                else
                    result_o = a_i % b_i;
            end

            default: result_o = '0;
        endcase
    end

endmodule
