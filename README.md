# <img src="icon48.png" width="30" height="30" alt=""> Tweaks for Aside

I missed hitting **Ctrl+T** in Arc and Zen, typing what I wanted, and only opening a tab once I hit Enter. So I tried to bring that back to Aside. If you miss it too, give this a shot.

There's also a floating tab bar, mostly because I wanted something smaller that would get out of the way. It sits over the page and leaves Aside's own sidebar alone.

> I made this for myself. It's entirely vibecoded and **I won't be maintaining it**. If an Aside update breaks it, assume it'll stay broken. Have a look at the code before you install it and use it at your own risk.

## Try it

**[Download the ZIP](https://github.com/cloudkreme/tweaks-for-aside/archive/refs/heads/main.zip)** and extract it somewhere you won't delete it. In Aside, go to `chrome://extensions`, turn on **Developer mode**, click **Load unpacked**, and pick the folder with `manifest.json` in it.

On a regular website, press **Ctrl+Shift+Y**. Type a search or a URL and hit **Enter** for a new tab, or **Shift+Enter** to stay in the current one. Use the arrow keys to pick an open tab, a page from your history, or a Google suggestion. **Esc** closes the bar. On pages that block extensions, try clicking the toolbar icon instead.

**Alt+Shift+S** toggles the floating tabs. Right-click the extension icon and open **Options** to change the size, colors, tab order, or which buttons show up. There's a JSON editor in there too.

![Tab settings in Tweaks for Aside](settings.jpg)

## Getting Ctrl+T back

Try assigning **Ctrl+T** to **Tweaks for Aside → Open command bar** at `chrome://extensions/shortcuts`. If it works, you're done. Aside's own **Search tabs** is a different command and won't do a web search when you hit Enter.

If Aside keeps opening a blank tab, here's what to do on **64-bit Windows (x64)**:

1. Assign **Ctrl+.** (Ctrl and the period key) to **Open command bar** instead. Try it on a website first. Make sure **Search tabs** isn't using either shortcut.
2. Open [aside-palette.wh.cpp](./aside-palette.wh.cpp) and copy the whole file. In [Windhawk](https://windhawk.net/), choose **Create a new mod**, replace the template, compile and enable it.
3. **Left Ctrl+T** now sends **Ctrl+.**. **Right Ctrl+T** still opens a blank tab by default. If you use a different shortcut, it needs to match the target in the mod's settings.

## Changing the font

For the command bar and floating tabs, go to **Options → Appearance → Font**. That's all you need.

For Aside's own Windows menus and tabs, I included a second optional Windhawk mod: [aside-inter.wh.cpp](./aside-inter.wh.cpp). Install [Inter](https://rsms.me/inter/) or pick another font you already have. Create a **separate** mod in Windhawk the same way as above. Set **Installed font family** to the exact Windows family name, save, then fully quit and reopen Aside. No need to recompile when you change fonts.

It replaces Segoe UI in parts of Aside's native interface, not websites or the entire AI chat. Both mods are optional and run inside Aside on Windows x64. To undo either one, disable it in Windhawk and restart Aside. Removing the extension alone won't disable the mods.

### Inter in Settings (experimental, Windows only)

If menus use Inter but `chrome://settings` still shows Tahoma, [Aside-Inter.ps1](./Aside-Inter.ps1) changes the font list used by Settings and other internal pages that share it. This is a separate PowerShell script, not a Windhawk mod. The extension never runs it.

**Only for Aside 2.0.2653.51, English (US), installed under `C:\Program Files\Aside`.** It modifies the installed `en-US.pak` for everyone using that installation. It checks the original file's SHA-256 and saves a backup beside it. Install and undo were tested on a copy, not verified on a live installation. Updates may overwrite the change. Don't force it onto another build.

1. Install [Inter](https://rsms.me/inter/), check your build at `chrome://version`, and review the script before running it as administrator.
2. Fully quit Aside, including the tray icon. Open PowerShell as administrator in the folder containing the script.
3. Run `.\Aside-Inter.ps1`, then reopen Settings. If Windows blocks the unsigned script, follow your device's script policy.

**Undo:** Quit Aside again and run `.\Aside-Inter.ps1 -Undo` from the same elevated PowerShell folder. Keep the `.before-inter` backup in place until then. Disabling Windhawk or removing the extension won't undo this patch.

## A note on privacy

Tweaks stores preferences locally and uses your tabs, history, and site icons to show results. **Google autocomplete is on by default**. It sends partial searches to `suggestqueries.google.com` as you type, not your history list. You can turn it off under **Options → Search sources**. Submitted searches go to your chosen provider.

The bar runs on top of the current page, so don't type anything sensitive into it. Edge hover is optional and needs ongoing access to websites. To uninstall the extension, remove it at `chrome://extensions` and refresh your tabs.

Unofficial. Not affiliated with Aside, Arc, or Zen.
