SpecStik Windows install kit
============================

This kit puts SpecStik on your tinySA from a Windows computer. It saves a copy
of what is on your tinySA first, so you can always go back.

It works with:
  - tinySA, the original one with the 2.8 inch screen
  - tinySA Ultra and Ultra+, with the 4 inch screen

It takes about 15 minutes the first time. Saving the copy and putting SpecStik
on can take a while, on the original tinySA sometimes much longer: leave the
cable plugged in until the window says it is done.


What you need
-------------

  - Your tinySA, charged.
  - A USB cable that carries data. Some cables only charge.
  - The kit, SpecStik-(version)-Windows-kit.zip, from the SpecStik releases
    page: https://github.com/HamRadioDude/SpecStik/releases


Step 1. Unpack the kit
----------------------

Right-click the zip and choose Extract All. The kit does not work from inside
the zip.

The folder it makes has everything: SpecStik for both models
(SpecStik-Basic-(version).bin and SpecStik-Ultra-(version).bin), the stock
tinySA firmware for switching back (see below), and dfu-util.exe and libusb-1.0.dll, which talk to the tinySA. Keep them all next
to install.bat.

Windows may warn that the files came from the internet. Choose "More info",
then "Run anyway". The scripts are plain text: open them in Notepad to see
exactly what they do.

Windows Defender flagged an earlier SpecStik kit as Trojan:Script/Wacatac.B!ml.
That was a false alarm, and Microsoft has since reviewed the kit and removed
the detection. This kit holds only plain-text .bat scripts, the firmware
files, and dfu-util.exe and libusb-1.0.dll exactly as the dfu-util project
ships them. You can check the zip against the SHA-256 on the SpecStik release
page. If Defender still blocks it, please tell us at
https://github.com/HamRadioDude/SpecStik/issues/18 and do not turn Defender
off to get round it. That page also has Microsoft's steps for clearing an old
detection.


Step 2. Run install.bat
-----------------------

Double-click install.bat. It asks you a few things and tells you what to do at
each step:

  - which tinySA you have,
  - how to put the tinySA in update mode,
  - then it saves a copy of your tinySA in the backups folder,
  - and only then puts SpecStik on it.

If anything goes wrong, it stops and tells you what to do. It never puts
SpecStik on the tinySA if the copy could not be saved.

When it is done: unplug the USB cable and switch the tinySA off and on again.
Your settings and calibration are kept. Then go to Settings, Calibrate, and
run Self Test.


If the tinySA is not found
--------------------------

Windows sometimes needs a different driver for update mode. This only needs
doing once:

  1. Download Zadig from https://zadig.akeo.ie/ and run it.
  2. Click Options, then List All Devices.
  3. Pick STM32 BOOTLOADER from the list.
  4. Make sure the box to the right of the green arrow says WinUSB.
  5. Click Install Driver, or Replace Driver, and wait for it to finish.
  6. Run install.bat again.


Going back
----------

Double-click restore.bat. It lists the copies in the backups folder. Pick one,
and it puts your tinySA back exactly as it was when that copy was saved,
settings and calibration included.

Keep the backups folder. Each copy is named with the date and time it was made.


Switching to the stock tinySA firmware
--------------------------------------

On the original tinySA, SpecStik takes the place of the stock menus, because
the two together do not fit in its memory. If you want the stock menus for a while, double-click
stock.bat. It works just like install.bat: it saves a copy first, then puts
the stock tinySA firmware on. Your calibration and settings are kept, and so
are your SpecStik settings, ready for when you come back.

To go back to SpecStik, run install.bat. You can switch as often as you like.

It is also a quick check when something looks wrong: if the stock firmware
shows the same problem, it is the tinySA or the setup, not SpecStik. Say so
when you report it.

The stock firmware in this kit is the tinySA firmware version 1.4-345,
built unchanged from Erik Kaashoek's source, the same version SpecStik
is based on (Stock-tinySA-v1.4-345.bin and Stock-Ultra-v1.4-345.bin). The
Ultra does not need this, as Expert on the SpecStik Home screen opens all the
stock menus, but it works there too. For the newest stock firmware, see
https://tinysa.org


Can this break my tinySA?
-------------------------

No. Update mode is built into the tinySA's chip and cannot be erased. If
something goes wrong, switch the tinySA off, hold the jog switch in while you
switch it on, and run install.bat, stock.bat or restore.bat again.


If dfu-util is missing
----------------------

If you got install.bat some other way, without dfu-util.exe next to it:

  1. Download dfu-util-0.11-binaries.tar.xz from
     https://dfu-util.sourceforge.net/releases/
  2. Unpack it. Windows 11 can usually do this: right-click the file and choose
     Extract All. If that is not offered, install the free program 7-Zip from
     https://www.7-zip.org/ and use it to extract. 7-Zip may give you a .tar
     file first: extract that one the same way.
  3. Open the dfu-util-0.11-binaries folder, then the win64 folder inside it.
  4. Copy dfu-util.exe and libusb-1.0.dll into this kit folder, next to
     install.bat.


About the included programs
---------------------------

dfu-util.exe and libusb-1.0.dll are free programs made by other people. They
are included unchanged, as built by the dfu-util project for version 0.11.

  - dfu-util 0.11: GNU General Public License version 2. See
    dfu-util-COPYING.txt.
  - libusb (the version built into dfu-util 0.11 for Windows, commit 1a906274,
    after release 1.0.24): GNU Lesser General Public License version 2.1. See
    libusb-COPYING.txt.

The source code of both is on the SpecStik release page for 0.8.0-test:
dfu-util-0.11.tar.gz and libusb-1.0.24-66-g1a906274-source.tar.gz. It is also
on the projects' own sites: https://dfu-util.sourceforge.net/ and
https://github.com/libusb/libusb


About the stock tinySA firmware
-------------------------------

The stock tinySA firmware is by Erik Kaashoek and others, under the GNU
General Public License version 3, the same licence as SpecStik (see
SpecStik-and-tinySA-COPYING.txt). Its source is
in the SpecStik repository at commit af38092, and at
https://github.com/erikkaashoek/tinySA


Need help?
----------

Ask at https://github.com/HamRadioDude/SpecStik/issues and say which tinySA
you have and what the window showed. You can copy the text from the window:
right-click the title bar, then Edit, then Select All, then press Enter.
