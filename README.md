# <img src="icon48.png" width="30" alt=""> Tweaks for Aside

Unofficial Chromium extension for Aside. Inter typography, a searchable command bar, and a floating tab rail. No build step. No changes to the Aside installation.

![Tab behavior settings](settings.jpg)

## Install or update

- **Existing Aside Deck users:** keep your old unpacked folder. Copy the new extension files directly into it, replacing the matching files. In chrome://extensions click **Reload**, then refresh open pages. Keeping the folder preserves the extension ID and saved settings. In Options, choose **Aside** from Presets and save to apply the new look to an older setup. Keep any existing Windhawk keyboard mapping.
- **Fresh install:** choose Code > Download ZIP, extract it, then open chrome://extensions, enable Developer mode, choose Load unpacked and select the folder containing manifest.json. Do not install two copies.
- **Easy updates:** clone this repository once using GitHub Desktop or the command below and load that checkout directly. To update, review the changes, pull and click Reload. Unpacked extensions do not auto-update from GitHub. Moving an existing installation to a different folder may change its ID. Export settings under Data & access first.

~~~sh
git clone https://github.com/cloudkreme/tweaks-for-aside.git
cd tweaks-for-aside
# Later, to update:
git pull --ff-only
~~~

## Controls

| Action | Default |
| --- | --- |
| Command bar on ordinary websites | Ctrl+Shift+Y |
| Floating rail | Alt+Shift+S |
| Previous tab or copy URL | Assign in chrome://extensions/shortcuts |
| Toolbar button | Compact popup |
| Options | Right-click extension > Options |

On protected pages the shortcut attempts the toolbar popup instead. If it does not appear, click the icon. Browser-reserved shortcuts such as Ctrl+T may need a separate OS mapping. Bind to **Open command bar**, not Aside's Search tabs.

- Enter opens a new search or URL. Shift+Enter uses the current tab. Arrow keys select results; Tab completes a Google suggestion. Esc dismisses. Aliases include gh, yt and r.
- Choose where tabs created by Tweaks appear, reuse matching URLs, or sort the displayed list by recency or title. In browser order the move buttons move actual unpinned tabs. The rail is an overlay, not a modification of Aside's native tab strip or AI chat.
- Use the visual controls or Advanced JSON. Changes apply on Save when you reopen Tweaks. Import/export under Data & access. Only import trusted search templates. The system style follows your OS; install Inter locally or use the system fallback.

## Privacy and permissions

Local extension storage holds preferences. Tabs, history and favicon permissions support tab controls, local suggestions and icons. History is searched locally, not uploaded to Google. Google autocomplete is **on by default** and sends partial queries to suggestqueries.google.com without cookies. Turn it off under Search sources. Search providers receive queries you submit. Private windows skip remote suggestions, history results and favicon lookup. ActiveTab and scripting display the interface on the current page. Optional edge hover requires ongoing site access; reload pages after permission changes. Web overlays are not trusted browser chrome: avoid sensitive input. No analytics or remote executable code.

## Development

Edit config.js for defaults, options.html and options.js for preferences, deck.js for the overlays and worker.js for browser actions. Bump the manifest and displayed version, test in an unpacked profile, commit and tag a release. The repository root is the installable extension. GitHub source ZIPs require no compilation.

### 0.6.0
Renamed from Aside Deck. Four icon sizes, Aside-inspired theme, searchable settings, 61 preferences, presets, import/export, placement and duplicate controls, tab actions and two assignable commands. Experimental: not affiliated with Aside.
