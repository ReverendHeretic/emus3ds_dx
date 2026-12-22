# Emus 3DS DX

## What is it?

### Upgraded Fork of Emus 3DS by bubble2k16

This project is a modified fork of the collection of 3DS emulators by bubble2k16 called Emus 3DS. Modifying the source code of v 1.02 and rebuilding the cia and 3dsx files for each of the 3 included emulators, we have added the ability to swap which port the 3DS registers as in game via hotkeys. You can toggle between Player 1 and Player 2 by pressing Y while holding L and R, and you can toggle whether the 3DS registers as Player 1 and 2 by pressing X while holding L and R. Also, we have incorporated the use of DSP audio for each emulator. This enables users to capture game audio for both the cia and 3dsx version using the 3DS Recorder homebrew application. Included emulators are: VirtuaNES DX for NES, Picodrive DX for Master System and Mega Drive/Genesis, and TemperPCE DX for Turbgrafx-16/PC Engine. The release and source code has then all together, but it is more than possible to only install only 1 or 2 of the emulators by choosing which subfolders to copy over to your SD card.

## Installation

### For both versions

* Download the current release of Emus 3DS DX
* If you want to be able to record audio via the 3DS Recorder app, dump your dsp audio. You can do this via the Rosalinq menu from the home menu or the standalone DSP1 app. For the Rosalina menu method, press L + Down + Select while on the home menu or an app that comes installed with the 3DS, then select "Miscellaneous options...", then select "Dump DSP firmware", then exit the menu(dspfirm.cdc should now be in sdmc:/3ds/). For the standalone DSP1 app, download it from the Universal Updater homebrew app or Github, then open the app after installation, and once it finishes dumping the firmware you choose to either keep the app or delete it

### For the CIA version(appears on home menu as an app)

* Copy the contents of the "cia_version" folder from the release onto the root of your SD card, or which the "3ds" folder should merge with any existing "3ds" folder on the root of your SD card, and likewise for the "cias" folder
* Open the FBI homebrew app that should come with your custom firmware, selecting SD, then scrolling down to select cias
* Select "install cia" or "install and delete cia" depending on if you want to keep your cia file after installing the application
* Once the cia is done installing, exit to the home menu, which should shortly show your new emulator(s) as new software on the home menu
* Enjoy!

### For the 3DSX version(appears in the homebrew launcher)

* Copy the contents of the "3dsx_version" folder from the release onto the root of your SD card, or which the "3ds" folder should merge with any existing "3ds" folder on the root of your SD card
* Open the homebrew launcher and scroll down to select the emulator you want to use
* If you want full system permissions and the ability to record DSP audio, turn one of your preinstalled 3ds applications into a homebrew launcher by opening the app you want to convert, opening Rosalina with the same button combo as before, selecting "Miscellaneous options", selecting "Switch the hb. title to the current app," pressing A until you see "Operation successful," pressing B to go back to the main Rosalina menu, selecting "Save settings," pressing B to go back to the main Rosaline menu, then either selecting "Return To HOME Menu" and closing the app or selecting "Power off / reboot"
* Enjoy!

## Why is it?

### Amazement at the features and performance of base Emus 3DS

After I successfully modded my Old 2DS, I wanted away to play my NES and SNES Classic games on the go. Luckily, I was able to find VirtuaNES and Snes9x on the Universal Updater and install them. It was pure delight when I found that they both ran all my NES and most of my SNES games, and at a solid framerate mind you. Eventually, I installed the Genesis emulator Picodrive on my Old 2DS so I could play Super Tic Tac Toe on the go. However, I noticed that a key aspect of Super Tic Tac Toe and the classic Mario games was missing: 2 Player pass-and-play. I could play Mario on the go, but if I was hanging out with a friend he would just be watching me play or the reverse, and so interest would be lost soon. That's when I started using Retroarch to relieve these problems, but the slow load times, the just ok frame rate, and the fact I'm using a completely seperate emulator for multiplayer than single-player discouraged me to consider Retroarch a suitable solution to my problem. Even worse for this was my desire to record my gameplay via an app I had just discovered: 3DS Recorder. While I could capture both audio and video at an ok frame rate using Retroarch, I could only capture at an acceptable framerate using the standalone emulators, but their use of CSND audio meant I would not be able to caputure audio. The one true solution I found was the updated fork of Snes9x, which added DSP audio and port swapping. However, the NES, Genesis, and Gameboy emulators still did not have these features. This project is starting to solve that, fixing the emulators for NES and Genesis, with Turbografx-16 being fixed for completeness.

### No perfect emulators for NES, GB, GBC, or Genesis on Old 3DS/2DS yet

As I mentioned above, there are some features that the Emus 3DS emulators lack that Retroarch has. The 2 most prominent are the ability to port swap so you can play 2 player pass-and-play games and the use of DSP audio. While it does add a bit more CPU overhead compared to the CSND, NDSP enables the audio from the emulator to be picked up by the 3DS Recorder homebrew application.

### Minor legal issues with base Emus 3DS

While not as big of a legal issue as other projects I have worked off of, base Emus 3DS does use the official Nintendo 3DS boot logo and bundles in the proprietary Nintendo code associated with it. Therefore, to keep this project ethically and legally safe, the boot logo is now the black and white homebrew logo, which to my knowledge is open source.
There is still one area of legal concern that I just found out and which I have not yet solved: licensing conflict with Retroarch. While not a straight copy of Retroarch cores, bubble2k16 did take some code from Retroarch for his emulators. While Retroarch's code is open source, it is licensed under GPLv3, which is not fully compatible with Emus 3DS' licensing under GPLv2. If anyone knows exactly which parts of the code bubble2k16 took from Retroarch, then those parts could be replaced with original code and this issue be resolved. Until then, Retroarch's open source licensing allows me to sleep at night.

## Development and testing(how you can help)

I NEED your(yes, you, the person reading this) help. I have done a decent amount of testing for this project myself, but I have limited access to materials that could fully certify it works perfectly. You see, I only own an Old 2DS, so, while it is likely that it would function on New models, possibly even functioning better, I cannot be certain unless someone with a New model 3DS/2DS helps me test. Further, while I own a good number of NES games from the NES classic, I do not own any commercial Genesis, Master System, or TurboGrafx-16 games; I used freeware or homebrew games to do my testing for those 2 emulators. I would greatly appreciate it if someone would be willing to test commericial games for those 2 emulators for me, especially the games on Turbografx-16 that require a BIOS file, as I do not have access legally to a TG-16 BIOS file. Make sure to also do some of your testing while recording with 3DS Recorder to make sure the audio is correctly picked up and does not desync from the video.
If you want to also work on this project developmentally, know that it was not developed with the latest version of libctru, but rather v1.1.0(https://github.com/devkitPro/libctru/releases/tag/v1.1.0), as using this version meant I would not have to rewrite the whole engine to correctly rebuild it. I also used devkitPro r45(https://wii.leseratte10.de/devkitPro/devkitARM/r45%20%282015%29/) for the same reason. 
Any help, especially feedback and bug testing, would be greatly appreciated. The 3DS homebrew community is so cool!

## Credit where credit is due

### Vibe coding

Being fully upfront, I heavily relied on vibe coding and AI assistance(particularly the AI overviews on google) to code this. I am not a person who knows how to code, and I frankly have little desire to do so. With that being said, if someone who has actual coding knowledge would like to help with the project or take the reins for improving it, I would be more than happy to grant your request. With that being said, I did not get AI to draw the textures of the home menu icon, banners, or menu png's for me. Further, this README, the release notes, and other documentation is all me! All the testing was done by me as well. I'm not total AI slop, you hear me!

### Credit for the base 3DS emulators

Emus 3DS DX is a modified fork of Emus 3DS by bubble2k16. Given the stipulations under his GPL-2.0 license, I am obliged to license this project under the GNU General Public License, or GPL-2.0. You can find the Github repository for base Emus 3DS at https://github.com/bubble2k16/emus3ds, and you can find the modified source code of the game at https://github.com/ReverendHeretic/emus3ds_dx. 
