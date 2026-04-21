// RISCV32I CPU top module
// Minimal stub: immediately writes to 0x30004 to signal stop.

module cpu(
  input  wire                 clk_in,           // system clock signal
  input  wire                 rst_in,           // reset signal
  input  wire                 rdy_in,           // ready signal, pause cpu when low

  input  wire [ 7:0]          mem_din,          // data input bus
  output wire [ 7:0]          mem_dout,         // data output bus
  output wire [31:0]          mem_a,            // address bus (only 17:0 is used)
  output wire                 mem_wr,           // write/read signal (1 for write)
  
  input  wire                 io_buffer_full,   // 1 if uart buffer is full
  
  output wire [31:0]          dbgreg_dout       // cpu register output (debugging demo)
);

localparam [1:0]
  S_RESET      = 2'd0,
  S_STOP_WRITE = 2'd1,
  S_DONE       = 2'd2;

reg [1:0]  state;
reg [31:0] addr;
reg [7:0]  dout;
reg        wr;

assign mem_a    = addr;
assign mem_dout = dout;
assign mem_wr   = wr;
assign dbgreg_dout = 32'b0;

always @(posedge clk_in) begin
  if (rst_in) begin
    state <= S_RESET;
    addr  <= 32'b0;
    dout  <= 8'b0;
    wr    <= 1'b0;
  end else if (!rdy_in) begin
    state <= state;
    addr  <= addr;
    dout  <= dout;
    wr    <= wr;
  end else begin
    case (state)
      S_RESET: begin
        addr <= 32'h0003_0004; // I/O stop register
        dout <= 8'h00;
        wr   <= 1'b1;
        state <= S_STOP_WRITE;
      end
      S_STOP_WRITE: begin
        wr <= 1'b0;
        state <= S_DONE;
      end
      default: begin
        wr <= 1'b0;
        state <= S_DONE;
      end
    endcase
  end
end

endmodule
