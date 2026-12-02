# Quicksave latency in Rift Crystal

F5 pauses gameplay while it drives the native save menu and writes Slot33. In the December 2 Rift Crystal player log, two saves took 337 and 360 ms from the request to gameplay. A fresh D3D11 run on a private copy of the Order of the Flame card, with audio enabled and card tracing off, took 366 and 389 ms. The two requests took 158 and 177 ms to reach the native writer. After both saves, F8 restored the new quicksave and the game exited with code 0. The multi-second freeze in the November 1 report did not recur.

With card tracing on, two Rift Crystal overwrites produced 1,319 and 1,317 memory-card write calls between request and gameplay. The calls include 1,317 and 1,315 writes on the save file descriptor. Each successful write currently calls `fflush` under the card mutex. The trace spent 334–357 ms between arming the native operation and entering the save file's close, including the cost of printing thousands of trace lines. This identifies repeated flushing as a candidate for a buffering change but does not measure the time spent in `fflush` alone. The memory-card API already exposes an explicit flush and checks close errors.

Close invokes the preview observer synchronously. It reads back a 4096 × 4096 RGBA frame (64 MiB), hashes the save, scales the image to 1024 × 1024, then writes and replaces a PNG. The observer logged completion 28–32 ms after the traced close entry. Both HD preview readers accept slots 1–32, while the writer accepts Slot33. The native thumbnail still lives in the save. Skipping the unused HD companion avoids the readback and PNG work for each F5.

The private runs are under `build/harness/quick-save-review-rift` and `build/harness/quick-save-review-rift-clean`. The clean run measures elapsed wall time between the request and return-to-gameplay logs. The trace run identifies work within that interval.

## Fix and verification

The card runtime now buffers writable `.rsg` streams in 64 KiB chunks. An explicit card flush or successful close
still publishes the bytes. A failed flush or close blocks the save-written observers. The preview observer accepts
the same manual slots as the load screen, so Slot33 keeps its native thumbnail and skips the HD frame readback.

| Rift Crystal, five F5 overwrites per executable | Before | After |
| --- | ---: | ---: |
| Request to gameplay, median | 352 ms | 323 ms |
| Request to gameplay, range | 339–485 ms | 314–345 ms |
| Native operation armed to gameplay, median | 210 ms | 172 ms |
| HD preview images written | 5 | 0 |

Both Windows runs used D3D11 with audio enabled and ray reflections and shadows disabled. Each started from the
same copied Rift Crystal card via F8, performed five F5 overwrites, and restored the result with F8. All 114
manual-slot files on each copy matched the source card. Logs and screenshots are under
`build/harness/quick-save-rift-before2` and `build/harness/quick-save-rift-final`. The first fixed run, before the final
multiplayer-only rebuild, measured 321 ms from request to gameplay.

In an isolated Windows CRT replay of a real 133,856-byte Rift Crystal save split into 1,315 chunks, the median
write-and-close time dropped from 5.37 ms to 1.14 ms over 16 alternating samples per policy. Every replay produced
the original bytes. That measurement isolates host file I/O. The in-game path also includes serialization, the
pause and slot screens, and resuming gameplay.

## Native save follow-up

The lifecycle trace put about half of the remaining F5 pause before the writer starts. Most of that time is spent
entering the pause and save screens and waiting for the native slot list. Sampling inside the writer pointed to the
linear object-reference lookup and its virtual array accessor. Each Rift Crystal save uses about 2,586 of those lookups.

During a quicksave, the runtime now scans the flat handle table directly when the native accessor, table layout and
memory bounds match. It returns the same first matching index and falls back to the native lookup for other layouts.
F5 also clears the native flag that reserves one frame for the “Reading…” label, which the quicksave overlay already
covers. The scan, overwrite selection, native serializer and error dialogs still run.

| Rift Crystal, five overwrites per run | Control | Flat lookup only | Installed, both changes |
| --- | ---: | ---: | ---: |
| F5 request to gameplay, median | 322 ms | 308 ms | 293 ms |
| F5 request to gameplay, range | 318–334 ms | 286–356 ms | 282–324 ms |
| Inside the native writer, median | 95 ms | 72 ms | 61 ms |
| Guest frame intervals before arming | 6 | 6 | 5 |

The control and lookup-only runs used the same executable with `DRAKAN_QUICKSAVE_FAST_LOOKUP` off and on. The
installed run also removed the reading frame. All three used D3D11 with audio enabled and ray reflections and shadows
disabled. Logs are under `build/harness/quick-save-reference-native`, `build/harness/quick-save-reference-flat`,
and `build/harness/quick-save-native-final`. All five overwrites wrote a native save. The installed run moved Rynn
about 740 units away and F8 restored her exact coordinates. All 114 manual-slot files matched the source card.

`PS2X_PROFILE=75` with `PS2X_PROFILE_QUICKSAVE=1` samples guest PCs only during the Slot33 writer. The remaining
measured pause includes the transitions into and out of the native save screen and synchronous serialization.
