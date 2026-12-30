module.exports = [
  {
    "type": "heading",
    "defaultValue": "Origami Clock"
  },
  {
    "type": "text",
    "defaultValue":
      '<div style="text-align:center;margin:6px 0 4px;">' +
      '  <canvas id="watchface-preview" width="260" height="260" ' +
      '    style="width:208px;height:208px;border-radius:50%;background:#FFFFFF;' +
      '    box-shadow:0 2px 10px rgba(0,0,0,0.22);display:inline-block;"></canvas>' +
      '  <div style="margin:8px 8px 2px;display:flex;align-items:center;gap:8px;justify-content:center;">' +
      '    <span id="preview-time-label" style="font-family:monospace;font-size:13px;min-width:48px;">10:25</span>' +
      '    <input id="preview-time-slider" type="range" min="0" max="1439" value="625" style="flex:1;max-width:170px;">' +
      '    <button id="preview-play-btn" type="button" style="padding:3px 9px;font-size:12px;">Fold</button>' +
      '  </div>' +
      '</div>'
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Clock & Rim"
      },
      {
        "type": "select",
        "messageKey": "RimTicksStyle",
        "defaultValue": "2",
        "label": "Rim Ticks",
        "options": [
          { "label": "None", "value": "1" },
          { "label": "Minimal (12 notches)", "value": "0" },
          { "label": "Marked (12 + 60 dots)", "value": "2" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "ShowMinuteTab",
        "defaultValue": true,
        "label": "Folded Minute Rim Tab"
      },
      {
        "type": "select",
        "messageKey": "CenterDisplay",
        "defaultValue": "0",
        "label": "Time Readout",
        "description": "Automatically dodges the paper and minute tab between 6 and 12 o'clock.",
        "options": [
          { "label": "None", "value": "0" },
          { "label": "Hour numeral", "value": "1" },
          { "label": "Compact time (H:MM)", "value": "2" }
        ]
      },
      {
        "type": "select",
        "messageKey": "TimeMode",
        "defaultValue": "0",
        "label": "Time Format",
        "options": [
          { "label": "12-hour", "value": "0" },
          { "label": "24-hour", "value": "1" }
        ]
      },
      {
        "type": "select",
        "messageKey": "DateDisplay",
        "defaultValue": "2",
        "label": "Date Readout",
        "options": [
          { "label": "None", "value": "0" },
          { "label": "Day (29)", "value": "1" },
          { "label": "Weekday (TUE)", "value": "7" },
          { "label": "Month (DEC)", "value": "8" },
          { "label": "Weekday + Day (TUE 29)", "value": "2" },
          { "label": "Month + Day (DEC 29)", "value": "3" },
          { "label": "Month/Day (12/29)", "value": "4" },
          { "label": "Day/Month (29/12)", "value": "5" },
          { "label": "Full (TUE DEC 29)", "value": "6" }
        ]
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Sun & Moon Lighting"
      },
      {
        "type": "select",
        "messageKey": "SolarLightingMode",
        "defaultValue": "3",
        "label": "Lighting Mode",
        "description": "Uses your phone's location to track the Sun, Moon, and eclipses.",
        "options": [
          { "label": "Off (static studio light)", "value": "0" },
          { "label": "Long moving shadow & facets only", "value": "1" },
          { "label": "Low-sun dimming only", "value": "2" },
          { "label": "Full day–night dimming", "value": "3" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "SoftShadows",
        "defaultValue": false,
        "label": "Soft Cast Shadows",
        "description": "Adds a dithered soft outer edge to paper and minute-tab shadows."
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Motion"
      },
      {
        "type": "select",
        "messageKey": "HourHandMotion",
        "defaultValue": "0",
        "label": "Hour Tip Motion",
        "options": [
          { "label": "Step (aligned to hour)", "value": "0" },
          { "label": "Smooth drift", "value": "1" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "HourAnimEnabled",
        "defaultValue": true,
        "label": "Top-of-Hour Unfold & Rotate (:00)"
      },
      {
        "type": "toggle",
        "messageKey": "StageSnapAnimEnabled",
        "defaultValue": true,
        "label": "Stage Lock-In Bounce (:20 & :40)"
      },
      {
        "type": "toggle",
        "messageKey": "MinuteFoldAnimEnabled",
        "defaultValue": true,
        "label": "Per-Minute Crease & Tab Slide",
        "description": "Turn off for longest battery life."
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Palette"
      },
      {
        "type": "select",
        "id": "palette-preset",
        "defaultValue": "washi",
        "label": "Theme Preset",
        "options": [
          { "label": "Washi & Indigo (Default)", "value": "washi" },
          { "label": "Nocturne Jade", "value": "jade" },
          { "label": "Terracotta Cream", "value": "terracotta" },
          { "label": "Custom", "value": "custom" }
        ]
      },
      { "type": "color", "messageKey": "BackgroundColor",   "defaultValue": "0xFFFFFF", "label": "Background" },
      { "type": "color", "messageKey": "ShadowColor",       "defaultValue": "0xAAAAAA", "label": "Cast Shadow" },
      { "type": "color", "messageKey": "FoldLitColor",      "defaultValue": "0xFFFFFF", "label": "Front Sheet (Lit)" },
      { "type": "color", "messageKey": "FoldShadowColor",   "defaultValue": "0xAAAAAA", "label": "Front Sheet (Shadow)" },
      { "type": "color", "messageKey": "ActiveLitColor",    "defaultValue": "0xAAAAFF", "label": "Inner Lining (Lit)" },
      { "type": "color", "messageKey": "ActiveShadowColor", "defaultValue": "0x5555AA", "label": "Inner Lining (Shadow)" },
      { "type": "color", "messageKey": "HourLitColor",      "defaultValue": "0xFF5555", "label": "Hour Tip (Lit)" },
      { "type": "color", "messageKey": "HourShadowColor",   "defaultValue": "0xAA0000", "label": "Hour Tip (Shadow)" },
      { "type": "color", "messageKey": "CreaseColor",       "defaultValue": "0x000055", "label": "Creases, Ticks & Text" },
      { "type": "color", "messageKey": "AccentColor",       "defaultValue": "0xAA0000", "label": "Active Hour Accent" }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];
