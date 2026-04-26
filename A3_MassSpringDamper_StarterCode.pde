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

// the idea is to simulate a mass-spring-damper system that the user can interact with via the
// hapkit handle. the user applies forces to the mass, causing it to oscillate. the graphics
// show the handle avatar, moving mass, fixed wall, and spring-damper connection.
// euler integration updates the mass position and velocity each time step.

// positions in pixels
float xh_pixels = 0;
float xm_pixels = 0;
float xh_prev = 0;
float xm_prev = 0;

// physical range from Q2b measurements
float xh_min = -0.0655;  // minimum handle position (m)
float xh_max = 0.0628;   // maximum handle position (m)
float xwall_eq = 0.005;  // equilibrium/wall position (m)

//*****************************************************************
//******************* Initialize Variables (END) ******************
//*****************************************************************

void setup() {
  size(600, 400);
  println(Serial.list());
  myPort = new Serial(this, Serial.list()[2], 115200);
  myPort.bufferUntil('\n');
  background(0);
}
void draw() {
  background(0);
  stroke(127, 34, 255);
  strokeWeight(4);

  //*****************************************************************
  //***************** Draw Objects in Scene (START) *****************
  //*****************************************************************

 // (3) draw fixed wall as red ball
  float xwall_pixels = map(xwall_eq, xh_min, xh_max, 0, width);
  stroke(255, 0, 0);
  fill(255, 0, 0);
  ellipse(xwall_pixels, height/2, 40, 40);
  // (2) draw mass as orange ball
  stroke(255, 165, 0);
  fill(255, 165, 0);
  ellipse(xm_pixels, height/2, 40, 40);
  // (1) draw haptic avatar (handle) as purple ball, cannot penetrate mass
  stroke(127, 34, 255);
  fill(127, 34, 255);
  float display_xh = min(xh_pixels, xm_pixels - 25);
  ellipse(display_xh, height/2, 30, 30);
  //*****************************************************************
  //****************** Draw Objects in Scene (END) ******************
  //*****************************************************************
}

void serialEvent(Serial myPort) {
  //*****************************************************************
  //** Read in Handle and Mass Positions from Serial Port (START) ***
  //*****************************************************************
  // (1) read input string until newline
  String inString = myPort.readStringUntil('\n');
  // (2) if null, do nothing
  if (inString == null) return;
  // (3) trim and split by comma into [xh, xm]
  inString = trim(inString);
  String[] vals = split(inString, ',');
  if (vals.length < 2) return;
  float xh = float(vals[0]);
  float xm = float(vals[1]);
  // (4) handle NaN use previous value if bad reading
  if (Float.isNaN(xh)) {
    xh_pixels = xh_prev;
  } else {
    xh_pixels = map(xh, xh_min, xh_max, 0, width);
    xh_prev = xh_pixels;
  }
  if (Float.isNaN(xm)) {
    xm_pixels = xm_prev;
  } else {
    xm_pixels = map(xm, xh_min, xh_max, 0, width);
    xm_prev = xm_pixels;
  }
  //*****************************************************************
  //**** Read in Handle and Mass Positions from Serial Port (END) ***
  //*****************************************************************
}
