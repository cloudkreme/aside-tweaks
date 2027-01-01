# <img src="extension/icon48.png" width="30" height="30" alt=""> Tweaks for Aside

I missed how **Ctrl+T** worked in Arc and Zen. I wanted to type first and open a tab only when I hit **Enter**. So I built a command bar for Aside, along with a floating tab bar that leaves the sidebar alone.

> **Before you install:** I made this for myself and have only tested it on **Windows**. It's entirely vibecoded, and **I won't be maintaining it**. If an Aside update breaks something, it may stay broken. Read the code and use it at your own risk, especially on other operating systems. The Windhawk mod and PowerShell patch require Windows.

## Install the extension

1. [Download the full release](https://github.com/cloudkreme/tweaks-for-aside/releases/latest/download/Tweaks-for-Aside-Full.zip) and extract it somewhere permanent. It includes the extension, updater, and optional Windows tools. See [all release downloads](https://github.com/cloudkreme/tweaks-for-aside/releases/latest) for individual files.
2. Open `chrome://extensions` in Aside and turn on **Developer mode**.
3. Click **Load unpacked** and select the **`extension`** folder inside the extracted project, not the project folder itself.
4. On a regular website, press **Ctrl+Shift+Y** and type a search or URL. If the page blocks extensions, try the toolbar icon.

That's all you need for the command bar and floating tabs. Windhawk and the Settings patch are optional.

## Update the extension

**Extension only:** [Download the smaller ZIP](https://github.com/cloudkreme/tweaks-for-aside/releases/latest/download/Tweaks-for-Aside.zip), extract it into a permanent folder, and load that folder directly. The updater is [available separately](https://github.com/cloudkreme/tweaks-for-aside/releases/latest/download/Update-Aside.ps1).

**First time upgrading from an older copy?** Download the full release above. Copy the contents of `extension/` into your existing unpacked folder, then click **Reload** at `chrome://extensions`. Keep the same folder to preserve the extension ID and preferences. Keep the new `scripts/` folder too.

In **Options → Data & access**, click **Check for updates**. This contacts GitHub only on request. It checks stable [Releases](https://github.com/cloudkreme/tweaks-for-aside/releases), not commits on main. If the check fails, open the Releases page directly.

To install a newer release, open PowerShell in the extracted project folder and run [the updater](scripts/Update-Aside.ps1):

~~~powershell
.\scripts\Update-Aside.ps1
~~~

It targets the adjacent `extension/` folder. For a different install, add `-ExtensionPath "C:\path\to\extension"`. Add `-CheckOnly` to check without installing. Review the version and destination before typing **YES**. No administrator access required.

The updater checks the ZIP against GitHub's SHA-256 digest, backs up the files beside the extension folder, and replaces the extension in place. This overwrites local code edits. Click **Reload** at `chrome://extensions` and refresh open tabs. To roll back, copy the backup contents over the same folder and reload. Windhawk and the Settings patch are never updated by this script.

**Release format:** A stable `vX.Y.Z` tag with a `Tweaks-for-Aside.zip` asset containing the 12 extension files at the ZIP root, including the matching manifest. GitHub's automatic source archives aren't update packages.

## Everyday shortcuts

| Shortcut | Action |
| --- | --- |
| **Ctrl+Shift+Y** | Open the command bar |
| **Up / Down** | Choose an open tab, history result, or search suggestion |
| **Enter** | Open a search or URL in a new tab |
| **Shift+Enter** | Use the current tab instead |
| **Esc** | Close the command bar |
| **Alt+Shift+S** | Show or hide the floating tabs |

Right-click the extension icon and choose **Options** to change colors, size, tab order, and buttons. **Appearance → Font** changes the command bar and floating tabs. There's also a JSON editor.

![Tab settings in Tweaks for Aside](extension/settings.jpg)

## Get Ctrl+T back

First, open `chrome://extensions/shortcuts` and assign **Ctrl+T** to **Tweaks for Aside → Open command bar**. If it works, you're done. Aside's **Search tabs** is a different command.

If Aside still opens a blank tab, assign **Ctrl+.** to **Open command bar** instead. Make sure **Search tabs** isn't using either shortcut. Test **Ctrl+.** on a website before installing the mod below.

## Windhawk (optional)

The [combined mod](./windhawk/tweaks-for-aside.wh.cpp) handles shortcuts and native fonts independently on x64. If you used **Aside Command Bar** or **Aside UI Font**, disable those mods first. Their settings don't transfer automatically.

In [Windhawk](https://windhawk.net/), choose **Create a new mod**, replace the template with the entire linked file, then compile and enable it once.

- **Redirect Ctrl+T** (on by default): Left Ctrl+T sends **Ctrl+.** and Right Ctrl+T opens a normal new tab. If you chose another shortcut, match it under **Target shortcut**. Turn this off if you only want the font change.
- **Replace the native UI font** (off by default): Install [Inter](https://rsms.me/inter/) or use another installed font. Enable this option, set **Installed font family** to the exact family name, save, and fully restart Aside. This affects native menus and tabs, not websites or the entire AI chat.

To undo both changes, disable the mod and restart Aside. Removing the extension doesn't disable Windhawk.

### Hide Aside Vault from the Extensions menu

[This separate mod](./windhawk/hide-aside-vault.wh.cpp) removes the **Aside Vault** row from the Extensions menu, with no gap left behind. Aside's menu already skips its own Ask Aside agent, and the mod makes that same check skip Vault. It doesn't remove or disable Vault, and it leaves your other extensions alone.

Add it in Windhawk as a new mod, the same way as above, then reopen the Extensions menu. Turn it off to bring the row back.

The method was tested on Aside 2.0.2653.51 (x64). It searches for the check instead of using a fixed address. If an update changes that code, the mod should log `Menu check not found` and do nothing. Turn it off if Aside misbehaves after an update.

## Inter in Settings (Experimental)

If menus use Inter but `chrome://settings` still shows Tahoma, [Aside-Inter.ps1](./scripts/Aside-Inter.ps1) changes the font list shared by Settings and some other internal pages. Neither the extension nor Windhawk runs this script.

**Only for Aside 2.0.2653.51, English (US), installed under `C:\Program Files\Aside`.** It modifies the installed `en-US.pak` for everyone using that installation. It checks the original file's SHA-256 and saves a backup beside it. Install and undo were tested on a copy, not verified on a live installation. Updates may overwrite the change. Don't force it onto another build.

1. Install [Inter](https://rsms.me/inter/), check your build at `chrome://version`, and review the script before running it as administrator.
2. Fully quit Aside, including the tray icon. Open PowerShell as administrator in the folder containing the script.
3. Run `.\Aside-Inter.ps1`, then reopen Settings. If Windows blocks the unsigned script, follow your device's script policy.

**Undo:** Quit Aside again and run `.\Aside-Inter.ps1 -Undo` from the same elevated PowerShell folder. Keep the `.before-inter` backup in place until then. Disabling Windhawk or removing the extension won't undo this patch.

## Privacy and removal

Tweaks stores preferences locally and uses your tabs, history, and site icons to show results. **Google autocomplete is on by default**. It sends partial searches to `suggestqueries.google.com` as you type, not your history list. You can turn it off under **Options → Search sources**. Submitted searches go to your chosen provider.

The bar runs on top of the current page, so don't type anything sensitive into it. Edge hover is optional and needs ongoing access to websites. To uninstall the extension, remove it at `chrome://extensions` and refresh your tabs.

Unofficial. Not affiliated with Aside, Arc, or Zen.
