# Pocket Pouch FM

A playful, independent M-VAVE FM-1 MIDI companion for Koala Sampler, with 64 pad triggers, an eight-track step sequencer, 32 assignable mix/FX macros, and an original eight-voice synthesizer.

![Pocket Pouch preview](Pocket-Pouch-0.3.1-preview.png)

## First public beta: 0.3.1

- Four banks of 16 pads, labeled A1–D16 to match Koala, with standard MIDI notes 36–99.
- Eight local sequencer tracks, 1–16 steps, velocity, mute and optional MIDI clock.
- Assignable MIDI CCs, chromatic keyboard and separate local synth channel.
- Original wave-blend synth, multimode filter, ADSR, modulation, LFO and six patches.
- Save configuration, pattern and current patch. USB MIDI and device-to-host audio capture; phone audio routing remains experimental.

**Important:** this is a MIDI controller and original synthesizer, not a standalone sampler. Samples reside in Koala. The Freenove standalone sampler and 0.5 Rhythm Mutator are separate experimental builds and are not part of this release.

The 0.3 controller was confirmed working with Koala on an Honor Android phone. 0.3.1 corrects the A1–D16 labels, installed successfully using the normal desktop updater and returned the exact full firmware identity after reboot. Rob subsequently confirmed that the phone flasher recognized the unit again and the requested stock V15 round-trip completed successfully. USB audio latency and full controller/synth feature verification remain pending. Do not force flash unsupported or unidentified hardware. See [the user guide](USER-GUIDE.md) and [verification](Pocket-Pouch-0.3.1-Verification.txt).

## Download

[0.3.1 Beta release](https://github.com/SonicAirPollution/Pocket-Pouch-FM/releases/tag/v0.3.1-beta) — FM-1 FWSC, matching complete source, and validation notes. Keep the official stock recovery firmware available and MASTER low during first tests.

## Credit and license

SonicAirPollution – Polka. Built using [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita/Hugelton Instruments and contributors. The complete matching source archive includes MPL-2.0 and upstream license notices. No proprietary Koala code, patches, graphics, or audio are included. Not affiliated with M-VAVE, Elf Audio or Koala Sampler.

