# UI Modernization Notes

## Mockup Intent

This first implementation batch establishes the dark engineering-style shell for a modernized oscilloscope UI. The immediate goal is to make the application feel closer to a contemporary lab instrument: a compact top command bar, darker low-glare chrome, clearer spacing, and consistent channel accents.

## Mockup Reference

There is not yet a bitmap/Figma asset checked into the repository. For this change, the canonical mockup reference is this document's token tables, interaction notes, and the wireframe below. That keeps the redesign reviewable in-repo and aligned with the Qt Widgets implementation constraints.

## Layout Map

```text
+-----------------------------------------------------------------------------------+
| Menu bar                                                                          |
+-----------------------------------------------------------------------------------+
| Toolbar: Run/Stop | Autoset | Save Capture | Refresh || Phosphor | Histogram ... |
+-----------------------------------------------------------------------------------+
| Scope viewport / measurements                                                     |
|                                                                                   |
|                                                           Right dock stack        |
|                                                           - Voltage / CH cards    |
|                                                           - Horizontal            |
|                                                           - Trigger               |
|                                                           - Spectrum / math       |
+-----------------------------------------------------------------------------------+
| Status bar                                                                        |
+-----------------------------------------------------------------------------------+
```

## Design Tokens

### Color system

| Token | Dark value | Intent |
|------|------------|--------|
| Window | `#ff171b22` | Main application chrome |
| Panel | `#ff1b2029` | Toolbars, menus, docks |
| Surface | `#ff12161d` | Inputs and dense controls |
| Border | `#ff2e3745` | Low-contrast separators |
| Text | `#ffeaeff7` | Primary labels |
| Muted text | `#ff96a3b5` | Secondary metadata |
| Accent | `#ff489ff5` | Selection and active states |
| CH1 | `#fff2d04f` | Primary voltage channel |
| CH2 | `#ff57a8ff` | Secondary voltage channel |
| Scope background | `#ff080c12` | Waveform area |
| Scope grid | `#ff2b3644` | Grid lines |
| Scope axes | `#ff4b5766` | Stronger axes |

### Metrics

| Token | Value |
|------|-------|
| Toolbar height | `42px` |
| Icon size | `18px` |
| XS / SM / MD / LG spacing | `4 / 8 / 12 / 16px` |
| Small / medium radius | `6 / 10px` |

## Interaction Notes

- Toolbar actions use hover and checked feedback through shared stylesheet rules.
- Run/Stop remains the primary command.
- Save Capture reuses the screenshot export flow instead of introducing a second capture path.
- Autoset is intentionally disabled until a real hardware/backend capability is wired, preventing misleading affordances.
- Saved layouts are preserved when possible; if restoration fails, the app falls back to the refreshed top-toolbar layout.

## Migration Notes

- Theme and Fusion-style preferences are persisted in both global `QSettings` and device config files.
- Startup precedence is now explicit: global `QSettings` drive the default application chrome, while an explicitly opened config file overrides theme/Fusion style for that session and re-applies the UI immediately after loading.
- No configuration version bump was introduced in this batch because the changes remain backward-compatible.
- Scope rendering colors can migrate to the shared `ui/designtokens.*` palette in later batches.

## Translation Status

- The UI modernization follow-up now completes the new/changed strings introduced by this redesign across the currently shipped Qt translation sources.
- Scope remains intentionally narrow: only the modernization strings were updated, while unrelated legacy `type="unfinished"` entries elsewhere in the locale files were left untouched.
- Updated files include `openhantek/translations/openhantek_{de,es,fr,it,pl,pt,ru,sv,zh}.ts`.

## Rendering Approach and Compatibility

- The waveform path still uses the existing dynamic VBO upload flow in `glscopegraph.cpp`; this batch does NOT introduce a broad shader or geometry rewrite.
- Default trace rendering remains `GL_LINE_STRIP` when interpolation is enabled and falls back to `GL_POINTS` when interpolation is disabled.
- `QSurfaceFormat::setSamples(4)` continues to request MSAA, and `GlScope` now reports whether multisampling is actually active at runtime.
- The renderer intentionally avoids relying on wide-line or line-smoothing features for the main trace path because GLSL 1.20 desktop drivers and OpenGL ES 2.0 / GLSL 1.00 do not guarantee consistent support.
- For compatibility/profiling, set `OPENHANTEK_TRACE_RENDER_POINTS=1` to force trace drawing through the point path without changing VBO generation.

## Fallback Constraints

- No QPainter fallback was added for live traces in this batch; that would be a broader rewrite with higher latency risk.
- The runtime fallback is intentionally narrow: it only switches the final draw mode for voltage/spectrum traces and leaves buffer uploads, shaders, and histogram rendering unchanged.
- Saved-state compatibility is preserved by keeping existing dock object names and by restoring a deterministic right-side dock stack only when `restoreState()` fails.

## Static Validation Checklist

- Confirm `restoreState()` is still used first and that fallback only runs when restoration fails.
- Confirm all right-side docks are re-added in the expected order: Voltage → Horizontal → Trigger → Spectrum.
- Confirm trace fallback does not alter interpolation preprocessing or VBO upload behavior.
- Confirm GLSL 1.20 / GLES 1.00 code paths still compile from the same shader sources and do not assume unsupported smoothing extensions.

## Performance Measurement Guidance

- Compare normal rendering vs `OPENHANTEK_TRACE_RENDER_POINTS=1` in demo mode to isolate line-strip rasterization cost from upload cost.
- Record the active GL/GLSL string from the About dialog before comparing platforms.
- When measuring repaint responsiveness, keep the same interpolation mode and phosphor depth to avoid mixing CPU-side graph generation changes with GPU-side rasterization changes.
- Prefer side-by-side manual profiling notes over synthetic benchmarks until a lightweight non-build profiling harness exists.
