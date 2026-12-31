# Monique

A WCLAP port of [Monique](https://github.com/surge-synthesizer/monique-monosynth) by Thomas Arndt and the Surge Synth Team, a monophonic
synthesizer. There is no release with a version, so this is the newest commit (df7d339, July 2024), which calls itself 1.2.0. It is not an
official build.

Licence: the project offers the MIT licence and the GPL 3 to choose from, its source files name the GPL 3. That is taken here. The bundle also
contains JUCE 8 under the AGPL 3.

Build: `scripts/build-port.sh ../monique` in `circuit-forge`. No submodule is needed.

## What is different

- **Bank B is left out**, 39 programs of another author without a statement of their rights. The 104 programs of bank A are there.
- The logos and trademark texts of plugin formats are gone from the setup page.
- No MTS-ESP tuning, no program changes by MIDI, no feedback to MIDI controllers.
- Assignments of MIDI controllers, mono/stereo, the arpeggiator's "keep" switches and the times for smoothing, morphing and MIDI pickup are saved in
  the project. The original keeps them in files for all projects, or forgets them.

## What works

`check-port.sh` passes. Compared with a native build of the original with its JUCE 7: all 143 programs (also those of bank B) and 30 random
settings with automation, at 44.1 to 192 kHz and different block sizes, differ by less than -58 dB, 38 programs
by less than -100 dB. The rest is put down to the mathematical functions of the two systems, which round differently.

Tried by script in the kit's test page, in Chromium, WebKit and Firefox: choosing, saving, overwriting and renaming programs, all panels and
popups, morphing, assigning a controller, the keyboard, changing the size, reopening the editor, loading a state under every open panel,
choosing a program and loading a state while the host has paused the audio. Themes and the arpeggiator's options in Chromium only.

It takes 5 to 6 % of a core of an M-series Mac while playing, and 3 % without a note.

## What was changed

- "All notes off" (CC 123) and "all sound off" (CC 120) did nothing.
- A reset or a stop left notes, pedals, the delay and the loop recorder as they were. A key held then sounded without end after the next note.
  Now it starts like a new instance, to the bit.
- The chorus wrote behind its buffer after a change to a lower sample rate, and never cleared it.
- Nothing is allocated while playing: held keys are in fixed memory, buffers are made for the slowest tempo (20 BPM) in advance.
- The ladder filter (`src/core/monique_core_LadderFilter.h`) is written anew from a specification, as the original's came from the
  internet without a licence. It clears itself if it runs away, which left the original's silent or broken until a reset.
- Values that are no numbers are refused in states and from the host. The output is limited to ±100.
- It always plays. The original is silent if the host has no transport, and idle in parts while its editor is closed.
- The parameters are JUCE's old kind, by number. Each has an object now; numbers, names, texts and ids are the original's.
- Morphing changes many parameters at once. The engine and the editor each work it out, and the host is asked to read the values once it rests.
- A project with an unchanged program shows that program as chosen, not "0RIGINAL WAS". After loading something else, Save can't
  overwrite the program chosen before.
- Save As and Rename with a name that is taken show the name that was really used ("... - 1").
- The window can't get smaller than the smallest size that is kept.

## As in the original

- The Delete button for programs and themes does nothing.
- All MIDI events of a block act at its start.
- Mono squares the signal. The original's menu with the switch for it can't be opened, so everything is stereo.
- The loop recorder (Fill) keeps playing its loop after the last note and after it is switched off, fading by its release knob.
  "All sound off" (CC 120) ends it, "all notes off" (CC 123) doesn't.
- With some programs the sustain pedal doesn't hold a note.

Not tested: the page in a native host, long sessions, touch.
