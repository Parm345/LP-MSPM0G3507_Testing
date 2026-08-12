#include "ti_msp_dl_config.h"

void initLightSensor(I2C_Regs *_lightSensor);
void sendLuxReadCommand(void);
void handleI2CInterrupt(void);
double_t getLuxValue(void);