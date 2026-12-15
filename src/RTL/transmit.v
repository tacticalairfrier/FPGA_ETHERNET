`define TRUE 1'b1
`define FALSE 1'b0

module transmit(
    input wire sysclk, phyclk, //fpga system clock and rmii phy clock at 50mhz
    input wire duplex, //duplex select true means full
    input wire [1:0] mode,//mode (100base-t or 100base-tx)
    //fifo control signals
    
    //rmii signals
    output wire TX_EN,
    output wire [1:0] TXD,
    //likely architecture i should use here is to use 2 fifos, one for rx, one for tx 
); 
endmodule