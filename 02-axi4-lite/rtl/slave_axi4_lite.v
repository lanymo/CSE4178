`timescale 1ns / 1ps

module slave_axi4_lite #(
    parameter integer C_S_AXI_DATA_WIDTH = 32,
    parameter integer C_S_AXI_ADDR_WIDTH = 6
)(
    // ============================================================
    // User Logic Interface
    // ============================================================

    output reg  [C_S_AXI_DATA_WIDTH-1:0] reg_a,
    output reg  [C_S_AXI_DATA_WIDTH-1:0] reg_b,
    input  wire [C_S_AXI_DATA_WIDTH-1:0] result,

    // ============================================================
    // AXI4-Lite Interface
    // ============================================================

    input  wire                              S_AXI_ACLK,
    input  wire                              S_AXI_ARESETN,

    // Write Address Channel
    input  wire [C_S_AXI_ADDR_WIDTH-1:0]     S_AXI_AWADDR,
    input  wire [2:0]                        S_AXI_AWPROT,
    input  wire                              S_AXI_AWVALID,
    output wire                              S_AXI_AWREADY,

    // Write Data Channel
    input  wire [C_S_AXI_DATA_WIDTH-1:0]     S_AXI_WDATA,
    input  wire [(C_S_AXI_DATA_WIDTH/8)-1:0] S_AXI_WSTRB,
    input  wire                              S_AXI_WVALID,
    output wire                              S_AXI_WREADY,

    // Write Response Channel
    output wire [1:0]                        S_AXI_BRESP,
    output wire                              S_AXI_BVALID,
    input  wire                              S_AXI_BREADY,

    // Read Address Channel
    input  wire [C_S_AXI_ADDR_WIDTH-1:0]     S_AXI_ARADDR,
    input  wire [2:0]                        S_AXI_ARPROT,
    input  wire                              S_AXI_ARVALID,
    output wire                              S_AXI_ARREADY,

    // Read Data Channel
    output wire [C_S_AXI_DATA_WIDTH-1:0]     S_AXI_RDATA,
    output wire [1:0]                        S_AXI_RRESP,
    output wire                              S_AXI_RVALID,
    input  wire                              S_AXI_RREADY
);

    // ============================================================
    // Register Address Map
    // ============================================================

    localparam ADDR_A      = 0;
    localparam ADDR_B      = 4;
    localparam ADDR_RESULT = 8;


    // ============================================================
    // Write Transaction Internal Registers
    // ============================================================

    // AW Channel에서 받은 Write Address 저장
    reg [C_S_AXI_ADDR_WIDTH-1:0] awaddr_reg;
    reg                           awaddr_valid;

    // W Channel에서 받은 Write Data 저장
    reg [C_S_AXI_DATA_WIDTH-1:0] wdata_reg;
    reg                           wdata_valid;

    // B Channel
    reg axi_bvalid;


    // ============================================================
    // Read Transaction Internal Registers
    // ============================================================

    reg [C_S_AXI_DATA_WIDTH-1:0] axi_rdata;
    reg                           axi_rvalid;


    // ============================================================
    // Handshake Signals
    // ============================================================

    wire aw_hs;
    wire w_hs;
    wire b_hs;
    wire ar_hs;
    wire r_hs;

    // TODO #1: Handshake condition
    assign aw_hs = S_AXI_AWVALID && S_AXI_AWREADY;
    assign w_hs  = S_AXI_WVALID  && S_AXI_WREADY;
    assign b_hs  = S_AXI_BVALID  && S_AXI_BREADY;

    assign ar_hs = S_AXI_ARVALID && S_AXI_ARREADY;
    assign r_hs  = S_AXI_RVALID  && S_AXI_RREADY;


    // ============================================================
    // AXI Output Signals
    // ============================================================

    // ------------------------------------------------------------
    // AW / W
    // ------------------------------------------------------------

    // 아직 저장된 Write Address가 없고
    // 이전 Write Response 처리 중이 아니면 Address 수신 가능
    assign S_AXI_AWREADY =
        !awaddr_valid && !axi_bvalid;

    // 아직 저장된 Write Data가 없고
    // 이전 Write Response 처리 중이 아니면 Data 수신 가능
    assign S_AXI_WREADY =
        !wdata_valid && !axi_bvalid;


    // ------------------------------------------------------------
    // B
    // ------------------------------------------------------------

    assign S_AXI_BRESP  = 2'b00;     // OKAY
    assign S_AXI_BVALID = axi_bvalid;


    // ------------------------------------------------------------
    // AR / R
    // ------------------------------------------------------------

    // 이전 Read Data가 아직 남아있지 않을 때만
    // 새로운 Read Address 수신
    assign S_AXI_ARREADY = !axi_rvalid;

    assign S_AXI_RDATA  = axi_rdata;
    assign S_AXI_RRESP  = 2'b00;     // OKAY
    assign S_AXI_RVALID = axi_rvalid;


    // ============================================================
    // WRITE TRANSACTION
    // ============================================================

    always @(posedge S_AXI_ACLK) begin

        if (!S_AXI_ARESETN) begin

            awaddr_reg   <= {C_S_AXI_ADDR_WIDTH{1'b0}};
            awaddr_valid <= 1'b0;

            wdata_reg    <= {C_S_AXI_DATA_WIDTH{1'b0}};
            wdata_valid  <= 1'b0;

            reg_a        <= {C_S_AXI_DATA_WIDTH{1'b0}};
            reg_b        <= {C_S_AXI_DATA_WIDTH{1'b0}};

            axi_bvalid   <= 1'b0;

        end
        else begin

            // ====================================================
            // AW Channel
            // ====================================================

            if (aw_hs) begin
                awaddr_reg   <= S_AXI_AWADDR;
                awaddr_valid <= 1'b1;
            end


            // ====================================================
            // W Channel
            // ====================================================

            if (w_hs) begin
                wdata_reg   <= S_AXI_WDATA;
                wdata_valid <= 1'b1;
            end


            // ====================================================
            // Actual Register Write
            // ====================================================
            // TODO #2: Register write 조건 채우기
            // Write Address와 Write Data가 모두 수신된 경우
            if (awaddr_valid && wdata_valid && !axi_bvalid) begin

                case (awaddr_reg)

                    ADDR_A: begin
                        reg_a <= wdata_reg;
                    end

                    ADDR_B: begin
                        reg_b <= wdata_reg;
                    end

                    default: begin
                        // RESULT 등 Write를 지원하지 않는 주소
                    end

                endcase

                // 저장해둔 Address / Data 사용 완료
                awaddr_valid <= 1'b0;
                wdata_valid  <= 1'b0;

                // Write Response 생성
                axi_bvalid <= 1'b1;

            end


            // ====================================================
            // B Channel
            // ====================================================

            // Write Response Handshake 완료
            if (b_hs) begin
                axi_bvalid <= 1'b0;
            end

        end
    end


    // ============================================================
    // READ TRANSACTION
    // ============================================================

    always @(posedge S_AXI_ACLK) begin

        if (!S_AXI_ARESETN) begin

            axi_rdata  <= {C_S_AXI_DATA_WIDTH{1'b0}};
            axi_rvalid <= 1'b0;

        end
        else begin

            // ====================================================
            // AR Channel
            // ====================================================

            if (ar_hs) begin

                case (S_AXI_ARADDR)

                    // RESULT만 Read 가능
                    ADDR_RESULT: begin
                        axi_rdata <= result;
                    end

                    default: begin
                        axi_rdata <=
                            {C_S_AXI_DATA_WIDTH{1'b0}};
                    end

                endcase

                // RDATA / RRESP가 유효함
                axi_rvalid <= 1'b1;

            end


            // ====================================================
            // R Channel
            // ====================================================

            // Read Data Handshake 완료
            else if (r_hs) begin
                axi_rvalid <= 1'b0;
            end

        end
    end

endmodule