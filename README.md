# <img src="extension/icon48.png" width="30" height="30" alt=""> Tweaks for Aside

I missed how **Ctrl+T** worked in Arc and Zen: type first, and open a tab only when you hit **Enter**. This adds that command bar to Aside, plus some native tweaks.

**Made for Aside 2.0.2653.51 (Chromium 160) on Windows x64.** Other versions are untested.

> **Disclaimer:** I no longer use Aside, so **this project is not maintained** and the repository is archived (read-only). It's entirely vibecoded and was only ever used on my own Windows PC. If an Aside update breaks something, it will stay broken. Read the code and use it at your own risk. Unofficial, and not affiliated with Aside, Arc or Zen.

![Settings page with live preview](extension/settings.jpg)

## What's in it

| Part | What it does |
| --- | --- |
| **Extension** | Command bar for open tabs, history and search, with a settings page and live preview |
| **Windhawk mod** (optional) | Ctrl+T redirect, Alt-click Peek, native UI font, smaller or larger interface, faster animations, quit on close, no gap above an auto-hide taskbar, hide Vault from the Extensions menu |
| **Scripts** (optional) | Inter in Aside's own screens, and native text size |

## Install the extension

1. [Download the full release](https://github.com/cloudkreme/tweaks-for-aside/releases/latest/download/Tweaks-for-Aside-Full.zip) and extract it somewhere permanent.
2. Open `chrome://extensions`, turn on **Developer mode**, click **Load unpacked** and select the **`extension`** folder.
3. Open `chrome://extensions/shortcuts` and assign **Ctrl+.** to **Open command bar**.

Upgrading from an older copy: replace the files in your existing folder and click **Reload**. Keeping the same folder keeps your settings.

| Key | Action |
| --- | --- |
| **Up / Down** | Choose a result |
| **Enter** | Open in a new tab |
| **Shift+Enter** | Open in the current tab |
| **Tab** | Complete a Google suggestion |
| **Esc** | Close |

Extensions can't draw on `aside://` or `chrome://` pages. There, the shortcut opens a normal new tab and shows a short notification.

Click the extension icon to open the settings.

## Windhawk mod

In [Windhawk](https://windhawk.net/), choose **Create a new mod**, replace the template with [tweaks-for-aside.wh.cpp](windhawk/tweaks-for-aside.wh.cpp), compile and enable it. Then quit Aside with `chrome://quit` and reopen it. Do the same after changing a setting. Disable the older Command Bar, UI Font and Hide Aside Vault mods first.

| Setting | Default | Notes |
| --- | --- | --- |
| Redirect Ctrl+T | On | Right Ctrl+T still opens a normal new tab |
| Alt-click opens Peek | On | Replaces Alt-click download |
| Interface size | 100% | Below 100 also shrinks web pages. At 90, set page zoom to 110% to compensate |
| Fix left-edge hover | On | Below 100%, Aside's tab bar autohide stops working. This restores it. Aside must be focused on some setups |
| Closing the last window quits completely | Off | Asks first, after the window closes. Stops agent tasks and downloads |
| Animation length | 40% | Lower is faster. 100 is normal |
| Remove the taskbar gap | On | For auto-hide taskbars |
| Hide Aside Vault | Off | Only hides the menu row |
| Replace the native UI font | On | Needs [Inter](https://rsms.me/inter/) or another installed font |

**Limits:** the floating tab bar is drawn inside Aside's window, so its position, height and corners can't be changed, and Aside's own hover delay stays.

## Scripts

Quit Aside with `chrome://quit` first, then run these in an **administrator** PowerShell from the extracted folder. They edit files under `C:\Program Files\Aside`, so run them again after an Aside update.

~~~powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\Aside-Inter-Chat.ps1
~~~

| Script | Changes | Undo |
| --- | --- | --- |
| `Aside-Inter-Chat.ps1` | Inter in the AI chat, Settings window, new tab and mini popup | `-Undo` |
| `Aside-Inter.ps1` | Inter in `chrome://settings`. Only for 2.0.2653.51, English (US) | `-Undo` |
| `Aside-TextSize.ps1` | Native text size, for example `-Percent 90` | `-Percent 100` |

`Aside-Inter.ps1` and `Aside-TextSize.ps1` edit the same file. Run `Aside-Inter.ps1` first. To undo both, run `Aside-TextSize.ps1 -Percent 100`, then `Aside-Inter.ps1 -Undo`; if it reports an unexpected file, restore `Locales\en-US.pak` from the `.before-inter` copy.

## Privacy and removal

Settings stay on your computer. **Google suggestions are on by default** and send what you type to `suggestqueries.google.com`. Turn them off in the settings.

To remove everything, undo the scripts, disable the Windhawk mod, and remove the extension at `chrome://extensions`.
