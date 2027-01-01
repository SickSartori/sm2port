# Changelog

## 0.2.6 (in development)

### Fixed

- **The final fight with Doc Ock no longer goes back to the flight to the warehouse** (issue 17). Since 0.2.0 the city
  loads faster than on the Xbox, and the mission took a short gap in the loading of the arena for its end: it went on
  before all nine control panels were there, and the game started the mission over. It now waits for one second without
  loading, and so do the other missions with the same wait: they start about a second later. Tried with the save of the
  player who reported it: at 30 fps the mission started over each time without the change and never with it, and at 60 and
  120 fps the fight starts too. Not tried: the fight to its end, and a Steam Deck.
  The European disc in French, German and Spanish has that part of the game elsewhere, and a player's log shows the same
  restarts there: the change is now looked for by its content, and if it is not found the city loads at the Xbox's pace.
  Not tried on that disc.
- **At 120 fps the films play at their own speed** (issue 17). They ran twice as fast, ahead of their sound: they show a
  picture every second refresh of the screen, and at 120 fps the port gives the game twice as many. Measured on the two
  opening films: 10.4 seconds each at 60 and at 120 fps, 5.2 before at 120.
- **sm2port starts from a folder with any letters in its name.** A Windows user name or a folder with letters the PC's
  language does not have (Cyrillic or Japanese on an English Windows, or the Polish ł) closed it at the first start
  without a word, and again each time a setting was saved. Needs Windows 10 version 1903 or later.
- **The settings are kept when the disk fills up while they are written**: a file cut short could take the place of the good
  one.
- **Your settings no longer get lost** when the window is moved or resized at the moment the launcher saves something else:
  `sm2port.ini` could be left with a few lines only, and the disc, the picture and the rest went back to their defaults.
- **Play no longer hangs for 21 seconds on a network that does not answer**, where the launcher was still waiting for its
  update check: about 8 now.

## 0.2.5 (2026-12-29)

### Fixed

- **In a wide picture, objects no longer vanish near its sides** (issue 13). The renderer leaves out each object past planes
  of its own, 45 degrees from the middle, while the 16:9 view added in 0.2.4 reaches 53: roof vents, air conditioners and the
  walls and roofs of buildings that stood whole in the last eighth of the picture, on either side, were missing, and came
  back as the view turned to them; a 21:9 screen lost more than a fifth on each side. The planes now follow the view. In
  test turns of the camera over the rooftops most had something missing at a side; with the fix nothing was found missing.
- **Objects in plain sight no longer vanish from a roof.** The game leaves out what is behind a building, and takes a
  building for the two diagonals of its plan: from its own roof or courtyard those stand in the open air, and hid water
  towers, roof vents, skylights, lamps, trees and cars that nothing covers, on and off as the view turned. From inside a
  building's plan its diagonals now hide nothing. Seen near the Daily Bugle, where one view had lost three water towers;
  the same views now lose none. The game's own mistake, whatever the picture's shape.
- **A building no longer loses its windows and lights as the view turns to it** (issue 13). The game draws buildings in full
  detail up to 220 meters away, but with the view tilted down it measured that short straight ahead: a building 150 to 220
  meters away, across a park for example, was a plain dark front in the middle of the picture and got its detail back at
  either side. The 16:9 view added in 0.2.4 brought this out: at the same place 4:3 shows nothing wrong. The distance is now
  the same wherever you look. Farther buildings stay plain, as on the Xbox; Settings > Graphics > Draw distance moves that
  limit.
- **A gap in the sound no longer leaves it late.** When the PC could not feed the sound device for a moment (a load, another
  program), the sound went on from where it had stopped while the game had gone on: a scene's speech and music stayed that
  much behind the picture until its end. The mixer now skips what the gap took, a third of a second at most, as the game
  does. Measured in the first scene with a gap of 200 ms made on purpose: 160 ms late to the end before, none now.
- **A stall right before a voice no longer leaves the picture ahead of it.** The game spreads the time a stall took over the
  15 frames after it, and when a scene's sound started in between, the characters moved early until that sound ended: the
  whole first scene, or a whole line where every line is a sound of its own. The time lost before the sound starts is now
  left out; a stall during it is caught up with as before. Measured with stalls of 300 ms made on purpose: 320 ms ahead in
  the first scene and 290 ms in a line of Jameson's before, 20 and 10 ms now. It may be what issue 11 reports; here no
  stall fell in that moment by itself, so that is not confirmed.
- **Below 10 fps the health ring stays in one piece.** On a PC that slow, or in a long stall, its red arcs were drawn outside
  the ring and the markers' arrows beside their circle: the last picture, shown again meanwhile, counted as a new frame.
- **At a low volume, loud effects no longer cover the music** (found in mc3port). sm2port turns down the effects when many
  play at once, so that music and voices stay audible; it did so after applying the volume, and at a low one never stepped
  in. The balance is now the same at every volume. At 100 nothing changes.
- **The Linux package's `install.sh` runs, and installs all of the package.** It was packed with Windows' line endings, so on
  Linux it stopped at its first command; and it left out the ready-made shaders and the costume template (this second part
  found in mc3port). Tried on Arch Linux with Wine 11.23; to play, Proton is the better choice (README, Linux).
- **Under Wine, old pictures no longer show through** (found in mc3port, in its sky and HUD): Wine leaves out the way sm2port
  cleared the picture, which is now drawn. Not seen to matter in this game yet; on Windows the picture is as before in the
  scenes compared, with no drop at 60 and 120 fps.
- **Without Vulkan under Proton, sm2port says what is missing** instead of closing with nothing on the screen (found in
  mc3port, not tried with this game).
- **R is Spider Reflexes and the middle mouse button recenters the camera**, as the Keyboard tab says: the two were the
  other way round, against the game's own Controller Setup page (Black is Spider Reflexes, White recenters). If you have
  changed any key, yours are kept as they are: put these two right in Settings > Keyboard.

### Changed

- **On RecompLauncher** the game's page has buttons for the saves, the logs and the mods folders and says what PC the
  game needs, and a crash is no longer explained as Direct3D 11 not starting: the two ended with the same exit code.
- **The Linux package is named `linux-wine`**, as mc3port's is: it holds the Windows game and a script that installs it
  under Wine.

## 0.2.4 (2026-12-26)

### Added

- **Backups of your saves, from the launcher** (Settings, Game; the idea is from WebBug2): one button copies them to a
  new numbered folder in `saves_backup`, and a list puts one back. The saves a restore replaces become a backup
  themselves, so nothing is lost by choosing the wrong one.

- **System Link's network card, experimental and off by default** (setting `system_link = 1`; found in mc3port, where
  two copies on one PC listed, hosted and joined a match): the game's own network driver has a card to talk to, its
  frames travelling in UDP on your local network, or, with `system_link_transport = 1`, to a tunnel program such as
  XLink Kai (`system_link_remote`, `system_link_local`). With `system_link = 0` nothing is opened on the network and
  the game behaves as before. Not tried with Spider-Man 2 beyond starting it with the setting on and off: in its
  first minute it did not use the card.

- **Automatic setup in the launcher** (found in mc3port): at the first start, and with Apply in Settings > Display,
  the launcher fits the settings to the screen its window is on and to the graphics card the game draws with: the
  internal resolution of the screen (720p on integrated graphics), its shape when wider than 16:9, 120 fps on a screen
  of 120 Hz or more with a card of its own, the sharp textures with 4 GB of video memory or more. A line says what it
  found and what it set; the quality preset and the rest stay as you left them.

- **The game's motion blur can be switched off** (Settings > Graphics > Motion blur, or `motion_blur = 0`; asked on
  RecompLauncher): the blur the game lays over the whole picture in fast moves and attacks. The game has a developer
  option for it, never set on a retail disc; sm2port takes the game's own way out of the effect while the setting is
  off, and changing it applies at once, in the in-game menu too. The option and the effect were found in WebBug2's
  notes.
- **Hero costume** in Settings > Game and in the in-game menu (by Wastelander121, pull request 15): Spider-Man, Peter
  Parker or Spider-Man unmasked, with the game's own costume change (the one its missions use). Only the look changes:
  swinging, crawling and the rest stay. Missions that change the costume themselves still do. `hero_skin` in
  `sm2port.ini`.
- **Skins of your own** (by Wastelander121, pull request 15): every folder in `skins`, in the data folder or beside
  `sm2.exe`, shows up under Hero after the game's three costumes, and swaps the hero's look at once. A skin is repainted
  textures and a `skin.ini` that names the costume they paint; the models stay the game's. "Skins folder...", last under
  Hero in the launcher, makes the folder and opens it, with a template to copy: its README lists every texture of the
  three costumes by name and size, and how to get the originals from your disc.
- **sm2port's own logo**, as mc3port has: the game's name in the same letters, redrawn sharp, with a "PC PORT" tag under
  it, on the title screen, behind the menus before the game and in the launcher, where the name was only written. The
  title picture still comes from your disc: only the logo is laid over it. A picture of your own in `textures_replace`
  wins. The program's icon and the installer's pictures say "PC PORT" too.

- **When the camera goes back behind Spider-Man, with the mouse** (issue 14; Controls > Mouse, in the launcher and in
  the in-game menu): at once, after 3 seconds as before, or never. With "Never" the camera no longer
  goes back behind him by itself while he runs: it waits for the mouse or for the game's own button to centre it. The
  setting is `mouse_camera_hold`: a time of your own in `sm2port.ini` stays, and -1 is never.

### Changed

- **The launcher's choices follow your PC** (found in mc3port): the internal resolution list goes up to your screen's
  lines, with one more marked "supersampling" on a card of its own; the third shape is offered only on a screen wider
  than 16:9, named as that screen is (21:9 or 32:9); the frame rate row says how many Hz your screen runs at and what
  suits it. A choice made before stays in the list. The Play page has a "Your PC" card (graphics card, its memory,
  the screen) with Edit to the automatic setup, and the sliders show how far along they are.

- **Compiled shaders come with sm2port** (the `shader_cache` folder next to `sm2.exe`, 2.7 MB; found in mc3port):
  the first swing through the city no longer compiles them while you play. In a test from a clean install, 211 draws
  waited for a shader or were left out for a frame; with the shipped ones, none. A shader not among them is still
  compiled in the background and kept in your own `shader_cache`.
- **A little less work for each thing the game draws** (found in mc3port, where it measured 3 to 5% less time on the
  GPU thread for each draw): its vertices go from the game's memory straight into the queue for the thread that
  draws, one copy instead of two, and its matrices, lights and vertex-program values are copied only when they
  changed. In Spider-Man 2 tried swinging through the city for two minutes; not measured there.
- **The drawing thread no longer keeps a processor core busy while it waits for work** (found in mc3port, xport
  0.2.34): it now sleeps sooner and is woken in batches, when it has a processor core of its own (from three cores
  up). Measured alternating both while swinging through the city on a laptop (i7-1360P): half the processor cycles on
  that thread; the graphics thread waits about 5 ms a second longer for it (half a percent of its time). With two
  cores and four threads it waits as before.
- **The window remembers where it was and how big**, and whether it was maximized: at the next start it opens there
  (settings `window_left`, `window_top`, `window_width`, `window_height`, `window_maximized`). If that place is on a
  monitor no longer connected, it opens centred as before; if it is larger than the monitor's usable area, it is
  made to fit. If a monitor is unplugged or its resolution lowered while playing, the window comes back into view.
- **Full screen without a border, better kept**: F11 and Alt+Enter now remember the mode for the next start (they did
  not; only the launcher did). Started in full screen, the framed window no longer shows for an instant first. If the
  resolution or the monitors change while in full screen, the window covers its monitor again. Back to the window, it
  returns as it was, also if it had been minimized.
- **Updating from the launcher without the browser**: in a copy installed with the setup, Update downloads the new
  installer, keeps it only if its SHA-256 is the release's and it is signed by the same publisher as the running
  program, and starts it when you press Install. If that cannot be done, your browser downloads it as before. The
  portable and Linux packages are updated as before. It shows from the update after this one.
- **Quit in the launcher asks first**, on a page of its own as in the in-game menu (found in mc3port).
- **The window cannot be made smaller than 800x585** (found in mc3port): below that the menu's page covered the logo and
  the buttons.

### Improved

- **Enlarging the pictures (setting `sharp_2d`) takes about a third of the time** (found in mc3port, where a picture
  redrawn every few seconds kept the enlarging thread busy): the enlarged pictures are the same but for one level of
  255 in some values, where a calculation fell exactly between two.
- **The graphics thread no longer reads the clock and does an atomic exchange for every draw** (a check for the debug
  window that is nearly always off).
- **The shader constants are queued for the drawing thread only when the game changed them** (found in mc3port, xport
  0.2.25): each draw copied them again, almost always the same as the draw before.
- **The game's drawing commands are read in blocks also after it goes back to the start of its buffer** (found in
  mc3port, where it took about 10% off the time per draw of the thread that limits slower PCs; not measured in
  Spider-Man 2): until then that stretch was read one word at a time.
- **True 16:9** (by Wastelander121, pull request 15): the game's widescreen mode kept the width of its 4:3 view and showed less above and below, which
  looked like a 4:3 picture stretched. The view now keeps the height of 4:3 and widens to the sides (at 16:9, 106
  degrees across instead of 90), and the same at 21:9 and wider. `wide_view = 0` in `sm2port.ini` brings back the
  game's own way. On the World disc the game's widescreen mode was never on at all, only its 4:3 picture stretched
  (issue 13): it now is.

### Fixed

- **Opening Settings can no longer close the launcher or the game** (found in mc3port, where it did in the builds made on
  GitHub; not seen in sm2port, which has the same code): the release's compiler could read a value from the stack in a way
  that depends on who asks for it. The code is written so that it cannot, and every package is checked for it.
- **Saves left in another folder are really found**: the question before the game starts, added in 0.1.5, never came up,
  because the launcher looked for the saves one folder above the one the game writes them in. If you changed the way
  you install or start sm2port, it now tells you where your earlier saves are and offers to copy them, once.
- **Cars and the other sounds the game places in the city are heard from where they are**: each gets louder as it comes
  near and fades out at the distance the game gives it (30 metres for a car's engine), is heard on its side as you turn
  the camera, and changes pitch a little as it passes. Until now they all played in the middle and at full volume, near
  or far. The distance is worked out as on the Xbox; the side is a level in each ear, not the console's filters.
- **Sound effects stop under the game's pause menu** and go on from there when you leave it: the call with which the
  game pauses a sound effect did nothing, so a sound playing in a loop could be heard for as long as the menu was
  open. Music and voices already stopped.
- **No sound device no longer stops the sounds for good**: with no speakers or headphones plugged in (or all
  disabled), the sounds were never mixed, so streamed sounds never ended and the game could wait for them. They now
  move on in time, silently (the same fix as mc3port, where the game froze at a race).
- **Nor does a sound output that is stuck**: Windows can list the device as working while it plays nothing, and the
  streamed sounds then never ended either. After half a second the game goes on without sound, and the log says so (the
  same fix as mc3port, where the game froze at a loading).
- **Stopped streamed sounds give their voice back**: a streamed sound stopped while XACT was still sending it pieces
  kept them, so XACT never got that sound's voice back. The same fault made voice lines cut the music in Midnight
  Club 3 (mc3port issue 43). Those pieces now go back to XACT as played at the next audio update.
- **One game at a time**: starting sm2port again while it was already running (a second click on the shortcut,
  a script run twice) opened a second game on the same settings, saves and log, and the two halved each other's
  frame rate. The second start now says that sm2port is already running and closes. A copy in another folder still
  starts; restarting from the in-game menu is not affected.
- **No pause at start when the window opens behind others** (found in mc3port, issue 49): with
  `pause_in_background = 1`, a window that opened without focus (Wine under XWayland) paused the game before it was
  ever shown. The game now pauses in the background only after its window has been in front once.

- **The launcher's problem report opens GitHub's form again** (found in mc3port, discussion 44): it filled in the system
  from the log, where Windows' own version texts ("Microsoft® Windows®") are not written as UTF-8, and GitHub answered
  that address with HTTP ERROR 400. They are made UTF-8 first.

- **Shaders made wrong under Wine and Proton** (found in mc3port, issue 49, where car paint, films and menu text came
  out black): Wine's own shader compiler makes some of the port's shaders wrong. The packages now hold Microsoft's
  compiler, from the Windows SDK, as `d3dcompiler_47_microsoft.dll`, used only under Wine. On Windows nothing changes.
  Not tried under Wine yet.

- **The launcher opens sooner on laptops with a dedicated graphics card asleep** (found in mc3port, 1.7 s on an RTX
  A500): for the log, sm2port asked Windows how much of the card's memory programs may use, and that question woke the
  card first. It is now asked aside and written to the log when the answer comes.

- **Commands written over before the GPU read them** (found in mc3port, the same Direct3D: "unknown push buffer
  command" in the log and garbled drawing after a load): a wait for room in the command buffer could end on a
  wake-up meant for an earlier wait. It now also waits for its own marker. Not tried in Spider-Man 2 beyond building.

- **The game no longer quits at start when its hard disk file cannot be opened** (mc3port issue 42): when another
  program holds `Partition0.raw` (cloud sync of the Documents folder, an antivirus) or it is read-only, sm2port waits a
  moment and then uses an empty one for that session. The log says which Windows error it was.
- **A press of Start or Back no longer lost now and then** (mc3port issue 35): 0.2.3 covered quick taps, but a press a little
  longer than the moment sm2port waits to tell it from Back+Start reached the game for a few milliseconds only, and
  one let go while the game was busy could be over before it looked. The press now waits for the game to read
  it, for up to a second.
- **The keyboard works with a controller connected** (found in mc3port, issue 48): it was controller 1 only while no
  controller was there, so a pad left plugged in made the keyboard do nothing. Keys and controller 1 now work
  together; the mouse still steers the camera only without a controller.
- **With a Steam Controller, Steam's own keys no longer reach the game** (found in mc3port, issue 61): Steam can turn that
  controller into a keyboard for the desktop, so what you press could arrive twice. The keyboard's own keys work as
  before. Not tried with the controller itself.
- **Loud moments no longer make the music jump and the volume pump** (found in mc3port): when many effects play at
  once they add up to several times full scale, and the one limiter on the whole mix took the music down with them
  and brought it back over a fifth of a second. The effects now have a limiter of their own, and the songs, the
  voices and the films' sound do not go through it. The loudest peaks of the effects are a little softer than
  before, to leave the music room.
- **A stray word in the GPU's commands no longer stops the game** (found in mc3port, issue 47, where the game stopped
  with "GPU generated an error"; Spider-Man 2 has the same Direct3D code and no such report yet): the game stops with
  that error when a software method of a kind it has no code for reaches it, which it never sends itself, so the
  port's reading of the commands would have been out of step. Such a method is now skipped, and `sm2port.log` says where
  the GPU was reading and the words around it. This is a safeguard, not a fix: the cause is not found yet. The same
  words are now written when the commands are read out of step in another way (a call inside a call, a command the GPU
  does not know, a jump outside the memory).
- **Nothing disappears at the sides of the screen** (by Wastelander121, pull request 15): the game chooses what to draw for a 90-degree, 4:3 view, so with
  a field of view above 100%, or the wider view, cars, people and props near the sides were left out. That choice
  now follows the picture's real angle and shape.
- **No dark lines in the sky** (issue 16): the ambient occlusion, one of the modern effects, darkened the edges of the
  dome the game's sky is painted on, more so with a wide field of view. In Spider-Man 2 it was applied before the city
  was drawn, so the streets and buildings never had it: it is gone from the settings, and the city looks the same.
- **The missions' markers stay on their place** with the wider view or a field of view other than 100%: the game
  places them for a 90-degree, 4:3 view, so they were drawn away from it (at 150%, in the sky). The arrow of one out
  of the picture is near the picture's edge at any shape, and the minimap is no longer too narrow at 21:9.
- **Crash after entering your name with the draw distance above 200% on the European disc in French, German and
  Spanish** (reported on RecompLauncher): the longer list of near objects that 0.2.3 brought does not fit that disc's
  build, so the game's own list of 750 still ran past its end. There the distance now stops at 200%. The same
  crash, at the same instruction, was made on the World disc by leaving the list as that disc has it, and is gone with
  the limit; not tried on that disc itself.
- **No double speed at 120 fps on that same disc**: the game's step could not be set for 120 fps there, but the screen's
  rate was raised all the same. It now plays at 60 fps.

## 0.2.3 (2026-12-02)

### Added

- **Ready for Recomp Achievements**, as in mc3port 0.4.3: started from RecompLauncher, sm2port lets its achievements
  watch the game, so they unlock as you play once the game has a list there. Outside RecompLauncher nothing changes.

### Improved

- **The camera turns like in today's games**: the right stick up looks up and right turns the view to the right, and
  the mouse, which goes through the stick, does the same. Spider-Man 2 did the opposite on both axes. The game's two
  Invert options in its menu now give the old way; `camera_modern = 0` in `sm2port.ini` brings back the game's own
  behaviour. Nothing in the save changes.

- **The game no longer keeps a core busy while it waits for the drawing**: Direct3D's wait for a nearby fence checked
  over and over; it now sleeps until the drawing gets there, as in mc3port 0.4.3 (the same Direct3D). In a test at
  60 fps the frame rate and the processor time stayed the same here: Spider-Man 2 waited there far less than
  Midnight Club 3.

### Fixed

- **Stopped music keeps what the game gives it until the game lets it go**, as in mc3port 0.4.3: handing it straight
  back made Midnight Club 3 decode the rest of a song in a row at every song change. The same code runs here.

- **At 120 fps nothing in the game runs twice as fast any more**: two clocks of the game, among them the one its
  drawing takes its time from, counted the screen's refreshes as sixtieths of a second, and at 120 fps there are 120
  of them a second. They now go at the speed they have at 30 and 60 fps; the rest of the game already did.
- **The health ring stays whole in the first tutorial**: when the tutorial enlarges the ring and moves it towards the
  middle, its red arcs were pulled off it towards the left edge (with "Round HUD" on, in 16:9). While the ring is out
  of its corner it is now drawn as the game draws it, a little wide, and round again once back.
- **The minimap's "N" stays with the map** (issue 10): on the disc's near side it was left at full size off the
  map, so it jumped in and out as the camera turned.
- **A quick tap of Start or Back is no longer lost now and then** (mc3port issue 35): the tap that sm2port holds back
  for a moment, to tell it from Back+Start, reached the game for one reading of the controller only.
- **The log's line about the session before** no longer says "froze" after a session that ended normally: it read
  that session's own line about the one before it.

### Changed

- **The log says where a late frame's time went**: for each frame shown late, how long the emulated graphics chip
  waited for the game's commands, for the screen and for the drawing, and how long it decoded; and the same on
  average every 600 frames on time. A drop in the frame rate then shows whether the game, the decoding or the drawing
  fell behind (as in mc3port 0.4.3).

## 0.2.2 (2026-11-28)

### Improved

- **Lighter on the processor**: waiting for the graphics card, the game's core now sleeps instead of checking over and
  over, as in mc3port (where it went from about 70% busy to about 40% in a drive at 60 fps; not measured here yet).
- **A log that tells more**: every line has the time since the start, the first lines say how the session before
  ended (a crash, a freeze, closed normally), and every 5 minutes one line sums up the frame rate and the hitches.
- **Smoother where the city is busy**: the drawing thread no longer checks the game's memory for changed textures
  itself, as in mc3port. The texture filter setting applies at once.
- **Mouse look is smoother**: the camera follows how fast the mouse moves, the same at 30, 60 or 120 fps (at 60
  and 120 fps it turns faster than before at the same speed setting); a slow movement turns the camera at once
  instead of waiting in the stick's dead zone and then jumping; and none of the mouse's movement is lost any more
  between the game's reads. New setting under Controls, Mouse: **invert up and down**.
- **The camera stays where the mouse puts it**: for 3 seconds after the mouse last moved, the game no longer swings
  the camera back behind Spider-Man while he swings or runs (`mouse_camera_hold` in sm2port.ini; 0 = as before).
- **The minimap no longer flickers**: with the drawing on its own thread (the default), the minimap's tilted map
  was sometimes sized or placed with another draw's position for a frame.

### Fixed

- **A freeze that mc3port had in the garage can't happen here either**: the same graphics code, the same fix.
- **No more flicker at 21:9**: at high frame rates a frame could be taken for a film and shown at 16:9 for an
  instant, as in mc3port.
- **Black Cat's chase meter in one piece** in 16:9 with the round HUD: its right end was narrowed apart from the rest,
  leaving a gap in the middle (issue #8).

## 0.2.1 (2026-11-26)

### New

- **Controller rumble** in the settings (Game), also in the in-game menu: how strongly the controllers rumble, from 0
  (off) to 100% of what the game asks, the default. It changes at the game's next rumble.
- **Gamma and brightness** in the settings (Effects), also in the in-game menu, for a screen that shows the game too
  dark or too light: they change the 3D scene only, at once, with the modern effects on or off; the HUD, the menus and
  the films stay as they are.

### Improved

- **Report the crash stands out**: after a crash, the button over the bar has an amber border and a ring that
  widens and fades every second and a half, so the report is not missed.
- **A setup step on RecompLauncher**: after your disc image is checked, the launcher makes sure Direct3D 11 starts
  on this PC (a few seconds, no window), so a graphics card or a Wine without it is named at setup instead of
  with a black window at the first start. The game's page also lists the disc image the newer way (named inputs),
  which RecompLauncher 1.0 will need.
- **More settings on RecompLauncher's page**: 120 frames per second, 21:9, the field of view, the draw distance, the
  texture filter, sharp textures, the modern effects and the frame counter, which the launcher and the in-game menu
  already had.

### Fixed

- **The final fight with Doc Ock with a fixed time of day**: it could start and go straight back to the flight to the
  warehouse. A fixed time of day was written into the game's clock every frame, also after a mission had set its own
  hour and timed itself on that clock. Now the clock is the mission's from the moment a script sets the time, until a
  save is loaded or the setting changes. Not tried in that fight: no save before it was at hand.
- **Back to the game's own time of day**: choosing Game again after a fixed hour left the clock at that hour, so a
  night stayed day. The game's hour from before is put back.
- **Crash on entering the city with the draw distance above 200%** (issue 9): the game keeps the objects near the
  camera in a list of 750, made for the Xbox's distances; with more of them in view the list ran past its end into the
  game's own memory, and it crashed at the start or soon after. The list now holds 4096, and 300% plays.
- **The window mode in the settings after F11 or Alt+Enter**: the row showed the mode in `sm2port.ini`, not the
  window's own, so after F11 the in-game menu could say "Window" in full screen. It now shows the window as it is.
  The settings also say that full screen has no border, which it always had: Alt+Tab is instant.

## 0.2.0

### New

- **Draw distance** (Settings, Graphics, 100% by default): how far away cars, pedestrians and the buildings' full
  detail are drawn, up to three times the game's own. On the Xbox, objects fade out between 20 and 280 metres
  depending on their size, and city blocks lose their detail beyond 250 metres at street level. Traffic and pedestrians also appear
  further away instead of popping up close. It costs frames: in tests at 60 fps, 200% took about a tenth of them.
- **21:9**: a third aspect ratio next to 4:3 and 16:9 in the launcher's and the in-game menu's settings. On a screen
  wider than 16:9 (21:9, 32:9) the game takes your screen's shape and sees more to the sides, as it does in 16:9
  compared with 4:3; the health ring and the minimap stay round. Films and loading screens are made for 16:9 and keep
  bars at the sides. The game's menus and texts, and the web counter, come out wider than they should.
- **120 frames per second**: a third choice next to 30 and 60 in the launcher's and the in-game menu's settings, as in
  mc3port. The game runs at the same speed, with up to twice the frames of 60. It needs a fast processor and a screen
  of 120 Hz or more; where the PC cannot keep up, fewer frames are shown and the game keeps its speed.
- **Sharp textures** (in the settings, next to Sharp HUD pictures, off by default), as in mc3port: the textures of streets, buildings and people
  enlarged two times with their edges kept, as Sharp HUD pictures does for the HUD. It shows from close; from afar the
  picture is the game's own. The textures sharpen a few seconds after a place loads, and take more graphics memory.
- **VSync** (Settings, Display, off by default), as in mc3port: frames are shown at once, and the picture can tear in fast
  camera moves. With VSync on it never tears, but a PC that cannot keep up may skip frames. It applies at the next start.

### Improved

- **More natural light and colour from the modern effects**: the glow, contrast, saturation and vignette now apply to
  the 3D scene before the HUD is drawn, so the HUD keeps its own colours. Contrast follows a curve that keeps
  detail in the darkest and brightest parts (before, dark corners lost their detail and bright surfaces burnt
  out), and the glow around lights is softer and wider.
- **The launcher's buttons**, as in mc3port: Report a problem and Support the project sit above the bottom bar, on
  every page and in the in-game menu, and a speaker at the left of the bar turns the launcher's music off and on
  (`launcher_mute` in `sm2port.ini`; the game's volume stays in the settings). The hints' keys are drawn as keyboard
  keys. Support goes to Ko-fi only.
- **First start**: after the disc and the quality the launcher opens its menu, with every page, instead of starting
  the game. The disc's row no longer cuts its text short.
- **A shorter black screen at start**: the game's loader reads its first 18 MB in 151 pieces and rested 30 ms after
  each one, waiting for the main thread too. It now rests 1 ms, and the Activision logo comes after about 4 to 6
  seconds instead of 7 to 11. The same thread loads the city while you play, now with less waiting between pieces.
- **Drawing on two threads**, as in mc3port: one reads the game's drawing commands, the other makes the picture with
  Direct3D. Here the gain is small (59 frames a second instead of 54 at 120 fps in the city, the two ways taking turns
  in the same flight), since that thread is not what limits Spider-Man 2. It needs four processor threads or more;
  `render_thread = 0` in `sm2port.ini` goes back to one thread, should the picture or the game misbehave. The two
  threads each have processor cores of their own, as in mc3port.
- **A little faster again where the PC works hardest**: for each draw the textures and the vertex state are found
  without being looked up again, a few percent less work on the thread that limits the frame rate.
- **Replacement pictures for any texture**, as in mc3port: `SM2_DUMP_TEXTURE=all` saves every texture the game
  draws with as a PNG in a folder `textures_dump` next to `sm2port.ini`. Redrawn or enlarged with a tool of your
  own and put in a folder `textures_replace` there under the same name (16 hex digits), at any size, they are
  drawn instead of the game's.
- **The launcher's new layout**, in the in-game menu too: each page sits in a column from the top of the window to the
  bottom bar, with Play at its foot. A page longer than the window scrolls (the mouse wheel, or the selection kept in
  sight with the keys and the controller). In a 4:3 or smaller window everything is larger than before (it was sized
  for 16:9 and shrank). A slider's value now sits beside its grab instead of under it, the rows of a page come in one
  after another, a light runs round Play when the game is ready and along the menu's selected item. The bottom bar no
  longer shows Enter twice on the keyboard. With the keys or a controller the selected row is lit, as in mc3port: on a
  choice already made (VSync on, say) nothing showed where the selection was. The internal resolution is a drop-down
  list, like the game language, instead of six narrow buttons.
- **Settings in five shorter tabs**: Game held nine rows. Game keeps the language, the time of day and the pause in the
  background; Display has the aspect ratio, field of view, window, frames per second, VSync and the frame counter;
  Graphics opens with the quality and the internal resolution; a new Audio tab has the two volumes. Mouse look and the
  mouse's speed are in Controls, in a Mouse tab of their own.
- **The launcher's webs** stretch towards the mouse pointer, and the spider lowers itself on its thread to the menu's
  selected item instead of going up and down by itself.

- **Fewer pauses the first time you reach a place**: the shaders a scene needs the first time are made on two helper
  threads instead of in the middle of a frame; a frame waits for them at most 8 ms, and what is still missing is
  drawn a frame or two later (as in mc3port, whose city entry ran at about 42 fps instead of 32 in tests).

- **Shadows fade out smoothly in the distance**: the game takes them from full to none within a short span of
  distance, which showed as a light arc around the camera on walls and pavements (and in 24 visible steps). The fade
  now spreads over about three times the distance, with no edge. This is a change from the original game.

- **A little lighter on the PC**: the work that turns each frame's Xbox drawing commands into Direct3D takes about 5%
  less time (more in Midnight Club 3, whose port shares this code).
- **An incomplete disc image is named in the log**, as in mc3port: when a file or folder of the image lies past its
  end (a download cut short), or a read from the disc fails, `sm2port.log` says so. Before, it showed only as a crash
  later.
- **Linux and macOS**, as in mc3port: at start the port checks that the picture it hands from one Direct3D device to
  the other really arrives, and shows it the plain way where it does not. Not yet tried on those systems.
- **Fewer antivirus false alarms**, as in mc3port. Started by RecompLauncher, `sm2.exe` no longer starts the game
  process suspended and then resumes it, which is how malware hides its code in another process: the game process
  starts as usual and joins `sm2.exe`'s job at once. `sm2.exe` and `sm2runtime.dll` also carry the checksum in
  their header, which was left empty.
- **Code signed files**: `sm2.exe`, `sm2runtime.dll`, the installer and its uninstaller are signed (Windows shows the
  publisher "Open Source Developer Gabriel Sartori"), which Windows and antivirus programs trust more than
  unsigned files. The certificate is new, so SmartScreen may still ask once until it has seen enough downloads.

### Changed

- **A new launcher music**, made the same way as the one before it and under the same licence (CC BY 4.0, see
  THIRD_PARTY.md).
- **Updating from the launcher**, as in mc3port: Update opens the new installer's link and your browser downloads it;
  you start it, as any download. The launcher no longer downloads and starts the installer itself, which antivirus
  programs take for the way malware brings in more of itself.
- **The keyboard and the mouse's buttons are read from the game's window**, no longer by asking Windows for the whole
  keyboard's state, which antivirus programs also distrust. Keys pressed in other windows no longer reach the game.
- **New default keys**, after the game's own buttons and Marvel's Spider-Man on PC: Shift sprints, Ctrl dodges and
  clings to walls, F is the web attack, Q grabs and picks up (B+Y), E is the web zip (LT+RT), R the Spider Reflexes,
  the middle mouse button recenters the camera, Tab locks it on, Esc pauses and M opens the map. The Keyboard tab names
  each key's action instead of the pad's button. Keys you changed yourself stay as they are; Restore keys gives the
  new ones.
- **Release files with names that say what they are**: `-windows-setup.exe` (the installer), `-windows-portable.zip`
  and `-linux.tar.gz`, and a "Which file?" list at the end of the release notes, right above the files. "x86" is gone from the names.

### Fixed

- **Steadier 120 fps**: the vertical blank comes from a high-resolution timer. With waits in whole milliseconds a blank
  could come late and the next one early, and a frame that needed nearly a whole blank missed it: in the city 119.6
  to 119.8 frames a second instead of 111.
- **Frame timing**: a vertical blank was at times counted just after the frame that came with it, so two frames of
  the same length were timed as one short and one long, for the game's clock and in the log.
- **Sharp HUD pictures on the HUD's smallest pictures**: those enlarged four times got one level too many, Direct3D
  refused them (`cannot create an enlarged texture` in the log) and they stayed as the game's. Now they are sharp
  like the others.
- **Pieces of the city behind the minimap moved**: a door, a sign or a piece of wall at the foot of a building that came
  out behind the minimap was shrunk towards the map's centre with it, so it seemed to slide out of place. Only the
  minimap's own pieces, drawn over the scene, are scaled now.
- **Decals on surfaces seen at an angle** (marks laid on walls and pavements) get the whole depth offset the game asks
  for: above 480 lines it was too weak, by up to 2.25 times at 1080. The offset is also switched on and off by the
  game's own setting, not by the line width.

## 0.1.6

### Improved

- **RecompLauncher** marks a disc image as verified when it is a Redump copy of a supported release: `recomplauncher.json`
  lists their size and CRC32. Other images (trimmed ones, for example) play as before.
- **The installer says what sm2port connects to**: its first page explains that the only connection is the update
  check, and a box turns it off from the first start. The README has a Privacy section and the code signing policy.

### Fixed

- **sm2port and mc3port are two programs for Windows**: their installers shared an ID, so with both installed, Installed
  apps listed only the one installed last. This version installs over the old sm2port and replaces its entry; mc3port's
  is left alone. Uninstalling also removes the whole folder.

### Changed

- **The launcher music and pictures are under CC BY 4.0**, so every part of sm2port has an open licence.

## 0.1.5

### New

- **PlayStation buttons**: with a DualSense, DualShock 4 or DualShock 3 connected (or RecompLauncher's PlayStation
  pad when none is), the launcher and the in-game menu show the cross, circle, square and triangle, L1, R1, L2, R2,
  Options and Create (Share, Select) instead of the Xbox's buttons, and the Controls rows named after a button (Y,
  Black, White) take its PlayStation name. The game's own prompts stay the Xbox's.
- **Mouse look and its speed in the launcher** (issue 4), in Settings, Game, and in the in-game menu: the speed was only
  in `sm2port.ini`.
- **Saves left in another folder are found**: the game keeps its files in `Documents\sm2port`, or next to `sm2.exe` for a
  portable copy and when RecompLauncher starts it, so after changing the way you install or start it your saves seemed
  lost. Now, before the game starts, it tells you where they are and offers to copy them (also when RecompLauncher
  starts the game directly). Saves already there are kept in `saves_backup`, the other folder stays as it is, and it
  asks only once.
- **Support the project** from the About page of the launcher and of the in-game menu: a row with the links to GitHub
  Sponsors and Ko-fi. It is never needed to play and it unlocks nothing; there are no reminders.
- **When Direct3D 11 does not start**, sm2port says so and what to do (the graphics driver on Windows, the 32-bit
  Vulkan libraries under Wine) instead of showing a black window.
- **A Linux package** (`sm2port-<version>-linux.tar.gz`), with a script that installs the game under Wine and checks
  that Direct3D 11 starts there. Not tried on Linux yet. The log says which Direct3D is in use (Windows', Wine's or
  DXVK's) and whether Steam started the game.

### Improved

- **The minimap is a little smaller** (85%), with the same shape, its "N" and its markers, around its own centre.
- Choosing a file that is not a disc image (one of sm2port's own files, for example) now says that the game is not
  included and that your own `.iso` or `.cci` is needed, instead of only "not an Xbox disc image".

### Fixed

- **Every save was "damaged" when loaded** (issue 2): the game reads a save a sector at a time and waits for each read
  to be pending, as on the Xbox; the port finished it at once and the game stopped after two sectors. Saves made with
  0.1.4 and earlier were written whole and load again.
- **A harsh, ringing sound**: a call the game makes for every voice, its volume envelope, was read as a filter, which
  put a strong peak around 8 kHz on every sound and made the limiter turn the whole mix down.
- **The display went to sleep while playing** with a controller (issue 3): Windows saw no input. sm2port now tells it a
  game is running.
- **The mouse cursor stayed on screen** with mouse look (issue 3): it was hidden only after 3 s without moving, and with
  mouse look the mouse is always moving. It is hidden at once now.
- **Mouse look turns as far as the mouse goes** (issues 3 and 4): it moves the camera through the right stick, and a
  fast swipe past the stick's full deflection was cut short, so a half turn took a swipe across the desk. What goes
  past it is now spent in the next moments (a quarter of a second at most; moving back drops it).
- With "Round HUD in 16:9" the minimap's markers were off the map: the player's arrow away from the centre, the
  objectives elsewhere. The minimap keeps the game's shape and its markers stay on it.
- **A dark half-disc beside the health ring** with "Round HUD in 16:9": the ring's dark lower half is drawn first, right
  after the 3D scene, and was the one piece of the ring left wide. It is narrowed with the rest now.
- The stencil shadows are faded with the depth of what they fall on, as the game asks: it reads the depth buffer as a
  picture and looks up a ramp with it, which the port did not do (the shadow was at full strength everywhere).
- **RecompLauncher**: `recomplauncher.json` follows the schema again (the launcher skipped it) and adds Window and
  Language; it also comes with the installer. Started by RecompLauncher, sm2port uses only the disc the launcher
  gives: no other disc in its place and no file dialog, but exit code 2, so the launcher asks for it again. Quitting
  the launcher reopened by "Back to the launcher" no longer ends with code 2.
- Started by RecompLauncher, the game's restarts (the in-game menu's restart, "Back to the launcher", moving the old
  data folder, a lost graphics card) no longer look to the launcher like the game had ended: `sm2.exe` stays as the
  process it started, starts each new one itself and ends with the game's exit code. In Big Picture mode the lost
  graphics card's message is not shown (a controller could not close it), only logged.

## 0.1.4

### New

- **A fixed time of day**: dawn, day, sunset or night, chosen in the Game settings (in the launcher and in
  the in-game menu). The sky and the city's lights stay at that hour; Game keeps the game's own clock.
- **The HUD keeps its shape in 16:9**: the game draws it with the proportions of 4:3, so the health ring came out a
  third too wide. Setting "Round HUD in 16:9" in Graphics, on by default.
- **Field of view**, from 75% to 130% of the game's own (Graphics); the camera still widens and narrows it as it goes.
- **F7 hides the HUD** and shows it again, for photos and videos.
- **The controller's buttons can be moved around** (Controls, Controller tab): each button of the game comes from the
  one of your pad you choose.
- **The right stick click on the keyboard** (middle mouse button by default).
- **A new version says what is new** when the launcher opens, from its release notes. Update downloads the installer
  with its progress and checks it against SHA256SUMS; Install starts it and closes the launcher. Nothing installs by
  itself, and a portable copy opens the release page instead.
- **Back to the launcher** from the in-game menu (F1): the game closes and the launcher opens again, where the disc
  and the settings that need a restart can be changed.
- **The launcher in Portuguese (Brazil) and Spanish**, keys and buttons included, after Windows' language.

### Improved

- The ambient occlusion (one of the modern effects) no longer leaves a fine grain on bright surfaces in the areas it
  darkens: it uses the same directions for every pixel.
- "Sharp HUD pictures" now covers the health ring and the tutorials' boxes too.
- The HUD keeps its shape in 16:9 also for the minimap and the grey tab beside the health ring.
- The Controls page in tabs (keyboard, controller, PC keys), the keyboard keys in groups: the PC keys were below the
  window's edge. "Down" in Italian and the arrows of the key names showed as odd characters.
- About says where to find the licences, the credits and how to contribute: on GitHub.
- sm2port's shared runtime is now open source, as [xport](https://github.com/SickSartori/xport) (MIT licence), so
  every line of the Windows files can be read and built from public code.

### Fixed

- **The music no longer disappears** after the opening film or the pause menu, and dialogue playing at that moment no
  longer goes silent. The game resumes its sounds with a value the port took as one more pause, and a sound stopped
  while paused kept its channel for ever.

## 0.1.3

### New

- **60 fps is back**, at the right speed: the game's own 59.94 fps mode, with the vertical blanks left at 60 Hz. The
  earlier attempt (0.1.1) also doubled the blanks to 120 Hz, so the game drew 120 frames a second with a 1/60 s step
  and ran at double speed.
- **The World release** of the game (`default.xbe` SHA-256 `e8353bf6...4313af`) is supported: its code is the Italian
  build's, placed a few hundred bytes further on, so every patch and redirected function moves with it.
- **PlayStation, Switch and other controllers** work directly, through SDL3, with the buttons in the Xbox positions:
  no more Steam Input or DS4Windows. Xbox controllers work as before.

### Improved

- **Overlays no longer break the textures**: RivaTuner Statistics Server, Steam, Discord and MSI Afterburner draw
  inside the call that shows a frame, and since that call has a thread of its own they drew with the game's Direct3D
  device while the game was drawing. The window now presents with a device of its own (as mc3port 0.3.6 does).
- Two faults in the game's Direct3D library that fast frames can trigger are closed, as in mc3port: a wait for the
  graphics card that could spin forever, and a frame that waited for the blank counter to come round. The library also
  reaches the graphics card's queue without a trap each time.
- Music and other streams are resampled with the same curve as sound effects (clearer top octave), and a stream told
  to end before its first data no longer stops.
- Compiled pixel shaders are kept in the shader cache too, so a place seen before no longer stutters while they are
  made again. On integrated graphics the automatic resolution stops at 1080 lines.
- sm2port now shares its game-independent runtime and its Direct3D 11 renderer with mc3port, so fixes to either reach
  both.
- On laptops with two graphics cards the game runs on the fast one, not on Windows' default (the integrated one), unless
  Windows' graphics settings say otherwise for `sm2.exe`.
- A disc of another release is refused with its region named (North America, Japan, Europe), in the message and in the
  log, so a report says which version the player has.
- Textures no draw has used for a minute are let go, so integrated graphics no longer run out of memory after a long
  session (on mc3port, new textures then came out black). The log's renderer line says how many are kept.
- A large texture that is written in one place (another texture or vertices sharing its memory) is checked page by
  page, not whole.
- The game no longer waits for the display after a slow frame (a laptop whose fast GPU draws into a display wired to
  the integrated one sat at 30 fps).
- Things drawn with the lights on but without lighting normals keep their own colour, as Direct3D does, instead of
  coming out almost black.
- Settings are written to a temporary file and renamed, so a crash while saving never leaves an empty `sm2port.ini`.
- The update check only follows links into sm2port's own releases.
- The release workflow uses fixed versions of its tools and checks the tag and the notes before building.
- Sound effects played at a pitch other than their own (engines, most loops) are cleaner: the mixer resamples them over
  four frames (Catmull-Rom) instead of two, which left copies of the sound in the top octave.
- The emulated graphics card takes a draw's indices and inline vertices as one block instead of word by word.

### Fixed

- **The mouse was held at the middle of the window** while the game ran: mouse look now reads the mouse's movement
  directly (raw input), so the cursor goes where you move it, and hides only after 3 s without moving.
- **Frame limiters and overlays** (RivaTuner Statistics Server, MSI Afterburner) made the game judder: they wait inside
  the call that shows a frame, which also ran the emulated graphics card. That call now has a thread of its own.
- **The game's clocks start with the game**, like an Xbox's at power on, not with Windows. Counted from Windows' start,
  after a few days of uptime a clock kept as a decimal number can no longer take a 1/60 s step and stands still (on
  mc3port this froze a menu at 60 fps). Windows' fast startup keeps that count across a normal shutdown.
- The Back+Start combo for the in-game menu is read only from what the game sees, so a quick press is no longer lost.
- A timed wait in the kernel ends at its timeout even when only some of the objects it waits for are set.
- A write just past one of the game's buffers lands in a fresh page, as a read there already did, instead of crashing.
- Damaged disc images and executables (sizes or counts out of range) are refused cleanly instead of being read past
  their end, and file names an Xbox drive cannot hold are refused instead of reaching Windows.
- Textures without a palette no longer get a new cache entry every time the palette address changes (the cache grew
  without end).

## 0.1.2

### New

- **Your files are easy to find**: saves, settings, logs and mods now go in `Documents\sm2port`. If you played an earlier version,
  your files stay where they were, in `%LOCALAPPDATA%\sm2port`, until the launcher's first page moves them on request;
  nothing is overwritten.

### Removed

- The 60 fps option: it did not run right yet, so the game runs at 30 fps, like the Xbox. The setting in
  `sm2port.ini` and the launcher rows are gone; an old `frame_rate` line is ignored.

### Fixed

- Textures are sharper: the game asks for slightly sharper texture detail on many surfaces (the filter's level-of-detail
  bias), and it was not applied, so they came out a level too blurred.
- Started by RecompLauncher, the game keeps its saves, settings and logs in its install folder from the first start, so
  they no longer seem to vanish when RecompLauncher writes its settings file.

## 0.1.1

### New

- **Crash reports**: the first start after a crash puts the log and the crash dump in `sm2port-crash-report.zip` in the logs
  folder, and the launcher says "The game crashed last time" with a link to report it.
- **Logs folder**: `logs` keeps the log of this start and of the two before (`sm2port.1.log`, `sm2port.2.log`). The log and
  the dump of 0.1.0 are moved there by themselves. The launcher's About page opens the folder.
- **Lost graphics card**: the game restarts once, with a message; the second time it tells you to update the driver or
  lower the resolution.
- **Mods**: files in `mods\<path on the disc>`, in the data folder, replace the disc's files (read-only).
- Messages in the log for stalls and late frames, and for a frame limiter such as RTSS, to help with reports of stutter.
- New music for the launcher, made for sm2port.
- An installer (`sm2port-<version>-windows-x86-setup.exe`) beside the portable zip, with sm2port's own pictures.
- `recomplauncher.json`, so that RecompLauncher can start the game and offer its main settings.

### Fixed

- **The sky**: the blocks of other colours are gone. The stars are drawn as points instead of filled shapes, the sky's
  dome fills the frame, and light blends that use a constant alpha now use it.
- Frames the game did not change are no longer presented again, so forced V-Sync or a frame limiter (RTSS) no longer
  slows down or blocks the game.
- The times shown for saves follow the time zone of Windows (they were in UTC).
- Region-free or re-signed dumps of the same game (same code, different executable header) are accepted.
- In the launcher, the A button works as soon as a page opens (it did not on the Exit page of the in-game menu).

### Improved

- The launcher's background no longer has horizontal light trails; the rain and the spider webs remain.
- The settings `hud_aspect`, `hud_style` and `hud_units`, and the speed blur and light streaks, are gone: the game does
  not use them, and in 16:9 the first could narrow parts of the picture.
- The program is built with link-time optimisation, and the project has automated tests (`ctest`).

### Known issues

- Some textures look wrong in places (blurred or stretched surfaces, odd stripes on some buildings).
- Some sound calls (3D positioning) are not emulated yet.
- 60 fps is experimental.

## 0.1.0 (first test version)

First public test of sm2port.

### New

- Spider-Man 2 for the Xbox runs on Windows: the Italian and the European (French, German, Spanish) releases, from the
  title screen to the missions, with the films, the music and the sound effects.
- Widescreen 16:9 (the game's own mode) showing the whole 576-line PAL picture, 30 or 60 fps, internal resolution up to
  4K, anisotropic filtering and optional modern effects.
- Keyboard and mouse: WASD to move, the mouse (or the arrow keys) for the camera, rebindable keys, and Xbox controllers.
- A launcher with new artwork and spider-web animations, an in-game menu (F1) and a new program icon.
- DirectSound entry points of this game replaced by the port's mixer; entry points not identified yet are logged.

### Known issues

- Rectangular blocks of other colours in the sky in some views.
- Some sound calls (3D positioning) are not emulated yet.
- 60 fps is experimental.
