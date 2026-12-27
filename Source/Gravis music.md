# UltraSound music

The four 720 KiB disks carry three sequenced pieces. Each one needs its KMS and CFG files, the instrument assignments in BANK0.PAT, the sample descriptions in TIMB0.TIM and the signed 8-bit recordings in WAVE0.TIM. The music stays in your own profile. Flight Deck reads it from the disks you import and keeps the retail game in a separate folder.

| File | Tracks | Tempo | One pass | Repeat point |
| --- | ---: | ---: | ---: | --- |
| TITLE.KMS | 11 | 172 | 77.45 s | 1.34 s, after the opening pickup |
| SCREENS.KMS | 13 | 120 | 31.30 s | Start |
| WIN.KMS | 10 | 160 | 11.71 s | Plays once |

## How it works

`gravis_music.h` reads one pass into interleaved 16-bit stereo on the loading thread. The last argument to `gusmusic::render(folder, name, rate, output, &loopFrame)` receives a frame number. For a one-shot it equals half the number of stereo samples in the buffer. The player can then repeat the menu cues without decoding them again. The decoder rejects incomplete files, unknown instruments and disagreement about end or repeat points across tracks.

The following offsets are relative to the unpacked UltraSound program image, before the DOS load address is added.

- At 0x2EFE0 the program sets the PC timer divisor to 0x1233. The interrupt routine calls the sound service at 0x2F051. The check at 0x2BADD runs the sequencer every fourth interrupt. At 0x366B4 the sequencer reads the tempo and track count. At 0x366EA it divides 0x4E80 by the tempo. Each service adds 0x80 to an accumulator at 0x36BD2, consuming one sequence tick each time it reaches the quotient. The player keeps the integer division but spreads events over the output sample clock. Actual DOS timing can vary with interrupt delays.
- The KMS table points just past each TRAK header. Each event follows a variable-length delay. The music uses program changes, controller changes, pitch bends, note durations and loops. At 0x36E4A the driver saves the repeat position. All tracks agree on that position in the two looping cues.
- The patch lookup at 0x36344 uses a 192-byte index followed by 20-byte records. At 0x37A5F the driver adds the note to the patch's tuning byte. All 119 frequencies at 0x3BAE0 match the rounded equal-tempered frequencies used by the player. The bank has 14 waveforms with non-consecutive IDs. Multiple programs share a sample, including the toms.
- The note handler scales the patch gain by channel volume and reads the pan position. The controller handler at 0x3800C handles volume and pan. The renderer follows the supplied pitch bends and loop offsets. It uses linear sample interpolation, a short release ramp, stereo panning and peak headroom in place of a physical card's mixer.

## Checks

The importer was tested in a disposable profile against all four images. All 55 files matched a second extraction byte for byte. A damaged fourth image was rejected before changing the installed bank. Importing again from loose images repaired a deliberately damaged copy and preserved the previous directory.

All 34 tracks decoded in standalone checks at 8, 44.1, 48 and 192 kHz. At 48 kHz the three passes measured 3,717,760, 1,502,398 and 562,275 stereo frames respectively, with distinct left and right channels and no clipped samples. These checks cover file reading and playback timing. A recording from a real UltraSound card would be needed to compare hardware timing and mix levels.
