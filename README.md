# <img src="icon48.png" width="30" height="30" alt=""> Tweaks for Aside

A command bar, floating tab rail, and 61 settings for the Aside browser. Search your tabs, history, or the web without opening a blank tab first.

> [!WARNING]
> I made this for myself. It's entirely vibecoded, and **I won't be maintaining it**. Don't expect updates, support, security patches, or fixes when Aside changes. It's unofficial, comes with no warranty, and has access to your tabs and browsing history. Review the code and permissions before installing. **Use at your own risk.**

## Install

**[Download Tweaks for Aside (.zip)](https://github.com/cloudkreme/tweaks-for-aside/archive/refs/heads/main.zip)** · No Git, terminal, or build tools required.

1. Extract the ZIP somewhere permanent. Keep the extracted folder there while the extension is installed.
2. Open `chrome://extensions` in Aside and turn on **Developer mode**.
3. Click **Load unpacked** and choose the extracted `tweaks-for-aside-main` folder containing `manifest.json`. Don't select the ZIP itself.

On a regular website, press **Ctrl+Shift+Y** to try it. To uninstall, open `chrome://extensions`, click **Remove**, then refresh open tabs.

![Tweaks for Aside settings showing tab placement, sorting, and tab controls](settings.jpg)

## Using Tweaks

| Action | Shortcut |
| --- | --- |
| Open the command bar | Ctrl+Shift+Y |
| Toggle floating tabs | Alt+Shift+S |
| Open a search or URL in a new tab | Enter |
| Open in the current tab | Shift+Enter |
| Select a result or complete a Google suggestion | Arrow keys or Tab |
| Dismiss | Esc |

Right-click the extension icon and choose **Options** to adjust the layout, colors, tab order, and search sources. Use **Advanced JSON** for text settings or **Data & access** to back up your preferences. Only import settings you trust.

Change shortcuts or assign **Previous tab** and **Copy URL** at `chrome://extensions/shortcuts`. Some shortcuts, including Ctrl+T, may be reserved. On protected pages, click the toolbar icon for the compact popup. The floating rail overlays websites; it doesn't replace Aside's native sidebar or AI chat.

## Privacy

- **Local:** Preferences are stored in the browser. Tab, history, and favicon access powers local results and site icons. The extension doesn't send your history list to Google.
- **Google autocomplete is on by default.** Partial searches go to `suggestqueries.google.com` without cookies. Disable it in **Options > Search sources**. Your chosen search provider receives submitted queries.
- **Page access:** Active tab and scripting permissions display the overlay. Optional edge hover needs ongoing website access. Avoid typing sensitive information into page overlays.

## Contributors

- [cloudkreme](https://github.com/cloudkreme) · Project direction, design decisions, and testing.
- ChatGPT via Aside · AI contributor to implementation, testing, and documentation.

Independent project. Not affiliated with or endorsed by Aside.
