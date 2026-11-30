# Mounted input during Alwarren's Soul Wanderer cinematic

The “Meeting Tuiri” sequence starts when mounted Arokh enters the detector near the tunnel entrance. During the staged
landing, the controlled actor can regain its update flag (`handle+4`, bit `0x20`) before the cinematic ends. The old
input gate released mouse steering on that flag change. The camera still had bit `0x2000` set at `+0x48`, and the
global scripted-input word at `0x4fbafc` was zero. The original build applied mouse yaw and pitch while the sequence
was still running.

The mounted input gate now checks the camera's scene-control bit as well as the actor's update flag while a sequence
is active. The gate centres the sticks and blocks gameplay buttons and direct command presses. Start still skips the
scene, and Select remains available. Cross is blocked during the hold because the flight controls also use it to dive.

The regression test sets the actor's update flag while the camera still holds the scene. It failed on the original
input code and passed after the change. The in-game runs used copies of a mounted Alwarren checkpoint and placed
Arokh at the encounter trigger before supplying movement, look, and attack input. In both mouse and stick steering
modes the inputs left his position, orientation, and breath unchanged during the stationary part of the cinematic.
Arokh responded to movement after natural completion and after Start skipped the scene. The logs and RAM samples
are under `build/harness/soul-wanderer-*`.
