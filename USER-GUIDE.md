# Pocket Pouch FM 0.3.1 — SonicAirPollution - Polka

Experimental independent M-VAVE FM-1 firmware, combining a hardware MIDI controller and an original wave-blend synthesizer for Koala Sampler. Not affiliated with Koala Sampler or Elf Audio. Inspired by documented musical controls, not a port of proprietary source, assets, presets or audio.

## First physical test (one FM-1 only)
1. Keep the other FM-1 on known-good firmware. Keep MASTER low.
2. Use FM-1 Computer mode and your normal accepted .fwsc installer (not USB/SD host). This experimental beta passed native and host tests, and was installed successfully on one FM-1 using the normal updater. It is not hardware certified. Do not force flash an unknown chip or bypass a rejected identity. Keep stock V15 recovery handy.
3. After boot, reconnect a USB-C data cable and open Koala > Settings > MIDI. Choose device Pocket Pouch FM-1, default pad channel 1, MIDI Note Offset 36/C1, Use MIDI mapping OFF. Press the sixteen white keys; BANK A notes 36–51 correspond to Koala's grid bottom-left (A13) to top-right (A4). OCT +/- or the first four black keys select banks A–D (notes 36–99). Hold both OCT buttons to send panic/all notes off.
4. For a synth audio test, lower MASTER and press SEL. Play keys on FM-1. Confirm Koala receives audio from the FM-1 as its USB input before recording. The external synth defaults to incoming MIDI channel 2, separate from pad-control channel 1. In Koala create a MIDI-OUT pad (requires the feature in your Koala edition), select Pocket Pouch and channel 2, play/sequence notes. Listen through the FM-1 output or Koala's recording path. USB audio capture is enabled on the device; actual Android/iOS device routing and simultaneous MIDI/audio need testing. Do not assume phone speaker playback through FM-1; host-to-FM-1 audio playback is disabled.
5. Check SAVE, restart normally, verify configuration, pattern and current patch, then test normal return to stock V15 and a known-good custom firmware. If the phone flasher cannot identify the device, retry after a phone restart or use the normal fm1-base desktop updater; never force an unknown flash chip.

## Interface
Sampler-inspired dark plum theme, coral/rose pads, pastel bank colors and purple synth panels. Scope, filter response sketch, envelopes and LFO graphics are independently drawn illustrations.

## Controller
- HOME: pads. K1 velocity, K2 bank, K3 channel, K4 local BPM.
- EDIT: MIX macros, four CC banks. FX: PERFORM macros, four CC banks. K1–K4 send absolute CC values; OCT +/- or PRESET selects macro bank. White keys still play sample pads. CC ranges MIX 20–35, FX 36–51. These are assignable in Koala, not hardcoded mixer readback. The display is local value only.
- PLAY/REC outside the local sequencer send CC80/81, momentary 127/0. Use Koala's MIDI Learn for the desired controls. **With Use MIDI mapping ON, Koala requires learning pads too; there is no default note fallback**. Map all 64 pads if using bank A–D direct notes, and the 32 macros/transport controls you actually want. For a quick pad-only first test, leave MIDI mapping off.
- SEQ: eight independent pad tracks with the left eight black keys selecting track; the 16 white keys toggle steps. K1 tempo (40–240 BPM), K2 loop length 1–16, K3 pad destination A1–D16, K4 velocity. PLAY starts/stops local pattern; REC mutes selected track. K3 modifies the selected track's destination, not Koala's selected pad. Default empty pattern. MIDI clock output optional GLO K3 (24 PPQN), default OFF. Do not run Koala's own identical pattern and the FM-1 pattern simultaneously unless intentional.
- ARP: chromatic USB MIDI keyboard. K1 velocity, K2 octave, K3 channel, K4 mod wheel. OCT +/- shifts octave.
- GLO: pad channel, velocity, clock send, BPM. ALGO selects synth receive channel; choose a different channel from pad controls. SELECT encoder cycles all pages, SAVE stores settings and current patch only with local transport stopped.

## Original synth
- SEL opens SYNTH OSC. All 27 keys play local synth on synth pages, without sending duplicate notes to Koala. External MIDI notes receive on the separate synth channel on all pages.
- OSC: blend saw, pulse, sub saw and noise; morph changes pulse width and waveform drive. K3 oscillator pitch +/- two octaves (2 = neutral), K4 glide. SEL toggles mono/poly, ALGO also sets it. Eight poly voices and mono last-note priority. OCT buttons transpose local keyboard.
- EDIT from a synth page opens resonant FILTER: cutoff, resonance, LP/HP/BP/notch, drive.
- ENV cycles AMP ADSR, MOD ADSR, then modulation routing. MOD ROUTING K1 time scaling, K2 target (pitch/shape/morph/cutoff/amp), K3 signed depth (64 neutral), K4 synth receive channel.
- LFO: K1 sine/square/triangle/falling/rising ramp/sample & hold/noise, K2 free rate or tempo division, K3 target, K4 bipolar depth (64 neutral). SEL toggles tempo sync, ALGO retrigger. Tempo sync follows FM-1 BPM, not yet external clock recovery.
- PRESET encoder chooses six original patches: Pouch Bass, Velvet Pad, Dust Hit, Pulse Lead, Hollow Air, Init. SELECT can cycle to SYNTH PRESETS; K1 also browses. Current edited patch saves with SAVE. CC74 cutoff, CC71 resonance and CC1 morph received on synth channel. No Quokka preset file import, no claim of bit-identical sounds, no audio/sample file extraction.
- Panic: both OCT buttons. MASTER low at first audition. The synth output has bounded saturation and gain smoothing; CPU headroom, real sound, USB audio latency and device compatibility need physical verification.

## References
- Koala standard note map: https://koalasampler.com/help/midi/which-midi-note-plays-which-pad.html
- MIDI Learn and audio setup: https://manual.koalasampler.com/mobile/8-settings/
- Public Quokka interface and MIDI-OUT: https://manual.koalasampler.com/mobile/4-sample/

Credits: fm1-base by Charles Vestal, felucca-bsp by Leo Kuroshita and contributors. Independent firmware and original synth by SonicAirPollution - Polka. MPL-2.0 app and base with retained upstream notices. First public beta, 0.3.1.




## 0.3.1 correction
Koala pad labels count from the top-left (A1–A16), while MIDI starts at the bottom-left (A13 MIDI 36). All four banks now display the bank letter and Koala pad number beside the unchanged MIDI note. The sequencer destination and both encoders browse A1 through D16 in Koala's label order; stored internal MIDI indices are unchanged. SAVE your current settings before updating. This is the phone-first branch; the Buddy build is preserved separately.


