#include<stdbool.h>

#define ENCODER_I2C_ADDR 0x36
#define ANGLE_MASK 0x0FFF;
#define ENCODER_STATUS_REGISTER 0x1A

void encoder_init(void);
void config_RAW_ANGLE(void);
bool check_for_magnet(void);
uint16_t read_RAW_ANGLE(void);

/*

    For data MASTEt TO SLAVE Addr + R/W = 0;
    Data is transferred with the most
    significant bit (MSB) first.

     The 7-bit
AS5600 address is 0x36 (0110110 in binary).

Automatic Increment of the Address Pointer for ANGLE,
RAW ANGLE and MAGNITUDE Registers
These are special registers which suppress the automatic
increment of the address pointer on reads, so a re-read of these
registers requires no I²C write command to reload the address
pointer. This special treatment of the pointer is effective only if
the address pointer is set to the high byte of the register


    For data SLAVE TO MASTER Addr + R/W = 1
*/

