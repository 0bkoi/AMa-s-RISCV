// seg7 外设测试: iverilog -g2012 -o /tmp/seg7.vvp tests/seg7/seg7_tb.v rtl/perips/seg7.v && vvp /tmp/seg7.vvp
`timescale 1ns / 1ps
module seg7_tb;
    reg clk = 0, rst_n = 0;
    always #10 clk = ~clk;
    reg [31:0] addr, wdata;
    reg we, valid;
    wire ready, rvalid;
    wire [31:0] rdata;
    wire [7:0] seg0, seg1, an;
    seg7 dut (.clk(clk), .rst_n(rst_n), .addr_i(addr), .data_i(wdata), .sel_i(4'hF), .we_i(we),
              .data_o(rdata), .req_valid_i(valid), .req_ready_o(ready), .rsp_valid_o(rvalid), .rsp_ready_i(1'b1),
              .seg0(seg0), .seg1(seg1), .an(an));
    integer errors = 0;
    task wr(input [31:0] a, input [31:0] d);
        begin
            @(posedge clk); addr <= a; wdata <= d; we <= 1; valid <= 1;
            @(posedge clk); while (!ready) @(posedge clk);
            valid <= 0; we <= 0;
        end
    endtask
    // 等扫描到第 i 列并检查 (i=0: 左组最左, 右组最左)
    task check(input [1:0] i, input [7:0] l, input [7:0] r, input [127:0] name);
        begin
            while (an !== (8'h11 << i)) @(posedge clk);
            repeat (3) @(posedge clk);
            if (seg0 !== l || seg1 !== r) begin
                errors = errors + 1;
                $display("FAIL %0s col %0d: seg0=%b (want %b) seg1=%b (want %b)", name, i, seg0, l, seg1, r);
            end
        end
    endtask
    initial begin
        valid = 0; we = 0; addr = 0; wdata = 0;
        repeat (4) @(posedge clk); rst_n = 1;
        // 十六进制: 左到右 1 2 3 4 5 6 7 8
        wr(32'h0, 32'h12345678);
        check(0, 8'b0110_0000, 8'b1011_0110, "hex");  // 1 | 5
        check(1, 8'b1101_1010, 8'b1011_1110, "hex");  // 2 | 6
        check(3, 8'b0110_0110, 8'b1111_1110, "hex");  // 4 | 8
        // 小数点: 右数第 0 位 (最右)
        wr(32'h4, 32'h01);
        check(3, 8'b0110_0110, 8'b1111_1111, "dp");
        // 使能: 只亮最右
        wr(32'h8, 32'h01);
        check(0, 8'h00, 8'h00, "en");
        check(3, 8'h00, 8'b1111_1111, "en");
        // 十进制 + 去前导 0: 12345
        wr(32'h4, 32'h0); wr(32'h8, 32'hFF); wr(32'h0, 32'd12345); wr(32'hC, 32'b110);
        repeat (200) @(posedge clk);
        check(0, 8'h00, 8'b1101_1010, "dec");   // 左空 | 2
        check(3, 8'b0110_0000, 8'b1011_0110, "dec");  // 1 | 5
        // 十六进制 + 去前导 0: 0x1F -> 左边空, 最右两位 1 F
        wr(32'h0, 32'h1F); wr(32'hC, 32'b100);
        repeat (10) @(posedge clk);
        check(0, 8'h00, 8'h00, "hexblank");
        check(2, 8'h00, 8'b0110_0000, "hexblank");   // 左组第3个空 | 右组第3个 = 1
        check(3, 8'h00, 8'b1000_1110, "hexblank");   // F
        // 原始段码
        wr(32'hC, 32'b001); wr(32'h10, 32'h0000_00AA); wr(32'h14, 32'hBB00_0000);
        check(0, 8'hBB, 8'h00, "raw");
        check(3, 8'h00, 8'hAA, "raw");
        if (errors == 0) $display("seg7 PASS"); else $display("seg7 FAIL (%0d)", errors);
        $finish;
    end
    initial begin #50000000; $display("TIMEOUT"); $finish; end
endmodule
