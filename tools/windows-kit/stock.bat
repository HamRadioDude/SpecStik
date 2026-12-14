@echo off
rem Switch the tinySA back to the stock tinySA firmware, with all its menus.
rem Same safe steps as install.bat: a copy of the tinySA is saved first,
rem and calibration and settings are kept. Run install.bat to go back to SpecStik.
call "%~dp0install.bat" stock
