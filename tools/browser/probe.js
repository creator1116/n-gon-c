const P = Object.fromEntries(location.hash.slice(1).split('&').filter(Boolean).map(s => s.split('=')));
setTimeout(() => {
  simulation.startGame();
  setTimeout(() => {
    simulation.isHorizontalFlipped = P.flip === '1';
    level.levelsCleared = 1; level.levels = Array(20).fill(P.level); level.onLevel = 0; simulation.clearNow = true;
    setTimeout(() => {
      if (P.nomobs) { for (const x of mob) Matter.Composite.remove(engine.world, x); mob.length = 0; }
      const at = P.at ? P.at.split(',').map(Number) : null;
      setInterval(() => { m.immuneCycle = m.cycle + 60; m.health = m.maxHealth; if (at) { Matter.Body.setPosition(player, { x: at[0], y: at[1] }); Matter.Body.setVelocity(player, { x: 0, y: 0 }); } }, 16);
      setTimeout(() => { document.title = 'ready ' + simulation.cycle; }, +(P.wait || 3000));
    }, 500);
  }, 800);
}, 500);
