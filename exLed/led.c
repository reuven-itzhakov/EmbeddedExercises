#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <gpiod.h>

#define CHIP_PATH "/dev/gpiochip0"
#define GPIO_LINE 26
#define CONSUMER "exLed"

int main(){
    struct gpiod_chip *chip;
    struct gpiod_line *line;

    int ret = EXIT_FAILURE;

    chip = gpiod_chip_open(CHIP_PATH);
    if (!chip) {
        perror("Failed to open GPIO chip");
        return ret;
    }

    line = gpiod_chip_get_line(chip, GPIO_LINE);
    if (!line) {
        perror("Failed to get GPIO line");
        goto chip_close;
    }

    if(gpiod_line_request_output(line, CONSUMER, 0) < 0) {
        perror("Failed to request GPIO line as output");
        goto line_close;
    }
    
    if(gpiod_line_set_value(line, 1) < 0) {
        perror("Failed to set GPIO line value");
        goto line_close;
    }
    printf("Turning on LED connected to GPIO line %d, with value %d\n",
                                GPIO_LINE, gpiod_line_get_value(line));

    sleep(2);

    if(gpiod_line_set_value(line, 0) < 0) {
        perror("Failed to set GPIO line value");
        goto line_close;
    }
    printf("Turning off LED connected to GPIO line %d, with value %d\n",
                                GPIO_LINE, gpiod_line_get_value(line));

    ret = EXIT_SUCCESS;

line_close:
    gpiod_line_release(line);
chip_close:
    gpiod_chip_close(chip);

    return ret;
}