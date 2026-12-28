#ifndef CO2_Gadget_Buttons_h
#define CO2_Gadget_Buttons_h

#include "Button2.h"
#undef LONGCLICK_TIME_MS
#define LONGCLICK_TIME_MS 300  // https://github.com/LennartHennigs/Button2/issues/10
Button2 btnUp(BTN_UP);         // Initialize the up button
Button2 btnDwn(BTN_DWN);       // Initialize the down button

void IRAM_ATTR buttonUpISR() {
    if (actualDisplayBrightness == 0) {  // Turn on the display only if it's OFF
        shouldWakeUpDisplay = true;
        lastTimeButtonPressed = millis();
    }
    if (!menuInitialized) {  // If the menu is not initialized yet, initialize it now (disable Improv WiFi functionality)
        mustInitMenu = true;
        publishMQTTLogData("-->[BUTT] mustInitMenu: " + String(mustInitMenu));
    }
}

void IRAM_ATTR buttonDownISR() {
    if (actualDisplayBrightness == 0) {  // Turn on the display only if it's OFF
        shouldWakeUpDisplay = true;
        lastTimeButtonPressed = millis();
    }
    if (!menuInitialized) {  // If the menu is not initialized yet, initialize it now (disable Improv WiFi functionality)
        mustInitMenu = true;
        publishMQTTLogData("-->[BUTT] mustInitMenu: " + String(mustInitMenu));
    }
}

// void doubleClick(Button2& btn) {
//   Serial.println("-->[BUTT] Test double click...");
//   displayNotification("Test functionality", "double click", notifyInfo);
// }

// Short press: moves in the menu or, outside of it, changes the screen
void shortPress(navCmds menuCommand, int8_t screenStep) {
#ifdef SUPPORT_SCREENS
    if (!menuInitialized || nav.sleepTask) {
#ifndef SUPPORT_EINK  // Always on
        // With the display off, a press only turns it on
        if (actualDisplayBrightness == 0) {
            shouldWakeUpDisplay = true;
            return;
        }
        if ((displayWokenMillis != 0) && (millis() - displayWokenMillis < 700)) return;  // Turned on by this same press
#endif
        lastTimeButtonPressed = millis();
        restartTimerToDeepSleep();
        changeScreen(screenStep);
        return;
    }
#endif
    nav.doNav(menuCommand);
}

void setButtonHandlers(Button2 &up, Button2 &down) {
    up.setLongClickTime(LONGCLICK_TIME_MS);
    up.setLongClickHandler([](Button2 &b) { nav.doNav(enterCmd); });
    up.setClickHandler([](Button2 &b) { shortPress(downCmd, -1); });

    down.setLongClickTime(LONGCLICK_TIME_MS);
    down.setLongClickHandler([](Button2 &b) { nav.doNav(escCmd); });
    down.setClickHandler([](Button2 &b) { shortPress(upCmd, 1); });
}

void initButtons() {
    // Set Interrupt Service Routine to turn on the display on button UP or DOWN press (nothing to do with the button functionality for the menu itself)
    #if BTN_UP != -1
    attachInterrupt(BTN_UP, buttonUpISR, RISING);
    #endif
    #if BTN_DWN != -1
    // attachInterrupt(BTN_DWN, buttonUpISR, RISING); // Conflicts with Improv because of GPIO 0 
    #endif

    setButtonHandlers(btnUp, btnDwn);

    if (displayReverse) {
        reverseButtons(true);
    }

    // btnDwn.setDoubleClickHandler(doubleClick);
}

void reverseButtons(bool reversed) {
    if ((BTN_UP < 0) || (BTN_DWN < 0)) return;
    // Interrupt Service Routine to turn on the display on button UP press
    attachInterrupt(reversed ? BTN_UP : BTN_DWN, buttonUpISR, RISING);
    if (reversed) {
        setButtonHandlers(btnDwn, btnUp);
    } else {
        setButtonHandlers(btnUp, btnDwn);
    }
}

void buttonsLoop() {
    // Check for button presses
    if (BTN_UP >= 0) {
        btnUp.loop();
    }
    if (BTN_DWN >= 0) {
        btnDwn.loop();
    }
}

bool isButtonPressedOnWakeUp() {
    unsigned long buttonPressStartTime = millis();
    bool buttonState = digitalRead(BTN_DWN);  // Initial button state

    // If the button is not pressed, return false immediately
    if (buttonState == HIGH) {
        return false;
    }

    // Wait for the button to be released or for LONGCLICK_TIME_MS
    while (buttonState == LOW && (millis() - buttonPressStartTime < LONGCLICK_TIME_MS)) {
        delay(10);  // Debouncing delay
        buttonState = digitalRead(BTN_DWN);

        // Check if the button is released
        if (buttonState == HIGH) {
            // Button was released before LONGCLICK_TIME_MS
            return false;
        }
    }

    // Check if the button is still pressed after waiting
    if (buttonState == LOW && (millis() - buttonPressStartTime >= LONGCLICK_TIME_MS)) {
        // Button was pressed and held for LONGCLICK_TIME_MS
        return true;
    }

    return false;
}

#endif  // CO2_Gadget_Buttons_h