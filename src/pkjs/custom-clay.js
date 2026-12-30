module.exports = function(minified) {
  var clayConfig = this;

  function ditherRank16(x, y) {
    var h = (x * 4398 + y * 383) & 0xFFFF;
    return ((h * 53) & 0xFFFF) >>> 12;
  }

  var penumbraPatternCache = {};
  var penumbraCacheHex = null;

  function getPenumbraPattern(ctx, cssHex, thresh) {
    if (penumbraCacheHex !== cssHex) {
      penumbraPatternCache = {};
      penumbraCacheHex = cssHex;
    }
    if (!penumbraPatternCache[thresh]) {
      var n = parseInt(cssHex.replace('#', ''), 16);
      var cr = (n >> 16) & 255, cg = (n >> 8) & 255, cb = n & 255;
      var pc = document.createElement('canvas');
      pc.width = 260; pc.height = 260;
      var pctx = pc.getContext('2d');
      var img = pctx.createImageData(260, 260);
      var data = img.data;
      for (var y = 0; y < 260; y++) {
        for (var x = 0; x < 260; x++) {
          if (ditherRank16(x, y) < thresh) {
            var idx = (y * 260 + x) * 4;
            data[idx] = cr; data[idx + 1] = cg; data[idx + 2] = cb; data[idx + 3] = 255;
          }
        }
      }
      pctx.putImageData(img, 0, 0);
      penumbraPatternCache[thresh] = ctx.createPattern(pc, 'no-repeat');
    }
    return penumbraPatternCache[thresh];
  }

  var PENUMBRA_THRESH = [4, 8, 12];

  function drawSoftShadowRings(ctx, dx, dy, div, minStep, maxStep, color, drawFn) {
    var len = Math.sqrt(dx * dx + dy * dy);
    if (len <= 0.05) { return; }
    var step = clamp(len / div, minStep, maxStep);
    var ux = (dx / len) * step;
    var uy = (dy / len) * step;
    var r;
    for (r = 3; r >= 1; r--) {
      drawFn(dx + ux * r, dy + uy * r, getPenumbraPattern(ctx, color, PENUMBRA_THRESH[3 - r]));
    }
  }

  var PRESETS = {
    washi: {
      BackgroundColor:   0xFFFFFF,
      ShadowColor:       0xAAAAAA,
      FoldLitColor:      0xFFFFFF,
      FoldShadowColor:   0xAAAAAA,
      ActiveLitColor:    0xAAAAFF,
      ActiveShadowColor: 0x5555AA,
      HourLitColor:      0xFF5555,
      HourShadowColor:   0xAA0000,
      CreaseColor:       0x000055,
      AccentColor:       0xAA0000
    },
    jade: {
      BackgroundColor:   0x000000,
      ShadowColor:       0x005555,
      FoldLitColor:      0x005555,
      FoldShadowColor:   0x005500,
      ActiveLitColor:    0x55FFFF,
      ActiveShadowColor: 0x00AAAA,
      HourLitColor:      0xFFFF55,
      HourShadowColor:   0xFFAA00,
      CreaseColor:       0x000000,
      AccentColor:       0xFFAA00
    },
    terracotta: {
      BackgroundColor:   0xFFFFAA,
      ShadowColor:       0xAAAA55,
      FoldLitColor:      0xFFFFAA,
      FoldShadowColor:   0xAAAA55,
      ActiveLitColor:    0xFFAA55,
      ActiveShadowColor: 0xAA5555,
      HourLitColor:      0x00AAAA,
      HourShadowColor:   0x005555,
      CreaseColor:       0x550000,
      AccentColor:       0x005555
    }
  };

  var DIGITS = [
    [[-3, -8, 3, -8], [3, -8, 5, -5], [5, -5, 5, 5], [5, 5, 3, 8],
     [3, 8, -3, 8], [-3, 8, -5, 5], [-5, 5, -5, -5], [-5, -5, -3, -8]],
    [[-3, -5, 1, -8], [1, -8, 1, 8], [-3, 8, 4, 8]],
    [[-5, -5, -2, -8], [-2, -8, 2, -8], [2, -8, 5, -5],
     [5, -5, 5, -2], [5, -2, -5, 8], [-5, 8, 5, 8]],
    [[-5, -6, -2, -8], [-2, -8, 2, -8], [2, -8, 5, -5], [5, -5, 5, -2],
     [5, -2, 2, 0], [-1, 0, 2, 0], [2, 0, 5, 2], [5, 2, 5, 5],
     [5, 5, 2, 8], [2, 8, -2, 8], [-2, 8, -5, 6]],
    [[3, 8, 3, -8], [3, -8, -5, 3], [-5, 3, 5, 3]],
    [[5, -8, -4, -8], [-4, -8, -4, 0], [-4, 0, 2, 0], [2, 0, 5, 2],
     [5, 2, 5, 5], [5, 5, 2, 8], [2, 8, -2, 8], [-2, 8, -5, 6]],
    [[4, -7, 1, -8], [1, -8, -2, -8], [-2, -8, -5, -4], [-5, -4, -5, 5],
     [-5, 5, -2, 8], [-2, 8, 2, 8], [2, 8, 5, 5], [5, 5, 5, 2],
     [5, 2, 2, 0], [2, 0, -5, 0]],
    [[-5, -8, 5, -8], [5, -8, -1, 8]],
    [[-2, -8, 2, -8], [2, -8, 5, -5], [5, -5, 5, -2], [5, -2, 2, 0],
     [2, 0, -2, 0], [-2, 0, -5, -2], [-5, -2, -5, -5], [-5, -5, -2, -8],
     [-2, 0, -5, 2], [-5, 2, -5, 5], [-5, 5, -2, 8], [-2, 8, 2, 8],
     [2, 8, 5, 5], [5, 5, 5, 2], [5, 2, 2, 0]],
    [[-4, 7, -1, 8], [-1, 8, 2, 8], [2, 8, 5, 4], [5, 4, 5, -5],
     [5, -5, 2, -8], [2, -8, -2, -8], [-2, -8, -5, -5], [-5, -5, -5, -2],
     [-5, -2, -2, 0], [-2, 0, 5, 0]]
  ];

  // Keep in sync with src/c/origami_render.c
  var ENV_D = 92;
  var ENV_WING_Y = 38;
  var ENV_TAIL_END_Y = 2 * ENV_WING_Y - ENV_D; // -16 (lands flush on wings at :59)
  var PAPER_H_PX = 6;
  var MAX_SHADOW_PX = 22;
  var SIN_ALT_DAY = 0.104528;      // sin(+6.0 deg)
  var SIN_ALT_LOW = -0.026177;     // sin(-1.5 deg)
  var SIN_ALT_TWILIGHT = -0.139173;// sin(-8.0 deg)

  function intToCssHex(val, fallback) {
    var num = (typeof val === 'number') ? val : parseInt(String(val).replace(/^#|^0x/i, ''), 16);
    if (isNaN(num)) { num = fallback; }
    var hex = (num & 0xFFFFFF).toString(16);
    while (hex.length < 6) { hex = '0' + hex; }
    return '#' + hex.toUpperCase();
  }

  function dimHex(hex, steps, keepHue) {
    if (steps <= 0) { return hex; }
    var s = hex.replace('#', '');
    var cr = Math.round(parseInt(s.slice(0, 2), 16) / 85);
    var cg = Math.round(parseInt(s.slice(2, 4), 16) / 85);
    var cb = Math.round(parseInt(s.slice(4, 6), 16) / 85);
    var r = Math.max(0, cr - steps);
    var g = Math.max(0, cg - steps);
    var b = Math.max(0, cb - steps);
    if (keepHue && (r + g + b) === 0 && (cr + cg + cb) > 0) {
      var mx = Math.max(cr, Math.max(cg, cb));
      if (cr === mx) { r = 1; }
      if (cg === mx) { g = 1; }
      if (cb === mx) { b = 1; }
    }
    var to2 = function(v) {
      var h = (v * 85).toString(16).toUpperCase();
      return h.length < 2 ? ('0' + h) : h;
    };
    return '#' + to2(r) + to2(g) + to2(b);
  }

  function hexBrightness(hex) {
    var s = hex.replace('#', '');
    return Math.round(parseInt(s.slice(0, 2), 16) / 85) +
           Math.round(parseInt(s.slice(2, 4), 16) / 85) +
           Math.round(parseInt(s.slice(4, 6), 16) / 85);
  }

  function easeInOut(t) {
    if (t < 0) { t = 0; }
    if (t > 1) { t = 1; }
    if (t < 0.5) { return 4 * t * t * t; }
    var u = 1 - t;
    return 1 - 4 * u * u * u;
  }

  function lerp(a, b, t) { return a + (b - a) * t; }
  function clamp(v, lo, hi) { return v < lo ? lo : (v > hi ? hi : v); }

  function normRad(a) {
    var tau = Math.PI * 2;
    var m = a % tau;
    return m < 0 ? m + tau : m;
  }

  function lerpAngle(a, b, t) {
    var diff = b - a;
    if (diff < -Math.PI) { diff += Math.PI * 2; }
    if (diff > Math.PI) { diff -= Math.PI * 2; }
    return normRad(a + diff * t);
  }

  function polar(cx, cy, clockAngleRad, r) {
    return { x: cx + r * Math.sin(clockAngleRad), y: cy - r * Math.cos(clockAngleRad) };
  }

  function xformPt(p, cx, cy, sinA, cosA, scale) {
    var sx = p.x * scale;
    var sy = p.y * scale;
    return { x: cx + sx * cosA - sy * sinA, y: cy + sx * sinA + sy * cosA };
  }

  function sideDot(p, mid, n) {
    return (p.x - mid.x) * n.x + (p.y - mid.y) * n.y;
  }

  function reflectPt(p, mid, n, nLenSq) {
    if (nLenSq <= 0) { return p; }
    var k = (2 * sideDot(p, mid, n)) / nLenSq;
    return { x: p.x - k * n.x, y: p.y - k * n.y };
  }

  function foldPoly(poly, mid, n) {
    var keep = [];
    var rawFold = [];
    var i;
    if (poly.length < 3) { return { keep: [], fold: [] }; }
    var nLenSq = n.x * n.x + n.y * n.y;
    if (nLenSq <= 0) { return { keep: poly.slice(), fold: [] }; }
    for (i = 0; i < poly.length; i++) {
      var a = poly[i];
      var b = poly[(i + 1) % poly.length];
      var da = sideDot(a, mid, n);
      var db = sideDot(b, mid, n);
      var aIn = (da >= 0);
      var bIn = (db >= 0);
      if (aIn) { keep.push(a); } else { rawFold.push(a); }
      if (aIn !== bIn) {
        var frac = da / (da - db);
        var hit = { x: a.x + (b.x - a.x) * frac, y: a.y + (b.y - a.y) * frac };
        keep.push(hit);
        rawFold.push(hit);
      }
    }
    var fold = [];
    if (rawFold.length >= 3) {
      for (i = 0; i < rawFold.length; i++) {
        fold.push(reflectPt(rawFold[i], mid, n, nLenSq));
      }
    }
    return { keep: keep, fold: fold };
  }

  function stageCrease(stage, foldMin) {
    var start = (stage === 1) ? 0 : 20;
    var t = clamp((foldMin - start) / 20, 0, 1);
    if (t <= 0) { return null; }
    var sideX = (stage === 1) ? ENV_D : -ENV_D;
    var p0 = { x: sideX, y: 0 };
    var pt = { x: lerp(sideX, 0, t), y: lerp(0, ENV_WING_Y, t) };
    return { mid: { x: (p0.x + pt.x) / 2, y: (p0.y + pt.y) / 2 }, n: { x: pt.x - p0.x, y: pt.y - p0.y } };
  }

  function computeFoldLayers(foldMin) {
    var capY = -ENV_D + 30;
    var init = {
      poly: [{ x: 0, y: -ENV_D }, { x: ENV_D, y: 0 }, { x: 0, y: ENV_D }, { x: -ENV_D, y: 0 }],
      capL: [{ x: 0, y: -ENV_D }, { x: -30, y: capY }, { x: 0, y: capY }],
      capR: [{ x: 0, y: -ENV_D }, { x: 0, y: capY }, { x: 30, y: capY }]
    };

    var after1 = init;
    var wingR = { poly: [], capL: [], capR: [] };
    var c1 = stageCrease(1, foldMin);
    if (c1) {
      var rP = foldPoly(init.poly, c1.mid, c1.n);
      var rR = foldPoly(init.capR, c1.mid, c1.n);
      after1 = { poly: rP.keep, capL: init.capL, capR: rR.keep };
      wingR = { poly: rP.fold, capL: [], capR: rR.fold };
    }

    var after2 = after1;
    var wingL = { poly: [], capL: [], capR: [] };
    var c2 = stageCrease(2, foldMin);
    if (c2) {
      var lP = foldPoly(after1.poly, c2.mid, c2.n);
      var lL = foldPoly(after1.capL, c2.mid, c2.n);
      after2 = { poly: lP.keep, capL: lL.keep, capR: after1.capR };
      wingL = { poly: lP.fold, capL: lL.fold, capR: [] };
    }

    var base = after2;
    var tailBase = [];
    var t3 = clamp((foldMin - 40) / 19, 0, 1);
    if (t3 > 0) {
      var creaseY = (ENV_D + lerp(ENV_D, ENV_TAIL_END_Y, t3)) / 2;
      var rb = foldPoly(after2.poly, { x: 0, y: creaseY }, { x: 0, y: -1 });
      base = { poly: rb.keep, capL: after2.capL, capR: after2.capR };
      tailBase = rb.fold;
    }
    return { base: base, wingR: wingR, wingL: wingL, tailBase: tailBase };
  }

  function isLeapYear(y) {
    return (y % 4 === 0 && y % 100 !== 0) || (y % 400 === 0);
  }

  function computeSkyState(loc, totalMin) {
    var now = new Date();
    var year = now.getFullYear();
    var yday = Math.floor((Date.UTC(year, now.getMonth(), now.getDate()) - Date.UTC(year, 0, 0)) / 86400000);
    var daysInYear = isLeapYear(year) ? 366 : 365;
    var offsetMin = -now.getTimezoneOffset();
    var lat = (loc && typeof loc.lat === 'number') ? loc.lat : 0;
    var lon = (loc && typeof loc.lon === 'number') ? loc.lon : (offsetMin / 4);

    var utcMin = totalMin - offsetMin;
    if (utcMin < 0) {
      utcMin += 1440;
      yday -= 1;
      if (yday < 1) {
        year -= 1;
        yday = isLeapYear(year) ? 366 : 365;
      }
    } else if (utcMin >= 1440) {
      utcMin -= 1440;
      yday += 1;
      if (yday > daysInYear) {
        year += 1;
        yday = 1;
      }
    }

    var d = 0;
    var y;
    if (year >= 2000) {
      for (y = 2000; y < year; y++) { d += isLeapYear(y) ? 366 : 365; }
    } else {
      for (y = year; y < 2000; y++) { d -= isLeapYear(y) ? 366 : 365; }
    }
    d += (yday - 1) + (utcMin - 720) / 1440;

    var rad = Math.PI / 180;
    var Lp = (218.3165 + 13.17639648 * d) * rad;
    var Mp = (134.9634 + 13.06499295 * d) * rad;
    var D  = (297.8502 + 12.19074912 * d) * rad;
    var F  = (93.2721  + 13.22935024 * d) * rad;
    var Ls = (280.4665 +  0.98564736 * d) * rad;
    var Ms = (357.5291 +  0.98560028 * d) * rad;

    var lamM = Lp + (6.289 * Math.sin(Mp) + 1.274 * Math.sin(2 * D - Mp) + 0.658 * Math.sin(2 * D) +
                     0.214 * Math.sin(2 * Mp) - 0.186 * Math.sin(Ms) - 0.114 * Math.sin(2 * F)) * rad;
    var betM = (5.128 * Math.sin(F) + 0.281 * Math.sin(Mp + F) - 0.278 * Math.sin(Mp - F) - 0.173 * Math.sin(2 * D - F)) * rad;
    var lamS = Ls + (1.915 * Math.sin(Ms) + 0.020 * Math.sin(2 * Ms)) * rad;
    var rEr = 60.27 - 3.30 * Math.cos(Mp) - 0.67 * Math.cos(2 * D - Mp);

    var lst = (280.4606 + 360.985647366 * d + lon) * rad;
    var clst = Math.cos(lst), slst = Math.sin(lst);
    var sinLat = Math.sin(lat * rad), cosLat = Math.cos(lat * rad);
    var ce = Math.cos(23.439 * rad), se = Math.sin(23.439 * rad);

    function ecToEnu(lam, bet) {
      var cb = Math.cos(bet), sb = Math.sin(bet);
      var xEq = cb * Math.cos(lam);
      var yEc = cb * Math.sin(lam);
      var yEq = yEc * ce - sb * se;
      var zEq = yEc * se + sb * ce;
      var cdCh = xEq * clst + yEq * slst;
      var cdSh = xEq * slst - yEq * clst;
      return { e: -cdSh, n: zEq * cosLat - sinLat * cdCh, u: sinLat * zEq + cosLat * cdCh };
    }

    var sun = ecToEnu(lamS, 0);
    var mg = ecToEnu(lamM, betM);
    var mte = mg.e * rEr, mtn = mg.n * rEr, mtu = mg.u * rEr - 1;
    var mLen = Math.sqrt(mte * mte + mtn * mtn + mtu * mtu) || 1;
    var moon = { e: mte / mLen, n: mtn / mLen, u: mtu / mLen };

    var dotGeo = mg.e * sun.e + mg.n * sun.n + mg.u * sun.u;
    var illum = clamp((1 - dotGeo) / 2, 0, 1);

    var lunSep = Math.acos(clamp(-dotGeo, -1, 1)) / rad;
    if (lunSep <= 0.45) { illum = 0; }
    else if (lunSep < 1.35) { illum *= (lunSep - 0.45) / 0.90; }

    var solSep = Math.acos(clamp(moon.e * sun.e + moon.n * sun.n + moon.u * sun.u, -1, 1)) / rad;
    var solEcl = (sun.u > 0) ? (solSep <= 0.55 ? 2 : (solSep < 1.00 ? 1 : 0)) : 0;

    return { sun: sun, moon: moon, moonIllum: illum, solarEclipse: solEcl };
  }

  function applyPaperDim(sv, ltSteps, shSteps) {
    sv.frontLt = dimHex(sv.frontLt, ltSteps, true);
    sv.frontSh = dimHex(sv.frontSh, shSteps, true);
    sv.backLt = dimHex(sv.backLt, ltSteps, true);
    sv.backSh = dimHex(sv.backSh, shSteps, true);
    sv.hourLt = dimHex(sv.hourLt, ltSteps, true);
    sv.hourSh = dimHex(sv.hourSh, shSteps, true);
  }

  function setBodyShadow(sv, body, isTwilight) {
    sv.sunX = body.e;
    sv.sunY = -body.n;
    if (body.u > 0) {
      var denom = Math.max(body.u, 1024 / 65536);
      var rx = (-body.e * PAPER_H_PX) / denom;
      var ry = (body.n * PAPER_H_PX) / denom;
      var len = Math.sqrt(rx * rx + ry * ry);
      if (len > MAX_SHADOW_PX) {
        rx = (rx * MAX_SHADOW_PX) / len;
        ry = (ry * MAX_SHADOW_PX) / len;
      }
      sv.shDx = rx;
      sv.shDy = ry;
    } else if (isTwilight) {
      var hlen = Math.sqrt(body.e * body.e + body.n * body.n);
      sv.shDx = hlen > 0 ? (-body.e * MAX_SHADOW_PX) / hlen : 0;
      sv.shDy = hlen > 0 ? (body.n * MAX_SHADOW_PX) / hlen : 0;
    } else {
      sv.shDx = 0;
      sv.shDy = 0;
    }
  }

  function computeSolarLighting(st, totalMin, loc) {
    var sv = {
      bg: st.BackgroundColor, shadow: st.ShadowColor,
      frontLt: st.FoldLitColor, frontSh: st.FoldShadowColor,
      backLt: st.ActiveLitColor, backSh: st.ActiveShadowColor,
      hourLt: st.HourLitColor, hourSh: st.HourShadowColor,
      crease: st.CreaseColor, accent: st.AccentColor,
      shDx: 4, shDy: 6, sunX: -0.5, sunY: -0.5
    };
    var nightWhiteTicks = false;

    if (st.solarMode !== 0) {
      var sky = computeSkyState(loc, totalMin);
      var isLowSun = (sky.sun.u > SIN_ALT_LOW && sky.sun.u <= SIN_ALT_DAY);
      var isTwilight = (sky.sun.u > SIN_ALT_TWILIGHT && sky.sun.u <= SIN_ALT_LOW);
      var isNight = (sky.sun.u <= SIN_ALT_TWILIGHT);

      if (!isNight) {
        setBodyShadow(sv, sky.sun, isTwilight);
      } else if (sky.moon.u > 0 && sky.moonIllum >= 100 / 1024) {
        setBodyShadow(sv, sky.moon, false);
      } else {
        sv.sunX = 0;
        sv.sunY = 0;
        sv.shDx = 0;
        sv.shDy = 0;
      }

      if (st.solarMode === 2 || st.solarMode === 3) {
        if (!isNight && sky.solarEclipse === 2 && st.solarMode === 3) {
          sv.bg = dimHex(sv.bg, 3, false);
          sv.shadow = dimHex(sv.shadow, 3, false);
          applyPaperDim(sv, 2, 3);
          sv.crease = dimHex(sv.crease, 1, false);
          sv.accent = '#FFFF00';
          nightWhiteTicks = true;
        } else if (!isNight && sky.solarEclipse >= 1) {
          sv.bg = dimHex(sv.bg, 2, false);
          sv.shadow = dimHex(sv.shadow, 2, false);
          applyPaperDim(sv, 1, 1);
        } else if (isLowSun || (isTwilight && st.solarMode === 2)) {
          sv.bg = dimHex(sv.bg, 1, false);
          sv.shadow = dimHex(sv.shadow, 2, false);
          sv.frontSh = dimHex(sv.frontSh, 1, true);
          sv.backSh = dimHex(sv.backSh, 1, true);
          sv.hourSh = dimHex(sv.hourSh, 1, true);
        } else if (isTwilight) {
          sv.bg = dimHex(sv.bg, 2, false);
          sv.shadow = dimHex(sv.shadow, 3, false);
          applyPaperDim(sv, 1, 1);
        } else if (isNight && st.solarMode === 3) {
          var effIllum = (sky.moon.u > 0) ? sky.moonIllum : 0;
          sv.shadow = dimHex(sv.shadow, 3, false);
          sv.crease = dimHex(sv.crease, 1, true);
          sv.accent = '#FFFF00';
          nightWhiteTicks = true;
          if (effIllum >= 0.5) {
            sv.bg = dimHex(sv.bg, 2, false);
          } else if (effIllum >= 0.25) {
            sv.bg = dimHex(sv.bg, 3, false);
            applyPaperDim(sv, 1, 1);
          } else if (effIllum >= 100 / 1024) {
            sv.bg = dimHex(sv.bg, 3, false);
            applyPaperDim(sv, 2, 2);
          } else {
            sv.bg = dimHex(sv.bg, 3, false);
            applyPaperDim(sv, 2, 3);
          }
        }
      }

      if (sv.crease === sv.bg && st.CreaseColor !== sv.bg) {
        sv.crease = st.CreaseColor;
      }
      if (st.ShadowColor !== st.BackgroundColor && (Math.abs(sv.shDx) > 0.05 || Math.abs(sv.shDy) > 0.05)) {
        var shCollides = (sv.shadow === sv.frontSh) || (sv.shadow === sv.frontLt) ||
                         (sv.shadow === sv.backSh) || (sv.shadow === sv.backLt);
        if (shCollides) {
          var darker = dimHex(sv.shadow, 1, false);
          if (darker !== sv.bg) { sv.shadow = darker; }
        }
      }
    }

    var needContrast = (sv.crease === sv.bg) || (hexBrightness(sv.bg) <= 3 && hexBrightness(sv.crease) <= 3);
    sv.uiInk = nightWhiteTicks ? '#FFFFFF' : (needContrast ? sv.backLt : sv.crease);
    sv.dotInk = nightWhiteTicks ? '#FFFFFF' : sv.shadow;
    sv.tabDark = needContrast ? sv.backSh : sv.crease;
    return sv;
  }

  function fillPoly(ctx, poly, cx, cy, sinA, cosA, scale, ox, oy, color) {
    if (poly.length < 3) { return; }
    var p0 = xformPt(poly[0], cx + ox, cy + oy, sinA, cosA, scale);
    ctx.beginPath();
    ctx.moveTo(p0.x, p0.y);
    var i;
    for (i = 1; i < poly.length; i++) {
      var pi = xformPt(poly[i], cx + ox, cy + oy, sinA, cosA, scale);
      ctx.lineTo(pi.x, pi.y);
    }
    ctx.closePath();
    ctx.fillStyle = color;
    ctx.fill();
  }

  function strokePoly(ctx, poly, cx, cy, sinA, cosA, scale, width, color) {
    if (poly.length < 2) { return; }
    var p0 = xformPt(poly[0], cx, cy, sinA, cosA, scale);
    ctx.beginPath();
    ctx.moveTo(p0.x, p0.y);
    var i;
    for (i = 1; i < poly.length; i++) {
      var pi = xformPt(poly[i], cx, cy, sinA, cosA, scale);
      ctx.lineTo(pi.x, pi.y);
    }
    ctx.closePath();
    ctx.lineWidth = width;
    ctx.lineJoin = 'round';
    ctx.strokeStyle = color;
    ctx.stroke();
  }

  function fillTri(ctx, p0, p1, p2, color) {
    ctx.beginPath();
    ctx.moveTo(p0.x, p0.y);
    ctx.lineTo(p1.x, p1.y);
    ctx.lineTo(p2.x, p2.y);
    ctx.closePath();
    ctx.fillStyle = color;
    ctx.fill();
  }

  function strokeLine(ctx, p0, p1, width, color) {
    ctx.beginPath();
    ctx.moveTo(p0.x, p0.y);
    ctx.lineTo(p1.x, p1.y);
    ctx.lineWidth = width;
    ctx.lineCap = 'round';
    ctx.strokeStyle = color;
    ctx.stroke();
  }

  var LETTERS = {
    A: [[-5,8,0,-8], [0,-8,5,8], [-3,2,3,2]],
    B: [[-4,8,-4,-8], [-4,-8,3,-8], [3,-8,4,-4], [4,-4,2,0], [-4,0,3,0], [3,0,5,4], [5,4,3,8], [3,8,-4,8]],
    C: [[5,-5,2,-8], [2,-8,-2,-8], [-2,-8,-5,-5], [-5,-5,-5,5], [-5,5,-2,8], [-2,8,2,8], [2,8,5,5]],
    D: [[-4,8,-4,-8], [-4,-8,1,-8], [1,-8,5,-4], [5,-4,5,4], [5,4,1,8], [1,8,-4,8]],
    E: [[4,-8,-4,-8], [-4,-8,-4,8], [-4,8,4,8], [-4,0,2,0]],
    F: [[4,-8,-4,-8], [-4,-8,-4,8], [-4,0,2,0]],
    G: [[5,-5,2,-8], [2,-8,-2,-8], [-2,-8,-5,-5], [-5,-5,-5,5], [-5,5,-2,8], [-2,8,3,8], [3,8,5,5], [5,5,5,1], [5,1,1,1]],
    H: [[-4,-8,-4,8], [4,-8,4,8], [-4,0,4,0]],
    I: [[0,-8,0,8], [-3,-8,3,-8], [-3,8,3,8]],
    J: [[4,-8,4,5], [4,5,1,8], [1,8,-2,8], [-2,8,-4,5]],
    L: [[-4,-8,-4,8], [-4,8,4,8]],
    M: [[-5,8,-5,-8], [-5,-8,0,1], [0,1,5,-8], [5,-8,5,8]],
    N: [[-4,8,-4,-8], [-4,-8,4,8], [4,8,4,-8]],
    O: DIGITS[0],
    P: [[-4,8,-4,-8], [-4,-8,2,-8], [2,-8,5,-5], [5,-5,5,-2], [5,-2,2,1], [2,1,-4,1]],
    R: [[-4,8,-4,-8], [-4,-8,2,-8], [2,-8,5,-5], [5,-5,5,-2], [5,-2,2,1], [2,1,-4,1], [1,1,5,8]],
    S: [[4,-6,1,-8], [1,-8,-2,-8], [-2,-8,-5,-5], [-5,-5,-5,-2], [-5,-2,5,2], [5,2,5,5], [5,5,2,8], [2,8,-2,8], [-2,8,-5,6]],
    T: [[-5,-8,5,-8], [0,-8,0,8]],
    U: [[-4,-8,-4,5], [-4,5,-1,8], [-1,8,1,8], [1,8,4,5], [4,5,4,-8]],
    V: [[-5,-8,0,8], [0,8,5,-8]],
    W: [[-5,-8,-3,8], [-3,8,0,-1], [0,-1,3,8], [3,8,5,-8]],
    Y: [[-5,-8,0,0], [5,-8,0,0], [0,0,0,8]],
    '/': [[-4,7,4,-7]]
  };
  var DOW_NAMES = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'];
  var MON_NAMES = ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'];

  function glyphAdv(ch, unit) {
    if (ch === ':') { return unit * 5; }
    if (ch === ' ') { return unit * 7; }
    if (ch === 'I') { return unit * 9; }
    if (ch === '/') { return unit * 10; }
    return unit * 13;
  }

  function formatDateLabel(now, mode) {
    var dow = DOW_NAMES[now.getDay()];
    var mon = MON_NAMES[now.getMonth()];
    var m = now.getMonth() + 1;
    var d = now.getDate();
    if (mode === 1) { return { text: String(d), halfH: 7, strokeW: 1.5, clearX: 18 }; }
    if (mode === 2) { return { text: dow + ' ' + d, halfH: 5, strokeW: 1.125, clearX: 30 }; }
    if (mode === 3) { return { text: mon + ' ' + d, halfH: 5, strokeW: 1.125, clearX: 30 }; }
    if (mode === 4) { return { text: m + '/' + d, halfH: 6, strokeW: 1.125, clearX: 28 }; }
    if (mode === 5) { return { text: d + '/' + m, halfH: 6, strokeW: 1.125, clearX: 28 }; }
    if (mode === 6) { return { text: dow + ' ' + mon + ' ' + d, halfH: 5, strokeW: 1.0, clearX: 42 }; }
    if (mode === 7) { return { text: dow, halfH: 6, strokeW: 1.125, clearX: 22 }; }
    if (mode === 8) { return { text: mon, halfH: 6, strokeW: 1.125, clearX: 22 }; }
    return null;
  }

  function drawVectorText(ctx, text, cx, cy, halfH, strokeW, color) {
    var unit = halfH / 8;
    var totalW = 0;
    var i;
    for (i = 0; i < text.length; i++) {
      totalW += glyphAdv(text.charAt(i), unit);
    }
    var curX = cx - totalW / 2;
    ctx.strokeStyle = color;
    ctx.fillStyle = color;
    ctx.lineWidth = strokeW;
    ctx.lineCap = 'round';
    for (i = 0; i < text.length; i++) {
      var ch = text.charAt(i);
      var adv = glyphAdv(ch, unit);
      var gx = curX + adv / 2;
      var strokes = (ch >= '0' && ch <= '9') ? DIGITS[parseInt(ch, 10)] : LETTERS[ch];
      if (strokes) {
        var s;
        for (s = 0; s < strokes.length; s++) {
          var st = strokes[s];
          ctx.beginPath();
          ctx.moveTo(gx + st[0] * unit, cy + st[1] * unit);
          ctx.lineTo(gx + st[2] * unit, cy + st[3] * unit);
          ctx.stroke();
        }
      } else if (ch === ':') {
        var rd = Math.max(strokeW * 0.75, 0.75);
        ctx.beginPath();
        ctx.arc(gx, cy - 3 * unit, rd, 0, Math.PI * 2);
        ctx.fill();
        ctx.beginPath();
        ctx.arc(gx, cy + 3 * unit, rd, 0, Math.PI * 2);
        ctx.fill();
      }
      curX += adv;
    }
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var canvas = document.getElementById('watchface-preview');
    var slider = document.getElementById('preview-time-slider');
    var timeLabel = document.getElementById('preview-time-label');
    var playBtn = document.getElementById('preview-play-btn');
    var presetItem = clayConfig.getItemById('palette-preset');
    if (!canvas || !canvas.getContext) { return; }
    var ctx = canvas.getContext('2d');
    var applyingPreset = false;

    var colorKeys = [
      'BackgroundColor', 'ShadowColor', 'FoldLitColor', 'FoldShadowColor',
      'ActiveLitColor', 'ActiveShadowColor', 'HourLitColor', 'HourShadowColor',
      'CreaseColor', 'AccentColor'
    ];
    var items = {};
    var i;
    for (i = 0; i < colorKeys.length; i++) {
      items[colorKeys[i]] = clayConfig.getItemByMessageKey(colorKeys[i]);
    }
    var uiItems = {
      rimTicks: clayConfig.getItemByMessageKey('RimTicksStyle'),
      minTab: clayConfig.getItemByMessageKey('ShowMinuteTab'),
      centerDisp: clayConfig.getItemByMessageKey('CenterDisplay'),
      timeMode: clayConfig.getItemByMessageKey('TimeMode'),
      dateDisp: clayConfig.getItemByMessageKey('DateDisplay'),
      hourMotion: clayConfig.getItemByMessageKey('HourHandMotion'),
      hourAnim: clayConfig.getItemByMessageKey('HourAnimEnabled'),
      minAnim: clayConfig.getItemByMessageKey('MinuteFoldAnimEnabled'),
      stageAnim: clayConfig.getItemByMessageKey('StageSnapAnimEnabled'),
      solarMode: clayConfig.getItemByMessageKey('SolarLightingMode'),
      softShadows: clayConfig.getItemByMessageKey('SoftShadows')
    };

    var animStart = 0;
    var animActive = false;
    var animType = 'none';
    var animDur = 850;
    var animPrevMin = 0;
    var animNextMin = 0;
    var animRaf = null;
    var lastSliderTotal = slider ? parseInt(slider.value, 10) : 625;

    function getState() {
      var st = {};
      var d = PRESETS.washi;
      var k;
      for (k = 0; k < colorKeys.length; k++) {
        var key = colorKeys[k];
        st[key] = intToCssHex(items[key] ? items[key].get() : d[key], d[key]);
      }
      st.rimTicks = uiItems.rimTicks ? parseInt(uiItems.rimTicks.get(), 10) : 2;
      st.minTab = uiItems.minTab ? !!uiItems.minTab.get() : true;
      st.centerDisp = uiItems.centerDisp ? parseInt(uiItems.centerDisp.get(), 10) : 0;
      st.timeMode = uiItems.timeMode ? parseInt(uiItems.timeMode.get(), 10) : 0;
      st.dateDisp = uiItems.dateDisp ? parseInt(uiItems.dateDisp.get(), 10) : 2;
      st.hourMotion = uiItems.hourMotion ? parseInt(uiItems.hourMotion.get(), 10) : 0;
      st.hourAnim = uiItems.hourAnim ? !!uiItems.hourAnim.get() : true;
      st.minAnim = uiItems.minAnim ? !!uiItems.minAnim.get() : true;
      st.stageAnim = uiItems.stageAnim ? !!uiItems.stageAnim.get() : true;
      st.solarMode = uiItems.solarMode ? parseInt(uiItems.solarMode.get(), 10) : 3;
      st.softShadows = uiItems.softShadows ? !!uiItems.softShadows.get() : false;
      return st;
    }

    function evalPose(st, hour, minute, step, animP) {
      var pose = {
        activeHourIdx: hour,
        hourAngle: hour * step + ((st.hourMotion === 1 && animP < 0) ? (minute / 60) * step : 0),
        foldMin: minute,
        tabAngle: (minute / 60) * Math.PI * 2,
        scale: 1, flapShScale: 1, hideTab: false
      };
      if (animP < 0) { return pose; }

      var taP = (animPrevMin / 60) * Math.PI * 2;
      var taN = (animNextMin / 60) * Math.PI * 2;

      if (animType === 'hour') {
        var aPrev = ((hour + 11) % 12) * step;
        var aNext = hour * step;
        if (animP < 0.47) {
          var q1 = easeInOut(animP / 0.47);
          pose.foldMin = lerp(59, 0, q1);
          pose.scale = lerp(1, 0.88, q1);
          pose.hourAngle = aPrev;
          pose.activeHourIdx = (hour + 11) % 12;
          pose.hideTab = true;
        } else {
          var rawQ = (animP - 0.47) / 0.53;
          var q2 = easeInOut(rawQ);
          var u = rawQ - 0.75;
          var spring = (rawQ > 0.5 && u * u < 0.0625) ? ((0.0625 - u * u) / 0.0625) * 0.027 : 0;
          pose.foldMin = 0;
          pose.scale = lerp(0.88, 1, q2) + spring;
          pose.hourAngle = lerpAngle(aPrev, aNext, q2);
        }
      } else if (animType === 'minute') {
        var qm = easeInOut(animP);
        pose.foldMin = lerp(animPrevMin, animNextMin, qm);
        pose.tabAngle = lerpAngle(taP, taN, qm);
        if (st.hourMotion === 1) {
          var hBase = hour * step;
          pose.hourAngle = lerpAngle(hBase + (animPrevMin / 60) * step, hBase + (animNextMin / 60) * step, qm);
        }
        var um = animP - 0.5;
        pose.scale = 1 + Math.max(0, (0.25 - um * um) / 0.25) * 0.014;
      } else if (animType === 'stage') {
        var slideEnd = st.minAnim ? 0.43 : 0;
        var bp = 0;
        if (slideEnd > 0 && animP < slideEnd) {
          var qs = easeInOut(animP / slideEnd);
          pose.foldMin = lerp(animPrevMin, animNextMin, qs);
          pose.tabAngle = lerpAngle(taP, taN, qs);
        } else {
          pose.foldMin = animNextMin;
          pose.tabAngle = taN;
          bp = (animP - slideEnd) / (1 - slideEnd);
        }
        if (bp > 0) {
          if (bp < 0.35) {
            var bq1 = easeInOut(bp / 0.35);
            pose.scale = lerp(1, 0.934, bq1);
            pose.flapShScale = lerp(1, 2, bq1);
          } else if (bp < 0.70) {
            var bq2 = easeInOut((bp - 0.35) / 0.35);
            pose.scale = lerp(0.934, 1.02, bq2);
            pose.flapShScale = lerp(2, 1, bq2);
          } else {
            pose.scale = lerp(1.02, 1, easeInOut((bp - 0.70) / 0.30));
          }
        }
      }
      return pose;
    }

    function render(animP) {
      var st = getState();
      var totalMin = slider ? parseInt(slider.value, 10) : 625;
      var hour24 = Math.floor(totalMin / 60) % 24;
      var hour = hour24 % 12;
      var minute = totalMin % 60;
      if (timeLabel) {
        var hDisp = hour === 0 ? 12 : hour;
        var mStr = minute < 10 ? ('0' + minute) : String(minute);
        timeLabel.textContent = hDisp + ':' + mStr + (hour24 < 12 ? 'a' : 'p');
      }

      var loc = (clayConfig.meta && clayConfig.meta.userData) ? clayConfig.meta.userData.location : null;
      var sv = computeSolarLighting(st, totalMin, loc);
      var w = canvas.width;
      var h = canvas.height;
      var cx = w / 2;
      var cy = h / 2;
      var step = (Math.PI * 2) / 12;
      var pose = evalPose(st, hour, minute, step, animP);
      var sinA = Math.sin(pose.hourAngle);
      var cosA = Math.cos(pose.hourAngle);

      var litRight = (st.solarMode !== 0) && ((sv.sunX * cosA + sv.sunY * sinA) > 0);
      var flapShX = (st.solarMode !== 0) ? (sv.shDx * pose.flapShScale) / 5 : (1 * pose.flapShScale);
      var flapShY = (st.solarMode !== 0) ? (sv.shDy * pose.flapShScale) / 5 : (2 * pose.flapShScale);
      var flapShLen = Math.sqrt(flapShX * flapShX + flapShY * flapShY);
      if (st.solarMode !== 0 && flapShLen > 2) {
        flapShX = (flapShX * 2) / flapShLen;
        flapShY = (flapShY * 2) / flapShLen;
      }
      var drawFlapSh = (Math.abs(flapShX) > 0.05 || Math.abs(flapShY) > 0.05);

      ctx.save();
      ctx.clearRect(0, 0, w, h);
      ctx.beginPath();
      ctx.arc(cx, cy, cx, 0, Math.PI * 2);
      ctx.clip();
      ctx.fillStyle = sv.bg;
      ctx.fillRect(0, 0, w, h);

      var layers = computeFoldLayers(pose.foldMin);
      var hourL = litRight ? sv.hourSh : sv.hourLt;
      var hourR = litRight ? sv.hourLt : sv.hourSh;

      function fillFlapShadowClipped(flapPoly) {
        if (!drawFlapSh || flapPoly.length < 3 || layers.base.poly.length < 3) { return; }
        ctx.save();
        var b0 = xformPt(layers.base.poly[0], cx, cy, sinA, cosA, pose.scale);
        ctx.beginPath();
        ctx.moveTo(b0.x, b0.y);
        var bi;
        for (bi = 1; bi < layers.base.poly.length; bi++) {
          var bpi = xformPt(layers.base.poly[bi], cx, cy, sinA, cosA, pose.scale);
          ctx.lineTo(bpi.x, bpi.y);
        }
        ctx.closePath();
        ctx.clip();
        fillPoly(ctx, flapPoly, cx, cy, sinA, cosA, pose.scale, flapShX, flapShY, 'rgba(0, 0, 0, 0.33)');
        ctx.restore();
      }

      function drawLayerCaps(layer) {
        if (layer.capL.length >= 3) {
          fillPoly(ctx, layer.capL, cx, cy, sinA, cosA, pose.scale, 0, 0, hourL);
          strokePoly(ctx, layer.capL, cx, cy, sinA, cosA, pose.scale, 1.0, sv.crease);
        }
        if (layer.capR.length >= 3) {
          fillPoly(ctx, layer.capR, cx, cy, sinA, cosA, pose.scale, 0, 0, hourR);
          strokePoly(ctx, layer.capR, cx, cy, sinA, cosA, pose.scale, 1.0, sv.crease);
        }
      }

      var showTab = st.minTab && !pose.hideTab;
      var lblTime = null;
      var lblDate = null;
      if (st.centerDisp !== 0) {
        var hNum = hour24;
        if (st.timeMode === 0) {
          hNum = hNum % 12;
          if (hNum === 0) { hNum = 12; }
        }
        lblTime = (st.centerDisp === 1)
          ? { text: String(hNum), halfH: 7, strokeW: 1.5, clearX: 18, tickIdx: 6, cy: cy + 112 }
          : { text: hNum + ':' + (minute < 10 ? ('0' + minute) : String(minute)), halfH: 6, strokeW: 1.25, clearX: 28, tickIdx: 6, cy: cy + 112 };
      }
      if (st.dateDisp !== 0) {
        var df = formatDateLabel(new Date(), st.dateDisp);
        if (df) {
          lblDate = { text: df.text, halfH: df.halfH, strokeW: df.strokeW, clearX: df.clearX, tickIdx: 6, cy: cy + 112 };
        }
      }
      if (lblTime || lblDate) {
        var scoreBot = 0;
        var scoreTop = 1;
        var tabBlocksBot = false;
        var tabBlocksTop = false;
        if (showTab) {
          var ma = normRad(pose.tabAngle);
          var dTop = (ma > Math.PI) ? (Math.PI * 2 - ma) : ma;
          var dBot = Math.abs(ma - Math.PI);
          var tabPad = (Math.PI * 2) / 15;
          tabBlocksBot = (dBot < tabPad);
          tabBlocksTop = (dTop < tabPad);
          if (tabBlocksBot) { scoreBot += 1000; }
          if (tabBlocksTop) { scoreTop += 1000; }
        }
        var bi;
        for (bi = 0; bi < layers.base.poly.length; bi++) {
          var bp = xformPt(layers.base.poly[bi], cx, cy, sinA, cosA, pose.scale);
          var vx = bp.x - cx;
          var vy = bp.y - cy;
          if (vx > -24 && vx < 24) {
            if (vy > 100) { scoreBot += 100; }
            if (vy < -100) { scoreTop += 100; }
          }
        }
        var flipTop = (scoreTop < scoreBot);
        if (lblTime && lblDate && (tabBlocksBot || tabBlocksTop)) {
          var stackTop = tabBlocksBot;
          var dir = stackTop ? -1 : 1;
          lblTime.tickIdx = stackTop ? 0 : 6;
          lblDate.tickIdx = lblTime.tickIdx;
          lblTime.cy = cy + dir * 118;
          lblDate.cy = cy + dir * 103;
          lblTime.halfH = 5;
          lblTime.strokeW = 1.125;
          lblDate.halfH = 4;
          lblDate.strokeW = 1.0;
        } else {
          if (lblTime) {
            lblTime.tickIdx = flipTop ? 0 : 6;
            lblTime.cy = flipTop ? (cy - 112) : (cy + 112);
          }
          if (lblDate) {
            var dateTop = lblTime ? !flipTop : flipTop;
            lblDate.tickIdx = dateTop ? 0 : 6;
            lblDate.cy = dateTop ? (cy - 112) : (cy + 112);
          }
        }
      }

      function dotCovered(lbl, dx, dy) {
        if (!lbl) { return false; }
        var side = (lbl.tickIdx === 0) ? -1 : 1;
        return (dx > -lbl.clearX && dx < lbl.clearX && dy * side > 100);
      }

      // 1. Dial markings painted flat onto the mat (underneath floating shadows & paper)
      var idx;
      if (st.rimTicks !== 1) {
        if (st.rimTicks === 2) {
          var m;
          for (m = 0; m < 60; m++) {
            if (m % 5 === 0) { continue; }
            var mp = polar(cx, cy, (m / 60) * Math.PI * 2, 121);
            var mdx = mp.x - cx;
            var mdy = mp.y - cy;
            if (dotCovered(lblTime, mdx, mdy) || dotCovered(lblDate, mdx, mdy)) { continue; }
            ctx.beginPath();
            ctx.arc(mp.x, mp.y, 1.1, 0, Math.PI * 2);
            ctx.fillStyle = sv.dotInk;
            ctx.fill();
          }
        }
        for (idx = 0; idx < 12; idx++) {
          if ((lblTime && idx === lblTime.tickIdx) || (lblDate && idx === lblDate.tickIdx)) { continue; }
          var isCard = (idx % 3 === 0);
          var isHr = (idx === pose.activeHourIdx);
          strokeLine(ctx,
            polar(cx, cy, idx * step, isCard ? 116 : 119),
            polar(cx, cy, idx * step, 126),
            isHr ? 2.85 : (isCard ? 2.0 : 1.25),
            isHr ? sv.accent : sv.uiInk);
        }
      }
      if (lblTime) {
        drawVectorText(ctx, lblTime.text, cx, lblTime.cy, lblTime.halfH, lblTime.strokeW,
          (lblTime.tickIdx === pose.activeHourIdx) ? sv.accent : sv.uiInk);
      }
      if (lblDate) {
        drawVectorText(ctx, lblDate.text, cx, lblDate.cy, lblDate.halfH, lblDate.strokeW,
          (lblDate.tickIdx === pose.activeHourIdx) ? sv.accent : sv.uiInk);
      }

      // 2. Floating paper cast shadow over dial markings
      var shOp = (hexBrightness(sv.bg) > 3) ? 'darken' : 'source-over';
      if (sv.shadow !== sv.bg && (Math.abs(sv.shDx) > 0.05 || Math.abs(sv.shDy) > 0.05)) {
        ctx.save();
        ctx.globalCompositeOperation = shOp;
        if (shOp === 'source-over') { ctx.globalAlpha = 0.5; }
        if (st.softShadows) {
          drawSoftShadowRings(ctx, sv.shDx, sv.shDy, 6, 0.75, 2.0, sv.shadow, function(ox, oy, pat) {
            fillPoly(ctx, layers.base.poly, cx, cy, sinA, cosA, pose.scale, ox, oy, pat);
          });
        }
        fillPoly(ctx, layers.base.poly, cx, cy, sinA, cosA, pose.scale, sv.shDx, sv.shDy, sv.shadow);
        ctx.restore();
      }

      fillPoly(ctx, layers.base.poly, cx, cy, sinA, cosA, pose.scale, 0, 0, sv.frontLt);
      var baseShaded = foldPoly(layers.base.poly, { x: 0, y: -ENV_D }, { x: litRight ? -1 : 1, y: 0 }).keep;
      fillPoly(ctx, baseShaded, cx, cy, sinA, cosA, pose.scale, 0, 0, sv.frontSh);
      var sbY = (pose.foldMin > 40) ? ((ENV_D + lerp(ENV_D, ENV_TAIL_END_Y, clamp((pose.foldMin - 40) / 19, 0, 1))) / 2) : ENV_D;
      strokeLine(ctx,
        xformPt({ x: 0, y: -ENV_D }, cx, cy, sinA, cosA, pose.scale),
        xformPt({ x: 0, y: sbY }, cx, cy, sinA, cosA, pose.scale),
        1.15, sv.crease);
      drawLayerCaps(layers.base);
      strokePoly(ctx, layers.base.poly, cx, cy, sinA, cosA, pose.scale, 1.35, sv.crease);

      if (layers.wingR.poly.length >= 3) { fillFlapShadowClipped(layers.wingR.poly); }
      if (layers.wingL.poly.length >= 3) { fillFlapShadowClipped(layers.wingL.poly); }

      if (layers.wingR.poly.length >= 3) {
        fillPoly(ctx, layers.wingR.poly, cx, cy, sinA, cosA, pose.scale, 0, 0, litRight ? sv.backLt : sv.backSh);
        drawLayerCaps(layers.wingR);
        strokePoly(ctx, layers.wingR.poly, cx, cy, sinA, cosA, pose.scale, 1.35, sv.crease);
      }
      if (layers.wingL.poly.length >= 3) {
        fillPoly(ctx, layers.wingL.poly, cx, cy, sinA, cosA, pose.scale, 0, 0, litRight ? sv.backSh : sv.backLt);
        drawLayerCaps(layers.wingL);
        strokePoly(ctx, layers.wingL.poly, cx, cy, sinA, cosA, pose.scale, 1.35, sv.crease);
      }

      if (layers.tailBase.length >= 3) {
        fillFlapShadowClipped(layers.tailBase);
        fillPoly(ctx, layers.tailBase, cx, cy, sinA, cosA, pose.scale, 0, 0, sv.backSh);
        strokePoly(ctx, layers.tailBase, cx, cy, sinA, cosA, pose.scale, 1.45, sv.crease);
      }

      // 6. Floating minute tab + cast shadow over painted dial markings
      if (showTab) {
        var mSin = Math.sin(pose.tabAngle);
        var mCos = Math.cos(pose.tabAngle);
        var mTip = { x: cx + 108 * mSin, y: cy - 108 * mCos };
        var mMid = { x: cx + 116 * mSin, y: cy - 116 * mCos };
        var mBL = polar(cx, cy, pose.tabAngle - (Math.PI * 2) / 115, 118);
        var mBR = polar(cx, cy, pose.tabAngle + (Math.PI * 2) / 115, 118);
        var tabLitRight = (st.solarMode !== 0) && ((sv.sunX * mCos + sv.sunY * mSin) > 0);
        if (sv.shadow !== sv.bg) {
          var tshX = (st.solarMode !== 0) ? (sv.shDx / 4) : 1;
          var tshY = (st.solarMode !== 0) ? (sv.shDy / 4) : 2;
          var tshL = Math.sqrt(tshX * tshX + tshY * tshY);
          if (tshL > 4) {
            tshX = (tshX * 4) / tshL;
            tshY = (tshY * 4) / tshL;
          }
          if (Math.abs(tshX) > 0.05 || Math.abs(tshY) > 0.05) {
            var sOff = function(p) { return { x: p.x + tshX, y: p.y + tshY }; };
            ctx.save();
            ctx.globalCompositeOperation = shOp;
            if (shOp === 'source-over') { ctx.globalAlpha = 0.5; }
            if (st.softShadows) {
              drawSoftShadowRings(ctx, tshX, tshY, 4, 0.5, 1.0, sv.shadow, function(ox, oy, pat) {
                var tOff = function(p) { return { x: p.x + ox, y: p.y + oy }; };
                fillTri(ctx, tOff(mTip), tOff(mBL), tOff(mMid), pat);
                fillTri(ctx, tOff(mTip), tOff(mMid), tOff(mBR), pat);
              });
            }
            fillTri(ctx, sOff(mTip), sOff(mBL), sOff(mMid), sv.shadow);
            fillTri(ctx, sOff(mTip), sOff(mMid), sOff(mBR), sv.shadow);
            ctx.restore();
          }
        }
        fillTri(ctx, mTip, mBL, mMid, tabLitRight ? sv.tabDark : sv.backLt);
        fillTri(ctx, mTip, mMid, mBR, tabLitRight ? sv.backLt : sv.tabDark);
        strokeLine(ctx, mTip, mBL, 0.9, sv.uiInk);
        strokeLine(ctx, mTip, mBR, 0.9, sv.uiInk);
        strokeLine(ctx, mBL, mMid, 0.9, sv.uiInk);
        strokeLine(ctx, mBR, mMid, 0.9, sv.uiInk);
      }

      ctx.restore();
    }

    function stepAnim(now) {
      if (!animActive) { return; }
      var p = (now - animStart) / animDur;
      if (p >= 1) { animActive = false; render(-1); return; }
      render(p);
      animRaf = window.requestAnimationFrame(stepAnim);
    }

    function startAnim(type, dur, pMin, nMin) {
      if (animRaf && window.cancelAnimationFrame) { window.cancelAnimationFrame(animRaf); }
      animActive = true;
      animType = type;
      animDur = dur;
      animPrevMin = pMin;
      animNextMin = nMin;
      animStart = (window.performance && window.performance.now) ? window.performance.now() : Date.now();
      if (window.requestAnimationFrame) {
        animRaf = window.requestAnimationFrame(stepAnim);
      } else {
        animActive = false;
        render(-1);
      }
    }

    function triggerFold() {
      if (getState().hourAnim) {
        startAnim('hour', 850, 59, 0);
      } else {
        render(-1);
      }
    }

    if (presetItem) {
      presetItem.on('change', function() {
        var preset = PRESETS[presetItem.get()];
        if (!preset) { return; }
        applyingPreset = true;
        var k;
        for (k = 0; k < colorKeys.length; k++) {
          var key = colorKeys[k];
          if (items[key]) { items[key].set(preset[key]); }
        }
        applyingPreset = false;
        syncVisibility();
        render(-1);
      });
    }

    function detectPreset() {
      var name, k, match, pr, key, curHex, pHex;
      for (name in PRESETS) {
        if (!PRESETS.hasOwnProperty(name)) { continue; }
        pr = PRESETS[name];
        match = true;
        for (k = 0; k < colorKeys.length; k++) {
          key = colorKeys[k];
          curHex = intToCssHex(items[key] ? items[key].get() : pr[key], pr[key]);
          pHex = intToCssHex(pr[key], pr[key]);
          if (curHex !== pHex) { match = false; break; }
        }
        if (match) { return name; }
      }
      return 'custom';
    }

    var j;
    for (j = 0; j < colorKeys.length; j++) {
      (function(it) {
        if (!it) { return; }
        it.on('change', function() {
          if (!applyingPreset && presetItem) {
            applyingPreset = true;
            presetItem.set(detectPreset());
            applyingPreset = false;
          }
          syncVisibility();
          render(-1);
        });
      })(items[colorKeys[j]]);
    }

    function syncVisibility() {
      if (uiItems.timeMode) {
        var showTimeMode = uiItems.centerDisp && parseInt(uiItems.centerDisp.get(), 10) !== 0;
        if (showTimeMode && uiItems.timeMode.show) {
          uiItems.timeMode.show();
        } else if (!showTimeMode && uiItems.timeMode.hide) {
          uiItems.timeMode.hide();
        }
      }
      if (uiItems.softShadows) {
        var bg = intToCssHex(items.BackgroundColor ? items.BackgroundColor.get() : PRESETS.washi.BackgroundColor, PRESETS.washi.BackgroundColor);
        var sh = intToCssHex(items.ShadowColor ? items.ShadowColor.get() : PRESETS.washi.ShadowColor, PRESETS.washi.ShadowColor);
        if (bg !== sh && uiItems.softShadows.show) {
          uiItems.softShadows.show();
        } else if (bg === sh && uiItems.softShadows.hide) {
          uiItems.softShadows.hide();
        }
      }
    }

    var uiKeys = ['rimTicks', 'minTab', 'centerDisp', 'timeMode', 'dateDisp', 'hourMotion', 'hourAnim', 'minAnim', 'stageAnim', 'solarMode', 'softShadows'];
    for (j = 0; j < uiKeys.length; j++) {
      if (uiItems[uiKeys[j]]) {
        uiItems[uiKeys[j]].on('change', function() {
          syncVisibility();
          render(-1);
        });
      }
    }

    if (slider) {
      slider.addEventListener('input', function() {
        var curTotal = parseInt(slider.value, 10);
        var prevMin = lastSliderTotal % 60;
        var curMin = curTotal % 60;
        var delta = curTotal - lastSliderTotal;
        lastSliderTotal = curTotal;
        var st = getState();
        if (Math.abs(delta) === 1) {
          if (curMin === 0 && delta > 0 && st.hourAnim) {
            startAnim('hour', 850, 59, 0);
            return;
          }
          if ((curMin === 20 || curMin === 40) && st.stageAnim) {
            startAnim('stage', 480, prevMin, curMin);
            return;
          }
          if (st.minAnim) {
            startAnim('minute', 260, prevMin, curMin);
            return;
          }
        }
        render(-1);
      });
    }
    if (playBtn) { playBtn.addEventListener('click', triggerFold); }

    if (presetItem) {
      applyingPreset = true;
      presetItem.set(detectPreset());
      applyingPreset = false;
    }
    syncVisibility();
    render(-1);
  });
};
