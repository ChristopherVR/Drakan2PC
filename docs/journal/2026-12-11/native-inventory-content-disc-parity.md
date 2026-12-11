# Native inventory page mouse input on PAL and USA

The Spells, Skills, Journal and shop hooks use the addresses for the running disc. The native selector reads
and writes the selected spell at controller `+0x4b4` on PAL and `+0x4b0` on USA. The spell renderer reads the
list and count at player `+0x1028/+0x1030` and `+0x1024/+0x102c`, respectively. Journal and shop capture use
paired call returns and the original section projections. The blacksmith setup uses the existing shop harness
with the profile's native opening routine.

Both Windows builds used the same pointer gesture to select Ice Blast and start its summon. The native spell
index changed from 0 to 1, and the player entered summon state 1. A separate run used the native Level Up
command to give Rynn an unspent point. Hover selected Archery, a click raised it from 1 to 2, and scrolling
down over the row refunded the point and restored Archery to 1.

Both Windows builds loaded an isolated Surdana card funded through the native Increase Gold command. The mouse
selected the Iron Short Sword in the blacksmith's second cell and opened the native Buy prompt. Confirming the
purchase added an inventory item and reduced the balance from 10,000 to 9,790 on each disc. The eight-item strip
kept its original selection on hover. Both runs exited through the script.

Both builds opened the Journal on the Surdana primary quest. The wheel over the text left the Journal open.
The wheel below the page switched to Equipment. Surdana had one region and one short quest at this checkpoint,
so arrow clicks and scrolling longer entries remain open.
