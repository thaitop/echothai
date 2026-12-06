---
version: alpha
name: EchoThai
description: Visual system for the EchoThai web flasher. Warm paper-grey canvas, signal-orange action, electric-violet and ink halftone fields, Kanit 800 walls of Thai, Anuphan 500 body, pill controls and large soft-cornered tiles. Derived from caldera.xyz (Dec 2026) and rebuilt for Thai.
colors:
  primary: "#FC5000"
  primary-pressed: "#EB4A00"
  secondary: "#524AE9"
  tertiary: "#F5F28E"
  neutral: "#E2E2DF"
  surface: "#E2E2DF"
  surface-raised: "#F7F6F2"
  surface-inverse: "#070607"
  on-surface: "#070607"
  on-surface-variant: "#4F4E4E"
  on-primary: "#F7F6F2"
  on-secondary: "#F7F6F2"
  on-inverse: "#F7F6F2"
  ink-900: "#151317"
  ink-800: "#1F1E1F"
  grey-600: "#757473"
  grey-500: "#8A8A89"
  grey-400: "#A0A09E"
  grey-300: "#C7C6C4"
  grey-200: "#DFDEDB"
  sand: "#EADAC7"
  error: "#E21B00"
  success: "#177C5E"
  info: "#1358DF"
typography:
  headline-display:
    fontFamily: Kanit
    fontSize: 160px
    fontWeight: 800
    lineHeight: 1.1
    letterSpacing: -0.02em
  headline-hero:
    fontFamily: Kanit
    fontSize: 120px
    fontWeight: 800
    lineHeight: 1.1
    letterSpacing: -0.02em
  headline-xl:
    fontFamily: Kanit
    fontSize: 72px
    fontWeight: 800
    lineHeight: 1.15
    letterSpacing: -0.015em
  headline-lg:
    fontFamily: Kanit
    fontSize: 56px
    fontWeight: 800
    lineHeight: 1.15
    letterSpacing: -0.01em
  headline-md:
    fontFamily: Kanit
    fontSize: 48px
    fontWeight: 800
    lineHeight: 1.15
    letterSpacing: -0.01em
  headline-sm:
    fontFamily: Kanit
    fontSize: 40px
    fontWeight: 800
    lineHeight: 1.15
  headline-xs:
    fontFamily: Kanit
    fontSize: 36px
    fontWeight: 800
    lineHeight: 1.15
  counter:
    fontFamily: Kanit
    fontSize: 56px
    fontWeight: 800
    lineHeight: 1
  title:
    fontFamily: Kanit
    fontSize: 28px
    fontWeight: 700
    lineHeight: 1.3
  body-xl:
    fontFamily: Anuphan
    fontSize: 28px
    fontWeight: 500
    lineHeight: 1.6
  body-reading:
    fontFamily: Anuphan
    fontSize: 22px
    fontWeight: 500
    lineHeight: 1.75
  body-lg:
    fontFamily: Anuphan
    fontSize: 18px
    fontWeight: 500
    lineHeight: 1.7
  body-md:
    fontFamily: Anuphan
    fontSize: 16px
    fontWeight: 500
    lineHeight: 1.7
  label-button:
    fontFamily: Anuphan
    fontSize: 18px
    fontWeight: 600
    lineHeight: 1.3
  label-lg:
    fontFamily: Anuphan
    fontSize: 18px
    fontWeight: 500
    lineHeight: 1.4
  label-md:
    fontFamily: Anuphan
    fontSize: 16px
    fontWeight: 500
    lineHeight: 1.4
  label-sm:
    fontFamily: Anuphan
    fontSize: 14px
    fontWeight: 500
    lineHeight: 1.4
  mono:
    fontFamily: IBM Plex Mono
    fontSize: 14px
    fontWeight: 400
    lineHeight: 1.5
rounded:
  none: 0px
  xs: 8px
  sm: 16px
  md: 20px
  lg: 24px
  xl: 40px
  xxl: 72px
  full: 800px
spacing:
  xs: 8px
  sm: 12px
  md: 16px
  lg: 24px
  xl: 40px
  xxl: 56px
  section-sm: 96px
  section-md: 160px
  section-lg: 200px
  gutter: 16px
  margin: 56px
  max-width: 1808px
components:
  button-primary:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    typography: "{typography.label-button}"
    rounded: "{rounded.full}"
    padding: 12px 28px
    height: 56px
  button-primary-hover:
    backgroundColor: "{colors.primary-pressed}"
  button-primary-sm:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    rounded: "{rounded.full}"
    padding: 8px 24px
    height: 48px
  button-primary-lg:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    typography: "{typography.label-button}"
    rounded: "{rounded.full}"
    padding: 14px 32px
    height: 64px
  button-secondary:
    backgroundColor: transparent
    textColor: "{colors.on-surface}"
    typography: "{typography.label-button}"
    rounded: "{rounded.full}"
    padding: 12px 28px
    height: 56px
  button-secondary-hover:
    backgroundColor: "{colors.grey-200}"
  button-ink:
    backgroundColor: "{colors.surface-inverse}"
    textColor: "{colors.on-inverse}"
    typography: "{typography.label-button}"
    rounded: "{rounded.full}"
    padding: 12px 28px
    height: 56px
  button-ink-hover:
    backgroundColor: "{colors.ink-800}"
  play-button:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    rounded: "{rounded.full}"
    size: 80px
  play-button-on-orange:
    backgroundColor: "{colors.surface-inverse}"
    textColor: "{colors.on-inverse}"
    rounded: "{rounded.full}"
    size: 112px
  nav-bar:
    backgroundColor: "{colors.surface-raised}"
    textColor: "{colors.on-surface}"
    typography: "{typography.label-md}"
    rounded: "{rounded.full}"
    padding: 8px 8px 8px 20px
    height: 64px
  card:
    backgroundColor: "{colors.surface-raised}"
    textColor: "{colors.on-surface}"
    rounded: "{rounded.xl}"
    padding: 40px
  card-accent:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    rounded: "{rounded.xl}"
    padding: 40px
  card-violet:
    backgroundColor: "{colors.secondary}"
    textColor: "{colors.on-secondary}"
    rounded: "{rounded.xl}"
    padding: 40px
  card-inverse:
    backgroundColor: "{colors.surface-inverse}"
    textColor: "{colors.on-inverse}"
    rounded: "{rounded.xl}"
    padding: 40px
  highlight-accent:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    rounded: "{rounded.sm}"
    padding: 0 0.12em
  sentence-highlight:
    backgroundColor: "{colors.surface-inverse}"
    textColor: "{colors.on-inverse}"
    rounded: "{rounded.xs}"
    padding: 0.05em 0.2em
  stat-tile:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    typography: "{typography.headline-lg}"
    rounded: "{rounded.xl}"
    padding: 40px
  tag-chip:
    backgroundColor: "{colors.tertiary}"
    textColor: "{colors.on-surface}"
    typography: "{typography.label-sm}"
    rounded: "{rounded.full}"
    padding: 4px 12px
  icon-tile:
    backgroundColor: "{colors.surface-inverse}"
    textColor: "{colors.on-inverse}"
    rounded: "{rounded.md}"
    size: 80px
  social-button:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.on-primary}"
    rounded: "{rounded.full}"
    size: 112px
  segment-pill:
    backgroundColor: "{colors.surface-raised}"
    textColor: "{colors.on-surface}"
    typography: "{typography.label-sm}"
    rounded: "{rounded.xl}"
    padding: 16px
---

# Design System: EchoThai

## Overview

**Creative North Star: "The Voice As Halftone"**

EchoThai is firmware that reads Thai books aloud on a Metalio E-Ink4-Plus, offline. Its web flasher looks like an editorial poster, not a dark tech site. It sits on a **warm, light paper-grey canvas** (`#E2E2DF`), not black. The system was derived from caldera.xyz and rebuilt for Thai text and for this product. The mood comes from three elements:

1. **Heavy display type in huge sizes.** Kanit 800 sets walls of Thai, up to 120px on this page (160px is in the system).
2. **Hot orange, electric violet and ink in large flat or halftone dot fields.** The dots are the brand's texture, and in the sample player they become data: each dot column is the real loudness of a real clip.
3. **Big soft-cornered tiles** (40px radius) laid out as a mosaic on a 16px gap.

The device's own reading highlight (a box around the words being read) carries through the page: it marks the headline's accent word and walks through the sentences of each sample clip.

**Key Characteristics:**
- Paper-grey canvas, bone tiles, ink and colour tiles. Flat, no shadows.
- Orange is the one colour that means "click". Text on orange is always bone.
- Halftone dot fields per tile colour; dot waveforms in the players.
- A thick-outlined line-art E-Ink4-Plus with a real screenshot inside.
- Dotted rules and dividers; solid strokes only in line art.
- Thai-safe line heights everywhere.

## Colors

The palette is built on warm neutrals (paper and bone), with a single hot accent for every action and two partner field colours.

### Primary
- **Signal Orange** (`#FC5000`): every CTA, the play buttons on bone, violet and ink tiles, the wordmark, the accent-word highlight, step counters, list markers, progress bars and focus rings. **Pressed Orange** (`#EB4A00`) is the hover state. Text and icons on orange are bone.

### Secondary
- **Electric Violet** (`#524AE9`): a field colour for tiles that hold the device art, the OTA tile and one sample player. Text on violet is bone. Never used as a text or button colour.

### Tertiary
- **Highlighter Yellow** (`#F5F28E`): small chips only (the release version chip, the device spec chip). Never on large areas.

### Neutral
- **Paper Grey** (`#E2E2DF`): the page background and the `theme-color`.
- **Bone** (`#F7F6F2`): text tiles, the nav pill, the install dialog, and text on violet and ink.
- **Ink** (`#070607`): all body text and headlines on light surfaces, ink tiles. Use it instead of pure `#000`. **Ink 800** (`#1F1E1F`) is the hover for ink buttons.
- **Soft Ink** (`#4F4E4E`): secondary text on paper and bone, dotted dividers on ink tiles.
- **Greys** (`#8A8A89`, `#C7C6C4`, `#DFDEDB`): inactive dialog steps, body text on ink tiles (`#C7C6C4`), disabled buttons, code and note backgrounds, outline-button hover (`#DFDEDB`).
- **In the system, not used on this page:** `#151317`, `#757473`, `#A0A09E`, sand `#EADAC7`, and the status colours error `#E21B00`, success `#177C5E`, info `#1358DF`.

### Named Rules
**The One Click Colour Rule.** Orange is the only colour that means "click". The only exception is the ink button on an orange tile, where an orange button would vanish.

**The Bone On Orange Rule.** Any text or icon on orange is bone (`#F7F6F2`), as the owner decided. Bone on orange is 3.1:1, which passes WCAG AA only for large text, so button labels are weight 600 at 18px or larger, and small text is kept off orange where possible.

## Typography

**Display Font:** Kanit 800 and 700 (fallback Anuphan, sans-serif)
**Body Font:** Anuphan 500 and 600 (fallback Noto Sans Thai, system-ui, sans-serif)
**Label/Mono Font:** IBM Plex Mono 400 (fallback Anuphan, ui-monospace)

**Character:** Kanit is the Thai-capable stand-in for Caldera's tall, poster-like display face. Anuphan is a loopless, geometric Thai sans that holds up at 500 next to the heavy headlines.

**Self-hosted fonts.** All fonts are self-hosted woff2 files in `fonts/`, declared with `@font-face` and split into a Thai subset and a Latin subset with `unicode-range`, `font-display: swap`. Kanit ships 700 and 800; Anuphan ships one 500–600 file per subset; IBM Plex Mono ships 400 Latin only. The Kanit 800 Thai and Anuphan Thai files are preloaded. There is no Google Fonts CDN link. Weights not shipped (Anuphan 400, Kanit below 700) are not available.

### Hierarchy
Headline sizes are fluid. The token is the desktop maximum; the clamp floor is the mobile endpoint.
- **Hero** (Kanit 800, `clamp(52px, 7vw, 120px)`, 1.1, -0.02em): the page headline, three short lines.
- **Section headline** (Kanit 800, `clamp(44px, 5.6vw, 72px)`, 1.15, -0.015em): one per section.
- **Feature headline** (Kanit 800, `clamp(36px, 3.8vw, 56px)`, 1.15, -0.01em): feature-row titles.
- **Card headline** (Kanit 800, `clamp(32px, 3vw, 40px)` to `clamp(28px, 2.4vw, 36px)`, 1.15): install card, themes, after-install and voice tiles.
- **Step counter** (Kanit 800, 56px, 1): numbered steps.
- **Title** (Kanit 700, `clamp(24px, 2vw, 28px)`, 1.3): player titles, fact headings, release title, step titles (24px).
- **Reading text** (Anuphan 500): the hero clip at `clamp(20px, 1.7vw, 28px)` / 1.6, other clips at `clamp(18px, 1.4vw, 22px)` / 1.75.
- **Body** (Anuphan 500, 16px / 1.7; lead text 18px / 1.7): paragraph widths 40–52ch.
- **Button label** (Anuphan 600, 18px / 1.3; 16px in small buttons).
- **Label** (Anuphan 500, 14px / 1.4): chips, fine print, theme captions.
- **Mono** (IBM Plex Mono 400, 14px): code, release metadata, progress percent.

### Thai typesetting rules
- **Line height must be looser than the original.** Caldera used 0.94–1.0 for headlines, which clips Thai upper vowels and tone marks (ั ิ ี ่ ้ ๊ ๋) and lower vowels (ุ ู). Use ≥1.1 for display and 1.6–1.75 for body and reading text.
- **Sizes are smaller than the original** (189→160, 136→120, 80→72), because Kanit is wider than the original condensed face.
- Don't use `letter-spacing` above 0 on Thai text, and don't use `text-transform: uppercase` on blocks that mix Thai and English.
- Thai has no spaces between words. Wrap each phrase that must not break in a no-wrap span and let headlines use `text-wrap: balance` (paragraphs use `pretty`). A zero-width space or `<wbr>` at word breaks is the fallback for long runs.
- Set `lang="en"` on English passages inside the Thai page.

### Named Rules
**The Reading Highlight Rule.** The device's reading highlight is the one text treatment beyond weight and size: a box around the words being read, `box-decoration-break: clone` so it wraps cleanly over Thai lines.

## Layout

- **Full-bleed with a fluid side margin** (`clamp(12px, 2.9vw, 56px)`). Tiles run nearly the full width of the screen.
- **Gutter between tiles is 16px** everywhere, so the tiles read as one mosaic.
- **Generous vertical rhythm between sections**: `clamp(96px, 9vw, 160px)`. Section heads sit 32–56px above their tiles.
- **Tile padding** is fluid, `clamp(24px, 2.6vw, 40px)`.
- **Hero:** the headline sits top left; a bone intro tile with the install CTA sits top right; a wide orange sample-player tile sits bottom left; a violet halftone tile with the device sits bottom right (`1fr / 0.42fr` columns).
- **Section head:** headline left, a short soft-ink paragraph right, bottom-aligned (`1fr / 0.8fr`).
- **Feature rows:** a bone text tile beside a colour field holding the device, `0.82fr / 1fr`, alternating sides.
- **Install:** a 2×2 grid of steps, install card, OTA tile and after-install tile, followed by a full-width orange voice-pack tile.
- **Nav:** a sticky floating bone pill, 16px from the top.
- **Breakpoints:** at 1100px the headline and intro span full width; at 900px every two-column grid becomes one column and dotted dividers turn horizontal; at 760px the nav links hide, the hero stacks, primary CTAs go full width and the theme row becomes 2 columns.

## Elevation & Depth

**Flat, no shadows at all.** Depth comes from tone and texture:

- **Tonal layers:** paper canvas → bone tiles → orange, violet and ink tiles.
- **Halftone dot fields:** one SVG per field colour, dots on a 26px grid whose radius falls off from one corner. Each colour tile carries the field of a partner colour: ink dots on violet, violet dots on orange, orange dots on ink, anchored to a bottom corner at 110–120% width (38% on the OTA tile).
- **Line art:** the device is a thick-outlined drawing, which gives depth inside the tile instead of shadows.
- The only overlay is the install dialog backdrop, ink at 60%.

### Named Rules
**The Flat Tone Rule.** No `box-shadow`, gradient glow or blur anywhere. Depth is tone, dots and line.

## Shapes

- **Tiles: 40px radius** is the main shape, fluid to 28px on small screens. Large tiles may go to 72px (not used on this page).
- **Buttons, nav, chips, progress bars: full pills** (800px). Play buttons are circles.
- **Small radii:** 20px for notes inside tiles, 16px for the accent highlight, screenshot frames and dialog notes, 8px for code, sentence highlights and focus rings.
- **Dotted lines:** the outline button, nav divider, fact and step dividers, release and SD dividers, theme captions, link underlines and the footer link separators are 2px dotted.
- **Solid strokes belong to line art only:** the device outline (6px ink), which also frames the Home theme screenshots.
- **Notched / interlocking corners** (a concave cut where tiles meet, like links in a chain) remain in the system but are not used on this page yet.

## Components

### Buttons
- **Shape:** full pill (800px), 56px tall; small 48px (nav), large 64px (install).
- **Primary:** orange with bone label at Anuphan 600, 18px, an optional 22px inline SVG icon at a 10px gap. Hover is pressed orange; press scales to 0.97 over 160ms.
- **Secondary (outline):** transparent with a 2px dotted ink outline inset by 2px and ink label; hover fills `#DFDEDB`.
- **Ink:** ink with bone label, used only on orange tiles; hover ink 800.
- **Disabled:** grey 300 with soft-ink label, `not-allowed` cursor.
- **Focus:** 3px orange outline, 3px offset, 8px radius; ink outline inside orange tiles.

### Chips
- **Style:** yellow pill, ink label at 14px, 4px 12px padding. A mono variant carries device specs. A chip whose value is empty hides itself.

### Cards / Containers
- **Corner Style:** 40px (fluid to 28px).
- **Background:** bone, orange, violet or ink. Text is ink on bone, bone on orange, violet and ink (body text on ink is grey 300).
- **Shadow Strategy:** none; see Elevation & Depth.
- **Internal Padding:** `clamp(24px, 2.6vw, 40px)`; art tiles are unpadded and clip their contents.

### Navigation
- **Style:** a sticky bone pill, 64px tall: orange Kanit 800 wordmark with the logo, a dotted divider, pill-shaped text links that fill `#DFDEDB` on hover, and a small primary button. Below 760px only the wordmark and button remain. It starts full width; after 24px of scroll it shrinks to a centred 920px pill (340px on phones) over 420ms.

### Headline Accent
- The accent word of the hero headline wears the device's reading highlight: an orange box (16px radius, `0 0.12em` padding) with bone text. Only one word per page.

### Sample Player
The page's signature. A figure on an orange, violet or ink tile:
- **Play button:** 80px circle, 112px in the hero (`clamp(80px, 7.8vw, 112px)`), inline SVG play and pause icons at 34% width. Orange with bone icon on violet and ink tiles; ink with bone icon on the orange tile. Press scales to 0.95.
- **Dot waveform:** 80 columns of dots built from the clip's real loudness (80 bins, levels 0–9 measured with ffmpeg). Each column has as many dots as its level, centred, shrinking toward the ends; silent columns are a single tiny dot. Two copies are stacked: a dim copy (ink at 55%, 60% on violet; bone at 40% on ink) and a lit copy (bone; orange on ink) clipped to the play position, so the dots light left to right with progress.
- **Seek:** an invisible range input covers the waveform, so the waveform is the seek slider. Its focus ring outlines the whole waveform (3px bone, ink on orange, 12px radius). It announces the time as "current of total".
- **Sentence highlight:** the clip text is split into sentences with start times. The sentence being spoken gets the reading highlight (8px radius): ink with bone text on orange, bone with ink text on violet, orange with bone text on ink. In the hero player the other sentences dim to 70% while playing. Colour change over 220ms.
- **Behaviour:** one clip plays at a time; the time readout shows "current / total" while playing; without JavaScript the native audio control shows instead.

### Device Frame
- A line-art E-Ink4-Plus (bone body, 6px ink outline, side buttons) drawn as an SVG with a hole for the screen, laid over a real device screenshot (cropped to fill, bone behind). Aspect 448:750. It sits centred near the top of a colour tile, rotated a few degrees in the hero and install card.

### Halftone Fields
- One SVG per colour: ink, violet, orange and grey dots. Pair each tile colour with a partner field as described in Elevation & Depth. The grey field (dots `#C7C6C4` falling off from the top centre, for section backgrounds on paper) remains in the system but is not used on this page yet.

### Steps List
- An ordered list on an ink tile: each item has an orange Kanit 800 counter at 56px in a 64px column, a bone Kanit 700 title at 24px and grey 300 body text. Items are separated by 2px dotted soft-ink rules. Plain ordered lists elsewhere use orange or Kanit 700 markers.
- **Install card:** the section's hero. A full-width ink tile split about 60/40: the left holds the yellow hardware chip, a Kanit 800 title up to 72px, the steps list, an 80px primary button with a 24px label, then the release notes and SD fallback; the right is an orange panel with violet halftone and the tilted line-art device bleeding off the bottom. Stacks to one column below 900px.

### Install Dialog
- A bone dialog with a 40px radius over a 60% ink backdrop. Progress steps use a dotted grey circle (waiting), a spinning orange ring (active, static under reduced motion) and a filled orange circle with a bone tick (done). The progress bar is an orange pill in a `#DFDEDB` pill track.

### In the system, not on this page yet
Stat tiles, icon tiles, social circles, segment pills, blog cards with yellow chips, and the notched-corner tile joins keep their tokens for future surfaces.

## Do's and Don'ts

### Do:
- **Do** use orange `#FC5000` for every action, with bone text at weight 600.
- **Do** set every headline in Kanit 800 with slightly tight letter spacing and line height ≥1.1, and size it with a clamp whose floor works at 390px wide.
- **Do** use the 40px radius and 16px gap consistently, so the tiles read as one mosaic.
- **Do** use halftone dot fields as the brand's texture, pairing each tile colour with a partner dot colour.
- **Do** use the reading highlight (a box around the words) for emphasis, never colour alone.
- **Do** use dotted lines for borders, dividers and link underlines.
- **Do** self-host fonts as Thai and Latin woff2 subsets.
- **Do** keep contrast at WCAG AA.

### Don't:
- **Don't** use drop shadows, gradient glows or glassmorphism. The style is flat, built from tone.
- **Don't** use violet or yellow on buttons or text. Violet is a field colour; yellow is only for small chips.
- **Don't** put bone or white text on orange.
- **Don't** use pure black `#000` or pure white `#FFF`. Use ink `#070607` and bone `#F7F6F2`.
- **Don't** set body text at weight 400 next to display headlines. Use 500.
- **Don't** mix sharp corners into the layout. Everything has rounded corners.
- **Don't** use solid lines as dividers; solid strokes are for line art only.
- **Don't** set line height below 1.1 for Thai headlines or below 1.6 for Thai body text.
- **Don't** load fonts from the Google Fonts CDN.
