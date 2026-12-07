module mac_int8 (
    input wire clk, rst, clear, in_valid,
    input wire signed [7:0] a, w,
    output reg signed [31:0] acc,
    output reg out_valid, overflow
);
    reg signed [15:0] prod;
    reg prod_valid;

    // Mở rộng dấu trước khi cộng để phát hiện tràn.
    wire signed [32:0] sum_ext =
        $signed({acc[31], acc}) +
        $signed({{17{prod[15]}}, prod});
    localparam signed [32:0] MAX32 = 33'sd2147483647;
    localparam signed [32:0] MIN32 = -33'sd2147483648;

    always @(posedge clk) begin
        if (rst || clear) begin
            prod <= 0; prod_valid <= 0;
            acc <= 0; out_valid <= 0; overflow <= 0;
        end else begin
            // Stage 1: lưu tích mới.
            prod_valid <= in_valid;
            if (in_valid) prod <= a * w;

            // Stage 2: cộng tích từ cạnh clock trước.
            out_valid <= prod_valid;
            overflow <= 0;
            if (prod_valid) begin
                overflow <= (sum_ext > MAX32) || (sum_ext < MIN32);
                if (sum_ext > MAX32)      acc <= MAX32[31:0];
                else if (sum_ext < MIN32) acc <= MIN32[31:0];
                else                     acc <= sum_ext[31:0];
            end
        end
    end
endmodule