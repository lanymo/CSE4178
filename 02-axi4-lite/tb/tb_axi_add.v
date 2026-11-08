`timescale 1ns / 1ps

module tb_axi_add;

    parameter DATA_WIDTH = 32;
    parameter ADDR_WIDTH = 6;

    // ============================================================
    // Clock / Reset
    // ============================================================

    reg S_AXI_ACLK;
    reg S_AXI_ARESETN;

    // ============================================================
    // Write Address Channel
    // ============================================================

    reg  [ADDR_WIDTH-1:0] S_AXI_AWADDR;
    reg  [2:0]            S_AXI_AWPROT;
    reg                   S_AXI_AWVALID;
    wire                  S_AXI_AWREADY;

    // ============================================================
    // Write Data Channel
    // ============================================================

    reg  [DATA_WIDTH-1:0] S_AXI_WDATA;
    reg  [DATA_WIDTH/8-1:0] S_AXI_WSTRB;
    reg                   S_AXI_WVALID;
    wire                  S_AXI_WREADY;

    // ============================================================
    // Write Response Channel
    // ============================================================

    wire [1:0] S_AXI_BRESP;
    wire       S_AXI_BVALID;
    reg        S_AXI_BREADY;

    // ============================================================
    // Read Address Channel
    // ============================================================

    reg  [ADDR_WIDTH-1:0] S_AXI_ARADDR;
    reg  [2:0]            S_AXI_ARPROT;
    reg                   S_AXI_ARVALID;
    wire                  S_AXI_ARREADY;

    // ============================================================
    // Read Data Channel
    // ============================================================

    wire [DATA_WIDTH-1:0] S_AXI_RDATA;
    wire [1:0]            S_AXI_RRESP;
    wire                  S_AXI_RVALID;
    reg                   S_AXI_RREADY;


    // ============================================================
    // Address Map
    // ============================================================

    localparam ADDR_A      = 6'h00;
    localparam ADDR_B      = 6'h04;
    localparam ADDR_RESULT = 6'h08;


    // ============================================================
    // DUT
    // ============================================================

    axi_add #(
        .C_S_AXI_DATA_WIDTH(DATA_WIDTH),
        .C_S_AXI_ADDR_WIDTH(ADDR_WIDTH)
    ) dut (
        .S_AXI_ACLK     (S_AXI_ACLK),
        .S_AXI_ARESETN  (S_AXI_ARESETN),

        .S_AXI_AWADDR   (S_AXI_AWADDR),
        .S_AXI_AWPROT   (S_AXI_AWPROT),
        .S_AXI_AWVALID  (S_AXI_AWVALID),
        .S_AXI_AWREADY  (S_AXI_AWREADY),

        .S_AXI_WDATA    (S_AXI_WDATA),
        .S_AXI_WSTRB    (S_AXI_WSTRB),
        .S_AXI_WVALID   (S_AXI_WVALID),
        .S_AXI_WREADY   (S_AXI_WREADY),

        .S_AXI_BRESP    (S_AXI_BRESP),
        .S_AXI_BVALID   (S_AXI_BVALID),
        .S_AXI_BREADY   (S_AXI_BREADY),

        .S_AXI_ARADDR   (S_AXI_ARADDR),
        .S_AXI_ARPROT   (S_AXI_ARPROT),
        .S_AXI_ARVALID  (S_AXI_ARVALID),
        .S_AXI_ARREADY  (S_AXI_ARREADY),

        .S_AXI_RDATA    (S_AXI_RDATA),
        .S_AXI_RRESP    (S_AXI_RRESP),
        .S_AXI_RVALID   (S_AXI_RVALID),
        .S_AXI_RREADY   (S_AXI_RREADY)
    );


    // ============================================================
    // Clock
    // ============================================================

    initial begin
        S_AXI_ACLK = 0;
        forever #5 S_AXI_ACLK = ~S_AXI_ACLK;
    end


    // ============================================================
    // AXI Write : AW First
    // ============================================================

    task axi_write_aw_first;
        input [ADDR_WIDTH-1:0] addr;
        input [DATA_WIDTH-1:0] data;

        begin
            // ---------------- AW ----------------
            @(negedge S_AXI_ACLK);

            S_AXI_AWADDR  = addr;
            S_AXI_AWVALID = 1'b1;

            while (!S_AXI_AWREADY)
                @(posedge S_AXI_ACLK);

            @(negedge S_AXI_ACLK);
            S_AXI_AWVALID = 1'b0;


            // ---------------- W ----------------
            @(negedge S_AXI_ACLK);

            S_AXI_WDATA  = data;
            S_AXI_WSTRB  = 4'b1111;
            S_AXI_WVALID = 1'b1;

            while (!S_AXI_WREADY)
                @(posedge S_AXI_ACLK);

            @(negedge S_AXI_ACLK);
            S_AXI_WVALID = 1'b0;


            // ---------------- B ----------------
            wait (S_AXI_BVALID == 1'b1);

            @(posedge S_AXI_ACLK);

            wait (S_AXI_BVALID == 1'b0);
        end
    endtask


    // ============================================================
    // AXI Write : W First
    // ============================================================

    task axi_write_w_first;
        input [ADDR_WIDTH-1:0] addr;
        input [DATA_WIDTH-1:0] data;

        begin
            // ---------------- W ----------------
            @(negedge S_AXI_ACLK);

            S_AXI_WDATA  = data;
            S_AXI_WSTRB  = 4'b1111;
            S_AXI_WVALID = 1'b1;

            while (!S_AXI_WREADY)
                @(posedge S_AXI_ACLK);

            @(negedge S_AXI_ACLK);
            S_AXI_WVALID = 1'b0;


            // ---------------- AW ----------------
            @(negedge S_AXI_ACLK);

            S_AXI_AWADDR  = addr;
            S_AXI_AWVALID = 1'b1;

            while (!S_AXI_AWREADY)
                @(posedge S_AXI_ACLK);

            @(negedge S_AXI_ACLK);
            S_AXI_AWVALID = 1'b0;


            // ---------------- B ----------------
            wait (S_AXI_BVALID == 1'b1);

            @(posedge S_AXI_ACLK);

            wait (S_AXI_BVALID == 1'b0);
        end
    endtask


    // ============================================================
    // AXI Read
    // ============================================================

    task axi_read;
        input  [ADDR_WIDTH-1:0] addr;
        output [DATA_WIDTH-1:0] data;

        begin
            // ---------------- AR ----------------
            @(negedge S_AXI_ACLK);

            S_AXI_ARADDR  = addr;
            S_AXI_ARVALID = 1'b1;

            while (!S_AXI_ARREADY)
                @(posedge S_AXI_ACLK);

            @(negedge S_AXI_ACLK);
            S_AXI_ARVALID = 1'b0;


            // ---------------- R ----------------
            wait (S_AXI_RVALID == 1'b1);

            data = S_AXI_RDATA;

            @(posedge S_AXI_ACLK);

            wait (S_AXI_RVALID == 1'b0);
        end
    endtask


    // ============================================================
    // Test
    // ============================================================

    reg [DATA_WIDTH-1:0] read_data;

    initial begin

        // --------------------------------------------------------
        // Initial Values
        // --------------------------------------------------------

        S_AXI_ARESETN = 1'b0;

        S_AXI_AWADDR  = 0;
        S_AXI_AWPROT  = 0;
        S_AXI_AWVALID = 0;

        S_AXI_WDATA   = 0;
        S_AXI_WSTRB   = 4'b1111;
        S_AXI_WVALID  = 0;

        S_AXI_BREADY  = 1'b1;

        S_AXI_ARADDR  = 0;
        S_AXI_ARPROT  = 0;
        S_AXI_ARVALID = 0;

        S_AXI_RREADY  = 1'b1;


        // --------------------------------------------------------
        // Reset
        // --------------------------------------------------------

        repeat (5)
            @(posedge S_AXI_ACLK);

        S_AXI_ARESETN = 1'b1;


        // --------------------------------------------------------
        // Write A = 2
        //
        // AW first
        // --------------------------------------------------------

        axi_write_aw_first(ADDR_A, 32'd2);


        // --------------------------------------------------------
        // Write B = 3
        //
        // W first
        // -> AW / W Channel이 독립적인지 확인
        // --------------------------------------------------------

        axi_write_w_first(ADDR_B, 32'd3);


        // --------------------------------------------------------
        // Read Result
        // --------------------------------------------------------

        axi_read(ADDR_RESULT, read_data);


        // --------------------------------------------------------
        // Check
        // --------------------------------------------------------

        if (read_data == 32'd5)
            $display("PASS : 2 + 3 = %0d", read_data);
        else
            $display("FAIL : Expected 5, Got %0d", read_data);


        #20;
        $finish;

    end

endmodule
