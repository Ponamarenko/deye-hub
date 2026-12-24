/* SG06 turntable. 240 Cycles views with alpha. Display only, independent of discovery.
   Keep at most four strips in the viewer. Never depend on a hardware hint alone. */
window.SG06Viewer = function (canvas, source) {
    'use strict';
    source = source || (strip => 'sg06/' + strip + '.webp');
    const ctx = canvas.getContext('2d', { alpha: true });
    if (!ctx) {
        canvas.dataset.fallback = 'true';
        return null;
    }
    const frames = 240, per = 4, sheets = frames / per, W = 288, H = 360, tempo = frames / 19, front = 18;
    const reduced = window.matchMedia('(prefers-reduced-motion: reduce)'), cache = new Map();
    const wrap = (n, m) => ((n % m) + m) % m;
    // Hints can be absent or rounded. Measure actual progress as well. No persistence or reporting.
    const low = (navigator.deviceMemory > 0 && navigator.deviceMemory <= 2) ||
        (navigator.hardwareConcurrency > 0 && navigator.hardwareConcurrency <= 4);
    let fps = low ? 30 : 60, slowWindows = 0, start = 0, progress = 0, changes = 0, stalls = 0;
    let age = 0, tick = 0, last = 0, due = 0, angle = front, velocity = 0, visible = false, inView = true, active = false, dead = false;
    let pointer = null, lastX = 0, lastMove = 0, stillUntil = 0, paused = false, painted = -1, dragTick = 0, dragDue = 0;
    canvas.width = W;
    canvas.height = H;
    function mode() {
        canvas.dataset.motion = reduced.matches ? 'reduced' : fps === 0 ? 'manual' : fps === 30 ? 'limited' : 'full';
    }
    function resetWindow() { start = progress = changes = stalls = 0; }
    function sample(time, changed) {
        if (!start) {
            start = progress = time;
            return;
        }
        if (changed) {
            if (time - progress > 100)
                stalls++;
            changes++;
            progress = time;
        }
        const elapsed = time - start;
        if (elapsed < 1800)
            return;
        const rate = changes * 1000 / elapsed;
        // A single interruption cannot put the viewer into manual-only mode.
        if (fps === 60 && (rate < 26 || stalls >= 3)) {
            fps = 30;
            due = time + 1000 / fps;
            mode();
        }
        else if (fps === 30) {
            slowWindows = rate < 16 || stalls >= 4 ? slowWindows + 1 : 0;
            if (slowWindows >= 2) {
                fps = 0;
                velocity = 0;
                angle = front;
                mode();
                stop();
                draw();
            }
        }
        resetWindow();
    }
    function load(index) {
        const i = wrap(index, sheets);
        if (cache.has(i))
            return cache.get(i);
        const a = new Image();
        a.decoding = 'async';
        a.onload = () => {
            if (dead || !active || cache.get(i) !== a)
                return;
            // Loading a prefetched neighbour should not repaint a complete frame.
            const k = Math.floor(wrap(angle, frames));
            if (i === Math.floor(k / per) || (k % per === per - 1 && i === wrap(Math.floor(k / per) + 1, sheets)))
                draw();
        };
        a.onerror = () => { a.onerror = null; canvas.dataset.fallback = 'true'; };
        cache.set(i, a);
        a.src = source(i);
        return a;
    }
    function discard(a) {
        a.onload = a.onerror = null;
        if (!a.complete)
            a.removeAttribute('src');
    }
    function draw() {
        if (!active || dead)
            return;
        const manual = !fps || reduced.matches || paused;
        const f = wrap(manual ? Math.round(angle) : angle, frames), k = Math.floor(f), n = Math.floor(k / per), dir = velocity < 0 ? -1 : 1;
        const fast = !manual && Math.abs(velocity) > tempo * 2;
        for (const [i, a] of cache) {
            if (i === n || (!manual && (i === wrap(n - 1, sheets) || i === wrap(n + 1, sheets))) ||
                (fast && i === wrap(n + 2 * dir, sheets)))
                continue;
            discard(a);
            cache.delete(i);
        }
        const main = load(n);
        if (!manual) {
            load(n + dir);
            load(n - dir);
            if (fast)
                load(n + dir * 2);
        }
        if (!main.naturalWidth)
            return;
        const other = f !== k && k % per === per - 1 ? load(n + 1) : main;
        const ratio = other.naturalWidth ? f - k : 0;
        if (painted === k + ratio)
            return;
        ctx.clearRect(0, 0, W, H);
        ctx.globalAlpha = 1 - ratio;
        ctx.drawImage(main, (k % per) * W, 0, W, H, 0, 0, W, H);
        if (ratio > .001) {
            ctx.globalCompositeOperation = 'lighter';
            ctx.globalAlpha = ratio;
            ctx.drawImage(other, ((k + 1) % per) * W, 0, W, H, 0, 0, W, H);
            ctx.globalCompositeOperation = 'source-over';
        }
        ctx.globalAlpha = 1;
        painted = k + ratio;
        canvas.dataset.frame = painted.toFixed(3);
        canvas.dataset.ready = '1';
    }
    function run() {
        if (active && fps && !tick && !dead && pointer === null && !paused && !reduced.matches)
            tick = requestAnimationFrame(step);
    }
    function step(time) {
        tick = 0;
        if (!active || !fps || dead || pointer !== null || paused || reduced.matches)
            return;
        // Anchor to the next deadline, including on 90/120 Hz panels, without catch-up bursts.
        if (time + .5 < due) {
            run();
            return;
        }
        const period = 1000 / fps;
        due = (due && time - due < period ? due : time) + period;
        const dt = last ? Math.min(.075, Math.max(0, (time - last) * .001)) : 0;
        last = time;
        age += dt;
        if (time > stillUntil && age > .75) {
            velocity += (tempo - velocity) * (1 - Math.exp(-3.4 * dt));
            const before = painted;
            angle = wrap(angle + velocity * dt, frames);
            draw();
            sample(time, before !== painted);
        }
        run();
    }
    function cancelDrag() { if (dragTick)
        cancelAnimationFrame(dragTick); dragTick = dragDue = 0; }
    function stop() {
        if (tick)
            cancelAnimationFrame(tick);
        tick = last = due = 0;
        slowWindows = 0;
        resetWindow();
        cancelDrag();
    }
    function refresh() {
        mode();
        const show = visible && inView && !document.hidden && !dead;
        if (!show) {
            active = false;
            stop();
            pointer = null;
            velocity = 0;
            for (const a of cache.values())
                discard(a);
            cache.clear();
            painted = -1;
            return;
        }
        active = true;
        if (reduced.matches) {
            stop();
            velocity = 0;
        }
        draw();
        run();
    }
    function down(e) {
        if (!active || pointer !== null || e.isPrimary === false || e.button > 0)
            return;
        stop();
        pointer = e.pointerId;
        lastX = e.clientX;
        lastMove = e.timeStamp;
        velocity = 0;
        stillUntil = 0;
        try {
            canvas.setPointerCapture(pointer);
        }
        catch (_) { }
    }
    function paintDrag(time) {
        dragTick = 0;
        if (!active || dead || pointer === null)
            return;
        if (time + .5 < dragDue) {
            dragTick = requestAnimationFrame(paintDrag);
            return;
        }
        dragDue = time + 1000 / (fps || 30);
        draw();
    }
    function move(e) {
        if (pointer === null || e.pointerId !== pointer)
            return;
        const delta = (e.clientX - lastX) * frames / Math.max(240, canvas.clientWidth * 1.8);
        const elapsed = Math.max(8, e.timeStamp - lastMove);
        lastX = e.clientX;
        lastMove = e.timeStamp;
        velocity = Math.max(-168, Math.min(168, .28 * velocity + .72 * delta * 1000 / elapsed));
        angle = wrap(angle + delta, frames);
        if (!dragTick)
            dragTick = requestAnimationFrame(paintDrag);
    }
    function release(e) {
        if (pointer === null || e.pointerId !== pointer)
            return;
        if (e.type !== 'pointerup' || e.timeStamp - lastMove > 85 || !fps || reduced.matches || paused)
            velocity = 0;
        cancelDrag();
        pointer = null;
        age = 1;
        draw();
        run();
    }
    function key(e) {
        if (!active)
            return;
        if (e.key === 'ArrowLeft' || e.key === 'ArrowRight') {
            velocity = 0;
            angle = wrap(angle + (e.key === 'ArrowLeft' ? -10 : 10), frames);
            draw();
            stillUntil = performance.now() + 800;
            resetWindow();
            slowWindows = 0;
        }
        else if (e.key === ' ' || e.key === 'Enter') {
            if (fps && !reduced.matches) {
                paused = !paused;
                if (paused)
                    stop();
                else
                    run();
            }
        }
        else
            return;
        e.preventDefault();
        e.stopPropagation();
    }
    const events = { pointerdown: down, pointermove: move, pointerup: release, pointercancel: release, lostpointercapture: release, keydown: key };
    for (const k in events)
        canvas.addEventListener(k, events[k]);
    const obs = window.IntersectionObserver ? new IntersectionObserver(v => { inView = v[v.length - 1].isIntersecting; refresh(); }) : null;
    if (obs)
        obs.observe(canvas);
    document.addEventListener('visibilitychange', refresh);
    reduced.addListener(refresh);
    return { show(value) { if (visible !== value) {
            visible = value;
            refresh();
        } },
        destroy() {
            dead = true;
            refresh();
            if (obs)
                obs.disconnect();
            document.removeEventListener('visibilitychange', refresh);
            reduced.removeListener(refresh);
            for (const k in events)
                canvas.removeEventListener(k, events[k]);
        } };
};
