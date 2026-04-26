// Pro_Graph2.pde
/*
 Based on the Arduining example which is based on the Tom Igoe example.
 Modified by Cara Nunez 5/1/2019:
  -A wider line was used. strokeWeight(4);
  -Continuous line instead of vertical lines.
  -Bigger Window size 600x400.
*/

import processing.serial.*;
Serial myPort;

//*****************************************************************
//****************** Initialize Variables (START) *****************
//*****************************************************************

// Handle and proxy positions in pixels (updated each serial event)
float xh_pixels = 0;
float xproxy_pixels = 0;
float xh_prev = 0;
float xproxy_prev = 0;

// physical range of handle 2B measurements
float xh_min = -0.0655;
float xh_max = 0.0628;
float xwall = 0.005; // wall position

//*****************************************************************
//******************* Initialize Variables (END) ******************
//*****************************************************************

void setup() {
  size(600, 400);
  println(Serial.list());
  // change index if needed later but its fine 
  myPort = new Serial(this, Serial.list()[2], 115200);
  myPort.bufferUntil('\n');
  background(0);
}

void draw() {
  background(0);

  //*****************************************************************
  //***************** Draw Objects in Scene (START) *****************
  //*****************************************************************

  // (1). draw virtual wall as a red vertical line
  float xwall_pixels = map(xwall, xh_min, xh_max, 0, width);
  stroke(255, 0, 0);
  strokeWeight(4);
  line(xwall_pixels, 0, xwall_pixels, height);

  // (2). draw haptic avatar (ball) at proxy position - does not visually penetrate wall
  // proxy position is clamped to wall surface in Arduino code, creating visuohaptic illusion
  stroke(127, 34, 255);
  fill(127, 34, 255);
  float display_x = min(xproxy_pixels, xwall_pixels - 25);
  ellipse(display_x, height/2, 40, 40);

  //*****************************************************************
  //****************** Draw Objects in Scene (END) ******************
  //*****************************************************************
}

void serialEvent(Serial myPort) {
  //*****************************************************************
  //******** Read in Handle Position from Serial Port (START) *******
  //*****************************************************************

  // (1) read the input string until newline character
  String inString = myPort.readStringUntil('\n');

  // (2) if null, do nothing
  if (inString == null) return;

  // (3) trim whitespace and split by comma into [xh, xproxy]
  inString = trim(inString);
  String[] vals = split(inString, ',');
  if (vals.length < 2) return;

  float xh = float(vals[0]);
  float xproxy = float(vals[1]);

  // (4) handle NaN, lets use previous value if bad reading
  if (Float.isNaN(xh)) {
    xh_pixels = xh_prev;
  } else {
    // map handle position from meters to screen pixels
    xh_pixels = map(xh, xh_min, xh_max, 0, width);
    xh_prev = xh_pixels;
  }

  if (Float.isNaN(xproxy)) {
    xproxy_pixels = xproxy_prev;
  } else {
    // map proxy position from meters to screen pixels
    xproxy_pixels = map(xproxy, xh_min, xh_max, 0, width);
    xproxy_prev = xproxy_pixels;
  }

  //*****************************************************************
  //******** Read in Handle Position from Serial Port (END) ********
  //*****************************************************************
}
