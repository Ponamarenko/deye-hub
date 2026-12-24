/* Adapted LCD geometry/art. Attribution: NOTICE.txt. */
(() => {
    'use strict';
    const screenWhite = '#ffffff', gaugeRadius = 41, gaugeStart = 142, gaugeSweep = 256, defaultModel = 0;
    const pair = (en, uk) => ({ en, uk }), textAttributes = (text, kind = 'text') => 'data-lcd-en="' + text.en + '" data-lcd-uk="' + text.uk + '" data-lcd-kind="' + kind + '"';
    const gaugeLayout = [
        { key: "pv_power", source: "pv", label: "Сонячна генерація", english: "Solar", icon: "solar", x: 70, y: 87 },
        { key: "grid_power", source: "grid", label: "Мережа", english: "Grid", icon: "grid", x: 333, y: 87, invert: "invert_grid" },
        { key: "battery_power", source: "battery", label: "Батарея", english: "Battery", icon: "battery", x: 70, y: 204, invert: "invert_battery" },
        { key: "load_power", source: "load", label: "Навантаження", english: "Load", icon: "house", x: 333, y: 204 },
    ];
    const gaugeByKey = Object.fromEntries(gaugeLayout.map(gauge => [gauge.key, gauge]));
    const wireLayout = [
        { name: "solar", from: [118, 83], bendX: 143, to: [168, 133] },
        { name: "grid", from: [285, 83], bendX: 259, to: [235, 133] },
        { name: "battery", from: [168, 150], bendX: 143, to: [118, 200] },
        { name: "load", from: [235, 150], bendX: 259, to: [285, 200] },
    ];
    function gaugePoint(radius, angle) {
        const radians = angle * Math.PI / 180;
        return [radius * Math.cos(radians), radius * Math.sin(radians)].map(n => n.toFixed(3)).join(" ");
    }
    function arc(from, to) {
        const start = gaugeStart + from * gaugeSweep;
        const end = gaugeStart + to * gaugeSweep;
        const large = (to - from) * gaugeSweep > 180 ? 1 : 0;
        return `M${gaugePoint(gaugeRadius, start)} A${gaugeRadius} ${gaugeRadius} 0 ${large} 1 ${gaugePoint(gaugeRadius, end)}`;
    }
    const sunRays = Array.from({ length: 16 }, (_, index) => `<path d="M-2.1 -10.1L-.3 -13.3Q0 -13.7 .3 -13.3L2.1 -10.1Z" transform="rotate(${index * 22.5})"/>`).join("");
    const towerArms = [-1, 1].map(direction => `<g transform="scale(${direction} 1)" fill="none" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round">
    <path d="M4.5-16 11.5-9v3.8m-7-3.8h7M4.5-5.1l7 7v3.8m-7-3.8h7" stroke-width="1.65"/>
    <path d="M12.2-9.5Q17.9-5.1 24 .2M12.2-4.2Q18.6-.8 24 1.7M12.2 2.4Q18.3 3.2 24 3.3" stroke-width=".8"/>
  </g>`).join("");
    const gearIcon = `
    <path fill-rule="evenodd" d="M13.35 0a13.35 13.35 0 1 0-26.7 0 13.35 13.35 0 1 0 26.7 0ZM8.3 0a8.3 8.3 0 1 0-16.6 0 8.3 8.3 0 1 0 16.6 0Z"/>
    ${Array.from({ length: 12 }, (_, index) => `<path d="M-2.9-12.6-2.65-16.1Q-2.6-16.7-2-16.7h4q.6 0 .65.6l.25 3.5Z" transform="rotate(${index * 30})"/>`).join("")}
    <circle r="3.45"/>`;
    const icons = {
        solar: `<g transform="translate(-10.6 -8.2)" fill="currentColor">
      <circle r="11.15"/>${sunRays}
      <circle r="8.85" fill="none" stroke="${screenWhite}" stroke-width="1.2"/>
      <path d="M-6.65 3.45C-9.25-2.35-4.87-8.22 1.42-7.48C-3.9-6.54-6.96-2.18-6.65 3.45Z" fill="${screenWhite}"/>
    </g>
    <path d="M-10.3-6H16.4L22 12.8H-15.2Z" fill="currentColor" stroke="${screenWhite}" stroke-width="1.25" stroke-linejoin="round"/>
    <path d="M-3.6-6-5.9 12.8M3.1-6l.3 18.8M9.8-6l2.9 18.8M-12 .2h30.3m-32 6.2h33.8" fill="none" stroke="${screenWhite}" stroke-width="1.1"/>
    <path d="M-15.2 13.4H22v2.4H5.8v3l2.5 1.4h4.4v1.7h-18v-1.7h4.7l2.3-1.4v-3h-16.9Z" fill="currentColor"/>`,
        grid: `${towerArms}
    <path d="M-9.9 21.7-4.55 1.6V-16.9Q-4.55-18.65-2.8-18.65h5.6q1.75 0 1.75 1.75V1.6L9.9 21.7" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linejoin="round"/>
    <path d="M-4.15-17.5 4.15-8.95M4.15-17.5-4.15-8.95M-4.15-8.95 4.15 1.6M4.15-8.95-4.15 1.6
      M-4.15 1.6 7.05 11.7M4.15 1.6-7.05 11.7M-7.05 11.7 9.9 21.7M7.05 11.7-9.9 21.7
      M-4.35-8.95h8.7M-4.35 1.6h8.7M-7.05 11.7h14.1" fill="none" stroke="currentColor" stroke-width="1.18" stroke-linejoin="round"/>
    <rect x="-13.7" y="21" width="27.4" height="3.2" rx=".25" fill="currentColor"/>`,
        battery: `<rect x="-23" y="-9" width="44" height="21" rx="3" fill="none" stroke="currentColor" stroke-width="2.3"/>
    <path d="M22-3h3v9h-3M-17-6 4 8l-2-7 13 4L-6-6l2 5z" fill="currentColor"/>`,
        dual: [-7, 7].map(x => `<g transform="translate(${x} 0)"><rect x="-5.8" y="-9" width="11.6" height="24" rx="1.7" fill="none" stroke="currentColor" stroke-width="1.4"/><path d="M-2-11h4v2h-4m4 3-6 10h4l-2 7 6-10H0Z" fill="currentColor"/></g>`).join(""),
        house: `<path d="M-24-5 0-18l10 5v-5h5v8l9 5-2 3L0-14-22-2Z" fill="currentColor"/>
    <path d="M-18-1 0-11l18 10v21h-36zm10 5v12h6V4zm10 0v12h6V4zM-19 23h38l3 3h-44z" fill="currentColor" fill-rule="evenodd"/>`,
    };
    function technikaGlow(id, deviation, opacity) {
        return `<filter id="tehnika-technika-${id}" x="-55%" y="-55%" width="210%" height="210%" color-interpolation-filters="sRGB">
      <feGaussianBlur in="SourceGraphic" stdDeviation="${deviation}" result="halo"/>
      <feComponentTransfer in="halo" result="softHalo"><feFuncA type="linear" slope="${opacity}"/></feComponentTransfer>
      <feMerge><feMergeNode in="softHalo"/><feMergeNode in="SourceGraphic"/></feMerge>
    </filter>`;
    }
    const technikaDefinitions = `
    <radialGradient id="tehnika-technika-status" cx=".43" cy=".34" r=".75">
      <stop stop-color="#667847"/>
      <stop offset=".55" stop-color="#4f6333"/>
      <stop offset="1" stop-color="#374728"/>
    </radialGradient>
    <radialGradient id="tehnika-technika-face" cx=".4" cy=".31" r=".76">
      <stop offset="0" stop-color="#fbfbe8"/>
      <stop offset="0.55" stop-color="#e5ebc7"/>
      <stop offset="1" stop-color="#b7c48f"/>
    </radialGradient>
    <linearGradient id="tehnika-technika-power" gradientUnits="userSpaceOnUse" x1="-33" y1="0" x2="34" y2="0">
      <stop offset="0" stop-color="#64832d"/>
      <stop offset=".37" stop-color="#8ca935"/>
      <stop offset=".64" stop-color="#b99239"/>
      <stop offset="1" stop-color="#ca6e3c"/>
    </linearGradient>
    <linearGradient id="tehnika-technika-icon-dark" x1="0" y1="0" x2=".18" y2="1">
      <stop offset="0" stop-color="#73814c"/>
      <stop offset="0.48" stop-color="#535f38"/>
      <stop offset="1" stop-color="#313b21"/>
    </linearGradient>
    <linearGradient id="tehnika-technika-icon-light" x1="0" y1="0" x2=".18" y2="1">
      <stop offset="0" stop-color="#fbfbe4"/>
      <stop offset="0.53" stop-color="#d8dfac"/>
      <stop offset="1" stop-color="#a5b37a"/>
    </linearGradient>
    <clipPath id="tehnika-technika-face-cut" clipPathUnits="userSpaceOnUse">
      <path d="M-48-48H48V19.5H32Q25 28.5 19.2 28.5H-19.2Q-25 28.5-32 19.5H-48Z"/>
    </clipPath>
    <radialGradient id="tehnika-technika-sun" cx=".34" cy=".27" r=".78">
      <stop offset="0" stop-color="#FFE09A"/>
      <stop offset=".59" stop-color="#EAC16B"/>
      <stop offset="1" stop-color="#C49346"/>
    </radialGradient>
    <linearGradient id="tehnika-technika-gear" x1=".20" y1="0" x2=".67" y2="1">
      <stop offset="0" stop-color="#8a9961"/>
      <stop offset=".38" stop-color="#6b794a"/>
      <stop offset=".62" stop-color="#4e5c33"/>
      <stop offset="1" stop-color="#3a4827"/>
    </linearGradient>
    <mask id="tehnika-technika-gear-hole" maskUnits="userSpaceOnUse" maskContentUnits="userSpaceOnUse" x="-22" y="-22" width="44" height="44">
      <rect x="-22" y="-22" width="44" height="44" fill="#fff"/>
      <circle r="5.36" fill="#000"/>
    </mask>
    <linearGradient id="tehnika-technika-gear-bevel" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#3b4632"/>
      <stop offset="1" stop-color="#b6c398"/>
    </linearGradient>
    ${technikaGlow("ring-light", 1.1, .75)}
    ${technikaGlow("ring-dark", 2.25, 1.65)}
    ${technikaGlow("dot-light", 1.2, .75)}
    ${technikaGlow("dot-dark", 2.2, 1.65)}
  `;
    const technikaIcons = {
        solar: `
      <g stroke-width="1.08" stroke-linecap="round" stroke-linejoin="round">
        <circle cx="-12.7" cy="-9.9" r="6.2" fill="url(#tehnika-technika-sun)" stroke="#A07035" stroke-width=".85"/>
        <path d="M-12.7-19.5v2.05m-6.8-.2 1.4 1.45m-4.45 6.3h2.1m.5 6.55 1.5-1.45m12.4-12.85-1.4 1.45m4.1 6.3h-2.05" fill="none" stroke="#A07035" stroke-width="1.1"/>
        <path d="M-12-3h27l6 16h-39z" fill="url(#tehnika-technika-icon-dark)" stroke="#3e4929"/>
        <path d="M-12.1-2.6h27.7" fill="none" stroke="#f5f8df"/>
        <path d="M-14.6 5h32.7M-3.1-2l-2.3 14M6.5-2l2.2 14" fill="none" stroke="#C3D9CC"/>
        <path d="M1.5 13v6m-8 0h16" fill="none" stroke="#3e4929" stroke-width="2"/>
      </g>`,
        grid: `
      <g fill="none" stroke="#3e4929" stroke-width="1.12" stroke-linecap="round" stroke-linejoin="round">
        <path d="M-22-9q4 3 9 .5q13 11 26 4q4 2.5 8.4 1.0                M-21-3.8q3 2.4 8 1.1q13 9.4 26 3.1q4 2.2 8 1.3" stroke="#3e4929" stroke-width="1.16"/>
        <path d="M-13.7-19h2.9l.35 39h-3.7zM12.0-14h2.2l.3 31.5h-2.8z" fill="url(#tehnika-technika-icon-dark)" stroke-width=".8"/>
        <path d="M-13.05-16.7l-.25 33.4m25.8-28.6-.18 27.4" stroke="#e6ebc9" stroke-width=".85"/>
        <path d="M-19.8-12.8h15.4m-.8 0v2.8m-13.8-2.8v2.8m-1 2.7h14.1                M8.1-8.4h10.4m-.7 0v2.1m-8.9-2.1v2.1m.6 2.3h7.5" stroke-width="1.45"/>
        <path d="M-15.4 20.2h6.4m20-2.5h5.3" stroke-width="1.3"/>
      </g>`,
        battery: `
      <g stroke-width="1.08" stroke-linecap="round" stroke-linejoin="round">
        <rect x="-20" y="-9" width="38" height="19" rx="3.5" fill="url(#tehnika-technika-icon-light)" stroke="#3e4929" stroke-width="1.6"/>
        <rect class="bat-fill" x="-18.4" y="-7.4" width="0" height="15.8" clip-path="url(#tehnika-bat-clip)" stroke="none"/>
        <path class="bat-glass" d="M-17.5-6.8h33.2q1 0 1 1v2.2q-17.6 2.6-35.2 0v-2.2q0-1 1-1z" fill="#fff" opacity=".38" stroke="none"/>
        <path d="M18-3h4v7h-4z" fill="#486F59" stroke="#3e4929"/>
        <path class="battery-bolt" d="M2.3-6-6.6 1.5h6L-2.1 7l8.9-8.6H1z" fill="url(#tehnika-technika-icon-dark)" stroke="#fff" stroke-width=".9" paint-order="stroke"/>
      </g>`,
        house: `
      <g stroke-width="1.08" stroke-linecap="round" stroke-linejoin="round">
        <path d="M-15 1 0-12 15 1v19h-30z" fill="url(#tehnika-technika-icon-light)" stroke="#3e4929"/>
        <path d="m-21 1 21-18 9 7.7v-4.7h3.6v7.6L21 1l-2.4 2.6L0-12-18.6 3.6Z" fill="url(#tehnika-technika-icon-dark)" stroke="#3e4929"/>
        <path d="M-18.3 1.1 0-15l10.1 8.7" fill="none" stroke="#D3E2CD" stroke-opacity=".76"/>
        <path d="M-4 10h8v10h-8z" fill="#394927"/>
        <rect x="-12.7" y="3.2" width="6" height="7.2" rx=".65" fill="#f1f3d4" stroke="#394927" stroke-width="1"/>
        <path d="M-11.95 6.8h4.5" fill="none" stroke="#394927" stroke-width=".75"/>
        <rect x="6.7" y="3.2" width="6" height="7.2" rx=".65" fill="#f1f3d4" stroke="#394927" stroke-width="1"/>
        <path d="M7.45 6.8h4.5" fill="none" stroke="#394927" stroke-width=".75"/>
      </g>`,
    };
    const technikaGearShape = "M-4.28 -11.75L-2.85 -12.17L-2.33 -15.02L-1.87 -15.69L1.87 -15.69L2.33 -15.02L2.85 -12.17L4.28 -11.75L5.64 -11.16L7.87 -13.00L8.65 -13.22L11.52 -10.82L11.44 -10.01L10.01 -7.49L10.83 -6.25L11.49 -4.92L14.39 -4.90L15.13 -4.57L15.78 -0.88L15.20 -0.32L12.48 0.70L12.31 2.17L11.97 3.61L14.17 5.50L14.52 6.22L12.65 9.46L11.85 9.52L9.11 8.56L8.03 9.58L6.84 10.46L7.32 13.32L7.12 14.10L3.61 15.38L2.95 14.91L1.48 12.41L0.00 12.50L-1.48 12.41L-2.95 14.91L-3.61 15.38L-7.12 14.10L-7.32 13.32L-6.84 10.46L-8.03 9.58L-9.11 8.56L-11.85 9.52L-12.65 9.46L-14.52 6.22L-14.17 5.50L-11.97 3.61L-12.31 2.17L-12.48 0.70L-15.20 -0.32L-15.78 -0.88L-15.13 -4.57L-14.39 -4.90L-11.49 -4.92L-10.83 -6.25L-10.01 -7.49L-11.44 -10.01L-11.52 -10.82L-8.65 -13.22L-7.87 -13.00L-5.64 -11.16Z";
    function technikaGear(dark) {
        const outline = dark ? "#748451" : "#3e4929";
        const face = technikaGearShape + (dark ? "" : " M-5.55 0a5.55 5.55 0 1 1 11.1 0a5.55 5.55 0 1 1 -11.1 0Z");
        const center = dark
            ? '<circle r="5.83" fill="none" stroke="url(#tehnika-technika-gear-bevel)" stroke-width=".82" stroke-opacity=".94"/>'
            : `<path d="M-5.9 .7A5.95 5.95 0 0 1 4.65-3.72" fill="none" stroke="#223d33" stroke-width="1.4" stroke-linecap="round"/>
         <path d="M5.59 2.05A5.95 5.95 0 0 1-4.55 3.86" fill="none" stroke="#d5dfb4" stroke-width="1.08" stroke-linecap="round" opacity=".66"/>`;
        return `<g class="technika-gear-${dark ? "dark" : "light"}"${dark ? ' mask="url(#tehnika-technika-gear-hole)"' : ""}>
      <path d="${face}" fill="#1c3a2f" fill-rule="evenodd" opacity=".13" transform="translate(.65 1.75)" stroke="#1c3a2f" stroke-width="1.45" stroke-linejoin="round"/>
      <path d="${face}" fill="${dark ? "#2c4538" : "#394927"}" fill-rule="evenodd" transform="translate(.22 1.1)" stroke="${dark ? "#bdc894" : outline}" stroke-width="1.25" stroke-linejoin="round"/>
      <path d="${face}" fill="url(#tehnika-technika-gear)" fill-rule="evenodd" stroke="${outline}" stroke-width="1" stroke-linejoin="round"/>
      <path d="${technikaGearShape}" transform="scale(.91)" fill="none" stroke="${dark ? "#eaf2d1" : "#d2e6d3"}" stroke-width=".88" stroke-linejoin="round" opacity=".42"/>
      ${center}
    </g>`;
    }
    const technikaBackground = "data:image/png;base64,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";
    const graphiteBackground = "data:image/png;base64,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AAILAEBgAQAgsAAABBYAgMACAEBgAQAILACADjS5k/v0ph+2qAYAamMECwAgWZMjWEatAICaGcECAEj2dAigda+rEqffeRj0BTidESwAgGRGsKB5rwNUhqwABBaQz24mABcyRQid1xUA5zOCBX3WlVErAIEFpJFWAJczRQj9iwiThgBnMoIFfRbV8MUwmmVMC0BgAXspKoBrmSIEABBYAAACCwBAYAG0x8WSQD0scgcqraXHytX6lvYDAgtALQHdMkUIACCwAAAEFgCAwAIAQGABAAgsAACBBQCAwAIAEFgAAAILAACBBQAgsAAABBYAgMACAEBgAQAILAAAgQUAgMACABBYAAACCwAAgQUAILAAAAQWAAACCwBAYAH0IyIiwnGAjj0dAoCTlVIcBOibESwAAIEFACCwAAAEFgBns/IdemKRO0AVrHyHnhjBAgAQWADnMnMHCCyAZCbvAIEFACCwALiOqxfhCK4iBO6eF8MX++cBXzOliblFE6AgsADqzQulAoxMEQK0yuweVMsIFkCrjJmBwAIOMQxgONFW8hexJ33ejkX5mwWBBVzACbihv4i3Nby/zNQ2CCyAO5pWVES8baCfYZR4wSMgsCDhrOaERA22ddVj8dDU8APTmPPMB4EFJ53PoLmn4qpf7mkPNbBNAwCAwAIAqJspQoB89lwAgQVAsu97MQACC4Cc3krc8goQWAB3Z8cQEFgAJNNVcDeuIgQAEFgAAAILAEBgAQAgsAAABBYAgMACAEBgAQAILAAAgQUAgMACABBYAAACCwBAYAEAILAAAAQWAIDAAgBAYAEACCwAAIEFAIDAAgAQWAAAAgsAAIEFACCwAAAEFgCAwAIAQGABAAgsAACBBQCAwAIAEFgAAAILAACBBQAgsAAABBYAAAILAEBgAQAILAAAgQUAgMACABBYAAACCwAAgQUAILAAAAQWAAACCwBAYAEACCwAAAQWAIDAAgAQWAAAAgsAAIEFACCwAAAEFgAAyzwdAg4VEa/fLKU4MgAILEigqwAQWCCtAEBgIa0AoAIWuQMACCwAAIEFACCwAAAQWAAAAgsAQGABACCwoHFvbzQEgMACtrNNK4DAAgBAYAEACCwAAIEFACCwAAAQWAAAAgsAQGABACCwAAAEFgCAwAIAQGABAAgsAACBBQAgsBwCAACBBQBQtb9cC9eSNaxlugAAAABJRU5ErkJggg==";
    const smokedLightBackground = "data:image/webp;base64,UklGRrIFAABXRUJQVlA4IKYFAADwUwCdASpYApIBPikUiUOhoSEQBAAYAoS0t34+RAzork7ZlmpbCzDf//2AubGVIB8/6kfP25W2h90dnflv3AJ7DERcnIwfbJx5vUbzbHKLRudYcIS//lfIu7HBvlfylVQUV3t2nz2jFPXf09YhUHAnnNVsVLBuI8GqRWhPUQpXy3pyKT0uQe1gPI3gd6e/CHvHEtw8ECwr+cRI3raEJez9VwPJ6p3jbsFh3Ov4lKYeCgQrjoZ9BvJIqkESs9cpzhIgB/c5nXGM3aamo7L1GSiIZFJ4oN+9eNyCpTQRzwcURoOQW1zJPZpg8lGYYYyCXcU43I1Hzbv3h3NZI1Cjpc1RWCfiFENVFyZJyF5iRPislJESDWrmDAiXt04H3Qp0ETfyepkrg3+m9dKpEOpWQ5MnWcDAaIVkOeRFpEGUFZQ+bZ7tcm4c7SGcL+hn/8MeI1mzv3nlrdXMn/xqPwTXATQ0HteBEocbk6ITB1gauMnvQtnu1xlnBoek34KlAZacGu2thhVwIQIFhbCQYSntMpqQJRQK2QpLIVkaGsI+NyeMp2pRBd67sylxlwb6T51IJFJKwxLfw0ZMxlStldRDIiIs3NASu/NTK/6N6FC4/XE2tZc14C7IS7z1FEeJ9d0rAUwLrcmrXM9z3w07Tk4LteoqTqfZO+ITaof4qhvRBbHEFiC0JA96VOLIfobvPOkEWgoo5pjTUOxJpC/43GEc6Kzg4upeS8qBZZEZqcYECdTVqmODRKBkOeX2m5qKn7zzKf7eT7p79aHfXd9tU8Ye1ESLP49tDd56aYB3xB9Khuj7GcR3QKA6Rg3TjIRBkufvPUVP2XkUQoU5BFS28ZLgoCub5v/oUcILpECBDRTXe8/4RM3iRQZ3TAn2qJtVhOz2lPki4IF4iJXIoAD+4dV5iCtiM/HkUQQkRdJl/bxCjM7TXE2F5PZbFRTFz7Mxdzepuk42s21BCJ8s2IfUgxrIR1IH0fPsRDWFM5Ih88cdgLbQeAnSU2CZLBt2VhrXRJOanRB2NOK5SMOQPLuN+N1D1dGTAjV3mgAa/iYMnKxo/OHdcdh9mToRu1jGhxAOCf8/DWhSVfI5qpgqGwRQsFCM7bcg7pwq9siQCQeKSwnBvvLlA9LYXg3O7yzueSxHBDv73L2qZJyZs3VWMhPLKeXe/7c5NnLHD0g8fAzWcl5bjvvW23EN5Ni85q8ADDm1mWuoDnoR6cfuvlO8fzjvw2zRsR+JAZxwcFybSO7KxcS81qtiTfSKWntFnAi9BiCYJp6KgNLV9ILiUl7iZRuqPS81e6G3T6yABgdi6MZQ0VPRxUGcY8jZoxxpuG3R/a8D97xEOb6Q/ZZgtkYUhBRCVMYDl7dUVcvK1+3sSMIUTgjVRItf0GKgMHh1a9GYhxB0mO+VGDK2ehp3ZYXXgbyFoJMOLhwQ7la496rYtXqaBufcx02t5axnxb7pY7a19VuR6NbH409qEXJjv7QZ4OPCnbp2MMzLTfe0+As03ZrOqtya04ppvikZxBbSp7Ay50w1iuntSt63SJvhJbJF1rTKsibAm29SOBZjZyYwsDqvSo/7RmGm0Pep6V0pbEc2vIMqzqnRR8TArgATdCa5eBsAzmJDMV+8Xke1QiLzrDY9zxN6hr0dIBWPlAJbryqPBVfiKmACmCK/fdQwlcBysjGnr8AyftRVnYIu6Ubpprjh1aXsg7MXDsat5jUikXEu+Y0dcdq2xWZNA9D3z92fAj4Bq9CiNDefgE+8wPsQYmJwAm3+ml7eKABVIgDkPqRXP9TUKXtVFTRp0coRNhfFgoWFP1KegYFAcfAVLyZ7d1fY8feSFxgl7V/UBWBTw8gC1FX5D5n0E39HXGBZzh9+74AcIFKMCEMoGlR/uDwIxGbs70BsBYAQKgKty9j8AcfIZ4KgDiyy6cEw/QDYAAA=";
    const smokedDarkBackground = "data:image/webp;base64,UklGRpoDAABXRUJQVlA4II4DAADwRwCdASpYApIBPikUiUOhoSEQBAAYAoS0t34+PbxbVyf9X/6C9j7PqOvPgb+b9wCs3a8XJyHvtk5D32ych77ZOQ99snIe+sT1CkBnjoKGdexSzPlECyXa8XJx/KUu2mII1oixcnIe+sQilLtdwo1s2qTaLxlbU2rJ4iImkiJpjEUzdIqzVUEci4/bHvHeEiUKd04FA15Klgkiq7JU7WBF6hUTCiUKIlsiaaU1bVCiuYiqQQosh/P5FAlSEiJ/KlpQsDymUIo7tLnauE3WdnDCITENGl3M8g/TpUaFPEiOyGrMTaErfSfp7u5NmU9dUOS6i4Mf6/Akit/iYDgn6dKImHWUE5S52yYlZNxeyE2DjgJTZe0EIpSltKHsPZ/A+Lp0XqkETgzReeWtBE8R4jyhQGiG61ygEEMp7TpREyr8a45MSggoLmxNqmKQzDztjpAiIhkRR90pZ6IM6ygmVgqclgPwFLtRU/eYhFdYS9KQRKIDnEUxwkDPzMtBWAFFLGanoGMqohT/KVJkoZqCiNv0biY6YQptvQIFFPpS6MZsSnlMXItOIdRGd4hEMvn4/oxmysSuEHGXuZ/g9/cJUiJwXrxlLlIwKkaUPYiC7sxuesp08URFwLRERMsfBN9GCJQonCZ24vXQ9eAhEq62cR4h1cCGAXtTsqTBygicGDnNE9/plECAgWv59h9Xw5giVwgv3NEQilLtyGj8/3tkxIifWGlQLRzMREREOoi5OFRDIppS6NURcnDG6CREREQyIiImmNLAPWp2AAD+8RbdW52HpqyAQ/JIQnB1Yc1wWPt6O/HC2NmgufnVJFIKGs+aTEpLAABUGTxScL2mKdgmMZiduHXx1kgfuwE494tSMRpxRqQbl93UVoADnvNh3HndGcVz2ps5c93ur1p9PBygWSgX3dpqPMxGsISlzvojXvA4jkw6CrKmMj5WtZmi20Ou19uFjDS0CqOrf0gDM0W2h0ZFdM//Q3xriKXroN9Ok+U6+hchE8C1Vxt0fLKGKbcd2FzYlA47g22bFpeSuoox1llvCMaThAj332rLkrpLS9GavOJqKeWHrugQ3aubrGxIseWQehQ5418hXo6t3309naJjwW6Pgdv3RlLv+NslOXosfQBt8R0SzUS5KD4MaxVLtIpVprByYzA9Lvjiypnfyz6h32gPRFwAAc3JWh50ShdJEDsKJh2ACoD5YytMAAAA";
    function dialIcon(icon) {
        const technika = icon === "dual" ? [-7, 7].map(x => `<g transform="translate(${x} 0)">
      <rect x="-5.3" y="-9" width="10.6" height="24" rx="1.8" fill="url(#tehnika-technika-icon-light)" stroke="#3e4929" stroke-width="1.1"/>
      <path class="battery-bolt" d="M-2-11h4v2h-4zM-1 0l-3 5.6h3l-.9 4.5 4.6-6.1H.1L1.1 0z" fill="url(#tehnika-technika-icon-dark)"/>
    </g>`).join("") : technikaIcons[icon];
        return `<g class="classic-only">${icons[icon]}</g><g class="technika-only" aria-hidden="true">${technika}</g>`;
    }
    const asset3d = (name) => new URL(`3d/3d-${name}.webp`, document.baseURI).href;
    const object3d = { solar: "sun", grid: "grid", battery: "battery", house: "house", generator: "generator" };
    const seasonal3d = new Set(["sun", "grid", "house"]);
    const picture3d = (object, night) => asset3d(seasonal3d.has(object) ? `${object}_${night ? "night" : "day"}_summer` : `${object}_${night ? "night" : "day"}`);
    // 0.8.36 · HUD gauge of the 3D theme: a 240° arc open at the bottom, drawn in code (no picture).
    const bezelStart = 150, bezelSweep = 240;
    function arc3d(fraction) {
        const end = bezelStart + fraction * bezelSweep;
        return `M${gaugePoint(gaugeRadius, bezelStart)} A${gaugeRadius} ${gaugeRadius} 0 ${fraction * bezelSweep > 180 ? 1 : 0} 1 ${gaugePoint(gaugeRadius, end)}`;
    }
    const smoke3d = (x, y, dark) => [0, 1, 2].map(k => `<circle class="a3-smoke${dark ? " a3-dark" : ""}" style="animation-delay:${k}s" cx="${x}" cy="${y}" r="2.2" filter="url(#tehnika-3d-soft)"/>`).join("");
    /*
     * 0.8.36 · energy on the power-line wires: the same particles as on the card's lines (style «Потоки»).
     * Each wire is a small «wire» of the flow engine; its path runs from the far pole to the near one, i.e. towards
     * the centre of the card, so importing power runs «forward» exactly like the Grid line.
     * Points are pixels of the picture, measured on it; the group is scaled down so the particles fit thin wires.
     */
    function poleWires(prefix, wires, map, scale) {
        return wires.map((points, k) => {
            const d = points.map(([cmd, ...xy]) => cmd + xy.reduce((out, value, i) => {
                if (i % 2)
                    return out;
                const [x, y] = map(value, xy[i + 1]);
                return `${out}${out ? " " : ""}${(x / scale).toFixed(2)} ${(y / scale).toFixed(2)}`;
            }, "")).join(" ");
            return `<g class="pole-wire" data-wire="${prefix}${k}" data-flow="off" transform="scale(${scale})" aria-hidden="true"><path class="wire-track" d="${d}"/><g class="flow-layer"></g></g>`;
        }).join("");
    }
    // The separate grid picture (1254 px) inside the gauge: 74 units at (-37,-42).
    const tileGridWires = [
        [["M", 830, 180], ["Q", 630, 341, 430, 350]],
        [["M", 840, 220], ["Q", 640, 387, 440, 385]],
        [["M", 860, 250], ["Q", 655, 435, 450, 420]],
    ];
    // The scene (1536 × 1024 px) covers the card: 0.2617 units per pixel, 1 unit cut on each side.
    const sceneScale = 268 / 1024;
    const scenePoint = (x, y) => [-1 + x * sceneScale, y * sceneScale];
    // 0.8.37 · Orange beacon on the repair truck cab (pictures with no grid).
    const beacon3d = ([x, y], r) => `<g class="beacon3d" transform="translate(${x.toFixed(2)} ${y.toFixed(2)})"><circle class="bc-halo" r="${(r * 2.6).toFixed(2)}"/><circle class="bc-core" r="${r}"/></g>`;
    const sceneGridWires = [
        [["M", 1340, 280], ["Q", 1262, 340, 1186, 305], ["Q", 1095, 330, 1010, 354]],
        [["M", 1357, 284], ["Q", 1282, 348, 1204, 306], ["Q", 1105, 350, 1010, 376]],
        [["M", 1375, 288], ["Q", 1300, 356, 1224, 304], ["Q", 1115, 365, 1010, 394]],
    ];
    const poleWireNames = [0, 1, 2].flatMap(k => [`pole_tile_${k}`, `pole_scene_${k}`]);
    function anim3d(icon, box = [-37, -42, 74]) {
        const [bx, by, size] = box;
        const P = (u, v) => [(bx + size * u).toFixed(1), (by + size * v).toFixed(1)];
        const pt = (u, v) => P(u, v).join(" ");
        const smoke = (u, v, dark) => smoke3d(...P(u, v), dark);
        if (icon === "solar") {
            const quad = [P(.12, .48), P(.33, .18), P(.84, .31), P(.63, .64)].map(p => p.join(",")).join(" ");
            return `<clipPath id="tehnika-3d-pv-clip"><polygon points="${quad}"/></clipPath>
        <circle class="a3-sun a3-day" cx="${P(.16, .16)[0]}" cy="${P(.16, .16)[1]}" r="6" filter="url(#tehnika-3d-soft)"/>
        <g clip-path="url(#tehnika-3d-pv-clip)"><g transform="skewX(-28)"><rect class="a3-glint" x="${bx - 30}" y="${by}" width="7" height="${size}" filter="url(#tehnika-3d-soft)"/></g></g>`;
        }
        if (icon === "grid")
            return "";
        if (icon === "battery")
            return [.339, .502, .666].flatMap((v, row) => [.307, .33, .352, .375].map((u, k) => `<circle class="a3-led" style="animation-delay:${(k * .25 + row * .08).toFixed(2)}s" cx="${P(u, v)[0]}" cy="${P(u, v)[1]}" r="1.1" filter="url(#tehnika-3d-soft)"/>`)).join("");
        if (icon === "house")
            return smoke(.678, .14, false);
        if (icon === "generator")
            return smoke(.865, .37, true);
        return "";
    }
    function gauge({ key, label, english, icon, x, y }) {
        var _a;
        const isBattery = key === "battery_power";
        const track = arc(0, 1);
        return `<g class="gauge" data-gauge="${key}" transform="translate(${x} ${y})" role="img" aria-label="${label}" ${textAttributes(pair(english, label), "label")}>
      <title ${textAttributes(pair(english, label))}>${label}</title>
      <rect class="hit" fill-opacity="0" x="-54" y="-47" width="108" height="107" rx="4"/>
      <g class="look3d-only" aria-hidden="true">
        <g class="sep3d">
          <image class="obj3d" x="-37" y="-42" width="74" height="74" data-obj3d="${(_a = object3d[icon]) !== null && _a !== void 0 ? _a : ""}"/>
          <g class="anim3d">${anim3d(icon)}</g>
          ${icon === "grid" ? poleWires("pole_tile_", tileGridWires, (x, y) => [-37 + 74 * x / 1254, -42 + 74 * y / 1254], .55) : ""}
          ${icon === "grid" ? beacon3d([-37 + 74 * 552 / 1254, -42 + 74 * 860 / 1254], .65) : ""}
        </g>
        <path class="hud-track" d="${arc3d(1)}"/>
        <path class="hud-glow" stroke="url(#tehnika-3d-hud)" filter="url(#tehnika-3d-glow)"/>
        <path class="hud-edge"/>
        <path class="hud-fill" stroke="url(#tehnika-3d-hud)"/>
        <ellipse class="under3d" cx="0" cy="${isBattery ? 40 : 45}" rx="${isBattery ? 33 : 30}" ry="${isBattery ? 24 : 18}" fill="url(#tehnika-3d-under)"/>
        <ellipse class="under3d" cx="-46" cy="42" rx="12" ry="10" fill="url(#tehnika-3d-under)"/>
        <ellipse class="under3d" cx="47" cy="42" rx="17" ry="10" fill="url(#tehnika-3d-under)"/>
      </g>
      <circle class="technika-only" r="36.65" fill="url(#tehnika-technika-face)" stroke="#f8f9e7" stroke-width=".55" stroke-opacity=".569" clip-path="url(#tehnika-technika-face-cut)" aria-hidden="true"/>
      <path class="technika-only" d="${track}" fill="none" stroke="#3e423e" stroke-width="9" stroke-linecap="round" aria-hidden="true"/>
      <path class="track" d="${track}"/>
      <path class="fill" fill="none" stroke="url(#tehnika-lcd-arc)"/>
      <path class="technika-only fill-gloss" fill="none" stroke="url(#tehnika-technika-gloss)" stroke-width="8.4" stroke-linecap="round" aria-hidden="true"/>
      <g class="symbol ${isBattery ? "single-battery" : ""}" transform="translate(0 ${isBattery ? "11" : "0"})">${dialIcon(icon)}</g>
      ${isBattery ? `<g class="dual-battery">
        <g class="symbol" transform="translate(0 4) scale(1.45)">${dialIcon("dual")}</g>
        <text class="soc-side" x="-43" y="-33" data-soc-left="">—</text>
        <text class="soc-side" x="43" y="-33" data-soc-right="">—</text>
      </g>` : ""}
      <text class="scale" x="-46" y="46" text-anchor="middle">0</text>
      <text class="scale" x="47" y="46" text-anchor="middle" data-scale="">${defaultModel.toFixed(1)}</text>
      <text class="value" x="0" y="46">—</text>
      <text class="unit" x="0" y="57">KW</text>
    </g>${isBattery ? `<g class="single-battery" data-battery-reading="" transform="translate(${x} ${y})">
      <g class="reading-position">
        <rect class="hit" x="-28" y="-31" width="56" height="31" rx="5" fill="transparent"/>
        <text class="soc" x="0" y="-10" data-soc="">—</text>
        <text class="soc" x="0" y="-3" data-battery-volts=""></text>
      </g>
    </g>` : ""}`;
    }
    function flowArrows([x, y], bendX, direction) {
        // Use the same endpoint as the wire, with the point facing away from its nearest bend.
        const sign = Math.sign(x - bendX);
        const base = x - sign * 7;
        const tail = x - sign * 8;
        const notch = x - sign * 5.6;
        return `<path class="classic-only arrow ${direction}" d="M${base} ${y - 3}L${x} ${y}L${base} ${y + 3}Z"/>
      <path class="technika-only technika-arrow ${direction}" d="M${x} ${y}L${tail} ${y - 3.8}L${notch} ${y}L${tail} ${y + 3.8}Z"/>`;
    }
    function wire({ name, from, bendX, to }, index) {
        const path = `M${from.join(" ")}H${bendX}V${to[1]}H${to[0]}`;
        return `<g class="wire" data-wire="${name}" data-flow="off">
      <path class="wire-track" d="${path}"/>
      ${flowArrows(to, bendX, "forward")}${flowArrows(from, bendX, "backward")}
      <circle class="classic-only dot forward" r="2.8"><animateMotion dur="2s" path="${path}" repeatCount="indefinite"/></circle>
      <circle class="classic-only dot backward" r="2.8"><animateMotion dur="2s" path="${path}" repeatCount="indefinite" calcMode="linear" keyTimes="0;1" keyPoints="1;0"/></circle>
      <g class="technika-only flow-layer" aria-hidden="true"></g>
      ${name === "grid" ? `<g class="grid-outage" role="img" aria-label="Мережу від’єднано" data-i18n-aria="Мережу від’єднано">
        <g class="outage-legacy">
          <text x="259" y="77">Off grid</text>
          <path d="M254 102h10v13h-10z" fill="${screenWhite}"/>
          <path d="M255 103l8 11m0-11-8 11" fill="none" stroke="currentColor" stroke-width="2.3"/>
        </g>
        <g class="look3d-only outage-x" transform="translate(259 108.5)">
          <g class="ox-pulse"><path d="M-4.5 -4.5 4.5 4.5M4.5 -4.5 -4.5 4.5"/></g>
          <path class="ox-glow" d="M-4.5 -4.5 4.5 4.5M4.5 -4.5 -4.5 4.5" filter="url(#tehnika-3d-glow)"/>
          <path class="ox-core" d="M-4.5 -4.5 4.5 4.5M4.5 -4.5 -4.5 4.5"/>
        </g>
      </g>` : ""}
    </g>`;
    }
    function onActivate(element, action) {
        element.addEventListener("click", action);
        element.addEventListener("keydown", (event) => {
            if (event.key !== " " && event.key !== "Enter")
                return;
            event.preventDefault();
            action();
        });
    }
    const styles = `
    :host {
      display:block;
      /* КЛАСіК keeps the original tehnika font stack; ТЕХНіКА uses the Home Assistant font, which is always loaded. */
      --lcd-font:Roboto,Arial,sans-serif;
    }
    ha-card { display:block; overflow:hidden; border:1px solid #303840; border-radius:12px; background:#171b1d; padding:6px; }
    .screen { display:block; width:100%; height:auto; background:${screenWhite}; border-radius:5px; font-family:var(--lcd-font); }
    text { font-variant-numeric:tabular-nums; }
    .top { fill:#142b38; font-size:15px; font-weight:600; }
    .track,.fill { stroke-width:9.7; stroke-linecap:butt; }
    .track { fill:none; stroke:#101415; }
    .symbol { color:#101415; }
    .scale { fill:#24404e; font-size:13px; }
    .value,.unit,.soc,.soc-side,.parallel { text-anchor:middle; }
    .value { fill:#165f49; font-size:13.6px; font-weight:600; }
    .value[data-unavailable] { fill:#626a68; }
    .unit { fill:#17363c; font-size:9.5px; font-weight:600; }
    .soc { fill:#229d56; font-size:16px; font-weight:600; }
    .soc-side,.parallel { fill:#285e51; font-size:10px; font-weight:600; }
    .dual-battery,.screen[data-battery="dual"] .single-battery { display:none; }
    .screen[data-battery="dual"] .dual-battery { display:inline; }
    .status { stroke:#2d8852; stroke-width:2.9; }
    .status-text { fill:#235f49; font-size:15px; font-weight:600; text-anchor:middle; }
    .status-text[data-on] { font-size:18px; }
    .status-text[data-long] { font-size:11.5px; }
    .screen[data-status="missing"] .status { stroke:#7b8687; }
    .screen[data-status="missing"] .status-text { fill:#626a68; }
    .screen[data-status="fault"] .status { stroke:#bc3b2b; }
    .screen[data-status="fault"] .status-text { fill:#a22f23; }
    .wire-track { stroke:#245163; stroke-width:1.25; stroke-dasharray:1.2 1.65; fill:none; }
    .arrow { fill:#131716; }
    .dot { fill:#43bd47; }
    .wire .forward,.wire .backward { visibility:hidden; }
    .wire[data-flow="forward"] .forward,.wire[data-flow="backward"] .backward { visibility:visible; }
    .grid-outage { display:none; color:#c32536; }
    .grid-outage text { fill:currentColor; font-size:11px; font-weight:650; text-anchor:middle; }
    .wire[data-disconnected] .grid-outage { display:inline; }
    .screen [role="button"] { cursor:pointer; }
    .screen [role="button"]:focus { outline:none; }
    .screen [role="button"]:focus-visible .hit { stroke:#346e30; stroke-width:1; stroke-dasharray:3 2; }
    [data-clock-tap],[data-open-about] { touch-action:manipulation; }
.about::backdrop { background:#0c100ade; }
.about-close button {
      display:grid; place-items:center; width:44px; height:44px; padding:0; border:1px solid #b1bc98;
      border-radius:50%; color:#f5f7ec; background:#171c13; font:400 28px/1 var(--lcd-font); cursor:pointer;
    }
.about-close button:focus:not(:focus-visible) { box-shadow:none; }
.about-content h2 { margin:2px 0 1px; font-size:32px; font-size:clamp(28px,8vw,40px); line-height:1.08; }
.about-message { margin:10px 0 16px; color:#d9e0d0; }
.about-links { display:flex; flex-wrap:wrap; gap:8px; }
.about-links .about-youtube { background:#e6002b; }
.about-links .about-monobank { background:#101012; border-color:#888; }
.about-youtube svg { width:26px; height:auto; flex:none; }
.about-links a:focus-visible { outline:2px solid #e6f3ba; outline-offset:3px; }
.about-qr { grid-area:qr; display:block; width:min(148px,100%); height:auto; }
.about-collage { grid-area:covers; display:grid; grid-template-columns:repeat(2,minmax(0,1fr)); gap:5px; }
@media (max-width:430px) {
}
    @media (prefers-reduced-motion:reduce) { .wire .dot { display:none; } }
    [hidden] { display:none !important; }
    .settings {
      --lcd-ink:#f4faff;
      --lcd-line:#aeedfc;
      --lcd-field:#def4ed;
      --lcd-dark:#12284e;
      --lcd-button:#08469744;
      --lcd-hover:#2169a1;
      --lcd-hint:#e4f6ff;
      --lcd-focus:#ffdf84;
      --lcd-selected:#f2bf32;
      --lcd-background:linear-gradient(180deg,#302183 13%,#2d46a2 53%,#157d98 100%);
      --lcd-adjust-surface:#172b40;
      --lcd-adjust-edge:#597d95;
      --lcd-adjust-button:#203d56;
      box-sizing:border-box; inline-size:100%; min-inline-size:0; container-type:inline-size;
      color:var(--lcd-ink); color-scheme:light; font:400 14px/1.18 var(--lcd-font);
    }
    .lcd-surface {
      display:flex; flex-direction:column; inline-size:100%; aspect-ratio:400 / 268;
      overflow:hidden; border-radius:5px; background:var(--lcd-background);
    }
    .settings-header {
      display:flex; align-items:center; justify-content:space-between; gap:1.5cqi; flex:none; box-sizing:border-box; height:8.5cqi; color:#000;
      padding:0 1.2cqi 0 2.1cqi; border-bottom:1px solid var(--lcd-line); background:linear-gradient(180deg,#159ac5,#157eab);
    }
    .settings-header h2 { margin:0; min-width:0; font-size:5.15cqi; line-height:1; }
    .settings-menu { display:flex; flex:1; flex-direction:column; padding:5cqi 3cqi 3cqi; min-height:0; }
    .settings-tiles {
      display:grid; flex:1; min-height:0; gap:2.4cqi;
      grid-template-columns:minmax(0,.9fr) repeat(2,minmax(0,1fr));
      grid-template-rows:repeat(3,minmax(0,1fr));
      grid-template-areas:"battery work smart" "battery grid gen" "basic advanced device";
    }
    .settings-tile[data-settings-menu="battery"] { grid-area:battery; }
    .settings-tile[data-settings-menu="work"] { grid-area:work; }
    .settings-tile[data-settings-menu="smart"] { grid-area:smart; }
    .settings-tile[data-settings-menu="grid"] { grid-area:grid; }
    .settings-tile[data-settings-menu="gen"] { grid-area:gen; }
    .settings-tile[data-settings-menu="basic"] { grid-area:basic; }
    .settings-tile[data-settings-menu="advanced"] { grid-area:advanced; }
    .settings-tile[data-settings-menu="device"] { grid-area:device; }
    .settings-tile,.settings-button,.settings-home {
      box-sizing:border-box; min-inline-size:0; color:var(--lcd-ink); background:var(--lcd-button);
      border:1px solid var(--lcd-line); border-radius:3px; font:inherit; cursor:pointer; touch-action:manipulation;
    }
    .settings-tile { min-height:0; overflow:hidden; padding:0 .8cqi; font-size:3.34cqi; line-height:1.16; overflow-wrap:normal; border-width:2px; }
    .settings-home { display:grid; place-items:center; flex:none; inline-size:9cqi; block-size:6.6cqi; padding:0; border-radius:5px; }
    .settings-home svg { display:block; block-size:74%; fill:currentColor; }
    .settings-tile:hover,.settings-button:enabled:hover,.settings-home:hover { background:var(--lcd-hover); }
    .settings-body {
      display:grid; flex:1; min-height:0; margin:0; grid-template-columns:minmax(0,1fr) 12.75cqi;
    }
    .settings-main,.settings-page { position:relative; min-width:0; min-height:0; }
    .settings-page { height:100%; overflow:hidden; }
    .native-caption,.native-rule,.native-readout,.native-alarms,
    .native-check,.native-number {
      position:absolute; inset-inline-start:calc(var(--x) * .25cqi); top:calc(var(--y) * .25cqi);
      inline-size:calc(var(--w) * .25cqi); block-size:calc(var(--h) * .25cqi);
      box-sizing:border-box; min-width:0; margin:0; padding:0;
      font-size:clamp(9px,3.48cqi,24px); line-height:1.08;
    }
    .native-caption {
      display:block; align-content:center; overflow:hidden; font-weight:600;
      font-size:clamp(8px,var(--caption-font),24px);
    }
    .settings-header .lcd-view-only { margin-inline-start:auto; font-size:2.95cqi; white-space:nowrap; }
    .settings-page[data-live] .native-number { font-variant-numeric:tabular-nums; font-size:3.32cqi; }
    .settings-page[data-live] .native-check { font-size:3.25cqi; }
    .settings-page[data-live] [data-setting="grid_output_voltage"] output { white-space:normal; font-size:3.03cqi; }
    .settings-page[data-live] .native-readout[data-lines] {
      overflow:auto; white-space:normal; overflow-wrap:anywhere; font-size:3.2cqi;
      line-height:1.12; overscroll-behavior:contain; touch-action:pan-y;
    }
    .settings-button[data-settings-button="refresh"] svg { width:68%; }
    .native-rule { background:var(--lcd-line); }
    .native-readout {
      display:block; align-content:center; line-height:1.05; white-space:nowrap; text-overflow:ellipsis; overflow:hidden;
    }
    .native-readout[data-setting="battery_lithium_profile"] {
      white-space:normal; overflow-wrap:anywhere; font-size:clamp(8px,3.3cqi,24px);
    }
    .native-box { text-align:center !important; background:var(--lcd-field); color:var(--lcd-dark); border:1px solid var(--lcd-line); }
    .native-alarms { overflow:auto; font-variant-numeric:tabular-nums; }
    .native-alarms div {
      display:grid; grid-template-columns:minmax(0,1fr) auto; min-height:4.8cqi; gap:.75cqi; align-items:center;
    }
    .native-alarms span { overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
    .native-alarms time { white-space:nowrap; font-size:.88em; }
    .native-number { display:flex; align-items:stretch; gap:.3cqi; }
    .lcd-number-value {
      display:flex; align-items:center; box-sizing:border-box; inline-size:100%; flex:1 1 auto; min-width:0;
      border:1px solid var(--lcd-line); border-radius:2px; background:var(--lcd-field); color:var(--lcd-dark);
    }
    .lcd-number input,.lcd-number select {
      box-sizing:border-box; min-width:0; width:auto; height:100%; flex:1 1 0; padding:0 .25cqi;
      border:0; background:transparent; color:inherit; text-align:center; border-radius:2px;
      font:inherit; font-variant-numeric:tabular-nums; appearance:none;
    }
    .lcd-number input:disabled,.lcd-number select:disabled { opacity:1; -webkit-text-fill-color:currentColor; }
    .lcd-number input::placeholder { color:inherit; opacity:.7; }
    .lcd-number select { text-overflow:ellipsis; cursor:pointer; }
    .lcd-number option { color:var(--lcd-dark); background:var(--lcd-field); }
    .lcd-unit { padding-inline-end:.45cqi; flex:none; font-size:.82em; }
    .lcd-number-value[data-unit] { justify-content:center; }
    .lcd-number-value[data-unit] input { flex:0 0 auto; padding:0; text-align:end; }
    .lcd-number-value[data-unit] .lcd-unit { padding:0; font-size:1em; }
    .lcd-unit:empty { display:none; }
    .native-number button {
      flex:0 0 5.8cqi; padding:0; font:inherit; border-radius:2px; color:var(--lcd-dark);
      border:1px solid var(--lcd-line); background:var(--lcd-field);
    }
    .native-check { display:flex; align-items:center; gap:.8cqi; cursor:pointer; }
    .native-check[data-inactive] { opacity:.45; cursor:default; }
    .native-check span { min-width:0; overflow-wrap:normal; }
    .native-check[data-compact] { justify-content:center; }
    .native-check input {
      box-sizing:border-box; appearance:none; display:grid; place-items:center; flex:none;
      width:calc(var(--h) * .25cqi); height:calc(var(--h) * .25cqi);
      margin:0; border:1px solid var(--lcd-line); border-radius:1px; background:var(--lcd-field);
      cursor:inherit;
    }
    .native-check input[type="radio"] { width:4.1cqi; height:4.1cqi; border-radius:50%; }
    .native-check input:checked::before { content:""; width:70%; height:70%; border-radius:50%; background:var(--lcd-mark,var(--lcd-dark)); }
    /* Radio dot drawn as a centred gradient: a pseudo element lands half a pixel off on fractional sizes. */
    .native-check:not([data-setting="energy_pattern"]) input[type="radio"]:checked { background:radial-gradient(circle closest-side, var(--lcd-mark,var(--lcd-dark)) 70%, transparent calc(70% + .6px)), var(--lcd-field); }
    .native-check:not([data-setting="energy_pattern"]) input[type="radio"]:checked::before { content:none; }
    .native-check[data-setting="energy_pattern"] input { width:5.2cqi; height:5.2cqi; border-radius:1px; }
    .native-check input[type="checkbox"]:checked::before,
    .native-check[data-setting="energy_pattern"] input:checked::before {
      box-sizing:border-box; width:35%; height:66%; border-radius:0; background:none;
      border:solid var(--lcd-mark,var(--lcd-dark)); border-width:0 2px 2px 0; transform:translateY(-9%) rotate(42deg);
    }
    .native-check input[type="checkbox"]:indeterminate::before { content:""; width:55%; height:1px; background:var(--lcd-dark); opacity:.45; }
    .native-check[data-unavailable],.native-number[data-unavailable] { opacity:.72; cursor:default; }
    .lcd-setting[data-dirty] .lcd-number-value,.lcd-setting[data-numeric-active] .lcd-number-value {
      outline:2px solid var(--lcd-selected); outline-offset:-2px;
    }
    .settings-controls { padding:.65cqi .65cqi .8cqi 0; display:flex; flex-direction:column; gap:.75cqi; }
    .settings-nav,.settings-actions {
      display:grid; grid-template-rows:repeat(3,minmax(0,1fr)); min-height:0; flex:3;
      padding:.5cqi; gap:.4cqi; border:1px solid var(--lcd-line); border-radius:4px;
    }
    .settings-actions { flex:2; grid-template-rows:repeat(2,minmax(0,1fr)); }
    .settings-page-name { align-content:center; text-align:center; font-size:clamp(8px,2.72cqi,16px); overflow-wrap:anywhere; }
    .settings-button { display:grid; place-items:center; width:100%; height:100%; padding:0; }
    .settings-button svg { display:block; width:82%; max-height:95%; fill:currentColor; }
    .settings-button:disabled { opacity:.5; cursor:default; }
    .settings :focus-visible { outline:2px solid var(--lcd-focus); outline-offset:-2px; }
    .lcd-number input:focus-visible { outline:0; }
    .lcd-number-value:focus-within { outline:2px solid var(--lcd-selected); outline-offset:-2px; }
    .settings h2:focus { outline:0; }
    .lcd-placeholder { position:absolute; inset:42% 0 auto; margin:0; text-align:center; font-size:4cqi; }
    .settings-feedback { color:var(--primary-text-color,#eef4f7); }
    .native-check[data-locked],.native-number[data-locked] { opacity:.45; cursor:not-allowed; }
    .sr-only { position:absolute; width:1px; height:1px; overflow:hidden; clip-path:inset(50%); white-space:nowrap; }
    .apply-confirm {
      box-sizing:border-box; width:min(440px,calc(100% - 24px)); max-height:calc(100% - 24px); overflow:auto;
      padding:18px; border:1px solid var(--lcd-adjust-edge); border-radius:14px; color:var(--lcd-ink);
      background:var(--lcd-adjust-surface); font:400 15px/1.4 var(--lcd-font); box-shadow:0 18px 50px #0007;
    }
    .apply-confirm::backdrop { background:#0a0d12b0; }
    .apply-confirm h3 { margin:0 0 10px; font-size:18px; }
    .apply-list { margin:0; padding:0; list-style:none; display:grid; gap:8px; }
    .apply-list li { display:grid; gap:3px; padding:9px 11px; border:1px solid var(--lcd-adjust-edge); border-radius:9px; background:var(--lcd-adjust-button); }
    .apply-list li[data-risk] { border-color:#d9822b; border-width:2px; }
    .apply-name { font-size:13px; opacity:.85; }
    .apply-change { display:flex; flex-wrap:wrap; gap:8px; align-items:baseline; font-variant-numeric:tabular-nums; }
    .apply-risk { margin:4px 0 0; padding:7px 9px; border-radius:6px; color:#3d1d05; background:#ffe1c2; font-size:13px; }
    .apply-actions { display:flex; justify-content:flex-end; flex-wrap:wrap; gap:8px; margin-top:14px; }
    .apply-actions button {
      min-height:44px; padding:8px 16px; border:1px solid var(--lcd-adjust-edge); border-radius:9px;
      color:var(--lcd-ink); background:var(--lcd-adjust-button); font:inherit; cursor:pointer;
    }
    .apply-actions .apply-go { color:#fff; background:#2f6b4a; border-color:#2f6b4a; font-weight:650; }
    :host([data-appearance="dark"]) .apply-actions .apply-go { color:#132017; background:var(--dark-mark); border-color:var(--dark-mark); }
    .apply-confirm :focus-visible { outline:2px solid var(--lcd-focus); outline-offset:2px; }
    .numeric-panel {
      display:grid; grid-template-columns:minmax(0,1fr) minmax(208px,43%); align-items:center; gap:9px;
      box-sizing:border-box; margin-block-start:8px; padding:clamp(7px,2.2cqi,13px);
      color:var(--lcd-ink); background:var(--lcd-adjust-surface); border:1px solid var(--lcd-adjust-edge); border-radius:7px;
    }
    .numeric-header { display:flex; flex-direction:column; align-items:start; gap:3px; min-width:0; }
    .numeric-header h3 { margin:0; font-size:clamp(13px,3.25cqi,20px); }
    .numeric-header span { font-size:clamp(11px,2.7cqi,16px); flex:none; }
    @container (max-width:400px) {
      .numeric-panel { grid-template-columns:1fr; gap:6px; }
      .numeric-header { flex-direction:row; justify-content:space-between; align-items:center; }
    }
    .numeric-actions { display:grid; grid-template-columns:minmax(35px,.6fr) minmax(57px,1.3fr) minmax(35px,.6fr) minmax(68px,1fr); gap:4px; }
    .numeric-actions button,.numeric-entry {
      min-width:0; min-height:38px; padding:1px 4px; border:1px solid var(--lcd-line); border-radius:3px;
      color:var(--lcd-ink); background:var(--lcd-adjust-button); font:inherit;
    }
    .numeric-actions button { cursor:pointer; font-size:clamp(16px,4.9cqi,23px); touch-action:manipulation; }
    .numeric-actions button:disabled { opacity:.5; cursor:default; }
    .numeric-actions .numeric-close { font-size:clamp(11px,3.1cqi,16px); }
    .numeric-entry { display:flex; align-items:center; background:var(--lcd-field); color:var(--lcd-dark); }
    .numeric-entry input {
      width:auto; flex:1 1 0; min-width:0; min-height:32px; border:0; padding:0; background:transparent; color:inherit;
      text-align:center; font:600 clamp(16px,4.9cqi,25px)/1.15 var(--lcd-font);
    }
    .numeric-entry span { flex:none; font-size:.82em; }
    .numeric-entry:focus-within { outline:2px solid var(--lcd-selected); outline-offset:-2px; }
    .numeric-entry input:focus-visible { outline:0; }
.details-history-toggle { margin:4px; min-height:32px; padding:3px 8px; font:inherit; font-size:.88em; width:auto; cursor:pointer; }
.history-part h4 { margin:3px 8px; font-size:clamp(11px,3.2cqi,16px); }
.generator { color:#101618; font-family:inherit; }
    .generator text { text-anchor:middle; }
    .generator-status { fill:currentColor; font-size:11px; font-weight:600; }
    .generator-amount { fill:#355c4e; font-size:13px; font-weight:700; }
    .generator-connector { fill:none; stroke:currentColor; opacity:.65; stroke-width:1; stroke-dasharray:1 1.65; }
    :host([data-appearance="dark"]) .generator { color:var(--dark-display-ink); }
    :host([data-appearance="dark"]) .generator-amount { fill:var(--dark-value); }
    :host([data-theme="technika"]) .generator { color:#4e6038; }
    :host([data-theme="technika"][data-appearance="dark"]) .generator { color:#c7d7a7; }
    .screen .soc[data-unweighted] { font-size:10px; }
    :host([data-theme="technika"]) .settings {
      --lcd-ink:#213b2e;
      --lcd-line:#62806b;
      --lcd-field:#f5f8ed;
      --lcd-dark:#2b5743;
      --lcd-button:#f6fae670;
      --lcd-hover:#c4dac7;
      --lcd-hint:#394f40;
      --lcd-focus:#674618;
      --lcd-background:radial-gradient(ellipse at 45% 5%,#f3f7e8,#e3eddd 60%,#cddfcc);
      --lcd-adjust-surface:#e5eddf;
      --lcd-adjust-edge:#77917c;
      --lcd-adjust-button:#edf4e9;
    }
    :host([data-theme="technika"]) .settings-header {
      background:linear-gradient(180deg,#adc5b0,#dce8d6);
    }
    :host([data-theme="technika"]) .settings-tile {
      border-radius:6px; box-shadow:inset 0 0 0 1px #ffffff84;
    }
    :host([data-theme="technika"]) .settings-button[data-settings-button="apply"]:enabled {
      color:#fff; background:#335945;
    }

    .technika-only,.technika-gear-dark { display:none; }
    :host([data-theme="technika"]) {
      --technika-background:url("${technikaBackground}");
      --technika-frame:#2a2d30;
      --technika-frame-edge:#4c5054;
      --flow:#5b7138;
      --flow-edge:#586b3d;
      --flow-body:#b1c687;
    }
    :host([data-theme="technika"]) .technika-only { display:inline; }
    :host([data-theme="technika"]) .classic-only { display:none; }
    :host([data-theme="technika"]) ha-card {
      border-color:var(--technika-frame-edge); border-radius:13px; background:var(--technika-frame);
    }
    :host([data-theme="technika"]) .screen {
      background:#e3e6e2 url("${smokedLightBackground}") center / 100% 100% no-repeat;
      border-radius:6px; box-shadow:inset 0 0 0 1px #fffc; font-family:var(--lcd-font);
    }
    :host([data-theme="technika"]) .top { fill:#23291a; }
    :host([data-theme="technika"]) .track { stroke:#abb193; stroke-width:9; stroke-linecap:round; }
    :host([data-theme="technika"]) .value { fill:#23291a; font-size:15px; font-weight:750; }
    :host([data-theme="technika"]) .value[data-unavailable] { fill:#4f5b4e; }
    :host([data-theme="technika"]) .scale { fill:#4b5238; font-size:11.5px; font-weight:550; }
    :host([data-theme="technika"]) .unit { fill:#4b5238; font-size:8.5px; font-weight:650; letter-spacing:.8px; }
    :host([data-theme="technika"]) .soc,
    :host([data-theme="technika"]) .soc-side { fill:#405921; font-weight:750; }
    :host([data-theme="technika"]) .status { stroke:#4b6031; stroke-width:1.65; }
    :host([data-theme="technika"]) .status-text,
    :host([data-theme="technika"]) .parallel { fill:#fcffe8; font-weight:750; }
    :host([data-theme="technika"]) .status-ring { stroke:#d9e7a4; stroke-opacity:.96; }
    :host([data-theme="technika"]) .screen:not([data-status="normal"]) .status-ring { display:none; }
    :host([data-theme="technika"]) .screen[data-status="missing"] .status { fill:#e5eee5; stroke:#708078; }
    :host([data-theme="technika"]) .screen[data-status="missing"] .status-text,
    :host([data-theme="technika"]) .screen[data-status="missing"] .parallel { fill:#475c52; }
    :host([data-theme="technika"]) .screen[data-status="fault"] .status { fill:#743e37; stroke:#9d3230; }
    :host([data-theme="technika"]) .screen[data-status="fault"] .status-text { fill:#ffe7d7; }
    :host([data-theme="technika"]) .screen .wire-track {
      stroke:var(--flow); stroke-width:1.4; stroke-dasharray:4.4 2.65 .25 2.65; stroke-linecap:round;
    }
    :host([data-theme="technika"]) .grid-outage [fill="#ffffff"] { fill:#edece9; }
    .technika-arrow,.particle-halo { fill:var(--flow); }
    .particle-edge { fill:var(--flow-edge); }
    .particle-body { fill:var(--flow-body); }
    .flow-glow-halo { fill:var(--flow); }
    .flow-core { fill:#fbfff2; }
    .flow-tail { fill:none; stroke:var(--flow); stroke-linecap:round; }
    .flow-spark { fill:var(--flow); }
    @media (prefers-reduced-motion:reduce) {
      :host([data-theme="technika"]) .flow-layer { display:none; }
    }

.details-header {
      display:flex; align-items:center; gap:8px; min-height:44px; padding:0 10px;
      border-bottom:2px solid var(--details-edge); background:linear-gradient(180deg,#0d75ae,#126499);
    }
.details-back {
      display:grid; place-items:center; box-sizing:border-box; width:38px; min-width:38px; height:36px;
      padding:0; border:1px solid var(--details-metric-edge); border-radius:4px;
      background:var(--details-metric-face); color:inherit; cursor:pointer; touch-action:manipulation;
    }
.details-back:focus-visible { outline:2px solid var(--details-focus); outline-offset:2px; }
.details-runtime {
      display:grid; grid-template-columns:minmax(0,1fr) auto; align-items:baseline; gap:2px 10px;
      margin:9px 9px 0; padding:7px 10px 8px; border:1px solid var(--details-metric-edge); border-radius:4px;
      background:var(--details-metric-face);
    }
.details-runtime-value { font-size:clamp(16px,5cqi,24px); font-weight:700; font-variant-numeric:tabular-nums; text-align:end; }
.details-readings { display:grid; grid-template-columns:repeat(3,minmax(0,1fr)); gap:5px; margin:9px 9px 7px; }
.details-metric {
      min-width:0; padding:5px 5px 6px; text-align:center; border:1px solid var(--details-metric-edge);
      border-radius:4px; background:var(--details-metric-face);
    }
.details-metric dd {
      margin:2px 0 0; font-size:16px; font-size:clamp(13px,4.4cqi,22px); font-weight:700;
      font-variant-numeric:tabular-nums; overflow-wrap:anywhere;
    }
.details-metric small { font-size:.58em; }
.details-breakdown {
      margin:0 9px 7px; border:1px solid var(--details-metric-edge); border-radius:4px;
      background:var(--details-metric-face);
    }
.details-breakdown caption {
      padding:6px 7px; text-align:start; font-size:clamp(12px,3.3cqi,16px); font-weight:700;
    }
.details-breakdown th { color:var(--details-muted); font-weight:600; }
.details-breakdown[data-breakdown="batteries"] th:first-child { width:40%; }
.details-history { margin:0 9px 9px; border:1px solid var(--details-metric-edge); border-radius:4px; background:var(--details-plot-face); }
.history-message {
      display:grid; min-height:108px; padding:4px 9px; margin:0; place-items:center;
      text-align:center; color:var(--details-muted); font-size:12px;
    }
.history-chart text { fill:var(--details-muted); font-size:10px; font-weight:600; }
.history-zero { stroke:var(--details-zero); }
:host([data-theme="technika"]) .details-screen {
      --details-ink:#172e26;
      --details-muted:#324e41;
      --details-rule:#63867441;
      --details-zero:#638674b0;
      --details-edge:#59826b;
      --details-metric-edge:#698f7580;
      --details-metric-face:#f6faf3a0;
      --details-plot-face:#f5f9f0a6;
      --details-line:#286549;
      --details-focus:#255d47;
      background:#ddebe0 var(--technika-background) center / 100% 100% no-repeat;
      border-radius:6px; font-family:var(--lcd-font);
    }
:host([data-appearance="dark"]) {
      color-scheme:dark;
      --dark-surface:#191d20;
      --dark-screen:var(--dark-surface) url("${graphiteBackground}") center / 100% 100% no-repeat;
      --dark-frame:#15181b;
      --dark-frame-edge:#717b83;
      --dark-track:#566269;
      --dark-display-ink:#858585;
      --dark-value:#bfbfbf;
      --dark-unit:#b1bfc5;
      --dark-soc:#a6e4b7;
      --dark-status:#a6e4b7;
      --dark-status-edge:#77c592;
      --dark-header:linear-gradient(180deg,#2b3033,#23282b);
      --dark-divider:#69747a;
      --dark-tile:#252b2e;
      --dark-edge:#626e74;
      --dark-ink:#dbe0e2;
      --dark-control-ink:#dfe3e5;
      --dark-muted:#abb6bd;
      --dark-field:#181d20;
      --dark-field-edge:#788489;
      --dark-hover:#333d42;
      --dark-mark:#a6e4b7;
      --dark-apply:#314b3b;
      --dark-plot:#1d2427;
      --dark-rule:#38454a;
      --dark-zero:#63737a;
      --dark-trace:#c6ced1;
    }
    :host([data-theme="technika"][data-appearance="dark"]) {
      --dark-frame:var(--technika-frame);
      --dark-frame-edge:var(--technika-frame-edge);
      --dark-track:#303530;
      --dark-display-ink:#f4f7e7;
      --dark-value:#f4f7e7;
      --dark-unit:#c9cdb6;
      --dark-soc:#d6ef97;
      --dark-status:#faffea;
      --dark-status-edge:#819955;
      --flow:#b5c98a;
      --flow-edge:#4b633e;
      --flow-body:#d9eea1;
      --dark-header:linear-gradient(180deg,#44574b,#35463d);
      --dark-divider:#84968a;
      --dark-tile:linear-gradient(180deg,#34423a,#28342e);
      --dark-edge:#788b7e;
      --dark-ink:#e6eee5;
      --dark-control-ink:#e8f0e5;
      --dark-muted:#bdccbc;
      --dark-field:#243029;
      --dark-field-edge:#95a699;
      --dark-hover:#405449;
      --dark-mark:#c9e7ba;
      --dark-apply:#3f5f4c;
      --dark-plot:#232f29;
      --dark-rule:#405649;
      --dark-zero:#819287;
      --dark-trace:#b7d5a9;
    }
    :host([data-appearance="dark"]) ha-card {
      background:var(--dark-frame); border-color:var(--dark-frame-edge);
    }
    /* КЛАСіК · dark: black screen, white icons and digits, gauges coloured by power (green → red); night-blue menu header. */
    :host([data-theme="classic"][data-appearance="dark"]) {
      --dark-surface:#050608;
      --dark-screen:#050608;
      --dark-frame:#050608;
      --dark-frame-edge:#1d2227;
      --dark-track:#262c32;
      --dark-display-ink:#ffffff;
      --dark-value:#ffffff;
      --dark-unit:#8b949c;
      --dark-soc:#ffffff;
      --dark-status:#f2f4f6;
      --dark-status-edge:#f2f4f6;
      --dark-header:linear-gradient(180deg,#0f2234,#0b1928);
      --dark-divider:#2a6f99;
      --dark-tile:#0b1116;
      --dark-edge:#22465c;
      --dark-ink:#f4faff;
      --dark-control-ink:#ffffff;
      --dark-muted:#9fb4c0;
      --dark-field:#0b1116;
      --dark-field-edge:#2e5c75;
      --dark-hover:#0c1c29;
      --dark-mark:#6fd86c;
      --dark-apply:#1d3a24;
      --dark-plot:#0a0e12;
      --dark-rule:#1f2a31;
      --dark-zero:#3c4a53;
      --dark-trace:#f2f4f6;
    }
    :host([data-theme="classic"][data-appearance="dark"]) .screen { background:radial-gradient(ellipse at 50% 40%,#0a0c0f 0%,#050608 75%); }
    :host([data-theme="classic"][data-appearance="dark"]) .gauge .fill { stroke:url(#tehnika-classic-power); }
    :host([data-theme="classic"][data-appearance="dark"]) .symbol { color:#f2f4f6; }
    :host([data-theme="classic"][data-appearance="dark"]) .wire-track { stroke:#4a535b; }
    :host([data-theme="classic"][data-appearance="dark"]) .arrow { fill:#8b949c; }
    :host([data-theme="classic"][data-appearance="dark"]) .dot { fill:#f2f4f6; }
    :host([data-theme="classic"][data-appearance="dark"]) .status { stroke-width:2; }
    :host([data-theme="classic"][data-appearance="dark"]) .t-ring-line,
    :host([data-theme="classic"][data-appearance="dark"]) .t-ring-letter { stroke:#f2f4f6; }
    :host([data-theme="classic"][data-appearance="dark"][data-update]) .t-ring-inner { stroke:#e8a317; }
:host([data-theme="classic"][data-appearance="dark"]) .details-metric dd { color:#ffffff; }

    :host([data-appearance="dark"]) .screen { background:var(--dark-screen); }
    :host([data-theme="technika"][data-appearance="dark"]) .screen {
      background:#1a1c1e url("${smokedDarkBackground}") center / 100% 100% no-repeat;
      box-shadow:inset 0 0 0 1px var(--technika-frame-edge);
    }
    :host([data-appearance="dark"]) .top { fill:var(--dark-display-ink); }
    :host([data-appearance="dark"]) .track { stroke:var(--dark-track); }
    :host([data-appearance="dark"]) .symbol { color:var(--dark-display-ink); }
    :host([data-appearance="dark"]) .screen [data-gear] { fill:var(--dark-display-ink); }
    :host([data-appearance="dark"]) .scale,
    :host([data-appearance="dark"]) .unit { fill:var(--dark-unit); }
    :host([data-appearance="dark"]) .value { fill:var(--dark-value); }
    :host([data-appearance="dark"]) .value[data-unavailable] { fill:var(--dark-muted); }
    :host([data-appearance="dark"]) .soc,
    :host([data-appearance="dark"]) .soc-side { fill:var(--dark-soc); }
    :host([data-appearance="dark"]) .status { fill:var(--dark-surface); stroke:var(--dark-status-edge); }
    :host([data-theme="technika"][data-appearance="dark"]) .status { fill:url(#tehnika-technika-status); }
    :host([data-appearance="dark"]) .status-text,
    :host([data-appearance="dark"]) .parallel { fill:var(--dark-status); }
    :host([data-appearance="dark"]) .screen[data-status="missing"] .status { fill:#283034; stroke:#7c8d91; }
    :host([data-appearance="dark"]) .screen[data-status="missing"] .status-text,
    :host([data-appearance="dark"]) .screen[data-status="missing"] .parallel { fill:#d0d9db; }
    :host([data-appearance="dark"]) .screen[data-status="fault"] .status { fill:#48292e; stroke:#de8789; }
    :host([data-appearance="dark"]) .screen[data-status="fault"] .status-text,
    :host([data-appearance="dark"]) .screen[data-status="fault"] .parallel { fill:#ffe5df; }
    :host([data-appearance="dark"]) .screen .classic-only [fill="#ffffff"],
    :host([data-appearance="dark"]) .screen .grid-outage [fill="#ffffff"] { fill:var(--dark-surface); }
    :host([data-appearance="dark"]) .screen .classic-only [stroke="#ffffff"] { stroke:var(--dark-surface); }
    :host([data-appearance="dark"]) .wire-track { stroke:#88a5ae; }
    :host([data-appearance="dark"]) .arrow { fill:var(--dark-display-ink); }
    :host([data-appearance="dark"]) .dot { fill:#85e381; }
    :host([data-appearance="dark"]) .grid-outage { color:#f0a5a3; }
    :host([data-appearance="dark"]) .screen [role="button"]:focus-visible .hit { stroke:var(--dark-mark); }

    :host([data-theme="technika"][data-appearance="dark"]) .gauge > circle.technika-only { stroke:#899875; }
    :host([data-theme="technika"][data-appearance="dark"]) .gauge > path.technika-only:not(.fill-gloss) { stroke:#121416; }
    :host([data-theme="technika"][data-appearance="dark"]) .status-ring { stroke:#dcf597; }
    :host([data-theme="technika"][data-appearance="dark"]) .grid-outage [fill="#ffffff"] { fill:#222426; }
    :host([data-theme="technika"][data-appearance="dark"]) .technika-gear-light { display:none; }
    :host([data-theme="technika"][data-appearance="dark"]) .technika-gear-dark { display:inline; }

    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(1) { stop-color:#596c3c; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(2) { stop-color:#42522d; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(3) { stop-color:#2a3620; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#3e4c30; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#303b25; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#242c1c; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#bdc68e; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#929e68; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#657346; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(1) { stop-color:#eef3ce; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(2) { stop-color:#c3cd9a; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(3) { stop-color:#8e9e64; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(1) { stop-color:#c1cc96; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(2) { stop-color:#a6b47c; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(3) { stop-color:#84915d; }
    :host([data-theme="technika"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(4) { stop-color:#647349; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#3e4929" i] { stroke:#bdc894; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#e6ebc9" i],
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#f5f8df" i],
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#f3f5dc" i] { stroke:#eaf2d1; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#c3d9cc" i],
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#d3e2cd" i] { stroke:#d5dfb4; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [stroke="#394927" i] { stroke:#2c4538; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [fill="#486f59" i] { fill:#738777; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [fill="#f1f3d4" i] { fill:#e9efcf; }
    :host([data-theme="technika"][data-appearance="dark"]) .symbol [fill="#394927" i],
    :host([data-theme="technika"][data-appearance="dark"]) .battery-bolt { fill:#2c4538; }

    :host([data-appearance="dark"]) .settings {
      --lcd-ink:var(--dark-ink);
      --lcd-line:var(--dark-edge);
      --lcd-field:var(--dark-field);
      --lcd-dark:var(--dark-control-ink);
      --lcd-button:var(--dark-tile);
      --lcd-hover:var(--dark-hover);
      --lcd-hint:var(--dark-muted);
      --lcd-focus:var(--dark-mark);
      --lcd-mark:var(--dark-mark);
      --lcd-background:var(--dark-screen); color-scheme:dark;
      --lcd-adjust-surface:var(--dark-tile);
      --lcd-adjust-edge:var(--dark-divider);
      --lcd-adjust-button:var(--dark-hover);
    }
    :host([data-appearance="dark"]) .settings-header { color:#fff; background:var(--dark-header); }
    :host([data-appearance="dark"]) .settings-header,
:host([data-theme="technika"][data-appearance="dark"]) .settings-tile {
      box-shadow:inset 0 0 0 1px #ffffff0c;
    }
    :host([data-appearance="dark"]) .lcd-number-value,
    :host([data-appearance="dark"]) .lcd-check input { border-color:var(--dark-field-edge); }
    :host([data-appearance="dark"]) .lcd-number input::placeholder { color:var(--dark-muted); }
    :host([data-appearance="dark"]) .settings-button[data-settings-button="apply"]:enabled {
      color:var(--dark-mark); background:var(--dark-apply);
    }
    :host([data-appearance="dark"]) .settings-button[data-settings-button="apply"]:enabled:hover {
      background:var(--dark-hover);
    }

:host([data-appearance="dark"]) .details-metric dd { color:var(--dark-control-ink); }

    @container (max-width:290px) {
}

    :host([data-theme="technika"]) .gauge .fill { filter:none; stroke-width:8.4; stroke-linecap:round; }
    /* «Т» button: a thin ring in КЛАСіК, a filled glowing ring in ТЕХНіКА. */
    .t-ring-line,.t-ring-letter { stroke:#101415; }
    :host([data-appearance="dark"]) .t-ring-line,:host([data-appearance="dark"]) .t-ring-letter { stroke:var(--dark-display-ink); }
    .t-fill { stroke:#7d8f4f; }
    .t-glow { stroke:#8ca935; opacity:.6; }
    .t-inner,.t-letter-light { stroke:#f5f9e6; }
    #tehnika-t-fill stop:nth-child(1) { stop-color:#77844f; }
    #tehnika-t-fill stop:nth-child(2) { stop-color:#485b32; }
    :host([data-palette="olive"][data-appearance="dark"]) .t-fill { stroke:#d6e4a8; }
    :host([data-palette="olive"][data-appearance="dark"]) .t-glow { stroke:#b5c98a; opacity:.9; }
    :host([data-palette="olive"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(1) { stop-color:#647443; }
    :host([data-palette="olive"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(2) { stop-color:#35462c; }
    :host([data-palette="graphite"]) .t-fill { stroke:#8c979b; }
    :host([data-palette="graphite"]) .t-glow { stroke:#7f9a8a; }
    :host([data-palette="graphite"]) .t-inner,:host([data-palette="graphite"]) .t-letter-light { stroke:#ffffff; }
    :host([data-palette="graphite"]) #tehnika-t-fill stop:nth-child(1) { stop-color:#747d80; }
    :host([data-palette="graphite"]) #tehnika-t-fill stop:nth-child(2) { stop-color:#434d50; }
    :host([data-palette="graphite"][data-appearance="dark"]) .t-fill { stroke:#d3dbdd; }
    :host([data-palette="graphite"][data-appearance="dark"]) .t-glow { stroke:#aebbbf; opacity:.9; }
    :host([data-palette="graphite"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(1) { stop-color:#5a6467; }
    :host([data-palette="graphite"][data-appearance="dark"]) #tehnika-t-fill stop:nth-child(2) { stop-color:#272f33; }
    /* A newer release: ТЕХНіКА gets a slowly breathing amber ring, КЛАСіК only a yellow inner ring with no motion. */
    /* ТЕХНіКА: power gauges in «sunny» colours with a soft volume; SOC colours 50 / 30 %. */
    .fill-gloss { pointer-events:none; }
    :host([data-theme="technika"]) .gauge .fill { stroke:url(#tehnika-technika-power-light); }
    :host([data-theme="technika"][data-appearance="dark"]) .gauge .fill { stroke:url(#tehnika-technika-power-dark); }
    :host([data-theme="technika"]) { --soc-ok:#3a9a22; --soc-mid:#b58900; --soc-low:#d0352a; }
    :host([data-theme="technika"][data-appearance="dark"]) { --soc-ok:#7fe05a; --soc-mid:#ffd84a; --soc-low:#ff6a55; }
    :host([data-theme="technika"]) .screen [data-battery-reading] .soc[data-level="ok"],:host([data-theme="technika"]) .screen .gauge .soc-side[data-level="ok"] { fill:var(--soc-ok); }
    :host([data-theme="technika"]) .screen [data-battery-reading] .soc[data-level="mid"],:host([data-theme="technika"]) .screen .gauge .soc-side[data-level="mid"] { fill:var(--soc-mid); }
    :host([data-theme="technika"]) .screen [data-battery-reading] .soc[data-level="low"],:host([data-theme="technika"]) .screen .gauge .soc-side[data-level="low"] { fill:var(--soc-low); }
    /* ТЕХНіКА frame can be switched off (shared with the outage card): the card then has the screen colour and a thin edge. */
    :host([data-theme="technika"]) { --tk-surface:#e3e6e2; }
    :host([data-theme="technika"][data-appearance="dark"]) { --tk-surface:#1a1c1e; }
    :host([data-theme="technika"][data-palette="graphite"]) { --tk-surface:#e4e7e9; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) { --tk-surface:#1d2124; }
    :host([data-theme="technika"][data-frame="off"]) ha-card { background:var(--tk-surface) !important; border-color:var(--technika-frame-edge) !important; box-shadow:none !important; }
    /* Menu items with no entity: pale, dashed, a «?» badge; a tap explains where to link it. */
    .lcd-setting[data-unbound] { cursor:help; opacity:.62; }
    .lcd-setting[data-unbound] .lcd-number-value,.lcd-setting[data-unbound] input { border-style:dashed; }
    .lcd-setting[data-unbound] input,.lcd-setting[data-unbound] select,.lcd-setting[data-unbound] button { pointer-events:none; }
    .lcd-setting[data-unbound] select { color:transparent; }
    .lcd-setting[data-unbound]::after {
      content:"?"; position:absolute; top:-1.6cqi; right:-1.4cqi; width:3.6cqi; height:3.6cqi; border-radius:50%;
      display:grid; place-items:center; font:700 2.4cqi/1 var(--lcd-font); background:#8a949c; color:#fff; pointer-events:none;
    }
    .native-check[data-unbound]::after { top:50%; right:auto; left:calc(var(--h) * .25cqi - 1.6cqi); transform:translateY(-110%); }
    .settings .lcd-surface { position:relative; }
    .unbound-pop {
      position:absolute; left:5%; right:18%; top:16%; z-index:20; padding:10px 12px; border-radius:10px; max-height:70%; overflow:auto;
      font:400 clamp(11px,3cqi,13px)/1.35 var(--lcd-font); background:#ffffff; color:#1c2a33; border:1px solid #9fb2be; box-shadow:0 10px 30px #0008;
    }
    :host([data-appearance="dark"]) .unbound-pop { background:#13202c; color:#eef4f8; border-color:#5b7d94; }
    .unbound-pop b { display:block; font-size:1.05em; margin-bottom:4px; }
    .unbound-pop .unbound-actions { text-align:right; margin-top:8px; }
    .unbound-pop button { font:inherit; font-weight:600; padding:5px 14px; border-radius:8px; border:1px solid currentColor; background:transparent; color:inherit; cursor:pointer; }
    .t-update-ring { display:none; stroke:#f2a33a; transform-box:fill-box; transform-origin:center; }
    :host([data-update]) .t-update-ring { display:inline; animation:t-update-pulse 2.4s ease-in-out infinite; }
    :host([data-update]) .t-ring-inner { stroke:#e8a317; stroke-width:1.9; opacity:1; }
    @keyframes t-update-pulse { 0%,100% { opacity:.25; transform:scale(.94); } 50% { opacity:1; transform:scale(1.04); } }
    @media (prefers-reduced-motion:reduce) { :host([data-update]) .t-update-ring { animation:none; opacity:.85; } }
    .ap-update { display:flex; gap:10px; align-items:flex-start; margin:0 0 11px; padding:9px 10px; border-radius:10px;
      border:1px solid #f2a33a99; background:#f2a33a1a; }
    .ap-update b { display:block; font-weight:650; }
    .ap-update p { margin:2px 0 4px; font-size:12px; color:var(--ap-muted); line-height:1.35; }
    .ap-update a { color:inherit; font-size:12px; }
    .appearance-dialog .ap-update button { margin-left:auto; flex:none; min-height:0; padding:0 4px; border:0; background:transparent;
      color:var(--ap-muted); font-size:18px; line-height:1; cursor:pointer; text-decoration:none; }
    .ap-version { font-size:11px; color:var(--ap-muted); }
    .appearance-trigger[aria-expanded="true"] .hit { stroke:currentColor; stroke-width:.8; stroke-dasharray:2 2; opacity:.5; }
    ha-card { position:relative; }
    ha-card[data-pop-open] { overflow:visible; z-index:2; }
    .look3d-only { display:none; }
    :host([data-look="3d"]) .look3d-only { display:inline; }
    :host([data-look="3d"]) .gauge > .technika-only, :host([data-look="3d"]) .gauge > .track, :host([data-look="3d"]) .gauge > .fill,
    :host([data-look="3d"]) .gauge .symbol, :host([data-look="3d"]) .gen-icon,
    :host([data-look="3d"]) .screen .status, :host([data-look="3d"]) .screen .status-ring { display:none; }
    /* 0.8.36 · two 3D views: «Сцена» (one picture of the homestead) and «Окремо» (a picture in every gauge). */
    :host([data-look="3d"][data-scene="scene"]) .sep3d, :host([data-look="3d"]:not([data-scene="scene"])) .scene3d { display:none; }
    .hud-track { fill:none; stroke:rgba(10,20,15,.4); stroke-width:4.6; stroke-linecap:round; }
    .hud-glow { fill:none; stroke-width:9.6; stroke-linecap:round; opacity:.9; }
    .hud-edge { fill:none; stroke:rgba(27,33,32,.5); stroke-width:6.4; stroke-linecap:round; }
    .hud-fill { fill:none; stroke-width:4.6; stroke-linecap:round; }
    :host([data-look="3d"][data-appearance="light"]:not([data-scene="scene"])) .hud-track { stroke:rgba(40,50,45,.22); }
    .hud-ring-bg { fill:rgba(10,20,15,.45); }
    .hud-ring, .hud-ring-glow { fill:none; stroke:#7dff9c; }
    .hud-ring { stroke-width:1.6; } .hud-ring-glow { stroke-width:3.5; opacity:.75; }
    .screen[data-status="fault"] :is(.hud-ring, .hud-ring-glow) { stroke:#ff5a4c; }
    .screen[data-status="missing"] :is(.hud-ring, .hud-ring-glow) { stroke:#9aa7a0; }
    /* 0.8.37 · .screen raises the weight above the olive palette rules, so both palettes get the same 3D sizes. */
    :host([data-look="3d"]) .screen .gauge .value { font-size:19px; }
    :host([data-look="3d"]) .screen .gauge .unit { font-size:8.5px; transform:translateY(1.5px); }
    :host([data-look="3d"]) .screen .gauge .scale { font-size:12px; }
    .under3d { pointer-events:none; }
    :host(:not([data-scene="scene"])) .under3d { display:none; }
    /* 0.8.37 · Battery time «⏱ 2г 45хв»: inside the dial above the charge, in 3D above the power figures. */
    .bat-time { transform:translate(var(--bt-shift, -17px), -29.5px); pointer-events:none; }
    :host([data-theme="technika"]) .bat-time { transform:translate(var(--bt-shift, -17px), 26.5px); }
    .bat-time[hidden] { display:none; }
    .bat-time text { font-size:9px; font-weight:700; fill:currentColor; }
    .bat-clock { fill:none; stroke:currentColor; stroke-width:1.1; stroke-linecap:round; transform:translateY(0); }
    .bat-time[data-dir="charge"] { color:#229d56; }
    .bat-time[data-dir="discharge"] { color:#d9822b; }
    :host([data-appearance="dark"]) .bat-time[data-dir="discharge"], :host([data-theme="technika"]) .bat-time[data-dir="discharge"] { color:#ffb056; }
    :host([data-appearance="dark"]) .bat-time[data-dir="charge"], :host([data-theme="technika"]) .bat-time[data-dir="charge"] { color:#57e389; }
    :host([data-look="3d"]) .bat-time { transform:translate(var(--bt-shift, -17px), 24px); }
    :host([data-look="3d"]) .bat-time[data-dir="discharge"] { color:#ffc078; }
    :host([data-look="3d"]) .bat-time[data-dir="charge"] { color:#8dffad; }
    .bat-time[data-dir="idle"] { color:#7d878c; }
    :host([data-appearance="dark"]) .bat-time[data-dir="idle"], :host([data-theme="technika"]) .bat-time[data-dir="idle"] { color:#aeb6b2; }
    :host([data-look="3d"]) .bat-time[data-dir="idle"] { color:#e2e8e4; }
    :host([data-look="3d"][data-scene="scene"]) .bat-time text { paint-order:stroke; stroke:rgba(0,0,0,.38); stroke-width:2px; stroke-linejoin:round; }
    /* 0.8.37 · No grid in 3D: a glowing red cross on the dotted grid line instead of the «Off grid» label. */
    :host([data-look="3d"]) .grid-outage .outage-legacy { display:none; }
    .outage-x path { fill:none; stroke-linecap:round; }
    .outage-x .ox-core { stroke:#ff3b30; stroke-width:2.6; }
    .outage-x .ox-glow { stroke:#ff2a1f; stroke-width:4.5; opacity:.8; }
    .outage-x .ox-pulse path { stroke:#ff4b3e; stroke-width:2.6; }
    .outage-x .ox-pulse { transform-box:fill-box; transform-origin:center; animation:ox-pulse 1.4s ease-out infinite; }
    .outage-x .ox-core { animation:ox-glow 1.4s ease-in-out infinite; }
    @keyframes ox-pulse { 0% { transform:scale(1); opacity:.75; } 100% { transform:scale(2.3); opacity:0; } }
    @keyframes ox-glow { 0%, 100% { stroke:#ff3b30; } 50% { stroke:#ffb0a8; } }
    :host([data-motion="off"]) .outage-x .ox-pulse { display:none; }
    :host([data-motion="off"]) .outage-x .ox-core { animation:none; }
    /* 0.8.37 · Beacon on the repair truck: only while there is no grid. */
    .beacon3d { display:none; pointer-events:none; }
    :host([data-grid-off]) .beacon3d { display:inline; }
    .bc-halo { fill:#ffae2b; opacity:.45; filter:url(#tehnika-3d-soft); }
    .bc-core { fill:#ffd36b; }
    .beacon3d { animation:bc-blink 1s steps(1) infinite; }
    @keyframes bc-blink { 0%, 55% { opacity:1; } 56%, 100% { opacity:.15; } }
    :host([data-motion="off"]) .beacon3d { animation:none; }
    /* The charge sits outside the arc, top-left of the battery gauge, so it never meets the power number. */
    [data-battery-reading] { pointer-events:none; user-select:none; -webkit-user-select:none; }
    [data-battery-reading][role="button"] { pointer-events:auto; cursor:pointer; touch-action:manipulation; -webkit-tap-highlight-color:transparent; }
    [data-battery-reading][data-pair] [data-soc] { font-size:14px; }
    [data-battery-reading][data-pair] [data-battery-volts] { font-size:11px; }
    [data-battery-reading][data-wide] [data-soc] { font-size:13px; }
    :host([data-look="3d"]) .reading-position { transform:translate(-44px, -26px); }
    :host([data-look="3d"]) [data-battery-reading] [data-soc] { font-size:11px; }
    :host([data-look="3d"]) [data-battery-reading][data-wide] [data-soc],
    :host([data-look="3d"]) [data-battery-reading] [data-battery-volts] { font-size:9.5px; }
    :host([data-look="3d"]) .parallel { fill:#eafff0; }
    /* On the scene the texts are light with a soft shadow, whatever the light / dark look of the card. */
    :host([data-look="3d"][data-scene="scene"]) .screen :is(.gauge .value, .gauge .unit, .gauge .scale, [data-battery-reading] .soc, .gauge .soc-side, .generator-status, .generator-amount, .generator .unit) {
      fill:#fff !important; paint-order:stroke; stroke:rgba(0,0,0,.38); stroke-width:2px; stroke-linejoin:round; }
    :host([data-look="3d"][data-scene="scene"]) .screen [data-battery-reading] .soc { fill:#9dffb8 !important; }
    :host([data-look="3d"][data-scene="scene"]) .screen[data-battery-flow="discharge"] [data-gauge="battery_power"] .value { fill:#ffc078 !important; }
    :host([data-look="3d"][data-scene="scene"]) .screen[data-battery-flow="charge"] [data-gauge="battery_power"] .value { fill:#8dffad !important; }
    :host([data-look="3d"][data-scene="scene"]) .screen[data-grid-flow="export"] [data-gauge="grid_power"] .value { fill:#8fd4ff !important; }
    :host([data-look="3d"][data-scene="scene"][data-night]) .screen text.top { fill:#e6eef8; }
    .pole-wire .wire-track { stroke:none !important; fill:none; }
    :host([data-look="3d"]) .status-text { fill:#7dff9c; }
    :host([data-look="3d"]) .screen[data-status="fault"] .status-text { fill:#ff6a5c; }
    .anim3d { pointer-events:none; }
    .gauge:not([data-active]) .anim3d, :host([data-motion="off"]) :is(.anim3d, .scene3d-anim) { display:none; }
    .a3-sun { fill:#fff3b0; opacity:.5; animation:a3-pulse 3s ease-in-out infinite; }
    :host([data-night]) .a3-day { display:none; }
    .a3-glint { fill:#fff; opacity:.4; animation:a3-glint 4.5s ease-in-out infinite; }
    .a3-flow { fill:none; stroke:#ffe66b; stroke-width:1.3; stroke-linecap:round; stroke-dasharray:2.5 7; filter:drop-shadow(0 0 1.2px #ffd23a); animation:a3-flow 1s linear infinite; }
    .screen[data-grid-flow="export"] .a3-flow { animation-direction:reverse; }
    .a3-led { fill:#8dffad; animation:a3-led 1.6s ease-in-out infinite; }
    .a3-smoke { fill:#d9dde0; opacity:0; transform-box:fill-box; transform-origin:center; animation:a3-smoke 3s ease-out infinite; }
    .a3-smoke.a3-dark { fill:#7d8389; }
    :host([data-motion="on"]) .gen3d { animation:a3-vib .14s steps(2) infinite; }
    @media (prefers-reduced-motion: reduce) { .anim3d, .scene3d-anim { display:none; } .gen3d { animation:none !important; } }
    @keyframes a3-pulse { 50% { opacity:.85; } }
    @keyframes a3-glint { 0% { transform:translateX(0); } 60%, 100% { transform:translateX(110px); } }
    @keyframes a3-flow { to { stroke-dashoffset:-9.5; } }
    @keyframes a3-led { 0%, 100% { opacity:.25; } 50% { opacity:1; } }
    @keyframes a3-smoke { 0% { transform:translate(0,0) scale(.45); opacity:0; } 15% { opacity:.7; } 100% { transform:translate(2.5px,-13px) scale(2.2); opacity:0; } }
    @keyframes a3-vib { 50% { transform:translate(.35px,-.3px); } }

    :host([data-direct-stale]) :is(.anim3d,.scene3d-anim,.beacon3d,.outage-x), :host([data-direct-paused]) :is(.anim3d,.scene3d-anim,.beacon3d,.outage-x){animation:none!important;visibility:hidden}
    :host([data-direct-paused]) *{animation-play-state:paused!important}
    .appearance-dialog {
      --ap-bg:#f3f5f1; --ap-ink:#25302c; --ap-muted:#4f5e56; --ap-field:#e4e9e1;
      --ap-edge:#a6b2a8; --ap-active:#435f4c; --ap-on:#fff;
      position:absolute; z-index:5; box-sizing:border-box; width:min(310px,calc(100% - 16px));
      padding:12px; max-height:calc(100dvh - 80px); overflow:auto; border:1px solid var(--ap-edge); border-radius:14px; background:var(--ap-bg); color:var(--ap-ink);
      color-scheme:light; font:400 14px/1.35 var(--lcd-font); box-shadow:0 12px 32px #0000004d; text-align:start;
    }
    .appearance-dialog * { box-sizing:border-box; }
    .ap-grid { display:grid; grid-template-columns:auto minmax(0,1fr); align-items:center; gap:8px 10px; }
    .ap-label { font-size:13px; font-weight:600; color:var(--ap-muted); white-space:nowrap; }
    .ap-seg { display:flex; gap:3px; padding:3px; border-radius:10px; background:var(--ap-field); }
    .ap-seg button {
      flex:1; display:flex; align-items:center; justify-content:center; gap:5px; min-width:0; min-height:38px; padding:4px 6px;
      border:0; border-radius:8px; background:transparent; color:var(--ap-ink); font:inherit; font-size:13px; cursor:pointer;
    }
    .ap-seg button[aria-pressed="true"] { background:var(--ap-active); color:var(--ap-on); font-weight:650; }
    .ap-seg svg { width:18px; height:18px; flex:none; fill:none; stroke:currentColor; stroke-width:2; stroke-linecap:round; stroke-linejoin:round; }
    .ap-swatches { display:flex; align-items:center; gap:10px; }
    .ap-swatches button {
      width:38px; height:38px; padding:0; border-radius:50%; border:3px solid var(--ap-bg); cursor:pointer;
      box-shadow:0 0 0 1px var(--ap-edge);
    }
    .ap-swatches button[aria-pressed="true"] { box-shadow:0 0 0 2px var(--ap-active); }
    .ap-swatches [data-visual-value="olive"] { background:#566b39; }
    .ap-swatches [data-visual-value="graphite"] { background:#42494d; }
    .ap-footer { display:flex; align-items:center; justify-content:space-between; gap:8px; margin-top:10px; padding-top:8px; border-top:1px solid var(--ap-edge); }
    .ap-footer p { margin:0; font-size:12px; color:var(--ap-muted); }
    .ap-footer button {
      min-height:36px; padding:6px 8px; border:0; background:transparent; color:var(--ap-ink); font:inherit; font-size:13px;
      text-decoration:underline; text-underline-offset:3px; cursor:pointer;
    }
    .ap-look { display:grid; grid-template-columns:2fr 1fr 1fr; position:relative; }
    .ap-look button[data-visual-value="auto"] { flex-direction:column; gap:3px; }
    .ap-auto { display:flex; align-items:center; gap:5px; line-height:1; }
    .ap-dots { display:flex; gap:4px; }
    .ap-dots i { width:5px; height:5px; border-radius:50%; background:currentColor; opacity:.3; }
    .ap-dots i[data-current] { opacity:1; }
    .ap-look button[data-visual-value="auto"][aria-pressed="false"] .ap-dots { display:none; }
    .ap-hint {
      position:absolute; left:3px; top:calc(100% + 5px); width:calc(50% - 4px); z-index:2; padding:4px 6px; border-radius:8px;
      border:1px solid var(--ap-active); background:var(--ap-bg); color:var(--ap-ink); font-size:12px; text-align:center; white-space:nowrap;
      opacity:0; transform:translateY(-3px); transition:opacity .35s, transform .35s; pointer-events:none;
    }
    .ap-hint[data-show] { opacity:1; transform:none; }
    .ap-flags { display:flex; gap:4px; }
    .ap-footer .ap-flag {
      display:grid; place-items:center; width:30px; height:24px; min-height:0; padding:0; border:1.5px solid transparent; border-radius:6px;
      background:transparent; opacity:.55; text-decoration:none;
    }
    .ap-footer .ap-flag[aria-pressed="true"] { border-color:var(--ap-active); opacity:1; }
    .ap-flag svg { display:block; width:20px; height:14px; border-radius:2px; }
    .appearance-dialog button:focus-visible { outline:2px solid var(--ap-active); outline-offset:2px; }
    :host([data-theme="technika"]) .appearance-dialog { --ap-bg:#e7ebdf; --ap-field:#dce3d0; --ap-active:#566b39; }
    :host([data-appearance="dark"]) .appearance-dialog { color-scheme:dark; --ap-bg:#24292b; --ap-ink:#e4e9e7; --ap-muted:#b4c0ba; --ap-field:#333c38; --ap-edge:#64746b; --ap-active:#a8c18f; --ap-on:#182114; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .appearance-dialog { --ap-bg:#282d25; --ap-field:#383f2e; --ap-edge:#707d5b; --ap-active:#b6c98a; }
    :host([data-theme="technika"][data-palette="graphite"]) .screen { background:#e5e7e6; box-shadow:inset 0 0 0 1px var(--technika-frame-edge); }
    :host([data-theme="technika"][data-palette="graphite"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#f3f5f3; }
    :host([data-theme="technika"][data-palette="graphite"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#e1e6e2; }
    :host([data-theme="technika"][data-palette="graphite"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#b7c2b9; }
    :host([data-theme="technika"][data-palette="graphite"]) .track { stroke:#a6b0a8; }
    :host([data-theme="technika"][data-palette="graphite"]) .settings,
:host([data-theme="technika"][data-palette="graphite"]) .appearance-dialog { --ap-bg:#e9edeb; --ap-field:#dce3de; --ap-active:#486554; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen { background:#232729; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) { --dark-header:linear-gradient(180deg,#3c4643,#303a37); --dark-tile:#303a35; --dark-field:#252d29; --dark-plot:#242d28; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#434e46; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#343e38; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#29312d; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .track { stroke:#303732; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .settings,
:host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .appearance-dialog { --ap-bg:#252b29; --ap-field:#343d37; --ap-active:#afc598; }
    /* ── Meaning colours (0.8.13): charge / discharge, export, battery level ───────────────── */
    :host([data-theme="technika"]) {
      --lcd-font:var(--ha-font-family-body, Roboto, "Noto Sans", "Segoe UI", Arial, sans-serif);
      --sem-charge:#2f6e1f; --sem-discharge:#9a4f15; --sem-export:#22617f; --sem-low:#b3261e; --sem-mid:#9a4f15;
      --flow-charge:#4f8a35; --flow-charge-edge:#3e6e29; --flow-charge-body:#c9e8a8;
      --flow-discharge:#b46d2c; --flow-discharge-edge:#8a521f; --flow-discharge-body:#f4cf9f;
      --flow-export:#2f7394; --flow-export-edge:#245a75; --flow-export-body:#c3e4f3;
    }
    :host([data-theme="technika"][data-appearance="dark"]) {
      --sem-charge:#bfe895; --sem-discharge:#f5bb72; --sem-export:#95d3ea; --sem-low:#ff9d8f; --sem-mid:#f5bb72;
      --flow-charge:#b9e58f; --flow-charge-edge:#4b7a33; --flow-charge-body:#e2f6cd;
      --flow-discharge:#f2b46a; --flow-discharge-edge:#8a521f; --flow-discharge-body:#fbe2bf;
      --flow-export:#8fd0e8; --flow-export-edge:#2d6a80; --flow-export-body:#dbf2fb;
    }

    /* ── ТЕХНіКА · Графіт: a full steel palette, not olive on grey ─────────────────────────── */
    :host([data-theme="technika"][data-palette="graphite"]) {
      --technika-frame:#26292c; --technika-frame-edge:#4d5359;
      --flow:#56697a; --flow-edge:#46586a; --flow-body:#b8c8d5;
    }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen { background:#e4e7e9; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .top,
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .value { fill:#20262b; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .scale,
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .unit { fill:#4a535a; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .soc,
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .soc-side { fill:#2c4a5e; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .track { stroke:#a7afb5; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .status { stroke:#46525c; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .status-ring { stroke:#dbe3e8; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .generator { color:#4a5560; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(1) { stop-color:#f5f6f7; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(2) { stop-color:#e3e7ea; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-face stop:nth-child(3) { stop-color:#b8c0c6; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#7e8890; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#555f67; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#333b42; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(1) { stop-color:#f7f8f9; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(2) { stop-color:#d9dee2; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-icon-light stop:nth-child(3) { stop-color:#aab3ba; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(1) { stop-color:#9aa3aa; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(2) { stop-color:#737d85; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(3) { stop-color:#535c64; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-gear stop:nth-child(4) { stop-color:#3b434a; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(1) { stop-color:#6e7a84; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(2) { stop-color:#4b555e; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-status stop:nth-child(3) { stop-color:#323a41; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-power stop:nth-child(1) { stop-color:#5d7486; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-power stop:nth-child(2) { stop-color:#7f97a8; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-power stop:nth-child(3) { stop-color:#c49a45; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) #tehnika-technika-power stop:nth-child(4) { stop-color:#c8703a; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#3e4929" i] { stroke:#343c43; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#394927" i] { stroke:#2f363c; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [fill="#394927" i],
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [fill="#1c3a2f" i] { fill:#2f363c; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#1c3a2f" i] { stroke:#2f363c; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [fill="#486f59" i] { fill:#5b6770; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [fill="#f1f3d4" i] { fill:#f4f6f8; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#e6ebc9" i],
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#f5f8df" i],
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#f3f5dc" i] { stroke:#f2f4f6; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#c3d9cc" i],
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#d3e2cd" i],
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#d2e6d3" i] { stroke:#cfd8de; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#223d33" i] { stroke:#2a3238; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .screen [stroke="#d5dfb4" i] { stroke:#dfe5e9; }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .settings {
      --lcd-ink:#222a30; --lcd-line:#6e7c86; --lcd-field:#f4f6f7; --lcd-dark:#2e3b45; --lcd-button:#ffffff70;
      --lcd-hover:#cfd8de; --lcd-hint:#3d4850; --lcd-focus:#5b4a1a;
      --lcd-adjust-surface:#e3e8eb; --lcd-adjust-edge:#7b8992; --lcd-adjust-button:#eef2f4;
    }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .settings-header { background:linear-gradient(180deg,#c3cdd4,#e2e7ea); }
    :host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .settings-button[data-settings-button="apply"]:enabled { background:#3b4f5e; }
:host([data-theme="technika"][data-palette="graphite"]:not([data-appearance="dark"])) .details-header { background:linear-gradient(180deg,#eef1f3,#cfd7dd); }

    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) {
      --dark-track:#353c41; --dark-display-ink:#eef2f4; --dark-value:#f2f5f7; --dark-unit:#c4ccd1; --dark-soc:#bcd9ee;
      --dark-status:#f4f8fa; --dark-status-edge:#8797a3;
      --flow:#a9bccb; --flow-edge:#4b5b68; --flow-body:#d6e3ec;
      --dark-header:linear-gradient(180deg,#3c4449,#30373c); --dark-divider:#7d8a93; --dark-tile:#2f363b; --dark-edge:#75828b;
      --dark-ink:#e6eaed; --dark-control-ink:#eef1f3; --dark-muted:#b9c2c8; --dark-field:#23292d; --dark-field-edge:#8f9aa2;
      --dark-hover:#3d464c; --dark-mark:#cfe0ec; --dark-apply:#3d4f5c; --dark-plot:#262c30; --dark-rule:#3f484e;
      --dark-zero:#7f8a91; --dark-trace:#c7d6e0;
    }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen { background:#1d2124; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .settings,
:host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .generator { color:#cfd8de; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .gauge > circle.technika-only { stroke:#88949c; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .status-ring { stroke:#dfe8ee; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(1) { stop-color:#424a50; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(2) { stop-color:#343b40; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-face stop:nth-child(3) { stop-color:#282e32; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#c3cbd1; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#98a2aa; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#6c767e; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(1) { stop-color:#e8ecef; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(2) { stop-color:#bcc4ca; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-icon-light stop:nth-child(3) { stop-color:#8d969d; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(1) { stop-color:#c4ccd2; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(2) { stop-color:#a7b1b8; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(3) { stop-color:#858f97; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-gear stop:nth-child(4) { stop-color:#66707a; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(1) { stop-color:#56626c; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(2) { stop-color:#3b454d; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-status stop:nth-child(3) { stop-color:#262d33; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-power stop:nth-child(1) { stop-color:#7f9bb0; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-power stop:nth-child(2) { stop-color:#a3b6c4; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-power stop:nth-child(3) { stop-color:#d6ae5a; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) #tehnika-technika-power stop:nth-child(4) { stop-color:#d98450; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#3e4929" i] { stroke:#c3ccd2; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#e6ebc9" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#f5f8df" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#f3f5dc" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#eaf2d1" i] { stroke:#eef2f4; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#c3d9cc" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#d3e2cd" i] { stroke:#d4dbe0; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#394927" i] { stroke:#2a3238; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [fill="#486f59" i] { fill:#7b8791; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [fill="#f1f3d4" i] { fill:#e9edf0; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [fill="#394927" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [fill="#2c4538" i],
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .battery-bolt { fill:#2a3238; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#748451" i] { stroke:#8d9aa3; }
    :host([data-theme="technika"][data-palette="graphite"][data-appearance="dark"]) .screen [stroke="#bdc894" i] { stroke:#c3ccd2; }

    /* ── Олива · «Контрастна» (0.8.13): deeper olive icons, darker and bolder numbers, clearer scale ── */
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .value,
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .top { fill:#141a0e; }
    :host([data-theme="technika"][data-palette="olive"]) .value { font-weight:800; font-size:15.7px; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .scale,
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .unit { fill:#333a23; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .track { stroke:#9aa27f; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) .status { stroke:#2f3d1f; stroke-width:2.2; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#5d6b3a; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#3f4c26; }
    :host([data-theme="technika"][data-palette="olive"]:not([data-appearance="dark"])) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#26301a; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .value,
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .top { fill:#ffffff; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .scale,
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .unit { fill:#e1e6cf; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) .track { stroke:#262a24; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(1) { stop-color:#d3dca5; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(2) { stop-color:#aab679; }
    :host([data-theme="technika"][data-palette="olive"][data-appearance="dark"]) #tehnika-technika-icon-dark stop:nth-child(3) { stop-color:#7c8a51; }

    /* Meaning colours: ТЕХНіКА only (КЛАСіК repeats the original tehnika screen). They come last so every palette shows them. */
    :host([data-theme="technika"]) .screen[data-battery-flow="charge"] [data-gauge="battery_power"] .value { fill:var(--sem-charge); }
    :host([data-theme="technika"]) .screen[data-battery-flow="discharge"] [data-gauge="battery_power"] .value { fill:var(--sem-discharge); }
    :host([data-theme="technika"]) .screen[data-grid-flow="export"] [data-gauge="grid_power"] .value { fill:var(--sem-export); }
    :host([data-theme="technika"]) .screen [data-battery-reading] .soc[data-level="low"],:host([data-theme="technika"]) .screen .gauge .soc-side[data-level="low"] { fill:var(--soc-low); }
    :host([data-theme="technika"]) .screen [data-battery-reading] .soc[data-level="mid"],:host([data-theme="technika"]) .screen .gauge .soc-side[data-level="mid"] { fill:var(--soc-mid); }
    :host([data-theme="technika"]) .screen[data-battery-flow="charge"] .wire[data-wire="battery"] { --flow:var(--flow-charge); --flow-edge:var(--flow-charge-edge); --flow-body:var(--flow-charge-body); }
    :host([data-theme="technika"]) .screen[data-battery-flow="discharge"] .wire[data-wire="battery"] { --flow:var(--flow-discharge); --flow-edge:var(--flow-discharge-edge); --flow-body:var(--flow-discharge-body); }
    :host([data-theme="technika"]) .screen[data-grid-flow="export"] .wire[data-wire="grid"] { --flow:var(--flow-export); --flow-edge:var(--flow-export-edge); --flow-body:var(--flow-export-body); }
    /* 0.8.31 · particle colour follows how many particles run on the line: 1 — no glow, 2 green, 3 yellow, 4 red (same rule on all four lines). */
    :host([data-theme="technika"]) .flow-layer .flow-core { stroke:var(--flow-edge); stroke-width:.6; }
    :host([data-theme="technika"]) .flow-layer[data-level="1"] :is(.particle-halo, .flow-glow-halo, .flow-tail-glow, .flow-spark) { display:none; }
    :host([data-theme="technika"]) .flow-layer[data-level="2"] { --flow:#2fbf6a; --flow-edge:#2fbf6a; }
    :host([data-theme="technika"]) .flow-layer[data-level="3"] { --flow:#f2b632; --flow-edge:#f2b632; }
    :host([data-theme="technika"]) .flow-layer[data-level="4"] { --flow:#e5392b; --flow-edge:#e5392b; }

    /* ── Smooth change between themes and looks ─────────────────────────────────────────────── */
    @media (prefers-reduced-motion:no-preference) {
      :host([data-theme="technika"]) ha-card,:host([data-theme="technika"]) .screen,:host([data-theme="technika"]) .settings,
:host([data-theme="technika"]) .screen text,:host([data-theme="technika"]) .screen path,:host([data-theme="technika"]) .screen circle,
      :host([data-theme="technika"]) .screen rect,:host([data-theme="technika"]) .screen stop {
        transition:fill .35s ease,stroke .35s ease,stop-color .35s ease;
      }
    }

    /* ── 0.8.29 · gauge windows (same layout as the editor) ── */
    
:host([data-editor-preview]) [data-generator] .hit { pointer-events:none; }
.details-screen .details-history-toggle[aria-pressed="true"] { background:var(--details-ink); color:#0d2340; }
:host([data-theme="technika"]:not([data-appearance="dark"])) .details-screen .details-history-toggle[aria-pressed="true"] { color:#f6faf3; }
    /* Editor preview: the main screen without T, clock, weekday and gear; the editor draws its own rings on top. */
:host([data-editor-preview]) .screen { pointer-events:none; }
  `;
    window.LcdArt = { styles, markup: () => `<style>${styles}</style><ha-card>
        <svg class="screen" data-status="missing" viewBox="0 0 400 268" aria-label="Головний екран ТЕХНіКА" data-i18n-aria="Головний екран ТЕХНіКА">
          <defs>
            <linearGradient id="tehnika-lcd-arc" gradientUnits="userSpaceOnUse" x1="-43" y1="12" x2="37" y2="20">
              <stop offset="0" stop-color="#3adb36"/><stop offset=".24" stop-color="#26a73b"/>
              <stop offset=".48" stop-color="#6e9133"/><stop offset=".66" stop-color="#a89131"/>
              <stop offset=".83" stop-color="#ca7825"/><stop offset="1" stop-color="#bc3e2b"/>
            </linearGradient>
            ${technikaDefinitions}
            <linearGradient id="tehnika-t-fill" x1="0" y1="0" x2=".3" y2="1"><stop offset="0"/><stop offset="1"/></linearGradient>
            <linearGradient id="tehnika-technika-power-light" gradientUnits="userSpaceOnUse" x1="-43" y1="12" x2="37" y2="20">
              <stop offset="0" stop-color="#4cbf2f"/><stop offset=".25" stop-color="#9fcf1f"/><stop offset=".5" stop-color="#ffc20e"/><stop offset=".75" stop-color="#ff8a1a"/><stop offset="1" stop-color="#e5392b"/>
            </linearGradient>
            <linearGradient id="tehnika-technika-power-dark" gradientUnits="userSpaceOnUse" x1="-43" y1="12" x2="37" y2="20">
              <stop offset="0" stop-color="#5ad13a"/><stop offset=".25" stop-color="#b0dc28"/><stop offset=".5" stop-color="#ffcc1f"/><stop offset=".75" stop-color="#ff9426"/><stop offset="1" stop-color="#ef4a36"/>
            </linearGradient>
            <radialGradient id="tehnika-technika-gloss" gradientUnits="userSpaceOnUse" cx="0" cy="0" r="45.2">
              <stop offset=".8142" stop-color="#000" stop-opacity=".18"/><stop offset=".8978" stop-color="#fff" stop-opacity="0"/>
              <stop offset=".9628" stop-color="#fff" stop-opacity=".32"/><stop offset="1" stop-color="#fff" stop-opacity="0"/>
            </radialGradient>
            <clipPath id="tehnika-bat-clip"><rect x="-18.4" y="-7.4" width="34.8" height="15.8" rx="2.2"/></clipPath>
            <linearGradient id="tehnika-bat-ok" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#6fd64a"/><stop offset=".45" stop-color="#4cbf2f"/><stop offset="1" stop-color="#2f8f1f"/></linearGradient>
            <linearGradient id="tehnika-bat-mid" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ffd84a"/><stop offset=".45" stop-color="#ffc20e"/><stop offset="1" stop-color="#c99400"/></linearGradient>
            <linearGradient id="tehnika-bat-low" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff6a55"/><stop offset=".45" stop-color="#e5392b"/><stop offset="1" stop-color="#a8231a"/></linearGradient>
            <linearGradient id="tehnika-classic-power" gradientUnits="userSpaceOnUse" x1="-38" y1="0" x2="38" y2="0">
              <stop offset="0" stop-color="#3ccf4e"/><stop offset=".45" stop-color="#b5e03a"/><stop offset=".65" stop-color="#ffd43b"/><stop offset=".82" stop-color="#ff9a2e"/><stop offset="1" stop-color="#ff3b30"/>
            </linearGradient>
            <linearGradient id="tehnika-t-shine" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".45"/><stop offset="1" stop-color="#fff" stop-opacity="0"/></linearGradient>
            <filter id="tehnika-t-glow" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="1.4"/></filter>
            <linearGradient id="tehnika-3d-hud" gradientUnits="userSpaceOnUse" x1="-41" y1="0" x2="41" y2="0">
              <stop offset="0" stop-color="#1fff6a"/><stop offset=".5" stop-color="#ffe01a"/><stop offset="1" stop-color="#ff2d2d"/>
            </linearGradient>
            <filter id="tehnika-3d-glow" filterUnits="userSpaceOnUse" x="-70" y="-70" width="140" height="140"><feGaussianBlur stdDeviation="1.5"/></filter>
            <filter id="tehnika-3d-ring-glow" filterUnits="userSpaceOnUse" x="150" y="90" width="104" height="104"><feGaussianBlur stdDeviation="1.6"/></filter>
            <filter id="tehnika-3d-soft" filterUnits="userSpaceOnUse" x="-400" y="-400" width="1200" height="1100"><feGaussianBlur stdDeviation="1.1"/></filter>
            <radialGradient id="tehnika-3d-under"><stop offset="0" stop-color="#000" stop-opacity=".48"/><stop offset=".55" stop-color="#000" stop-opacity=".3"/><stop offset="1" stop-color="#000" stop-opacity="0"/></radialGradient>
          </defs>
          <g class="look3d-only scene3d" aria-hidden="true">
            <image class="scene3d-bg" x="0" y="0" width="400" height="268" preserveAspectRatio="xMidYMid slice" data-scene3d/>
            ${poleWires("pole_scene_", sceneGridWires, scenePoint, .7)}
            <g class="scene3d-anim">${smoke3d(...scenePoint(1328, 668).map(n => n.toFixed(1)), false)}</g>
            ${beacon3d(scenePoint(1257, 390), .95)}
          </g>
          <g transform="translate(25 24)" class="appearance-trigger" role="button" tabindex="0" aria-haspopup="dialog" aria-expanded="false" aria-controls="appearance-dialog" ${textAttributes(pair("Card appearance", "Оформлення картки"), "label")} aria-label="Оформлення картки" data-open-appearance>
            <title ${textAttributes(pair("Card appearance", "Оформлення картки"))}>Оформлення картки</title>
            <rect class="hit" x="-22" y="-22" width="44" height="44" rx="6" fill="transparent"/>
            <g class="classic-only" aria-hidden="true">
              <circle class="t-ring-line" r="14.5" fill="none" stroke-width="2.4"/>
              <circle class="t-ring-line t-ring-inner" r="11" fill="none" stroke-width=".8" opacity=".5"/>
              <path class="t-ring-letter" d="M-5.3-5H5.3M0-5V6.6" fill="none" stroke-width="2.8" stroke-linecap="square"/>
            </g>
            <g class="technika-only" aria-hidden="true">
              <circle class="t-update-ring" r="18" fill="none" stroke-width="2"/>
              <circle class="t-glow" r="15" fill="none" stroke-width="2.4" filter="url(#tehnika-t-glow)"/>
              <circle class="t-fill" r="14.5" fill="url(#tehnika-t-fill)" stroke-width="1.3"/>
              <circle class="t-inner" r="11" fill="none" stroke-width=".7" opacity=".4"/>
              <path d="M-11-3.5C-9.5-10.5-4.5-12.6 0-12.6S9.5-10.5 11-3.5C5-6-5-6-11-3.5Z" fill="url(#tehnika-t-shine)"/>
              <path class="t-letter-light" d="M-5.3-5H5.3M0-5V6.6" fill="none" stroke-width="2.8" stroke-linecap="square"/>
            </g>
          </g>
          <g data-clock-tap="">
            <rect x="96" y="4" width="194" height="31" fill="transparent"/>
            <text class="top" x="193" y="25" text-anchor="middle" data-clock="">--/--/---- --:--:--</text>
          </g>
          <text class="top" x="340" y="25" text-anchor="end" data-weekday=""></text>
          <g transform="translate(373 24)" fill="#171b1b" role="button" tabindex="0" aria-label="Налаштування інвертора" ${textAttributes(pair("Inverter settings", "Налаштування інвертора"), "label")} data-gear="">
            <title ${textAttributes(pair("Inverter settings", "Налаштування інвертора"))}>Налаштування інвертора</title>
            <rect class="hit" x="-22" y="-22" width="44" height="44" rx="6" fill-opacity="0"/>
            <g class="classic-only">${gearIcon}</g>
            <g class="technika-only" aria-hidden="true">${technikaGear(false)}${technikaGear(true)}</g>
          </g>
          ${wireLayout.map(wire).join("")}
          <circle class="status" cx="202" cy="142" r="25" fill="${screenWhite}"/>
          <circle class="technika-only status-ring" cx="202" cy="142" r="21.75" fill="none" stroke="#719482" stroke-width=".7" aria-hidden="true"/>
          <g class="look3d-only ring3d" aria-hidden="true">
            <circle class="hud-ring-bg" cx="202" cy="142" r="24"/>
            <circle class="hud-ring-glow" cx="202" cy="142" r="24" filter="url(#tehnika-3d-ring-glow)"/>
            <circle class="hud-ring" cx="202" cy="142" r="24"/>
          </g>
          <text class="parallel" x="202" y="135" data-parallel=""></text>
          <text class="status-text" x="202" y="148" data-status-label="">—</text>

          ${gaugeLayout.map(gauge).join("")}
          
        </svg>
        
        
        
        <div class="appearance-dialog" id="appearance-dialog" role="dialog" aria-labelledby="appearance-title" hidden></div>
        
      </ha-card>`, gaugeLayout, wireLayout, poleWireNames, arc, arc3d, asset3d, picture3d };
})();
