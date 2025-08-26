#include <Mouse.h>
#include <HX711.h>

// ---------------- Joystick Pins ----------------

const int mouseEnableButton = 10;  
const int xAxis = A0;               // joystick X axis
const int yAxis = A1;               // joystick Y axis




// ---------------- Joystick Parameters ----------------
int range = 12;                 // output range of X or Y movement
int responseDelay = 5;          
int threshold = range / 4;      // dead zone threshold
int center = range / 2;         // joystick center

bool mouseIsActive = false;     // ON/OFF state


unsigned long lastDebounceTime = 0; // last time the button state changed
unsigned long debounceDelay = 50;   // the debounce time; increase if you get unwanted double-presses
int lastButtonState = HIGH;         // previous state of the button
int buttonState;                    // current debounced state of the button

// ---------------- HX711 Pins ----------------
#define DOUT 2
#define CLK 3
HX711 scale;

const float leftClickThreshold  = -10.0;  
const float rightClickThreshold = 10.0; 



// --- IMPROVEMENT: State variables for Single-Click Mode ---


bool leftClickFired = false;
bool rightClickFired = false;


// ---------------- Setup ----------------


void setup() {
  pinMode(mouseEnableButton, INPUT_PULLUP);
  
  Serial.begin(9600);
  Mouse.begin();
 

  // Initialize HX711


  scale.begin(DOUT, CLK);
  Serial.println("Calibrating HX711... Do not apply pressure.");

  scale.set_scale(); // Start with a default scale
  scale.tare();      // Reset the scale to 0
  

  Serial.println("HX711 Ready");
}

// ---------------- Main Loop ----------------


void loop() {
  // ----------- IMPROVEMENT: Non-Blocking Toggle Mouse ON/OFF -----------


  int reading = digitalRead(mouseEnableButton);

  if (reading != lastButtonState) {
    lastDebounceTime = millis(); // Reset the debouncing timer
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {

    // If the button state has been stable for long enough...
    if (reading != buttonState) {
      buttonState = reading;
      // Trigger the toggle only on the falling edge (when the button is pressed)
      if (buttonState == LOW) {
        mouseIsActive = !mouseIsActive;
        Serial.print("Mouse is now: ");
        Serial.println(mouseIsActive ? "ON" : "OFF");
      }
    }
  }
  lastButtonState = reading; // Save the reading for the next loop

  // ----------- Joystick Movement -----------
  if (mouseIsActive) {
    int xReading = readAxis(xAxis);
    int yReading = readAxis(yAxis);
    Mouse.move(xReading, yReading, 0);
  }

  // ----------- Pressure Sensor Click -----------
  if (scale.is_ready()) {
    
    float pressure = scale.get_units(5) * 100.0; // Pascals
    float pressure_kPa = pressure / 1000.0;      // Convert to kPa

    Serial.print("Pressure: ");
    Serial.print(pressure_kPa, 2);
    Serial.println(" kPa");

   

    // LEFT CLICK (Sip)
    if (pressure_kPa <= leftClickThreshold) {
      if (!leftClickFired) {
        Mouse.click(MOUSE_LEFT);
        leftClickFired = true; // Mark that we've clicked
      }
    } else {
      leftClickFired = false; // Reset the flag once pressure returns to neutral
    }

    // RIGHT CLICK (Puff)
    if (pressure_kPa >= rightClickThreshold) {
      if (!rightClickFired) {
        Mouse.click(MOUSE_RIGHT);
        rightClickFired = true; // Mark that we've clicked
      }
    } else {
      rightClickFired = false; // Reset the flag once pressure returns to neutral
    }

    /*
    
    // LEFT CLICK
    if (pressure_kPa <= leftClickThreshold) {
      if (!Mouse.isPressed(MOUSE_LEFT)) {
        Mouse.press(MOUSE_LEFT);
      }
    } else {
      if (Mouse.isPressed(MOUSE_LEFT)) {
        Mouse.release(MOUSE_LEFT);
      }
    }

    // RIGHT CLICK
    if (pressure_kPa >= rightClickThreshold) {
      if (!Mouse.isPressed(MOUSE_RIGHT)) {
        Mouse.press(MOUSE_RIGHT);
      }
    } else {
      if (Mouse.isPressed(MOUSE_RIGHT)) {
        Mouse.release(MOUSE_RIGHT);
      }
    }
    */
    
  } else {
    Serial.println("HX711 not found.");
  }

  delay(responseDelay);
}

// ---------------- Read Axis ------

int readAxis(int thisAxis) {
  int reading = analogRead(thisAxis);
  reading = map(reading, 0, 1023, 0, range);
  int distance = reading - center;
  if (abs(distance) < threshold) {
    distance = 0;
  }
  return distance;
}