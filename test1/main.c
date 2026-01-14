#include <stdio.h>
#include "pico/stdlib.h"

// #include "bsp/board_api.h"
// #include "tusb.h"

int main() {
  stdio_init_all();
  //   board_init();
  gpio_init(28);
  gpio_set_dir(28, false);

  bool old = false;
  bool state = false;
  while (true) {
    state = gpio_get(28);
    if (state != old) {
      printf("Button state: %d\n", state);
      old = state;
    }
    sleep_ms(10);
  }
}
