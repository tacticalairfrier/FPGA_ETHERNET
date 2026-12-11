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
                            "ras", "psr", "cnp", "rmf",
                            "sls","ieee", "rpa", "r6a",
                            "mode", "4b5", "rsi",
                            "sde", "dbs", "dbc" };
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
static inline bool spc_cls(void);
static inline bool spc_cja(void);
static inline bool spc_ras(void);
static inline bool spc_psr(void);
static inline bool spc_cnp(void);
static inline bool spc_rmf(bool sr);
static inline bool spc_sls(uint8_t option);
static inline bool spc_ieee(void);
static inline bool spc_rpa(void);
static inline bool spc_r6a(void);
static inline bool spc_mode(uint8_t mode);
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
    else if (!strcmp(tokens[0], commandtok[2])) { //special commands
        bool sr;
        if (!strcmp(tokens[2], "-set")) {
            sr = true;
        }
        else if (!strcmp(tokens[2], "-reset")) {
            sr = false;
        }

        if (!strcmp(tokens[1] + 1, "pcr")) {
            spc_pcr();
        }
        else if (!strcmp(tokens[1] + 1, "slm")) {
            spc_slm(sr);
        }
        else if (!strcmp(tokens[1] + 1, "sps")) {
            spc_sps(sr);
        }
        else if (!strcmp(tokens[1] + 1, "atn")) {
            spc_atn(sr);
        }
        else if (!strcmp(tokens[1] + 1, "imo")) {
            spc_imo(sr);
        }
        else if (!strcmp(tokens[1] + 1, "ratn")) {
            spc_ratn();
        }
        else if (!strcmp(tokens[1] + 1, "dpx")) {
            spc_dpx(sr);
        }
        else if (!strcmp(tokens[1] + 1, "cot")) {
            spc_cot(sr);
        }
        else if (!strcmp(tokens[1] + 1, "rfd")) {
            spc_rfd();
        }
        else if (!strcmp(tokens[1] + 1, "pao")) {
            // spc_pao();
        }
        else if (!strcmp(tokens[1] + 1, "cls")) {
            spc_cls();
        }
        else if (!strcmp(tokens[1] + 1, "cja")) {
            spc_cja();
        }
        else if (!strcmp(tokens[1] + 1, "ras")) {
            spc_ras();
        }
        else if (!strcmp(tokens[1] + 1, "psr")) {
            spc_psr();
        }
        else if (!strcmp(tokens[1] + 1, "cnp")) {
            spc_cnp();
        }
        else if (!strcmp(tokens[1] + 1, "rmf")) {
            spc_rmf(sr);
        }
        else if (!strcmp(tokens[1] + 1, "sls")) {
            uint8_t slsarg = strtoul(tokens[2] + 1, NULL, 10);
            spc_sls(slsarg);
        }
        else if (!strcmp(tokens[1] + 1, "ieee")) {
            spc_ieee();
        }
        else if (!strcmp(tokens[1] + 1, "rpa")) {
            spc_rpa();
        }
        else if (!strcmp(tokens[1] + 1, "r6a")) {
            spc_r6a();
        }
        else if (!strcmp(tokens[1] + 1, "mode")) {
            uint8_t mode = strtoul(tokens[2] + 1, NULL, 10);
            spc_mode(mode);
        }
        else if (!strcmp(tokens[1] + 1, "4b5")) {
            spc_4b5(sr);
        }
        else if (!strcmp(tokens[1] + 1, "rsi")) {
            spc_rsi();
        }
        else if (!strcmp(tokens[1] + 1, "sde")) {
            spc_sde(sr);
        }
        else if (!strcmp(tokens[1] + 1, "dbs")) {
            spc_dbs();
        }
        else if (!strcmp(tokens[1] + 1, "dbc")) {
            spc_dbc();
        }
        else {
            puts("invalid special command");
        }
    }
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
    puts("21. set/reset 4b5b <4b5>");
    puts("22. report speed indication from reg 31 <rsi>");
    puts("23. set/reset scramble disable <sde> (set disables scrambling)");
    puts("24. decode basic status <dbs>");
    puts("25. decode basic control <dbc>");
    puts("26. Report autonegotiation status <ras>");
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
    bitmask = sr ? (0x4000 | bitmask) : ((~0x4000) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_sps(bool sr) {
    puts("10/100mbps Speed Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    // bitmask = bitmask | (sr ? 0x2000 : 0x0000);
    bitmask = sr ? (0x2000 | bitmask) : ((~0x2000) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_atn(bool sr) {
    puts("Auto Negotiation Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    // bitmask = bitmask | (sr ? 0x1000 : 0x0000);
    bitmask = sr ? (0x1000 | bitmask) : ((~0x1000) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_imo(bool sr) {
    puts("Isolattion Toggle for PHY");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    // bitmask = bitmask | (sr ? 0x0400 : 0x0000);
    bitmask = sr ? (0x0400 | bitmask) : ((~0x0400) & bitmask);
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
    // bitmask = bitmask | (sr ? 0x0100 : 0x0000);
    bitmask = sr ? (0x40100 | bitmask) : ((~0x0100) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_cot(bool sr) {
    puts("Collision Test Toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(0x00);
    // bitmask = bitmask | (sr ? 0x0080 : 0x0000);
    bitmask = sr ? (0x0080 | bitmask) : ((~0x0080) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_rfd(void) {
    puts("checking Remote Fault");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0010;
    printf("The current Remote fault is %d\n", (bitmask > 0));
}
static inline bool spc_ras(void) {
    puts("checking Autonegociation status");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0002;
    printf("The current Autonegotiation Status is %d\n", (bitmask > 0));
}
static inline bool spc_cls(void) {
    puts("checking Link Status");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0004;
    printf("The current Link Status is %d\n", (bitmask > 0));
}
static inline bool spc_cja(void) {
    puts("checking Jabber Status");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0002;
    printf("The current Jabber Status is %d\n", (bitmask > 0));
}
static inline bool spc_psr(void) {
    puts("Checking Mode Control/Status Register");
    uint16_t bitmask = MDIO_READ_CYCLE(0x11);
    printf("Mode Register status is -> %04x\n", bitmask);
}
static inline bool spc_cnp(void) {
    puts("checking Jabber Status");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0002;
    printf("The current Jabber Status is %d\n", (bitmask > 0));
}
static inline bool spc_rmf(bool sr) {
    puts("Checing Next Page Ability");
    uint16_t bitmask = MDIO_READ_CYCLE(0x01);
    bitmask = bitmask & 0004;
    printf("The Current Next Page Ability is %d\n", (bitmask > 0));
}
static inline bool spc_sls(uint8_t option) {
    //bitmasks -0 -> 0x0100 (100btxfd)
    //-1 -> 0x0080 100btx
    //-2 -> 0x0040 10btfd
    //-3 -> 0x0020 10bt
    uint16_t bitmask = MDIO_READ_CYCLE(0x04);
    if (option == 0) {
        puts("specified speed was 100base-TX FULL DUPLEX");
        bitmask = bitmask | 0x0100;
    }
    else if (option == 1) {
        puts("specified speed was 100base-TX HALF DUPLEX");
        bitmask = bitmask | 0x0080;
    }
    else if (option == 2) {
        puts("specified speed was 10base-T FULL DUPLEX");
        bitmask = bitmask | 0x0040;
    }
    else if (option == 3) {
        puts("specified speed was 10base-T HALF DUPLEX");
        bitmask = bitmask | 0x0020;
    }
    else {
        puts("specify a link speed");
    }
    MDIO_WRITE_CYCLE(0x04, bitmask);
}
static inline bool spc_ieee(void) {
    puts("IEEE selector field");
    uint16_t bitmask = MDIO_READ_CYCLE(0x04);
    bitmask = bitmask & 0x001f;
    printf("IEEE selector field is %02x\n", bitmask);
}
static inline bool spc_rpa(void) {
    puts("Reporting Partner Ability");
    uint16_t bitmask = MDIO_READ_CYCLE(0x05);
    bitmask = (bitmask & 0x01e0) >> 5;
    printf("Partner ability is %02x\n", bitmask);
    puts("8 = 100 base tx full duplex");
    puts("4 = 100 base tx half duplex");
    puts("2 = 10 base tx full duplex");
    puts("1 = 10 base tx half duplex");
}
static inline bool spc_r6a(void) {
    puts("register 6 direct read");
    uint16_t bitmask = MDIO_READ_CYCLE(0x06);
    printf("data in 6th register is field is %04x\n", bitmask);
}
static inline bool spc_mode(uint8_t mode) {
    puts("Mode [2:0] register");
    mode = mode << 5;
    //filtering invalid modes
    mode = mode & 0x00e0;
    uint16_t bitmask = MDIO_READ_CYCLE(0x12);
    //011100000
    //100011111 -> 8f
    bitmask = bitmask & 0xff8f;
    bitmask = bitmask | mode;
    MDIO_WRITE_CYCLE(0x12, bitmask);
    puts("mode changed successfully");
}
static inline bool spc_4b5(bool sr) {
    puts("4b5 Encoding toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(31);
    bitmask = sr ? (0x0040 | bitmask) : ((~0x0040) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_rsi(void) {
    uint16_t bitmask = MDIO_READ_CYCLE(31);
    bitmask = (bitmask >> 2) & 0x0007;
    printf("HCDSPEED value:%01x\n", bitmask);
    puts("[0x1]=10Mbps Half-duplex");
    puts("[0x5]=10Mbps Full-duplex");
    puts("[0x2]=100Base-TX Half-duplex");
    puts("[0x6]=100Base-TX Full-duplex");

}
static inline bool spc_sde(bool sr) {
    puts("4b5 Encoding toggle");
    uint16_t bitmask = MDIO_READ_CYCLE(31);
    bitmask = sr ? (0x0040 | bitmask) : ((~0x0040) & bitmask);
    MDIO_WRITE_CYCLE(0x00, bitmask);
}
static inline bool spc_dbs(void) {
    puts("Decode basic status");
    uint16_t bitmask = MDIO_READ_CYCLE(0);
    printf("100Base-T4: %d\n", (bitmask & 0x8000) ? 1 : 0);
    printf("100Base-TX Full Duplex: %d\n", (bitmask & 0x4000) ? 1 : 0);
    printf("100Base-TX Half Duplex: %d\n", (bitmask & 0x2000) ? 1 : 0);
    printf("10Base-T Full Duplex: %d\n", (bitmask & 0x1000) ? 1 : 0);
    printf("10Base-T Half Duplex: %d\n", (bitmask & 0x0800) ? 1 : 0);
    printf("A/N Complete: %d\n", (bitmask & 0x0020) ? 1 : 0);
    printf("Remote Fault: %d\n", (bitmask & 0x0010) ? 1 : 0);
    printf("A/N Ability: %d\n", (bitmask & 0x0008) ? 1 : 0);
    printf("Link Status: %d\n", (bitmask & 0x0004) ? 1 : 0);
    printf("Jabber Detect: %d\n", (bitmask & 0x0002) ? 1 : 0);
    printf("Extended Capability: %d\n", (bitmask & 0x0001) ? 1 : 0);
}
static inline bool spc_dbc(void) {
    puts("Decode basic control");
    uint16_t bitmask = MDIO_READ_CYCLE(0);
    // Control Register: Register 0 (Basic)
    printf("Reset: %d\n", (bitmask & 0x8000) ? 1 : 0);
    printf("Loopback: %d\n", (bitmask & 0x4000) ? 1 : 0);
    printf("Speed Select: %d\n", (bitmask & 0x2000) ? 1 : 0);
    printf("A/N Enable: %d\n", (bitmask & 0x1000) ? 1 : 0);
    printf("Power Down: %d\n", (bitmask & 0x0800) ? 1 : 0);
    printf("Isolate: %d\n", (bitmask & 0x0400) ? 1 : 0);
    printf("Restart A/N: %d\n", (bitmask & 0x0200) ? 1 : 0);
    printf("Duplex Mode: %d\n", (bitmask & 0x0100) ? 1 : 0);
    printf("Collision Test: %d\n", (bitmask & 0x0080) ? 1 : 0);
}
#endif