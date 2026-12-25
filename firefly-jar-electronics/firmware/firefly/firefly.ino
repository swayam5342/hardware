// Firefly: one lone board that hurries a little whenever it sees another one flash.
// Every board runs this same program. There is no leader and no data wire.
//
// ATtiny412, Arduino IDE with the megaTinyCore boards package.
// Tools menu: Chip ATtiny412, Clock 10 MHz internal, Programmer SerialUPDI.
//
// Pin 1  +5 V          Pin 8  ground
// Pin 2  PA6 -> 330 ohm -> tail light
// Pin 3  PA7 <- both light sensors, with 22k to ground
// Pin 6  UPDI (programming)

#define LED PIN_PA6
#define EYE PIN_PA7

const int PERIOD = 1500;  // ms between flashes when alone
const int FLASH  = 90;    // ms the tail stays lit
const int REST   = 300;   // ms after its own flash when it ignores others
const int NUDGE  = 12;    // % of its own wait so far that it skips when it sees a flash
const int RISE   = 30;    // brightness step that counts as a flash (tenths of an ADC count)

int phase;                // ms since this firefly last flashed
long room;                // slow average of the room light, times 256
bool seen;                // still looking at the same flash
int ring[10], sum;        // the last 10 ms of light: evens out the flicker of mains lamps
byte at;

// Runs once a millisecond. Returns whether the tail should be lit.
bool tick(int light) {
  if (++phase >= PERIOD) phase = 0;
  sum += light - ring[at];
  ring[at] = light;
  if (++at == 10) at = 0;

  if (phase < REST) {                       // its own flash would blind it
    if (phase > FLASH + 10) room += (((long)sum << 8) - room) >> 6;
    seen = true;
    return phase < FLASH;
  }
  long above = ((long)sum << 8) - room;
  if (above < ((long)RISE << 8)) {
    room += above / 64;                     // follow the room
    seen = false;
  } else {
    room += above / 2048;                   // a lamp switched on fades in slowly
    if (!seen) phase += (long)phase * NUDGE / 100;   // someone flashed: hurry a little
    seen = true;
  }
  if (phase >= PERIOD) phase = 0;
  return phase < FLASH;
}

byte last;

void setup() {
  pinMode(LED, OUTPUT);
  unsigned long s = 1;
  for (byte i = 0; i < 10; i++) s = s * 31 + (&SIGROW.SERNUM0)[i];  // every chip has its own number
  phase = s % PERIOD;                       // so each one starts at a different moment
  int light = analogRead(EYE);
  for (byte i = 0; i < 10; i++) { ring[i] = light; sum += light; }
  room = (long)sum << 8;
  last = millis();
}

void loop() {
  byte now = millis();
  while (last != now) {
    last++;
    digitalWrite(LED, tick(analogRead(EYE)));
  }
}
