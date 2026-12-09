/* Clearly labelled local sample. It never uses a socket or requests network permission. */
(() => {
    'use strict';
    let timer = 0, step = 0;
    function sample() {
        const curve = [0, .08, .13, .06, -.04, -.1, -.03, .04], n = curve[step++ % curve.length], pv = Math.round(2250 * (1 + n)), load = Math.round(1480 * (1 - n / 2)), battery = -600, grid = load - pv - battery;
        window.onDemoTelemetry({ pv, grid, load, battery, soc: 76, stateCode: 2, gridConnected: 1, gridVoltage: 230 });
    }
    function changed() { clearInterval(timer); timer = 0; if (window.isDemoMode()) {
        step = 0;
        sample();
        timer = setInterval(sample, 10000);
    } }
    window.addEventListener('demochange', changed);
    for (const id of ['demoStart', 'demoTools']) {
        const b = document.getElementById(id);
        if (b)
            b.onclick = () => window.enterDemoMode();
    }
    const exit = document.getElementById('demoExit');
    if (exit)
        exit.onclick = () => window.leaveDemoMode();
})();
