#include <Arduino.h>
#include "app/Application.h"

static Magadan::Application app;

void setup() {
    app.begin();
}
void loop() {
    app.update();
    delay(20);
}
