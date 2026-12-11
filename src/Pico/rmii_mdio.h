#ifndef RMII_MDIO_H_
#define RMII_MDIO_H_

#define MDIO 20
#define MDC 21

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "pico/stdlib.h"


//structs for data types inside the program 
// struct fields {
//     uint16_t bitmask;
//     uint16_t timeout;
//     uint8_t readback; //0 for no readback 1 for read 2 for readback
//     uint8_t address;
//     bool sr; //set reset boolean operator 1 for set 0 for reset
//     bool write;
// };
// typedef struct fields fields;
//valid tokens
static char* specialtoks[] = { "pcr", "slm", "sps", "atn",
                            "imo", "ratn", "dpx", "cot",
                            "rfd", "pao", "cls", "cja",
                            "psr", "cnp", "rmf", "sls",
                            "ieee", "rpa", "r6a", "mode",
                            "datn", "4b5", "rsi", "sde",
                            "dbs", "dbc" };
//command tokens
static char* commandtok[] = { "raww", "rawr", "spc", "reset", "powerdown", "powerup", "powercycle", "help" };
//flag tokens 
static char* flagtok[] = { "-r", "-rb", "-0", "-1", "-2", "-3", "-set", "-reset" };


//fxn prototypes
static inline void smi_init(void);
static inline void delay_1us(void);
static inline void sendbit(bool tosend);
static inline void MDIO_WRITE_CYCLE(uint8_t opcode, uint16_t data);
static inline void switchdirINMDIO(void);
static inline void DONTswitchdirINMDIO(void);
static inline void printhelp(void);
static inline void powercycle(uint16_t time_ms);
static inline void rawrite(uint16_t bitmask, uint8_t address, uint8_t flags);
static inline bool getbit(void);
static inline bool parsestring(char* cmdword); //function returns true if worked
static inline bool spc_pcr(void);
static inline bool spc_slm(bool sr);
static inline bool spc_sps(bool sr);
static inline bool spc_atn(bool sr);
static inline bool spc_imo(bool sr);
static inline bool spc_ratn(void);
static inline bool spc_dpx(bool sr);
static inline bool spc_cot(bool sr);
static inline bool spc_rfd(void);
static inline bool spc_pao(void);
static inline bool spc_cls(void);
static inline bool spc_cja(void);
static inline bool spc_psr(void);
static inline bool spc_cnp(void);
static inline bool spc_rmf(bool sr);
static inline bool spc_sls(uint8_t option);
static inline bool spc_ieee(void);
static inline bool spc_rpa(void);
static inline bool spc_r6a(void);
static inline bool spc_mode(uint8_t mode);
static inline bool spc_datn(void);
static inline bool spc_4b5(bool sr);
static inline bool spc_rsi(void);
static inline bool spc_sde(bool sr);
static inline bool spc_dbs(void);
static inline bool spc_dbc(void);
static inline uint16_t MDIO_READ_CYCLE(uint8_t opcode);
static inline uint16_t generatebitmask(char* cmdword);
static inline char* getstring(void);

static inline void smi_init(void) {
    gpio_init(MDC);
    gpio_init(MDIO);
    //direction for MDC is always out
    gpio_set_dir(MDC, GPIO_OUT);
    //direction of MDIO will be changed at runtime
    gpio_set_dir(MDIO, GPIO_IN);
    gpio_set_function(MDC, GPIO_FUNC_SIO);
    gpio_set_function(MDIO, GPIO_FUNC_SIO);
}

static inline void delay_1us(void) {
    busy_wait_us_32(1);
}

static inline void sendbit(bool tosend) {
    gpio_put(MDC, false);
    gpio_put(MDIO, tosend);
    delay_1us();
    gpio_put(MDC, true);
    delay_1us();
}

static inline bool getbit(void) {
    bool recievedbit;
    gpio_put(MDC, true);
    delay_1us();
    gpio_put(MDC, false);
    recievedbit = gpio_get(MDIO);
    delay_1us();
    return recievedbit;
}

static inline void switchdirINMDIO(void) {
    gpio_put(MDC, false);
    delay_1us();
    gpio_set_dir(MDIO, GPIO_IN);
    gpio_put(MDC, true);
    delay_1us();
    gpio_put(MDC, false);
    delay_1us();
    // gpio_put(MDC, true);
    // delay_1us();
}

static inline void DONTswitchdirINMDIO(void) {
    gpio_put(MDC, false);
    gpio_put(MDIO, true);
    delay_1us();
    gpio_put(MDC, true);
    delay_1us();
    gpio_put(MDC, false);
    gpio_put(MDIO, false);
    delay_1us();
    gpio_put(MDC, true);
    delay_1us();
}
static inline void MDIO_WRITE_CYCLE(uint8_t opcode, uint16_t data) {
    //CHANGE STATE TO OUT
    gpio_set_dir(MDIO, GPIO_OUT);
    gpio_put(MDC, true);
    delay_1us();
    //sending preamble bits over the thing
    for (uint8_t i = 0;i < 32;i++) {
        sendbit(true);
    }
    //sending the opcode
    sendbit(false);
    sendbit(true);
    sendbit(false);
    sendbit(true);
    //sending the phy address
    sendbit(false);
    sendbit(false);
    sendbit(false);
    sendbit(false);
    sendbit(true);
    //sending the register address
    opcode = opcode << 3;
    for (uint8_t i = 0; i < 5;i++) {
        uint8_t bit = opcode & 0x80;
        sendbit((bit > 0));
        opcode = opcode << 1;
    }
    DONTswitchdirINMDIO();
    for (uint8_t i = 0; i < 16;i++) {
        sendbit(((data & 0x8000) > 0));
        data = data << 1;
    }
    gpio_put(MDC, false);
    //IDLE AT INPUT MODE
    gpio_set_dir(MDIO, GPIO_IN);
}

static inline uint16_t MDIO_READ_CYCLE(uint8_t opcode) {
    //START AT GPIO OUT
    gpio_set_dir(MDIO, GPIO_OUT);
    uint16_t recieveddata = 0x0000;
    bool recievedbit;
    gpio_put(MDC, true);
    delay_1us();
    //sending preamble bits over the thing
    for (uint8_t i = 0;i < 32;i++) {
        sendbit(true);
    }
    //sending the opcode
    sendbit(false);
    sendbit(true);
    sendbit(true);
    sendbit(false);
    //sending the phy address
    sendbit(false);
    sendbit(false);
    sendbit(false);
    sendbit(false);
    sendbit(true);
    //sending the register address
    opcode = opcode << 3;
    for (uint8_t i = 0; i < 5;i++) {
        uint8_t bit = opcode & 0x80;
        sendbit((bit > 0));
        opcode = opcode << 1;
    }
    switchdirINMDIO();
    for (uint8_t i = 0; i < 15;i++) {
        recievedbit = getbit();
        recieveddata = recieveddata | recievedbit;
        recieveddata = recieveddata << 1;
    }
    recievedbit = getbit();
    recieveddata = recieveddata | recievedbit;
    gpio_set_dir(MDIO, GPIO_OUT);
    sendbit(false);
    //IDLE AT GPIN
    gpio_set_dir(MDIO, GPIO_IN);
    return recieveddata;
}
//string input

static inline char* getstring(void) {
    uint8_t size = 30;
    char* cmdarg = (char*)malloc(size * sizeof(char));
    //get the user argument from the commandline
    if (stdio_usb_connected()) {
        printf("USB connected\n");
        printf("Enter Command Below, <help> for the help with the commands\n");
        fgets(cmdarg, size, stdin);
    }
    return cmdarg;
}
static inline bool parsestring(char* cmdword) {
    char* tokens[4];
    char* current;
    uint8_t amt = 0; //amount of decoded tokens
    //tokeniser
    current = strtok(cmdword, " \n");
    tokens[amt] = current;
    amt++;
    while (current != NULL) {
        current = strtok(NULL, " \n");
        if (current != NULL) {
            tokens[amt] = current;
            amt++;
        }
    }
    //now that i got all tokens along with their things, i can compare
    //comparing token 0
    if (!strcmp(tokens[0], commandtok[0])) { //raw write
        printf("selected raw write\n");
        uint8_t flags = 0x00;
        uint8_t address = strtoul(tokens[2], NULL, 10);
        uint16_t bitmask = strtoul(tokens[1], NULL, 16);
        if (!strcmp(tokens[3], flagtok[0])) { //read
            flags = 0x01;
        }
        else if (!strcmp(tokens[3], flagtok[1])) { //readback
            flags = 0x02;
        }
        else { //no read
            flags = 0x00;
        }
        if (address > 32) {
            return false;
        }
        rawrite(bitmask, address, flags);

    }
    else if (!strcmp(tokens[0], commandtok[1])) {//raw read
        printf("selected raw read\n");
        uint8_t address = strtoul(tokens[1], NULL, 10);
        if (address < 32) {
            uint16_t bitmask = MDIO_READ_CYCLE(address);
            printf("Bitmask for Register %d, is %04x\n", address, bitmask);
        }
        else {
            return false;
        }
    }
    // else if (!strcmp(tokens[0], commandtok[2])) { //special commands

    // }
    else if (!strcmp(tokens[0], commandtok[3])) { //reset
        printf("selected reset\n");
        //reset sets the 15th bit
        uint16_t bitmask = MDIO_READ_CYCLE(0x00);
        bitmask = bitmask | 0x8000;
        MDIO_WRITE_CYCLE(0x00, bitmask);
    }
    else if (!strcmp(tokens[0], commandtok[4])) { //powerdown
        printf("selected powerdown\n");
        uint16_t bitmask = MDIO_READ_CYCLE(0x00);
        //powerdown writes 1
        bitmask = bitmask | 0x0800;
        MDIO_WRITE_CYCLE(0x00, bitmask);
    }
    else if (!strcmp(tokens[0], commandtok[5])) { //powerup
        printf("selected powerup\n");
        //powerup writes 0
        uint16_t bitmask = MDIO_READ_CYCLE(0x00);
        bitmask = bitmask & 0xf7ff;
        MDIO_WRITE_CYCLE(0x00, bitmask);
    }
    else if (!strcmp(tokens[0], commandtok[6])) { //powercycle
        printf("selected powercycle\n");
        //extract the delay
        if (amt >= 2) {
            char* delaystr = tokens[1] + 3;
            uint16_t delay_ms = strtoul(delaystr, NULL, 10);
            powercycle(delay_ms);
        }
        else {
            //default delay 1 sec
            powercycle(1000);
        }
    }
    else if (!strcmp(tokens[0], commandtok[7])) { //help
        printf("selected help\n");
        printhelp();
    }
    else {
        //the command was invalid
        return false;
    }
    //returns true if the command was a valid command
    return true;
}
static inline void printhelp(void) {
    puts(" ");
    puts("functions for the 8270/8270A Control and Status registers");
    puts("");
    puts("a. special commands");
    puts("1. poll status register <pcr>");
    puts("2. set/reset loopback mode <slm>");
    puts("3. set/reset speed 100/10 (set = 100, reset = 10) <sps>");
    puts("4. set/reset auto negotiation <atn>");
    puts("5. set/reset isolated mode <imo>");
    puts("6. restart the autonegotiation process <ratn>");
    puts("7. set/reset duplex mode <dpx>");
    puts("8. set/reset collison test <cot>");
    puts("9. check remote fault detected <rfd>");
    puts("10. check pause operation <pao>");
    puts("11. check link status <cls>");
    puts("12. check jabber <cja>");
    puts("13. poll mode/status register <psr>");
    puts("14. check next page capablity <cnp>");
    puts("15. set/reset remote fault <rmf>");
    puts("16. set link speed -> 100base-tx full duplex -0 <sls> -<opt>");
    puts("                      100base-tx             -1");
    puts("                      10base-t full duplex   -2");
    puts("                      10base-t               -3");
    puts("17. selector field ieee 802.3 <ieee>");
    puts("18. report partner ability <rpa>");
    puts("19. report register 6 direct <r6a>");
    puts("20. write mode to reg 18 <mode>");
    puts("21. report autonegotiation <datn>");
    puts("22. set/reset 4b5b <4b5>");
    puts("23. report speed indication from reg 31 <rsi>");
    puts("24. set/reset scramble disable <sde> (set disables scrambling)");
    puts("25. decode basic status <dbs>");
    puts("26. decode basic control <dbc>");
    puts("");
    puts("b. command syntax");
    puts("1. raww -> raw bitmask write");
    puts("2. rawr -> raw bitmask read");
    puts("3. spc -> special commands (defined above)");
    puts("4. reset -> reset the phy");
    puts("5. powerdown -> powerdown the phy");
    puts("6. powerup -> powerup the phy");
    puts("7. powercycle -> power cycle the phy and reset");
    puts("8. help -> reference command list");
    puts("");
    puts("");
    puts("c. example:");
    puts("raww <0xhexbitmask> <0x5bit reg address> -<FLAGS>");
    puts("");
    puts("flags for raw writes");
    puts("-r -> read back the register which was written (read)");
    puts("-rb -> print the old and new bitmasks to that register (readback)");
    puts("");
    puts("d. example:");
    puts("rawr <0x5bit reg address>");
    puts("");
    puts("e. example:");
    puts("spc -<special command> -<set/reset> -<flags>");
    puts("or if the special command doesnt need set/reset");
    puts("spc -<special command>");
    puts("if the special command is speed");
    puts("spc -sls <0/1/2/3>");
    puts("");
    puts("flags for special writes");
    puts("-r -> read back the register which was written (read)");
    puts("-rb -> print the old and new bitmasks to that register (readback)");
    puts("");
    puts("f. example:");
    puts("reset (as is)");
    puts("");
    puts("g. example:");
    puts("powerdown (as is)");
    puts("");
    puts("example:");
    puts("powerup (as is)");
    puts("");
    puts("h. example:");
    puts("powercycle -T=<time> in ms for restart>");
    puts("default time is 1000ms");
    puts("");
    puts("i. example:");
    puts("help -> prints this");
}
//string decoder and bitmask generator for other functions
static inline void powercycle(uint16_t time_ms) {
    //read the bitmask
    //mask bits
    //write the bitmask
    printf("selected powercycle with delay %d\n", time_ms);
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | 0x0800;
    MDIO_WRITE_CYCLE(0x00, bitmask);
    sleep_ms(time_ms);
    bitmask = bitmask & 0xf7ff;
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
//raw write to register
static inline void rawrite(uint16_t bitmask, uint8_t address, uint8_t flags) {
    uint16_t readmask;
    printf("selected flag was %d\n", flags);
    if (flags == 0x00) {
        MDIO_WRITE_CYCLE(address, bitmask);
    }
    else if (flags == 0x01) {
        MDIO_WRITE_CYCLE(address, bitmask);
        readmask = MDIO_READ_CYCLE(address);
        printf("Bitmask for the register %d is %04x\n", address, readmask);
        MDIO_WRITE_CYCLE(address, bitmask);
    }
    else {
        readmask = MDIO_READ_CYCLE(address);
        printf("Previous Bitmask for the register %d is %04x\n", address, readmask);
        MDIO_WRITE_CYCLE(address, bitmask);
        readmask = MDIO_READ_CYCLE(address);
        printf("New Bitmask for the register %d is %04x\n", address, readmask);
    }
}
//all of the special functions, (spc command subcommands)
static inline bool spc_pcr(void) {
    puts("Polling control register");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    printf("The current bitmask at the status register is %04x", bitmask);
}
static inline bool spc_slm(bool sr) {
    puts("LoopBack-Mode Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x4000 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_sps(bool sr) {
    puts("10/100mbps Speed Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x2000 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_atn(bool sr) {
    puts("Auto Negotiation Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x1000 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_imo(bool sr) {
    puts("Isolattion Toggle for PHY");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x0400 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_ratn(void) {
    puts("Auto Negotiation Restart");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | 0x0200;
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_dpx(bool sr) {
    puts("Duplex Mode Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x0100 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_cot(bool sr) {
    puts("Collision Test Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    bitmask = bitmask | (sr ? 0x0080 : 0x0000);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_rfd(void) {
    puts("checking Remote Fault");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0100;
    printf("The current Remote fault is %d", (bitmask > 0));
}
static inline bool spc_pao(void) {

}
static inline bool spc_cls(void) {

}
static inline bool spc_cja(void) {

}
static inline bool spc_psr(void) {

}
static inline bool spc_cnp(void) {

}
static inline bool spc_rmf(bool sr) {

}
static inline bool spc_sls(uint8_t option) {

}
static inline bool spc_ieee(void) {

}
static inline bool spc_rpa(void) {

}
static inline bool spc_r6a(void) {

}
static inline bool spc_mode(uint8_t mode) {

}
static inline bool spc_datn(void) {

}
static inline bool spc_4b5(bool sr) {

}
static inline bool spc_rsi(void) {

}
static inline bool spc_sde(bool sr) {

}
static inline bool spc_dbs(void) {

}
static inline bool spc_dbc(void) {

}
#endif