#include "game.h"
#include <stdint.h>

extern const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Arena Brawl";
extern const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

int main(int argc, char * argv[]) {
  (void)argc;
  (void)argv;
  arenaGameMain();
  return 0;
}
