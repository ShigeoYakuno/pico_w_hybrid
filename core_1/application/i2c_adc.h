
#ifndef I2C_ADC_H
#define I2C_ADC_H

void adcDataRdy(void);
void initAdcTask(void);
UB hal_i2c_read_reg(W adr,UB reg);
void i2cAdcTransmit(W adr,UB mode,UB data);
ID getAdcDevID(void);
ID getAdcFlgID(void);



#endif  /* I2C_ADC_H */
