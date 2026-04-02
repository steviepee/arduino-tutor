# C++ vs JavaScript: A Mental Map

You know JavaScript. Here's how C++ and Arduino map to concepts you already have.

---

## The Big Differences

| Concept | JavaScript | C++ / Arduino |
|---|---|---|
| Types | Dynamic (`let x = 5`) | Static, explicit (`int x = 5;`) |
| Memory | Garbage collected | You manage it. On Arduino, almost never use heap (`new`) |
| Runtime | V8 engine, GBs of RAM | Bare metal, 8KB–256KB RAM |
| Event loop | Node.js `process`, browser event queue | `loop()` — your infinite while loop |
| Callbacks | `addEventListener`, `.then()` | ISRs (interrupt service routines) |
| Modules | `import` / `require` | `#include` |
| Console | `console.log()` | `Serial.println()` |
| `undefined` | Exists | Does not exist — uninitialized vars are garbage values |
| Exceptions | `try/catch` | Not used in Arduino — check return values |

---

## Types You Must Know

On AVR-based Arduino/Controllino (8-bit), `int` is only 16 bits (not 32 like on x86).
Always use explicit-width types from `<stdint.h>`:

```cpp
uint8_t   // 0 to 255         — like a byte
int8_t    // -128 to 127
uint16_t  // 0 to 65535
int16_t   // -32768 to 32767
uint32_t  // 0 to 4294967295  — use this for millis() results
int32_t   // signed 32-bit
bool      // true / false
float     // 32-bit float (slow on AVR — avoid if possible)
```

**Pitfall:** `int x = 50000;` overflows silently on AVR. Use `uint32_t` or `long`.

---

## Sketch Structure

Every Arduino program has exactly two required functions:

```cpp
void setup() {
  // Runs once at power-on or reset
  // Configure pins, start Serial, initialize libraries
}

void loop() {
  // Runs forever, as fast as possible
  // This is your event loop — keep it non-blocking
}
```

JS equivalent mental model:
```js
// setup() is like module initialization code at the top level
// loop() is like setInterval(() => { ... }, 0) — tight infinite loop
```

---

## Variables: Scope and Storage

```cpp
// Global — lives forever, in SRAM
int count = 0;

// Local — lives on the stack, gone when function returns
void myFunc() {
  int temp = 42;
}

// Constant stored in FLASH (not SRAM) — use for large read-only data
const char message[] PROGMEM = "Hello from flash";

// Volatile — tells compiler: "another context (ISR) can change this"
volatile bool triggered = false;
```

SRAM on a Controllino MEGA: 8KB. Every global costs real memory. Don't default to `String` — use `char[]`.

---

## Functions

```cpp
// Declaration (at top of file or in .h)
int add(int a, int b);

// Definition
int add(int a, int b) {
  return a + b;
}

// Void — no return value
void blink() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
}
```

No `function` keyword. Return type comes first. Semicolons required.

---

## Classes (Brief Intro)

Arduino libraries are usually classes. You don't need to write them immediately, but you'll use them:

```cpp
// Instantiation — like `new` in JS but without `new` for stack objects
LiquidCrystal_I2C lcd(0x27, 16, 2);  // constructor args

// Method calls — same dot syntax as JS
lcd.begin();
lcd.print("Hello");
```

---

## Preprocessor Directives

These run before compilation — closer to a text substitution engine than runtime code:

```cpp
#include <Wire.h>         // like import — brings in a library
#define LED_PIN 13        // constant substitution — prefer constexpr instead
#define MAX(a,b) ((a)>(b)?(a):(b))  // macro — dangerous, use inline functions instead

#ifdef DEBUG
  Serial.println(F("debug mode"));  // F() keeps string in flash, not SRAM
#endif
```

**Prefer `constexpr` over `#define` for constants:**
```cpp
#define FOG_PIN 8            // no type, no scope — can be accidentally redefined
const uint8_t FOG_PIN = 8;  // typed, scoped — good
constexpr uint8_t FOG_PIN = 8;  // typed, scoped, compile-time — best
```

**Numeric literal suffixes:**
```cpp
delay(1000);            // 1000 is int — fine here
millis() - lastTime >= 1000UL  // UL = unsigned long — use this for millis comparisons
3.14f                   // f = float (not double) — use on AVR to avoid unnecessary precision
```

---

## Pointers (You Will Encounter These)

```cpp
int x = 10;
int* ptr = &x;   // ptr holds the ADDRESS of x
*ptr = 20;       // dereference: set the value at that address → x is now 20
```

JS analogy: objects in JS are reference types — when you pass an object, you're passing a reference. Pointers make this explicit and apply to all types.

Most common use in Arduino: passing arrays to functions, working with strings as `char*`.

---

## Common Gotchas Coming From JavaScript

1. **No automatic type coercion.** `"5" + 3` is a compile error, not `"53"`.
2. **Semicolons are mandatory.** Missing one = compile error.
3. **`=` vs `==` vs `===`** — C++ has `=` and `==`, no `===`. Type coercion doesn't exist.
4. **No `console.log`** — use `Serial.println()` after `Serial.begin(9600)` in setup.
5. **`delay()` blocks everything** — no event loop running underneath. Nothing else happens.
6. **Integer division** — `5 / 2 = 2`, not `2.5`. Cast to float if needed: `(float)5 / 2`.
7. **Array bounds** — no range checking. Writing past an array corrupts memory silently.
