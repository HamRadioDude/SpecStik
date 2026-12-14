@echo off
rem SpecStik installer for the tinySA (Windows)
rem Saves a copy of what is on the tinySA first, then puts SpecStik on it.
rem Started by stock.bat (with the word stock), it puts the stock tinySA
rem firmware on instead, the same safe way.
rem Needs dfu-util.exe (version 0.11) in this same folder. See README.txt.

setlocal EnableExtensions EnableDelayedExpansion
title SpecStik installer
cd /d "%~dp0"

set "DFU=%~dp0dfu-util.exe"
set "USBID=0483:df11"
set "ADDR=0x08000000"
set "LOG=%TEMP%\specstik-install-%RANDOM%.txt"
set "STOCK=0"
if /i "%~1"=="stock" set "STOCK=1"
set "WHAT=SpecStik"
set "ME=install.bat"
if "%STOCK%"=="1" (
  set "WHAT=the stock tinySA firmware"
  set "ME=stock.bat"
  title Switch the tinySA to stock firmware
)

echo.
if "%STOCK%"=="1" goto intro_stock
echo  SpecStik installer for the tinySA
echo  ---------------------------------
echo.
echo  This puts SpecStik on your tinySA. Before it changes anything, it saves
echo  a copy of what is on your tinySA now, so you can always go back with
echo  restore.bat.
echo.
goto intro_done
:intro_stock
echo  Switch the tinySA to the stock firmware
echo  ---------------------------------------
echo.
echo  This puts the stock tinySA firmware, with all its menus, back on your
echo  tinySA. Your calibration and settings are kept. Before it changes
echo  anything, it saves a copy of what is on your tinySA now.
echo.
echo  To go back to SpecStik later, run install.bat.
echo.
:intro_done

rem ---------------------------------------------------------------------------
rem dfu-util must be in this folder, and must start
rem ---------------------------------------------------------------------------
if not exist "%DFU%" goto no_dfu
"%DFU%" -V 2>&1 | findstr /i /c:"dfu-util" >nul
if errorlevel 1 goto dfu_broken

rem ---------------------------------------------------------------------------
rem Which tinySA
rem ---------------------------------------------------------------------------
echo  Which tinySA do you have?
echo.
echo    1   tinySA, the original one with the 2.8 inch screen
echo    2   tinySA Ultra or Ultra+, with the 4 inch screen
echo.
choice /c 12 /n /m "  Type 1 or 2: "
if errorlevel 2 goto pick_ultra
set "MODEL=tinySA"
set "TAG=tinySA"
set "PATTERN=SpecStik-Basic-*.bin"
if "%STOCK%"=="1" set "PATTERN=Stock-tinySA-*.bin"
set "MAXSIZE=118784"
set "FULLSIZE=131072"
set "OTHERCHIP=128*0002Kg"
goto pick_file
:pick_ultra
set "MODEL=tinySA Ultra"
set "TAG=tinySA-Ultra"
set "PATTERN=SpecStik-Ultra-*.bin"
if "%STOCK%"=="1" set "PATTERN=Stock-Ultra-*.bin"
set "MAXSIZE=245760"
set "FULLSIZE=262144"
set "OTHERCHIP=064*0002Kg"

rem ---------------------------------------------------------------------------
rem The SpecStik file for that model, in this folder
rem ---------------------------------------------------------------------------
:pick_file
echo.
set "COUNT=0"
for %%F in (%PATTERN%) do (
  set /a COUNT+=1
  set "FILE_!COUNT!=%%~nxF"
)
if "%COUNT%"=="0" goto no_file
if "%COUNT%"=="1" (
  set "FW=%FILE_1%"
  goto check_file
)
echo  There is more than one file of %WHAT% for the %MODEL% in this folder:
echo.
for /l %%N in (1,1,%COUNT%) do echo    %%N   !FILE_%%N!
echo.
set "PICK="
set /p "PICK=  Type the number of the one to put on the tinySA, then press Enter: "
set "FW="
for /l %%N in (1,1,%COUNT%) do if "!PICK!"=="%%N" set "FW=!FILE_%%N!"
if not defined FW goto bad_pick

:check_file
for %%A in ("%FW%") do set "FWSIZE=%%~zA"
if %FWSIZE% GTR %MAXSIZE% goto too_big
if %FWSIZE% LSS 16384 goto too_small
echo  File to put on the tinySA: %FW%
echo.

rem ---------------------------------------------------------------------------
rem Update mode
rem ---------------------------------------------------------------------------
echo  Step 1 of 3: put the %MODEL% in update mode
echo.
echo    1. Switch the tinySA off.
echo    2. Push the jog switch in and hold it, then switch the tinySA on.
echo       Keep holding for a second, then let go.
echo    3. The screen goes black or white. That is update mode.
echo    4. Plug the tinySA into this computer with a USB cable that carries
echo       data. Some cables only charge.
echo.
echo    You can also use the menus. In SpecStik: Settings, then Firmware
echo    or Update firmware, then Enter DFU. In the stock firmware: CONFIG,
echo    then DFU.
echo.
echo  When the tinySA is in update mode and plugged in, press any key here.
pause >nul
echo.
echo  Looking for the tinySA...
"%DFU%" -l > "%LOG%" 2>&1
findstr /i /c:"%USBID%" "%LOG%" >nul
if errorlevel 1 goto not_found
rem The list shows the size of the chip: 064*0002Kg is 128 KB (original
rem tinySA), 128*0002Kg is 256 KB (Ultra). Stop only on a clear mismatch.
findstr /l /c:"%OTHERCHIP%" "%LOG%" >nul
if not errorlevel 1 goto wrong_model
echo  Found it.
echo.

rem ---------------------------------------------------------------------------
rem Backup first. Nothing is written to the tinySA unless this works.
rem ---------------------------------------------------------------------------
echo  Step 2 of 3: save a copy of what is on the tinySA now
echo.
call :timestamp
if not exist "backups" mkdir "backups"
set "BACKUP=backups\SpecStik-backup-%TAG%-%STAMP%.bin"
echo  Saving to %BACKUP%
echo  This takes up to a minute. Do not unplug the tinySA.
echo.
"%DFU%" -d %USBID% -a 0 -s %ADDR%:%FULLSIZE% -U "%BACKUP%" > "%LOG%" 2>&1
set "RC=%errorlevel%"
type "%LOG%"
echo.
if not "%RC%"=="0" goto backup_failed
if not exist "%BACKUP%" goto backup_failed
for %%A in ("%BACKUP%") do set "BSIZE=%%~zA"
if not "%BSIZE%"=="%FULLSIZE%" goto backup_failed
echo  The copy is saved and is the right size, %FULLSIZE% bytes.
echo.

rem ---------------------------------------------------------------------------
rem Put SpecStik on the tinySA
rem ---------------------------------------------------------------------------
echo  Step 3 of 3: put %WHAT% on the tinySA
echo.
echo  This takes up to a minute. Do not unplug the tinySA.
echo  A warning about a missing DFU suffix is normal.
echo.
"%DFU%" -d %USBID% -a 0 -s %ADDR% -D "%FW%" > "%LOG%" 2>&1
set "RC=%errorlevel%"
type "%LOG%"
echo.
findstr /c:"File downloaded successfully" "%LOG%" >nul
if not errorlevel 1 goto flashed
findstr /c:"Download done" "%LOG%" >nul
if errorlevel 1 goto flash_failed
if not "%RC%"=="0" goto flash_failed

:flashed
if "%STOCK%"=="1" goto flashed_stock
echo  ------------------------------------------------------------
echo  Done. SpecStik is on your %MODEL%.
echo  ------------------------------------------------------------
echo.
echo  What to do now:
echo.
echo    1. Unplug the USB cable, then switch the tinySA off and on again.
echo    2. SpecStik starts with its Home screen.
echo    3. Your settings and calibration from before are kept.
echo    4. Go to Settings, then Calibrate, and run Self Test. Connect the
echo       short cable the way the screen shows.
echo    5. If this tinySA was never calibrated, also run Level Cal there.
echo.
echo  Your saved copy is here:
echo    %~dp0%BACKUP%
echo  Keep it. To put it back on the tinySA, run restore.bat.
echo.
goto finish

:flashed_stock
echo  ------------------------------------------------------------
echo  Done. The stock firmware is on your %MODEL%.
echo  ------------------------------------------------------------
echo.
echo  What to do now:
echo.
echo    1. Unplug the USB cable, then switch the tinySA off and on again.
echo    2. The normal tinySA screen and menus show.
echo    3. Your settings and calibration from before are kept.
echo    4. To go back to SpecStik, run install.bat.
echo.
echo  Your saved copy is here:
echo    %~dp0%BACKUP%
echo  To put exactly that back on the tinySA, run restore.bat.
echo.
goto finish

rem ---------------------------------------------------------------------------
rem Problems. Each one stops the script.
rem ---------------------------------------------------------------------------
:no_dfu
echo  STOPPED: dfu-util.exe is not in this folder.
echo.
echo  This installer needs the free program dfu-util, version 0.11.
echo  It comes in the SpecStik Windows kit zip on the SpecStik releases page.
echo  Right-click that zip, choose Extract All, and run %ME% from the
echo  folder it makes. It does not work from inside the zip.
echo.
echo  If you got these files another way, get dfu-util yourself:
echo.
echo    1. Download dfu-util-0.11-binaries.tar.xz from
echo       https://dfu-util.sourceforge.net/releases/
echo    2. Unpack it, and open the win64 folder inside.
echo    3. Copy dfu-util.exe and libusb-1.0.dll into this folder:
echo       %~dp0
echo    4. Run %ME% again.
goto fail

:dfu_broken
echo  STOPPED: dfu-util.exe is here but will not start.
echo.
echo  dfu-util.exe needs libusb-1.0.dll in the same folder. Extract
echo  the SpecStik Windows kit zip again with Extract All, so both files are
echo  there, then run %ME% again.
goto fail

:no_file
echo  STOPPED: no file of %WHAT% for the %MODEL% is in this folder.
echo.
echo  The file you need has a name like this:
echo    %PATTERN%
echo  with the version number where the star is.
echo.
echo  It comes in the SpecStik Windows kit zip, from
echo  https://github.com/HamRadioDude/SpecStik/releases
echo  Put it in this folder:
echo    %~dp0
echo  Then run %ME% again.
goto fail

:bad_pick
echo  STOPPED: that is not one of the numbers in the list.
echo  Run %ME% again and type one of the numbers shown.
goto fail

:too_big
echo  STOPPED: %FW% is too big for the %MODEL%.
echo.
echo  It may be the file for the other tinySA model, or a damaged download.
echo  Nothing was written to your tinySA.
goto fail

:too_small
echo  STOPPED: %FW% is much too small to be firmware for the tinySA.
echo.
echo  The download may not have finished. Download it again.
echo  Nothing was written to your tinySA.
goto fail

:not_found
echo  STOPPED: this computer cannot see the tinySA in update mode.
echo.
echo  Check these first:
echo    - The screen is black or white. If it shows SpecStik or the normal
echo      tinySA screen, it is not in update mode. Do step 1 again.
echo    - Try another USB port, and another USB cable. Some cables only charge.
echo.
echo  If it still is not found, Windows needs a different driver for update
echo  mode. This is common and only needs doing once:
echo.
echo    1. Download Zadig from https://zadig.akeo.ie/ and run it.
echo    2. In Zadig, click Options, then List All Devices.
echo    3. Pick STM32 BOOTLOADER from the list.
echo    4. Make sure the box to the right of the green arrow says WinUSB.
echo    5. Click Install Driver, or Replace Driver, and wait for it to finish.
echo    6. Run %ME% again.
echo.
echo  Nothing was written to your tinySA.
goto fail

:wrong_model
echo  STOPPED: the tinySA that is plugged in does not look like a %MODEL%.
echo.
echo  Its memory size belongs to the other tinySA model. Run %ME%
echo  again and pick the other model at the start.
echo.
echo  Nothing was written to your tinySA.
goto fail

:backup_failed
echo  STOPPED: the copy of your tinySA could not be saved, or it is not the
echo  right size. It should be %FULLSIZE% bytes.
echo.
echo  To keep your tinySA safe, %WHAT% was NOT put on it.
echo  Nothing was written to your tinySA.
echo.
echo  Check that you picked the right model at the start. A tinySA Ultra
echo  picked as the original tinySA, or the other way round, can cause this.
echo  Then switch the tinySA off, put it in update mode again, and run
echo  %ME% again.
if exist "%BACKUP%" del "%BACKUP%" >nul 2>&1
goto fail

:flash_failed
echo  STOPPED: putting %WHAT% on the tinySA did not finish.
echo.
echo  Your tinySA is not damaged. Update mode is built into its chip and
echo  cannot be erased, so you can always try again:
echo.
echo    1. Switch the tinySA off.
echo    2. Put it in update mode again: hold the jog switch in while you
echo       switch it on.
echo    3. Run %ME% again. Or run restore.bat to put back the copy
echo       saved a moment ago:
echo       %BACKUP%
goto fail

rem ---------------------------------------------------------------------------
:timestamp
rem Date and time for the backup name, from Windows' own date and time, for
rem example 12-13-2026_06-15-30-25. The order depends on the PC's region, so
rem every character that can't go in a file name is changed to a dash.
set "SD=%date%"
set "ST=%time%"
set "ST=!ST: =0!"
set "STAMP=!SD!_!ST!"
set "STAMP=!STAMP:/=-!"
set "STAMP=!STAMP:\=-!"
set "STAMP=!STAMP::=-!"
set "STAMP=!STAMP:.=-!"
set "STAMP=!STAMP:,=-!"
set "STAMP=!STAMP: =-!"
goto :eof

:fail
echo.
if exist "%LOG%" del "%LOG%" >nul 2>&1
echo  Press any key to close this window.
pause >nul
endlocal
exit /b 1

:finish
if exist "%LOG%" del "%LOG%" >nul 2>&1
echo  Press any key to close this window.
pause >nul
endlocal
exit /b 0
