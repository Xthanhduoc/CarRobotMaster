#include <Arduino.h>
#include "bsp/bsp_main.h"

void setup() {
  bsp_initialize();
} 

void loop() {
  // put your main code here, to run repeatedly:
  bsp_main();
}