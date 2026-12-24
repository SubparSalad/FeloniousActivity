A new screen or feature in the browser game is now a file of its own in `Tools/prototype/web/parts/`, with no line in
`main.js`, so jobs that each add a screen no longer wait for each other. `web/registry.js` says what such a file can
hook into. Nothing changes in how the game plays.
