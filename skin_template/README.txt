sm2port skin template
=====================

A skin repaints the hero: pictures that sm2port draws instead of some of the game's textures. This folder is a
starting point. In the launcher, Settings > Game > Hero > "Skins folder..." opens the skins folder of the data folder
(Documents\sm2port, or beside sm2.exe for a portable copy) with this template in it: copy it there, rename the copy
(its name shows up under Hero), set the costume in skin.ini, and add your pictures.


1. The pictures
---------------

Each picture is named after the game texture it replaces: 16 hex digits, then .png or .jpg. These are the textures
of the hero's three costumes. Put in only the ones you change; the others stay the game's.

  Spider-Man  (base = spiderman)
    63EC3B75F682A2D4.png   the suit's colours: red and blue, the black web lines, the spiders, the eye lenses
                           (the game's is 512 x 256)
    35FD1FD24B6FC379.png   the web lines drawn over the suit: grey lines on white (512 x 256)
    D5188E36676EAC8F.png   the suit's shine, a reflection picture (64 x 64)

  Peter Parker  (base = peter_parker)
    5CF939D34A28A775.png   his clothes: jacket, shirt, jeans (256 x 256)
    7CCA5743CA6D3368.png   his face, hair, ears, hands and eyes (256 x 256)
    5FF22AAFB3FEB432.png   his glasses; the transparent part is the lens (64 x 64)

  Spider-Man unmasked  (base = spidey_unmasked)
    63EC3B75F682A2D4.png   the suit, as for Spider-Man (the same texture: a skin of either costume changes both)
    35FD1FD24B6FC379.png   the web lines, as for Spider-Man
    3BAE35721FA85588.png   Peter's face for the unmasked head (256 x 256)

Any size works: a picture is stretched over the same part of the model as the game's texture, so keep its layout
and its proportions (twice the size, 1024 x 512 for the suit, is sharper). PNG keeps transparency; JPG has none.


2. The originals to paint over
------------------------------

The game's textures are not included: they belong to the game, and every player has them on their own disc. To get
them from yours, as pictures with the names above:

  1. Open a command prompt in the folder of sm2.exe and type
         set SM2_DUMP_TEXTURE=all
         sm2.exe
  2. In the game, wear the costume you want to repaint (Hero, in the launcher's Settings > Game) and play for a moment.
  3. Quit. Every texture the game drew is now in the textures_dump folder of the data folder (Documents\sm2port,
     or beside sm2.exe for a portable copy), each named as above. Copy the ones you need into your skin's folder.


3. Texture packs made for Dolphin (the GameCube version)
--------------------------------------------------------

The GameCube's textures have the same layout, so a Dolphin pack's suit pictures can be used as they are, renamed:
Dolphin's 512 x 256 suit picture becomes 63EC3B75F682A2D4.png, and its 512 x 128 web picture 35FD1FD24B6FC379.png.
