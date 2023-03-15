@echo off
setlocal enabledelayedexpansion 

perl syncVersion.pl

set zip="%programfiles(x86)%\7-Zip\7z.exe"
set msbuild="%programfiles%\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
set project=..\farflipper.sln

for /F "tokens=3*" %%i  in (..\version.info) do set version=!version!.%%i
set version=!version:~1!#
set version=!version:.0#=!#!!
set version=!version:#=!!!

rd /q /s ..\Release
del /q *.7z

for %%p in (x64 x86) do (
	set arch=farflipper_%version%_%%p.7z
	rd /q /s %%p\
	echo "Building"
	%msbuild% %project% /p:Platform="%%p" /p:Configuration=Release /nologo /v:m
	IF ERRORLEVEL 1 EXIT /B 1

	echo "Preparing"
	mkdir ..\artefacts\%%p\FarFlipper
	xcopy /s /y /Exclude:exclude.txt ..\Release\%%p\* ..\artefacts\%%p\FarFlipper\
	IF ERRORLEVEL 1 EXIT /B 1

	echo "Archive"
	cd ..\artefacts\%%p
	%zip% a ..\!arch! FarFlipper
	IF ERRORLEVEL 1 EXIT /B 1
	cd ..
)
