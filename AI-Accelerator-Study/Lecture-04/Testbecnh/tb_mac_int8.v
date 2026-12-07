`timescale 1ns / 1ps

module tb_mac_int8;

    reg clk;
    reg rst;
    reg clear;
    reg in_valid;
    reg signed [7:0] a, w;

    wire signed [31:0] acc;
    wire out_valid;
    wire overflow;

    // Device Under Test
    mac_int8 DUT (
        .clk(clk),
        .rst(rst),
        .clear(clear),
        .in_valid(in_valid),
        .a(a),
        .w(w),
        .acc(acc),
        .out_valid(out_valid),
        .overflow(overflow)
    );

    // Clock 100 MHz
    initial clk = 0;
    always #5 clk = ~clk;

    initial begin

        // Initialization
        rst = 1;
        clear = 0;
        in_valid = 0;
        a = 0;
        w = 0;

        #20;
        rst = 0;

        // Test 1: acc = 2 x 3 = 6
        in_valid = 1;
        a = 2;
        w = 3;

        // Test 2: acc = 6 - 20 = -14
        #10;
        a = -4;
        w = 5;

        // Test 3: acc = -14 + 16384 = 16370
        #10;
        a = -128;
        w = -128;

        // Test 4: Flush pipeline
        #10;
        in_valid = 0;

        // Test 5: Hold accumulator
        #20;

        // Test 6: Clear accumulator
        clear = 1;
        #10;
        clear = 0;

        // Test 7: acc = 7 x 4 = 28
        in_valid = 1;
        a = 7;
        w = 4;

        #10;
        in_valid = 0;

        #30;
        $finish;

    end

endmodule