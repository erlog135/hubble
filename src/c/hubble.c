#include <pebble.h>
#include <stdlib.h>
#include <time.h>
#include "windows/home.h"
#include "utils/app_comm.h"
#include "utils/settings.h"
#include "utils/logging.h"

static void prv_init(void) {
  srand(time(NULL));
  settings_load();
  app_comm_init();
  home_init();
  home_show();
}

static void prv_deinit(void) {
  home_hide();
  home_deinit();
  app_comm_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
