`define TRUE 1'b1
`define FALSE 1'b0
`default_nettype none

module transmit(
    input wire sysclk, phyclk, //fpga system clock and rmii phy clock at 50mhz
    input wire reset, //global reset signal active-low
    input wire inframe, //tells the tx module that the transmitter is in a frame
    input wire [1:0] mode,//mode (100base-t or 100base-tx)
    //8-bit input bus
    input wire [7:0] inbus,
    //input handshake? signals
    input wire datavalid,
    output wire datarecieved,
    output wire busy,
    //rmii signals
    output wire TX_EN,
    output wire [1:0] TXD
    //likely architecture i should use here is to use 2 fifos, one for rx, one for tx 
); 
//inframe and TX_EN are the same
// localparam IDLE = 3'b001, ADATA = 3'b010, RDATA = 3'b100; //(adata = accepting data)
localparam INIT = 2'b11;
//rdata = rejecting data
reg [7:0] inputreg, shiftregister;
assign TX_EN = inframe;
assign TXD = shiftregister[1:0];
wire [7:0] nextshiftregister = {2'b00, shiftregister[7:2]};
//input register is synchronous with the system clokc 
// reg [2:0] state, nextstate;
reg [1:0] counter;
wire [1:0] decrcounter = counter - 1;
assign datarecieved = counter[1];
wire ready = (~datarecieved)&datavalid;
wire reboot = (counter == 0)&inframe;
assign busy = (counter>0);
//when busy, the input register's value changes
//so to stay synchronous update the input register when the controller is busy or des
//sysclk owns the register
always@(posedge sysclk, negedge reset) begin
    if(!reset) inputreg <= 8'h00;
    // else begin
    //     if(ready) inputreg = inbus;
    // end
    else if(ready) inputreg <= inbus;
end
//phyclk owns the finite state machine
always@(posedge phyclk, negedge reset) begin
    if(!reset)begin
        shiftregister <= 8'h00;
    end 
    else if(!inframe)begin
        shiftregister <= 8'h00;
        counter <= 2'b00;
    end
    else begin
        counter <= decrcounter; 
        if(reboot) shiftregister <= inputreg;
        else begin
        //ideally it should just underflow but lets see
        shiftregister <= nextshiftregister;
        end
    end
end
endmodule