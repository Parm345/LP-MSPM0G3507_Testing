#include "ti_msp_dl_config.h"
// #include "uart_interface.h"

/* 
Functions copied from https://github.com/crystalfontz/CFAF128128B1-0145T/blob/master/CFAF128128B1-0145T_SPI_Demo_Code/CFAF128128B1-0145T_SPI_Demo_Code.ino#L277.
Arduino commands need to be adpated to DriverLib.
*/

#define SYNC_PIN_SLAVE  (5)
#define SYNC_PIN_MASTER (6)
#define SD_CS           (7)
#define CLR_RS()    DL_GPIO_clearPins(LCD_PIN_REGISTER_SEL_PORT, LCD_PIN_REGISTER_SEL_PIN) 
#define SET_RS()    DL_GPIO_setPins(LCD_PIN_REGISTER_SEL_PORT, LCD_PIN_REGISTER_SEL_PIN)
#define CLR_RESET() DL_GPIO_clearPins(LCD_PIN_RESET_PORT, LCD_PIN_RESET_PIN)
#define SET_RESET() DL_GPIO_setPins(LCD_PIN_RESET_PORT, LCD_PIN_RESET_PIN)
#define CLR_CS()    DL_GPIO_clearPins(GPIO_LCD_CS0_PORT, GPIO_LCD_CS0_PIN) // handled by DL??? no
#define SET_CS()    DL_GPIO_setPins(GPIO_LCD_CS0_PORT, GPIO_LCD_CS0_PIN)// |
// #define clr_mosi  (portb &= ~(0x08)) // |
// #define set_mosi  (portb |=  (0x08)) // v
// #define clr_sck   (portb &= ~(0x20))
// #define set_sck   (portb |=  (0x20))


// Defines for the ST7735 registers.
// ref: https://www.crystalfontz.com/products/document/3277/ST7735_V2.1_20100505.pdf
#define ST7735_SLPOUT   (0x11)
#define ST7735_DISPON   (0x29)
#define ST7735_CASET    (0x2A)
#define ST7735_RASET    (0x2B)
#define ST7735_RAMWR    (0x2C)
#define ST7735_RAMRD    (0x2E)
#define ST7735_MADCTL   (0x36)
#define ST7735_COLMOD   (0x3A)
#define ST7735_FRMCTR1  (0xB1)
#define ST7735_FRMCTR2  (0xB2)
#define ST7735_FRMCTR3  (0xB3)
#define ST7735_INVCTR   (0xB4)
#define ST7735_PWCTR1   (0xC0)
#define ST7735_PWCTR2   (0xC1)
#define ST7735_PWCTR3   (0xC2)
#define ST7735_PWCTR4   (0xC3)
#define ST7735_PWCTR5   (0xC4)
#define ST7735_VMCTR1   (0xC5)
#define ST7735_GAMCTRP1 (0xE0)
#define ST7735_GAMCTRN1 (0xE1)

// ideally just need to change these functions to work with driverlib, rest call these
void SPI_sendCommand(uint8_t command);
void SPI_sendData(uint8_t data);
void SPI_send_pixels(uint8_t byte_count, uint8_t *data_ptr);

void Initialize_LCD(void);
void Set_LCD_for_write_at_X_Y(uint8_t x, uint8_t y);
void Fill_LCD(uint8_t R, uint8_t G, uint8_t B);
void Put_Pixel(uint8_t x, uint8_t y, uint8_t R, uint8_t G, uint8_t B);
void LCD_Circle(uint8_t x0, uint8_t y0, uint8_t radius, uint8_t R, uint8_t G, uint8_t B);

void show_BMPs_in_root(void);