This is a patch that fixes save loading in the Steam version of Disney High School Musical 3: Senior Year Dance.
https://store.steampowered.com/app/346060/Disney_High_School_Musical_3_Senior_Year_Dance/

Why?
====
The game has a bug where it assumes that all files within the SaveGames directory in the game's root are directories.
For whatever reason, Steam also puts a steam_autocloud.vdf file in the SaveGames directory and this messes with the game.

Someone wrote a batch file that just deletes the steam_autocloud.vdf file but I don't really like this solution.
Instead, this 16k static DLL hijacks dinput8.dll and detours the FindNextFileW function in kernel32/kernelbase (WoW64) using MinHook.
The new implementation ignores steam_autocloud.vdf when the game lists the directory.

How?
====
Download the zip file from Releases which contains a precompiled dinput8.dll file and drop it in the same directory as hsm.exe.
You can find the installation directory by right-clicking the game in your Library, then clicking Properties -> Installed Files -> Browse.

If you want to compile this yourself, it (in theory, at least) should "just work" from Visual Studio as long as you have vcpkg installed.