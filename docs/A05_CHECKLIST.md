# Samsung A05 checklist

Install the app, then tick what works. Nothing here counts as working until it
has been tried on the phone.

**Starting**
- [ ] The app installs and opens in landscape
- [ ] The picture fills the screen sensibly, with no stretched or cut-off parts
- [ ] Textures show properly (no black squares)

**Touch**
- [ ] ◀ ▶ and JUMP respond at once
- [ ] Running and jumping work with two thumbs at the same time
- [ ] Holding JUMP goes higher than a tap
- [ ] PAINT, then dragging, draws the block where the finger is
- [ ] FEED works near Umbra
- [ ] No button covers something you need to see

**Playing**
- [ ] Level 1 makes sense without anyone explaining it
- [ ] Levels 3 and 4: Umbra eats the bridge, and it still feels fair
- [ ] Level 9: the dark part is dark, but playable
- [ ] The story pictures are clear without words

**Phone behaviour**
- [ ] The game pauses when a call comes in or you press Home
- [ ] The Back button pauses, then goes back
- [ ] Progress is still there after closing the app
- [ ] Vibration works, and can be turned off in Settings
- [ ] Sound has no crackling

**Speed**
- [ ] Levels 1, 9 and 10 feel smooth all the way through
- [ ] After 15 minutes the phone is not too hot, and it has not slowed down

If something fails, note the level and what you did. With a USB cable,
`adb logcat -s raylib Lumbra` shows the game's log.
