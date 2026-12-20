# Entropy32 Plus

![Assembled PCB](images/entropy32.png)

**Entropy32** (aka *The Universe Bifurcator*) is a dedicated Bitcoin seed phrase generator that uses radioactive decay as its entropy source. It's completely open source and designed to be simple, auditable, and buildable by anyone with readily available components.

## Why radioactive decay?

Pseudo-random number generators are deterministic — given the same seed, they always produce the same output. True randomness for something as consequential as a Bitcoin wallet's seed phrase should come from a physical process nobody can predict or manipulate. Radioactive decay is quantum-mechanically random: the timing of individual decay events is fundamentally unpredictable, making it an ideal entropy source for generating cryptographic secrets.

## How it works

1. A Geiger counter detects decay events from a radioactive source (or background) and outputs a pulse via a 3.5mm audio jack.
![GMC-320S Geiger Pulse](images/raw0.png)
2. An LM393 comparator IC then takes the 0-1.5V pulse and compares it to a bias of ~0.5V via a voltage divider such that if V>0.5V we get HIGH else LOW.
![GMC-320S Geiger Pulse](images/lm3930.png)
3. The timing between events is captured and compared in non-overlapping pairs (each inter-arrival time feeds exactly one comparison, so adjacent output bits never share an input interval). Each resulting bit passes two continuous NIST SP 800-90B health tests (Repetition Count Test and Adaptive Proportion Test) before it's fed through SHA-256 conditioning to whiten the raw entropy and remove any bias — if either test trips, the device halts rather than generating a seed from a degraded source.
4. The conditioned entropy is mapped to words from the standard BIP39 English wordlist.
5. A simple button-driven, state-machine UI walks you through generating and displaying your seed phrase — entirely offline, with no wireless connectivity, no persistent storage of the seed, and no software dependencies beyond the device itself.

## How long does it take to generate a seed?

The firmware always fills a 512-bit raw pool before conditioning — that's true whether you pick a 12-word or 24-word phrase, since the seed length only changes how many of the whitened bits get used afterward, not how much raw entropy gets collected. Because of the non-overlapping interval pairing described above, each output bit costs two Geiger pulses, so at a steady count rate the pool fills in roughly:

```
minutes ≈ 1024 / CPM
```

The device's collection screen shows live CPM and a running ETA using this same math, so you don't need to do it by hand. Actual CPM depends heavily on your specific tube, source activity, distance, and shielding — treat the table below as a rough guide, not a spec, and follow appropriate safety/legal practices for any check source you use:

| Source | Typical CPM | Time to fill the pool |
|---|---|---|
| Ambient background | ~15–25 CPM | ~40–70 min |
| Uranium glass ("vaseline glass") | ~50–100 CPM | ~10–20 min |
| Thoriated tungsten welding rod (2% ThO₂) | ~100–200 CPM | ~5–10 min |
| Am-241 foil (smoke detector ionization chamber) | ~300–800 CPM | ~1.3–3.5 min |
| Low-activity calibration/check source | ~1,000–3,000 CPM | ~20 sec–1 min |
| High-activity check source (close contact) | ~5,000–10,000+ CPM | ~6–12 sec |

## Hardware

- Custom PCB built around an [ATmega328P microcontroller](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf), designed in [KiCad](https://www.kicad.org/)
- Geiger counter module as the entropy source (currently designed to take the 3.5mm output of the [GQ Electronics GMC-320S](https://www.gqelectronicsllc.com/comersus/store/comersus_viewItem.asp?idProduct=5787))
- [LM393 comparator IC](https://www.ti.com/product/LM393)
- Push-button interface for on-device operation
- Serveral common passives i.e. resistors, capacitors, and LEDs
- 16MHZ crystal oscillator
- 0.91" OLED display with I2C adaptor
- PJ320E 3.5mm audio jack
- USB-C receptacle 6 pin
- header pins

<p align="center">
  <img src="images/atmega328p.png" alt="ATmega328P" height="200">
  <img src="images/GMC-320S_350.png" alt="GMC-320S Geiger counter" height="200">
</p>

## 3D printed case

I have included a custom designed basic case which you can 3d print to protect your device. The design works by allowing the board to slide on tracks into the case, once inserted all the way, a small prong prevents the board from sliding back out. If you plan to use this case be sure to hold the board down while unplugging the USB and/or the 3.5mm audio cable as this would otherwise put excessive strain on the prong to the point it may break off and fail. 

![Basic Case](images/basic-case.png)

## Repository contents

| File | Purpose |
|---|---|
| `entropy32_plus.ino` | Main firmware — state machine, entropy capture, and UI logic |
| `sha256.h` / `sha256.cpp` | SHA-256 implementation used to condition raw entropy |
| `bip39_wordlist.h` | BIP39 English wordlist, compiled into firmware |
| `button.h` | Button state struct used by the debounce logic |
| `logo_bitmap.h` | Boot splash bitmap, compiled into firmware |
| `tools/english.txt` | Source BIP39 wordlist |
| `tools/generate_wordlist.py` | Script to regenerate `bip39_wordlist.h` from `english.txt` |
| `tools/generate_logo_bitmap.py` | Script to regenerate `logo_bitmap.h` from a rendered image |
| `KiCad/...` | Schematics, PCB and other files |
| `KiCad/production/...` | Fabrication data: bom, zipped fab files, and positions etc |
| `enclosures/...` | 3D print files for cases & enclosures |

## Building it yourself

![Entropy32 schematic](images/schematic.svg)

The Arduino sketch (`entropy32_plus.ino`) and its accompanying `.h`/`.cpp` files must remain in the same top-level folder for the Arduino IDE to compile correctly — it doesn't recurse into subfolders for sketch code. Open `entropy32_plus.ino` in the Arduino IDE, verify your board settings for the ATmega328P, and flash as normal.

Use the KiCad files to tailor the board to your liking before fabrication or use the premade production files to order your board and/or pick and place from your preferred fabrication plant i.e. JLCPCB or PCB Way etc.

### Programming a bare ATmega328P

A freshly fabricated board has a blank ATmega328P — there's no bootloader on it and no USB-to-serial chip to flash it through, so the usual "select a port and hit upload" Arduino flow doesn't apply until it's been programmed once via the ICSP header exposed on the board.

1. **Wire up an ISP programmer.** Either a second Arduino running the `ArduinoISP` example sketch, or a dedicated programmer such as a USBasp, connected to the ICSP header. If using a USBasp, make sure it's set to 5V logic to match this board.
2. **Burn the bootloader.** In the Arduino IDE, select **Arduino Uno** or **Arduino Nano** as the board type (either is a stand-in for a bare ATmega328P at this stage), select your ISP programmer under Tools → Programmer, and run **Tools → Burn Bootloader**. This also sets the fuses for running off the board's 16MHz external crystal rather than the internal oscillator.
3. **Flash the firmware.** With the bootloader in place and the board running at 16MHz external clock, open `entropy32_plus.ino` and upload it via **Sketch → Upload Using Programmer** (still through the same ISP connection — the board has no onboard USB-serial chip for a normal serial upload).

## Flash footprint

Geiger pulse capture, the SP 800-90B runtime health tests, SHA-256 conditioning, the full BIP39 wordlist, the OLED driver, and the entire menu/boot UI all fit on the ATmega328P's 32KB of flash — with 292 bytes to spare (Arduino Nano, ATmega328P old-bootloader profile; avr-gcc 7.3.0, Arduino AVR core 1.8.7):

```
Sketch uses 30428 bytes (99%) of program storage space. Maximum is 30720 bytes.
Global variables use 1059 bytes (51%) of dynamic memory, leaving 989 bytes for local variables. Maximum is 2048 bytes.
```

Breakdown of where it all goes, pulled from the compiled `.elf` with `avr-size`/`avr-nm`:

| Symbol | Bytes | What it is |
|---|---|---|
| `BIP39_WORDLIST_BLOB` | 13,117 | The official 2048-word BIP39 English wordlist |
| `main` (loop + inlined UI code) | 3,074 | State machine, screen drawing, menu logic |
| `SHA256::transform` | 2,290 | The SHA-256 compression function |
| `vfprintf` | 948 | Pulled in by `snprintf`, used for CPM/ETA/progress formatting |
| `u8x8_font_5x7_r` | 764 | Built-in OLED font glyph table |
| U8x8 / TwoWire internals | ~1,100 | I2C + SSD1306 driver plumbing |
| `LOGO_BITMAP` | 384 | Boot splash bitmap |
| `K` (SHA-256 round constants) | 256 | Fixed SHA-256 round constants |

The wordlist alone is 43% of the chip. Adafruit_GFX + Adafruit_SSD1306 don't fit alongside it — see the note in `entropy32_plus.ino` — which is why the firmware talks to the display through U8x8's text-only mode instead.

## Health tests and entropy assessment

The firmware runs the two minimal continuous health tests NIST SP 800-90B requires of a noise source at runtime — a Repetition Count Test (cutoff 21) and an Adaptive Proportion Test (512-bit window, cutoff 311), both set for a false-alarm rate of 2⁻²⁰ assuming 1 bit of min-entropy per bit (see `runHealthChecks()` in `entropy32_plus.ino`). If either trips at any point before the seed is generated, including while the seed-length menu is open, the device halts instead of generating a seed. Runtime health tests only catch a stuck or badly degraded source. They do not show that the source has enough entropy.

The APT cutoff was 328 before this revision. That value came from a normal approximation with the wrong z-score: it gave a false-alarm rate of about 2⁻³³, not the 2⁻²⁰ stated, and so a less sensitive test. 311 is the exact binomial cutoff.

### Full-length entropy assessment (2,000,000 edges)

A 23-day capture (2026-10-03 to 2026-10-26) was logged with [Entropy32 Recorder](https://github.com/captainchapster/Entropy32-Recorder). The recorder is a separate board that timestamps the same post-LM393 D2 rising edges the firmware reads. It captured 2,000,000 edges (~61 CPM average) with zero buffer overruns or transport drops. The source was a GMC-320S Geiger counter beside a glass jar of cut-up 2% thoriated tungsten welding electrodes, on top of background radiation.

The intervals were put through the firmware's exact bit derivation from this repository at `2b9893a`: 200 µs minimum interval, non-overlapping pairs and ties discarded. No intervals fell under the 200 µs cutoff (the detector's dead time is ~750 µs) and there were no ties. That produced 999,999 comparison bits (500,205 zeros, 499,794 ones, within 0.4 standard deviations of a fair coin). Those bits were assessed with NIST's [`ea_non_iid`](https://github.com/usnistgov/SP800-90B_EntropyAssessment) (v1.1.8):

| Estimator | Min-entropy (bits per bit) |
|---|---|
| Most Common Value | 0.996 |
| Collision | 0.885 |
| Markov | 0.996 |
| Compression | **0.828** |
| t-Tuple | 0.895 |
| LRS | 0.984 |
| MultiMCW prediction | 0.996 |
| Lag prediction | 0.998 |
| MultiMMC prediction | 0.983 |
| LZ78Y prediction | 0.983 |

The assessed min-entropy is the lowest of these: **H ≈ 0.828 bits per comparison bit**, set by the compression estimator. At that rate, the 512-bit raw pool holds about 424 bits of min-entropy before SHA-256 conditioning. That is well above the 256 bits a 24-word phrase needs.

What this does and doesn't show:

- **The dataset is one bit short of the 1,000,000-sample size.** 2,000,000 edges give 1,999,999 intervals and so 999,999 non-overlapping pairs. `ea_non_iid` prints a warning about it, and the recorder's `verify_evidence.py` therefore labels the package a pilot. The missing sample makes no practical difference to the estimates, but the recorder now stops captures on the comparison-bit count so the next run will clear the threshold.
- Only the sequential-dataset non-IID estimators were run. The SP 800-90B restart tests were not.
- It covers one device, one Geiger tube, one source and one environment. The enriched source ran at ~61 CPM; a background-only setup is slower, and this run says nothing about other builds or sources.
- It is an entropy assessment, not NIST certification or formal validation.
- Replaying the firmware's runtime health tests over the 999,999 assessed bits: the APT never trips (the highest same-value count in any window is 301, against a cutoff of 311). The RCT trips twice, on runs of 26 and 24 ones, so a device fed this exact stream would have halted twice and needed a power cycle. For fair coin flips about 0.48 such runs are expected in this many bits, so seeing two is somewhat unusual (p ≈ 0.08) but within chance. The intervals behind both runs look like ordinary decay, with no sign of double-triggering. This replay is not part of `verify_evidence.py`.

The raw edges, derived bits, full tool output, manifest and SHA-256 checksums are all published in the [evidence directory](https://github.com/captainchapster/Entropy32-Recorder/tree/d126967329e564d2764d65eb4a7c00ae7588aace/entropy32_sp80090b_2026-10-03a). Running `python tools/verify_evidence.py entropy32_sp80090b_2026-10-03a` in that repository re-derives the bits from the raw edges and checks every count and hash.

### Earlier pilot (10,000 edges)

Before the full-length run, a 10-hour pilot captured 10,000 edges (~17 CPM) and was derived with this repository at `311c859`. That produced 4,999 comparison bits (2,543 zeros, 2,456 ones). `ea_non_iid` assessed them at **H ≈ 0.738 bits per comparison bit** (collision estimator; compression was not run at that size). That is lower than the full-length result, most likely because the estimators' 99% confidence bounds are wide with so few samples. The source and setup details for that run were not recorded. Its [evidence directory](https://github.com/captainchapster/Entropy32-Recorder/tree/1d47487bc94c2b7c9baa2feec54d4443b60ba87c/entropy32_sp80090b_2026-09-22a) is kept for reference.

Please verify the entropy source you intend to use; otherwise, understand that you are using the device at your own risk.

## Disclaimer

This is a hobbyist/educational project. If you use it to generate a real Bitcoin seed phrase, understand the risks: verify the entropy quality yourself, review the code, and never trust a seed-generating device (this one included) with significant funds without independent auditing.

## Licenses

- For firmware/software, see [`MIT LICENSE`](./LICENSE).
- For hardware, see [`CERN-OHL-S v2 LICENSE`](./LICENSE-HARDWARE).