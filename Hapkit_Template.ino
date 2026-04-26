//--------------------------------------------------------------------------
// Code for Assignment 3 Spring 2026
// Updated by Megan Coram 4.14.26
//--------------------------------------------------------------------------
#include <math.h>

// Parameters that define what environment to render 
// ONLY ENABLE **ONE** AT A TIME

// for Question 2
//#define ENABLE_SIMPLE_FORCE

// for Question 3
//#define ENABLE_VIRTUAL_SPRING

// For Question 4
//#define ENABLE_VIRTUAL_WALL
//#define ENABLE_LINEAR_DAMPING
//#define ENABLE_NONLINEAR_FRICTION
//#define ENABLE_BUMP_VALLEY

// For Question 5
//#define ENABLE_VIRTUAL_WALL_VISUAL
#define ENABLE_MASS_SPRING_DAMPER_VISUAL

// Pin declares
int pwmPin = 5;
int dirPin = 8;
int sensorPosPin = A2;
int fsrPin = A3;

// Position tracking variables
int updatedPos = 0;
int rawPos = 0;
int lastRawPos = 0;
int lastLastRawPos = 0;
int flipNumber = 0;
int tempOffset = 0;
int rawDiff = 0;
int lastRawDiff = 0;
int rawOffset = 0;
int lastRawOffset = 0;
const int flipThresh = 700;
boolean flipped = false;

// Kinematics variables
double xh = 0;
double theta_s = 0;
double xh_prev;
double xh_prev2;
double dxh;
double dxh_prev;
double dxh_prev2;
double dxh_filt;
double dxh_filt_prev;
double dxh_filt_prev2;

//*****************************************************************
//****************** Initialize Variables (START) *****************
//*****************************************************************

// Question 5B: mass-spring-damper variables
double xm = 0.02;       // mass position, starts further right (m)
double vm = 0.0;        // mass velocity (m/s)
double am = 0.0;        // mass acceleration (m/s^2)
double m_mass = 2.0;    // mass (kg)
double b_msd = 1.0;     // damping (Ns/m)
double k_msd = 300.0;   // spring stiffness (N/m)
double k_user = 150.0;  // user-mass contact stiffness (N/m)
double xm_eq = 0.02;    // equilibrium position (m)
double dt = 0.001;      // time step (s)

//*****************************************************************
//******************* Initialize Variables (END) ******************
//*****************************************************************

// Force output variables
double force = 0;
double Tp = 0;
double duty = 0;
unsigned int output = 0;

void setup() 
{
  Serial.begin(115200);
  setPwmFrequency(pwmPin,1); 
  pinMode(sensorPosPin, INPUT);
  pinMode(fsrPin, INPUT);
  pinMode(pwmPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  analogWrite(pwmPin, 0);
  digitalWrite(dirPin, LOW);
  lastLastRawPos = analogRead(sensorPosPin);
  lastRawPos = analogRead(sensorPosPin);
  flipNumber = 0;
}

void loop()
{
  //*************************************************************
  //*** Section 1. Compute position in counts (do not change) ***  
  //*************************************************************
  rawPos = analogRead(sensorPosPin);
  rawDiff = rawPos - lastRawPos;
  lastRawDiff = rawPos - lastLastRawPos;
  rawOffset = abs(rawDiff);
  lastRawOffset = abs(lastRawDiff);
  lastLastRawPos = lastRawPos;
  lastRawPos = rawPos;
  
  if((lastRawOffset > flipThresh) && (!flipped)) {
    if(lastRawDiff > 0) {
      flipNumber--;
    } else {
      flipNumber++;
    }
    if(rawOffset > flipThresh) {
      updatedPos = rawPos + flipNumber*rawOffset;
      tempOffset = rawOffset;
    } else {
      updatedPos = rawPos + flipNumber*lastRawOffset;
      tempOffset = lastRawOffset;
    }
    flipped = true;
  } else {
    updatedPos = rawPos + flipNumber*tempOffset;
    flipped = false;
  }

  //*************************************************************
  //*** Section 2. Compute position in meters *******************
  //*************************************************************

  double rh = 0.072;        // handle length (m)
  double m_cal = -0.016719; // calibration slope
  double b_cal = 11.407743; // calibration intercept

  double ts = m_cal * updatedPos + b_cal;
  xh = rh * (ts * PI / 180.0);

  dxh = (double)(xh - xh_prev) / 0.001;
  dxh_filt = .9*dxh + 0.1*dxh_prev;
  xh_prev2 = xh_prev;
  xh_prev = xh;
  dxh_prev2 = dxh_prev;
  dxh_prev = dxh;
  dxh_filt_prev2 = dxh_filt_prev;
  dxh_filt_prev = dxh_filt;

  //*************************************************************
  //*** Section 3. Assign a motor output force in Newtons *******  
  //*************************************************************

  force = 0;

#ifdef ENABLE_SIMPLE_FORCE
  // constant force to verify motor works
  force = 0.6;
#endif

#ifdef ENABLE_VIRTUAL_SPRING
  // bidirectional spring centered at xh = 0
  double k_spring = 10.0;
  force = -k_spring * xh;
#endif

#ifdef ENABLE_VIRTUAL_WALL
  // one-sided wall at 0.5cm
  double xwall = 0.005;
  double k_wall = 300.0;
  if (xh >= xwall) {
    force = -k_wall * (xh - xwall);
  } else {
    force = 0;
  }
#endif

#ifdef ENABLE_LINEAR_DAMPING
  // linear viscous damping
  double b_damp = 2.0;
  force = -b_damp * dxh_filt;
#endif

#ifdef ENABLE_BUMP_VALLEY
  double L = 0.06; 
  if (xh < 0) {
    force = -0.15 * cos(xh * PI / L);
  } else {
    force = 0.15 * cos(xh * PI / L);
  }
#endif

#ifdef ENABLE_NONLINEAR_FRICTION
  // coulomb-like friction approximation
  double v_thresh = 0.15;
  double b_low = 2.0;
  double b_high = 0.5;
  if (abs(dxh_filt) < v_thresh) {
    force = -b_low * dxh_filt;
  } else {
    force = -b_high * dxh_filt;
  }
#endif

#ifdef ENABLE_VIRTUAL_WALL_VISUAL
  // virtual wall with proxy for visuohaptic illusion
  double xh_vis = -xh; // flip so positive = right
  double xwall_vis = 0.005;
  double k_wall_vis = 200.0;
  double xproxy = xh_vis;
  if (xh_vis >= xwall_vis) {
    force = -k_wall_vis * (xh_vis - xwall_vis);
    xproxy = xwall_vis;
  } else {
    force = 0;
  }
  Serial.print(xh_vis, 5);
  Serial.print(",");
  Serial.println(xproxy, 5);
#endif

#ifdef ENABLE_MASS_SPRING_DAMPER_VISUAL
  // the user can make and break contact with the mass via the hapkit handle.
  // when in contact, a spring force pushes the handle back (newton's 3rd law).
  // mass dynamics are integrated using euler's method each time step.

  double xh_flipped = -xh; // flip so positive = right, matching screen
  double f_contact = 0;
  double xh_display = xh_flipped;

  // only apply force when handle is actually past the mass surface
  if (xh_flipped > xm) {
    xh_display = xm; // clamp visual position to mass surface
    f_contact = k_user * (xh_flipped - xm); // contact spring force
    if (f_contact < 0) f_contact = 0; // never attract, only repel
  }

  // net force on mass: contact - damping - spring restoring
  double f_net = f_contact - b_msd * vm - k_msd * (xm - xm_eq);

  // euler integration
  am = f_net / m_mass;
  vm += am * dt;
  xm += vm * dt;

  // push handle back to the left (negative in flipped coords = positive in original)
  force = -f_contact;

  Serial.print(xh_display, 5);
  Serial.print(",");
  Serial.println(xm, 5);
#endif

  // force to torque conversion
  double rp = 0.005; // motor pulley radius (m)
  double rs = 0.075; // sector pulley radius (m)
  Tp = force * (rp / rs) * rh;

  //*************************************************************
  //*** Section 4. Force output (do not change) *****************
  //*************************************************************
  if(force > 0) { 
    digitalWrite(dirPin, HIGH);
  } else {
    digitalWrite(dirPin, LOW);
  }
  duty = sqrt(abs(Tp)/0.0183);
  if (duty > 1) {            
    duty = 1;
  } else if (duty < 0) { 
    duty = 0;
  }  
  output = (int)(duty* 255);
  analogWrite(pwmPin,output);
}

void setPwmFrequency(int pin, int divisor) {
  byte mode;
  if(pin == 5 || pin == 6 || pin == 9 || pin == 10) {
    switch(divisor) {
      case 1: mode = 0x01; break;
      case 8: mode = 0x02; break;
      case 64: mode = 0x03; break;
      case 256: mode = 0x04; break;
      case 1024: mode = 0x05; break;
      default: return;
    }
    if(pin == 5 || pin == 6) {
      TCCR0B = TCCR0B & 0b11111000 | mode;
    } else {
      TCCR1B = TCCR1B & 0b11111000 | mode;
    }
  } else if(pin == 3 || pin == 11) {
    switch(divisor) {
      case 1: mode = 0x01; break;
      case 8: mode = 0x02; break;
      case 32: mode = 0x03; break;
      case 64: mode = 0x04; break;
      case 128: mode = 0x05; break;
      case 256: mode = 0x06; break;
      case 1024: mode = 0x7; break;
      default: return;
    }
    TCCR2B = TCCR2B & 0b11111000 | mode;
  }
}