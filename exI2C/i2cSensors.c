#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <stdint.h>

#define I2C_BUS "/dev/i2c-1"
#define BME280_ADDR 0x76
#define CTRL_MEAS_REG 0XF4
#define CTRL_HUM_REG 0XF2
#define CTRL_MEAS_VALUE 0b00100111
#define CTRL_HUM_VALUE 0b00000001
#define TEMP_REG 0xFA
#define PRES_REG 0xF7
#define HUM_REG 0xFD
#define CALIB_TEMP_REG 0X88
#define CALIB_PRES_REG 0x8E
#define CALIB_HUM_H1_REG 0xA1
#define CALIB_HUM_REG 0xE1
#define CALIB_TEMP_DATA_LENGTH 6
#define CALIB_PRES_DATA_LENGTH 18
#define CALIB_HUM_DATA_LENGTH 7

volatile double t_fine = 0;

double BME280_compensate_T_double(double adc_T, double dig_T1, double dig_T2, double dig_T3) {
    double var1, var2, T;
    var1 = (((double)adc_T)/16384.0 - ((double)dig_T1)/1024.0) * ((double)dig_T2);
    var2 = ((((double)adc_T)/131072.0 - ((double)dig_T1)/8192.0) *
           (((double)adc_T)/131072.0 - ((double) dig_T1)/8192.0)) * ((double)dig_T3);
    t_fine = (double)(var1 + var2);
    T = t_fine / 5120.0;
    return T;
}

double BME280_compensate_P_double(double adc_P, double dig_P1, double dig_P2, double dig_P3, double dig_P4, double dig_P5, double dig_P6, double dig_P7, double dig_P8, double dig_P9) {
    double var1, var2, p;
    var1 = ((double)t_fine/2.0) - 64000.0;
    var2 = var1 * var1 * ((double)dig_P6) / 32768.0;
    var2 = var2 + var1 * ((double)dig_P5) * 2.0;
    var2 = (var2/4.0)+(((double)dig_P4) * 65536.0);
    var1 = (((double)dig_P3) * var1 * var1 / 524288.0 + ((double)dig_P2) * var1) / 524288.0;
    var1 = (1.0 + var1 / 32768.0)*((double)dig_P1);
    if (var1 == 0.0) {
        return 0; // avoid exception caused by division by zero
    }
    p = 1048576.0 - (double)adc_P;
    p = (p - (var2 / 4096.0)) * 6250.0 / var1;
    var1 = ((double)dig_P9) * p * p / 2147483648.0;
    var2 = p * ((double)dig_P8) / 32768.0;
    p = p + (var1 + var2 + ((double)dig_P7)) / 16.0;
    return p;
}

double BME280_compensate_H_double(double adc_H, double dig_H1, double dig_H2, double dig_H3, double dig_H4, double dig_H5, double dig_H6) {
    double var_H;
    var_H = (((double)t_fine) - 76800.0);
    var_H = (adc_H - (((double)dig_H4) * 64.0 + ((double)dig_H5) / 16384.0 *
    var_H)) * (((double)dig_H2) / 65536.0 * (1.0 + ((double)dig_H6) /
                67108864.0 * var_H *
                (1.0 + ((double)dig_H3) / 67108864.0 * var_H)));
    var_H = var_H * (1.0 - ((double)dig_H1) * var_H / 524288.0);
    if (var_H > 100.0)
        var_H = 100.0;
    else if (var_H < 0.0)
        var_H = 0.0;
    return var_H;
}

int read_registers(int file, uint8_t start_reg, uint8_t *buf, size_t len) {
    if (write(file, &start_reg, 1) != 1) {
        return -1;
    }
    if (read(file, buf, len) != (ssize_t)len) {
        return -1;
    }
    return 0;
}

int write_register(int file, uint8_t reg, uint8_t value) {
    uint8_t buf[2] = {reg, value};
    if(write(file, buf, 2) != 2) {
        return -1;
    }
    return 0;
}

int main() {

    uint8_t temp_reg = TEMP_REG;
    uint8_t pres_reg = PRES_REG;
    uint8_t hum_reg = HUM_REG;

    uint8_t temp_data[3] = {0};
    uint8_t pres_data[3] = {0};
    uint8_t hum_data[2] = {0};
    
    uint8_t calib_temp_data[CALIB_TEMP_DATA_LENGTH] = {0};
    uint8_t calib_pres_data[CALIB_PRES_DATA_LENGTH] = {0};
    uint8_t calib_hum_h1_data[1] = {0};
    uint8_t calib_hum_data[CALIB_HUM_DATA_LENGTH] = {0};

    int file = open(I2C_BUS, O_RDWR, 0);
    if (file < 0) {
        perror("open");
        return 1;
    }

    if (ioctl(file, I2C_SLAVE, BME280_ADDR) < 0) {
        perror("ioctl");
        close(file);
        return 1;
    }
    
    if (write_register(file, CTRL_HUM_REG, CTRL_HUM_VALUE) < 0) {
        perror("write_register");
        close(file);
        return 1;
    }
    
    if (write_register(file, CTRL_MEAS_REG, CTRL_MEAS_VALUE) < 0) {
        perror("write_register");
        close(file);
        return 1;
    }

    if (read_registers(file, CALIB_TEMP_REG, calib_temp_data, CALIB_TEMP_DATA_LENGTH) < 0) {
        perror("read_registers");
        close(file);
        return 1;
    }

    if (read_registers(file, CALIB_PRES_REG, calib_pres_data, CALIB_PRES_DATA_LENGTH) < 0) {
        perror("read_registers");
        close(file);
        return 1;
    }

    if (read_registers(file, CALIB_HUM_H1_REG, calib_hum_h1_data, 1) < 0) {
        perror("read_registers");
        close(file);
        return 1;
    }

    if (read_registers(file, CALIB_HUM_REG, calib_hum_data, CALIB_HUM_DATA_LENGTH) < 0) {
        perror("read_registers");
        close(file);
        return 1;
    }

    uint16_t dig_T1 = (uint16_t)(calib_temp_data[1]) << 8 | calib_temp_data[0];
    int16_t dig_T2 = (int16_t)(calib_temp_data[3]) << 8 | calib_temp_data[2];
    int16_t dig_T3 = (int16_t)(calib_temp_data[5]) << 8 | calib_temp_data[4];

    uint16_t dig_P1 = (uint16_t)(calib_pres_data[1]) << 8 | calib_pres_data[0];
    int16_t dig_P2 = (int16_t)(calib_pres_data[3]) << 8 | calib_pres_data[2];
    int16_t dig_P3 = (int16_t)(calib_pres_data[5]) << 8 | calib_pres_data[4];
    int16_t dig_P4 = (int16_t)(calib_pres_data[7]) << 8 | calib_pres_data[6];
    int16_t dig_P5 = (int16_t)(calib_pres_data[9]) << 8 | calib_pres_data[8];
    int16_t dig_P6 = (int16_t)(calib_pres_data[11]) << 8 | calib_pres_data[10];
    int16_t dig_P7 = (int16_t)(calib_pres_data[13]) << 8 | calib_pres_data[12];
    int16_t dig_P8 = (int16_t)(calib_pres_data[15]) << 8 | calib_pres_data[14];
    int16_t dig_P9 = (int16_t)(calib_pres_data[17]) << 8 | calib_pres_data[16];

    uint8_t dig_H1 = calib_hum_h1_data[0];
    int16_t dig_H2 = (int16_t)(calib_hum_data[1]) << 8 | calib_hum_data[0];
    uint8_t dig_H3 = calib_hum_data[2];
    int16_t dig_H4 = (int16_t)(((uint16_t)calib_hum_data[3] << 4) | (calib_hum_data[4] & 0x0F));
    if (dig_H4 & 0x0800) {
        dig_H4 |= 0xF000;
    }

    int16_t dig_H5 = (int16_t)(((uint16_t)calib_hum_data[5] << 4) | ((calib_hum_data[4] >> 4) & 0x0F));
    if (dig_H5 & 0x0800) {
        dig_H5 |= 0xF000;
    }
    int8_t  dig_H6 = (int8_t)calib_hum_data[6];

    printf("Temperature\tPressure\tHumidity\n");
    while (1) {
        if (read_registers(file, temp_reg, temp_data, 3) < 0) {
            perror("read_registers");
            close(file);
            return 1;
        }

        int32_t adc_T = ((int32_t)(temp_data[0] << 12))
                    | ((int32_t)(temp_data[1] << 4))
                    | ((int32_t)(temp_data[2] >> 4));

        double temperature = BME280_compensate_T_double(adc_T, dig_T1, dig_T2, dig_T3);

        if (read_registers(file, pres_reg, pres_data, 3) < 0) {
            perror("read_registers");
            close(file);
            return 1;
        }

        int32_t adc_P = ((int32_t)(pres_data[0] << 12))
                    | ((int32_t)(pres_data[1] << 4))
                    | ((int32_t)(pres_data[2] >> 4));

        double pressure = BME280_compensate_P_double(adc_P, dig_P1, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9);

        if (read_registers(file, hum_reg, hum_data, 2) < 0) {
            perror("read_registers");
            close(file);
            return 1;
        }

        uint32_t adc_H = ((uint32_t)(hum_data[0] << 8)) | ((uint32_t)hum_data[1]);

        double humidity = BME280_compensate_H_double(adc_H, dig_H1, dig_H2, dig_H3, dig_H4, dig_H5, dig_H6);

        printf("\r   %.2f C    %.2f Pa\t%.2f %%", temperature, pressure, humidity);
        fflush(stdout);
        usleep(100000);
    }

    close(file);

    return 0;
}