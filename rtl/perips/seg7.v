// 8 位数码管 (EGO1): 扫描和译码都在硬件里, C 只写寄存器, 写完立即返回。
//
// 地址 0x4000_5000, 寄存器 (32 位):
//   0x00 DATA   显示的数。每个 4 位对应一个数码管: [3:0] 是最右边, [31:28] 是最左边
//   0x04 DP     [7:0] 小数点, 第 n 位对应 DATA 的第 n 个 4 位 (bit0 = 最右边)
//   0x08 EN     [7:0] 位使能, 1 = 亮, 复位后 0xFF
//   0x0C CTRL   bit0 RAW   1 = 不译码, 段码直接来自 RAW_L / RAW_H
//               bit1 DEC   1 = DATA 当二进制数, 硬件转十进制 (0 ~ 99999999)
//               bit2 BLANK 1 = 高位的 0 不显示 (最右一位始终显示)
//   0x10 RAW_L  每字节是一个管的段码, byte0 = 最右边的管, 到 byte3
//   0x14 RAW_H  byte0 = 右数第 5 个管, 到 byte3 = 最左边
//        段码 {a,b,c,d,e,f,g,dp} 从 bit7 到 bit0, 1 = 亮
//
// 输出直接接板子: seg0/an[3:0] 是左边 4 个管, seg1/an[7:4] 是右边 4 个管,
// 两组同时扫描 (an[0] 是最左边, an[7] 是最右边), 全部高电平有效。
module seg7 (
    input wire clk,
    input wire rst_n,
    input wire [31:0] addr_i,
    input wire [31:0] data_i,
    input wire [3:0] sel_i,
    input wire we_i,
    output wire [31:0] data_o,
    input wire req_valid_i,
    output wire req_ready_o,
    output wire rsp_valid_o,
    input wire rsp_ready_i,

    output reg [7:0] seg0,
    output reg [7:0] seg1,
    output reg [7:0] an
);
    // ---------------- 总线 ----------------
    reg response_valid;
    reg [31:0] data_r;
    wire wen = we_i & req_valid_i & req_ready_o;
    wire ren = (~we_i) & req_valid_i & req_ready_o;
    assign req_ready_o = rst_n && (!response_valid || rsp_ready_i);
    assign rsp_valid_o = response_valid;
    assign data_o = data_r;

    reg [31:0] r_data, r_raw_l, r_raw_h;
    reg [7:0] r_dp, r_en;
    reg [2:0] r_ctrl;
    wire [2:0] off = addr_i[4:2];

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            r_data <= 0;
            r_dp <= 0;
            r_en <= 8'hFF;
            r_ctrl <= 0;
            r_raw_l <= 0;
            r_raw_h <= 0;
            response_valid <= 0;
            data_r <= 0;
        end else begin
            if (wen)
                case (off)
                    0: r_data <= data_i;
                    1: r_dp <= data_i[7:0];
                    2: r_en <= data_i[7:0];
                    3: r_ctrl <= data_i[2:0];
                    4: r_raw_l <= data_i;
                    5: r_raw_h <= data_i;
                    default: ;
                endcase
            if (response_valid && rsp_ready_i) response_valid <= 0;
            if (req_valid_i && req_ready_o) begin
                response_valid <= 1;
                data_r <= 0;
            end
            if (ren)
                case (off)
                    0: data_r <= r_data;
                    1: data_r <= {24'h0, r_dp};
                    2: data_r <= {24'h0, r_en};
                    3: data_r <= {29'h0, r_ctrl};
                    4: data_r <= r_raw_l;
                    5: data_r <= r_raw_h;
                    default: ;
                endcase
        end
    end

    wire ctl_raw = r_ctrl[0];
    wire ctl_dec = r_ctrl[1];
    wire ctl_blank = r_ctrl[2];

    // ---------------- 二进制转十进制 (逐位移位加 3, 27 拍转一次, 一直循环) ----------------
    reg [58:0] sh;
    reg [4:0] step;
    reg [31:0] bcd;
    integer ka, kb, kc;
    reg [31:0] adj;
    always @(*) begin
        for (ka = 0; ka < 8; ka = ka + 1) adj[4*ka+:4] = (sh[27+4*ka+:4] >= 4'd5) ? sh[27+4*ka+:4] + 4'd3 : sh[27+4*ka+:4];
    end
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            sh <= 0;
            step <= 0;
            bcd <= 0;
        end else if (step == 5'd27) begin
            bcd <= sh[58:27];
            sh <= {32'h0, r_data[26:0]};
            step <= 0;
        end else begin
            sh <= {adj, sh[26:0]} << 1;
            step <= step + 1'b1;
        end
    end

    // ---------------- 选要显示的 8 个 4 位数, 去掉高位 0 ----------------
    wire [31:0] src = ctl_dec ? bcd : r_data;
    reg [7:0] zero_above;  // zero_above[n] = 比 n 高的所有数字都是 0
    always @(*) begin
        zero_above[7] = 1'b1;
        for (kb = 6; kb >= 0; kb = kb - 1) zero_above[kb] = zero_above[kb+1] && (src[4*(kb+1)+:4] == 4'h0);
    end

    function [7:0] decode;
        input [3:0] d;
        case (d)
            4'h0: decode = 8'b1111_1100;
            4'h1: decode = 8'b0110_0000;
            4'h2: decode = 8'b1101_1010;
            4'h3: decode = 8'b1111_0010;
            4'h4: decode = 8'b0110_0110;
            4'h5: decode = 8'b1011_0110;
            4'h6: decode = 8'b1011_1110;
            4'h7: decode = 8'b1110_0000;
            4'h8: decode = 8'b1111_1110;
            4'h9: decode = 8'b1111_0110;
            4'hA: decode = 8'b1110_1110;
            4'hB: decode = 8'b0011_1110;
            4'hC: decode = 8'b1001_1100;
            4'hD: decode = 8'b0111_1010;
            4'hE: decode = 8'b1001_1110;
            default: decode = 8'b1000_1110;
        endcase
    endfunction

    // 每个管 (n = 0 最右) 的最终段码
    reg [7:0] code[0:7];
    reg [63:0] raw;
    always @(*) begin
        raw = {r_raw_h, r_raw_l};
        for (kc = 0; kc < 8; kc = kc + 1) begin
            if (ctl_raw) code[kc] = raw[8*kc+:8];
            else if (ctl_blank && kc != 0 && zero_above[kc] && src[4*kc+:4] == 4'h0) code[kc] = 8'h00;
            else code[kc] = decode(src[4*kc+:4]) | {7'b0, r_dp[kc]};
            if (!r_en[kc]) code[kc] = 8'h00;
        end
    end

    // ---------------- 扫描: 每 1 ms 换一列, 左右两组同时 ----------------
    reg [15:0] div;
    reg [1:0] idx;  // 0 = 每组最左边那个
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            div <= 0;
            idx <= 0;
        end else if (div == 16'd49999) begin
            div <= 0;
            idx <= idx + 1'b1;
        end else div <= div + 1'b1;
    end

    // 左组第 idx 个管 = 右数第 7-idx 个; 右组第 idx 个管 = 右数第 3-idx 个
    // 每列的头尾各留 10 us 全部熄灭, 段码只在位选全关时才换, 否则关断慢的那一位会拖尾 (鬼影)
    wire dead = (div < 16'd500) || (div >= 16'd49500);
    always @(posedge clk) begin
        an <= dead ? 8'h00 : (8'h11 << idx);
        seg0 <= code[3'd7-{1'b0, idx}];
        seg1 <= code[3'd3-{1'b0, idx}];
    end
endmodule
