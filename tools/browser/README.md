# n-gon in headless Chrome (turn 401)

These tools take screenshots of the reference game, to set beside the port's autoplay shots.

Setup (once): copy reference/ngon-baseline to a scratch folder. Move the .js files into js/ and matter.min.js into lib/, as index.html expects. Copy probe.js there, then add `<script src="probe.js"></script>` before `</body>` in index.html.

Shot: `node shot.mjs "file:///<scratch>/index.html#level=furnace&at=-3000,300&nomobs=1&wait=3000" out.png 7500`

The probe starts a game, loads the level (unflipped; `flip=1` flips it), removes the mobs (`nomobs`), holds the player at `at` with immunity, and marks the page title when it is ready. n-gon's camera leans toward the mouse, which stays at (0, 0), so the framing differs from the port's.
