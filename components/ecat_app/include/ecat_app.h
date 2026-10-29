
#define INDR_ADDR_START 0x0000
#define INDR_ADDR_END 0x0FFF
#define ECAT_CSR_CMD_ADDR 0x0304
#define ECAT_CSR_DATA 0x300
#define ECAT_PRAM_WR_ADDR_LEN 0x310
#define ECAT_PRAM_WR_CMD 0x314

#define ECAT_PRAM_RD_CMD 0x030C
#define PRAM_READ_BUSY 31
#define ECAT_PRAM_RD_ADDR_LEN  0x308
#define ECAT_PRAM_RD_DATA 0x000

#define INDR_CSR_CSR_BUSY 31 //31
#define INDR_CSR_R_W_BIT 30//30
#define INDR_CSR_CSR_SIZE 16

#define PRAM_START 0x1000
#define PRAM_END 0x1FFF


#define PRAM_WRITE_BUSY 0x1F
#define ECAT_PRAM_WR_DATA 0x0020 | (1U << 14) // until 0x003C
#define PRAM_WRITE_AVAIL 0
#define PRAM_WRITE_AVAIL_CNT_MASK (0x1FUL << 8)
#define PRAM_WRITE_LEN 16


#define IS_INDR_CSR_ADDRESS(address) ((address >= INDR_ADDR_START && address <= INDR_ADDR_END))
#define IS_IN_PDRAM(address) ((address >= PRAM_START) && (address <=PRAM_END))



#define AL_CONTROL_REGISTER 0x0120 //16-bit register
#define AL_STATUS_REGISTER  0x130 //16 bit register
#define DL_STATUS_REGISTER 0x0110 //16 bit register
#define AL_STATUS_EVENT_REGISTER 0x0220


void ESC_ALevent(void);
void ESC_reset(void);