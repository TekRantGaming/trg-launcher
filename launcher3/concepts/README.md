# TRG Launcher 3: design concepts

Three single-game layouts built on 2.0, to choose one before building. Each design is one HTML page with a screen per
`#hash` (`#home`, `#settings`, `#install`, `#shaders`, and `#projects` in C), drawn at 1920 x 1080.

| Board | Idea |
| --- | --- |
| `board-a-spotlight.png` | v2's game page becomes Home: Play, Settings, Saves, Add to Steam; cards; a strip of other TRG projects |
| `board-b-rail.png` | a left rail with every section (and Discord, Add to Steam, Other TRG Projects) one press away; setup steps live in the rail |
| `board-c-cinema.png` | logo, one big Play and a dock; settings and Other TRG Projects slide over the art |

The game art is painted in `common.js` as a stand-in for a project's SteamGridDB images; Outpost Kaloki X is only the
sample project. Rules from the xbox360-recomp-playbook shown in all three: nothing from the game before it is installed,
the shader page comes first and alone with a counted job that carries on at the next start, NEXT START tags, a
Rebuild shaders row, and the Back + Start way back to the launcher.

Render: `powershell -File render.ps1` (headless Edge, into `images/`), then `python make_boards.py`.
