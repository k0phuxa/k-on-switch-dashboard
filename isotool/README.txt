K-ON! DASHBOARD FOR NINTENDO SWITCH

A Russian version of this text is next to it, in README.ru.txt.

The menu replaces the HOME screen of the console: games are cakes on the
table, the settings are inside a synthesizer, and the girls walk around
the room.


WHAT YOU NEED

  - A Switch with Atmosphere. The menu has been tested on one console only:
    Switch Lite, firmware 22.5.0, Atmosphere 1.11.2. It may not start on
    other versions. Only files on the memory card change.
  - Your own image of the PSP game K-ON! Houkago Live!! as an .iso file,
    the ordinary Japanese version. The game is not in this archive.
  - A computer (Windows, macOS or Linux) with a recent Chrome, Edge or
    Firefox and 2 GB of free memory.
  - About 100 MB of space on the memory card.


STEP 1. BUILD THE MENU

  1. Unpack this archive.
  2. Double-click "Build the menu.html". The page is large and may take
     a few seconds to open.
  3. Drop the ISO of the game on the page and wait a few minutes.
  4. Download the finished keion-menu-sd.zip.

  No internet is needed, and the image is not sent anywhere.


STEP 2. PUT IT ON THE CONSOLE

  1. Turn the console off completely: hold the power button, then choose
     Power Options and Turn Off.
  2. Connect the memory card to the computer.
  3. Open atmosphere/contents on the card. If the folder 0100000000001000
     is there, move it to the computer and keep it. It is a theme or
     another menu and will not work together with this one.
  4. Unpack keion-menu-sd.zip into the root of the card. Agree to merge
     folders. On a Mac, do not choose "Replace": it deletes everything
     else in the folder.
  5. Put the card back and turn the console on as usual.

  The result should look like this:
     atmosphere/contents/0100000000001000/exefs/main
     atmosphere/contents/0100000000001000/exefs/main.npdm
     slaunch/bin/sMenu/main
     slaunch/keion/room.romfs


CONTROLS

  D-pad or stick     choose a game
  A                  start
  B                  return to the open game
  L and R            walk around the room
  X                  another shelf (all, recent, favorites)
  Y                  add to favorites
  HOME               from a game to the room, in the room to the table
  Synthesizer        all settings, including the menu language (room)
  After sleep        press the same button three times
  Door               sleep, restart, power off, the stock menu


BRING THE STOCK MENU BACK

  On the console: walk to the door and choose "Bring back the stock menu".

  On a computer: turn the console off, delete the folder
     atmosphere/contents/0100000000001000
  from the card and turn the console on. This is enough in any situation,
  even with a black screen. If you moved your theme away, put it back.

  To leave no traces, also delete the folders slaunch and
  switch/keion-room. If you use sLaunch itself, keep slaunch.
  The power-on screen, if you added it, is in
     atmosphere/exefs_patches/htt_logo
     bootloader/res/bootscreen.bmp


IF SOMETHING GOES WRONG

  The menu does not appear.
     Wait half a minute. Then hold the power button for 12 seconds and
     turn the console on again. After three failed starts in a row the
     menu steps aside for the stock one. If it does not, delete the
     folder as described above.

  Everything broke after a firmware or Atmosphere update.
     Delete the same folder. Bring the stock menu back before updates.

  The page says it is another version of the game.
     A complete Japanese .iso is needed. Convert .cso to .iso first.
     Translated versions have not been tested.

  The page stopped or the tab closed.
     Close other tabs and try another browser.

  Something crashed on the console.
     Open an issue on the project page, say what you pressed and attach
     slaunch/daemon.log, slaunch/daemon.trace.prev,
     switch/keion-room/log.txt and switch/keion-room/trace.txt.
     They can contain game names, your profile name and the console's
     local address, so look through them first.


UPDATE

  Build the menu with the new version of the page and unpack the archive
  over the old one. Favorites and settings stay.


LICENSES

  The code is under the GNU GPL version 3, the sources are at
  github.com/k0phuxa/k-on-switch-dashboard
  The background service is based on sLaunch by etonedemid,
  github.com/etonedemid/slaunch
  K-ON! belongs to its owners. This is a free fan project. Do not share
  the finished keion-menu-sd.zip: it contains parts of the game.
