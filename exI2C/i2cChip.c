#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <stdint.h>

#define I2C_BUS "/dev/i2c-1"
#define BME280_ADDR 0x76
#define ID_REG 0xD0

int main() {
    int file;
    uint8_t reg = ID_REG;
    uint8_t chip_id = 0;

    if ((file = open(I2C_BUS, O_RDWR)) < 0) {
        perror("Failed to open the i2c bus");
        return 1;
    }

    if (ioctl(file, I2C_SLAVE, BME280_ADDR) < 0) {
        perror("Failed to acquire bus access and/or talk to slave");
        close(file);
        return 1;
    }

    if (write(file, &reg, 1) != 1) {
        perror("Failed to write register address to the i2c bus");
        close(file);
        return 1;
    }

    if (read(file, &chip_id, 1) != 1) {
        perror("Failed to read from the i2c bus");
        close(file);
        return 1;
    }

    printf("BME280 Chip ID (0xD0): 0x%02X\n", chip_id);

    close(file);
    return 0;
}