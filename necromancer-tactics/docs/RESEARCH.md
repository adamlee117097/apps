# Phase 0 Research

Research date: 2026-11-25, on Linux, not on the Mac mini. Corrected 2026-11-26
after an independent audit that re-opened every cited page (see "Audit" below).

How to read this document:

- Quoted text is verbatim from the linked page, and the quotations are checked
  by script (`tools/citations/check_doc.py`). A claim without a quotation was
  read from the linked page; a claim with no link is arithmetic, or is marked.
- **Unverified** means no primary source was found. The text says what would
  settle it.
- **Inference** marks a conclusion drawn by Claude from sourced facts. It is not
  a sourced fact.
- Statements that something is absent ("no Apple page says...") cover the pages
  that were read, which are the ones linked. They are not claims about every
  page Apple publishes.
- Apple's documentation pages are rendered by JavaScript. They were read through
  the JSON that backs each page. The links are the normal page URLs.
- Later findings about the Mac, the toolchain and the free account are in
  `MAC_SETUP.md`, which supersedes section 2 here where they differ.

**Audit, 2026-11-26.** Five auditors re-opened the cited pages and reported 69
problems: 9 that could mislead, 38 inaccurate details and 22 cosmetic. All were
reviewed and the text below is corrected. The ones that changed a conclusion:
Unity does recognise iPhone Duo as a device (5.6); the two displays are a
quarter-turn apart, so one map does not simply scale between them (section 1);
Apple's statements on orientation locking conflict (3.1); Xcode Cloud on a free
account is contradicted by Apple's own pages (2.2); and Game Center needs the
paid program (2.2). The engine recommendation in section 8 stands.

## 1. Target hardware, re-verified

Sources for this section unless noted: Apple's spec page,
<https://www.apple.com/iphone-duo/specs/>, and Apple's press release,
<https://www.apple.com/newsroom/2026/09/apple-unveils-iphone-duo/>.

| Brief says | Apple says | Result |
|---|---|---|
| Released October 23, 2026 | "Pre-orders begin Friday, October 16, with availability beginning Friday, October 23." (press release) | Confirmed |
| Runs iOS 27 | The spec page lists iOS 27 under the heading Operating System. Press release: "iPhone Duo will be available with iOS 27.1." | Confirmed. Ships with 27.1 |
| Inner 7.6-inch OLED, 1878×2670, 430 ppi | "7.6‑inch (diagonal) all‑screen OLED folding display", "1878‑by‑2670-pixel resolution at 430 ppi" | Confirmed |
| Outer 5.4-inch OLED, 1398×2034, 460 ppi | "5.4‑inch (diagonal) all‑screen OLED display", "1398‑by‑2034-pixel resolution at 460 ppi" | Confirmed |
| Inner display roughly 4:3 | Computed from Apple's pixel counts (Apple gives no ratio figure): 2670 / 1878 = 1.42. 4:3 is 1.33, 3:2 is 1.50 | **Correction.** The inner display is about 1.42:1, between 4:3 and 3:2 |
| Wider than tall when open | Open: "Width: 6.48 inches (164.6 mm)", "Height: 4.64 inches (117.8 mm)" | Confirmed |
| 120Hz on both displays | Under Both displays: "ProMotion technology with adaptive refresh rates up to 120Hz" | Confirmed |
| A20 Pro, 6-core CPU (2 performance + 4 efficiency) | "6‑core CPU with 2 super cores and 4 efficiency cores" | Confirmed. Apple's term is "super cores" |
| 7-core GPU with Neural Accelerators, dual 16-core Neural Engine, ray tracing | "7‑core GPU with Neural Accelerators", "Dual 16‑core Neural Engine", "Hardware‑accelerated ray tracing" | Confirmed |
| RAM not listed | No RAM figure on the spec page | Confirmed. RAM is **unverified**; reading `ProcessInfo.physicalMemory` on the device would settle it |
| Apple Pencil (USB-C) on the inner display, no hover | "Supports Apple Pencil (USB-C)" is listed under Both displays. Footnote: "Hover is not supported when using Apple Pencil (USB-C) with iPhone Duo." | Hover: confirmed. **Correction:** the spec page lists Pencil support under both displays, not only the inner one. See 1.1 |
| No hinge or angle sensor listed | Under Sensors the spec page lists six items: Touch ID fingerprint sensor, barometer, high dynamic range gyro, high-g accelerometer, proximity sensor, four ambient light sensors | Confirmed for the spec page. iOS does expose the hinge angle to apps. See 3.2 |
| Dual battery, vapor-cooled | "Dual built-in rechargeable lithium‑ion batteries". Press release: "a custom-designed vapor chamber and a dual-battery architecture" | Confirmed |

Other facts that matter for the game:

- **Both displays have nearly the same shape, but a quarter-turn apart.** Press
  release: "Both displays share the same aspect ratio, so content scales
  proportionally, ensuring visual continuity." By pixel count the outer display
  is 2034 / 1398 = 1.455 and the inner is 2670 / 1878 = 1.42, so they are close
  but not identical. Their long sides point different ways. Closed, the phone is
  "Width: 3.31 inches (84.1 mm)" by "Height: 4.64 inches (117.8 mm)", so the
  outer display is taller than wide. Open, it is "Width: 6.48 inches (164.6 mm)"
  by the same height, so the inner display is wider than tall.
  Inference: one map shape fits both displays with small margins only if the map
  is turned a quarter-turn between them, or the player turns the phone. Kept the
  same way up, a map of 16 columns by 12 rows fills only about half the height
  of the outer display (1398 / 16 = 87 pixels per tile; 12 × 87 = 1044 of 2034
  pixels). The design document handles this by showing part of the map on the
  outer display (GDD 12.3).
- **Authentication is Touch ID**, not Face ID: "Fingerprint sensor built into the
  side button".
- **Split View exists on iPhone Duo.** Press release: "Split View allows users to
  open two apps side by side on iPhone for the first time." Apple's tech talk
  says every app takes part: "All apps participate in multitasking on iPhone
  Duo, where two apps can be placed in a side-by-side layout."
  <https://developer.apple.com/videos/play/tech-talks/111464/> The user can
  therefore move the game to one side of the inner display, and the game must
  resize.
- Apple markets gaming on it: "the vapor chamber sustains it for high-frame-rate
  gaming and multitasking on the large display."

### 1.1 Apple Pencil details

- Pencil support needs **iOS 27.2**, not 27.1. Apple Support: "You can use Apple
  Pencil (USB-C) with these iPad models with iPadOS 17.1.1 or later, and with
  iPhone Duo with iOS 27.2". <https://support.apple.com/en-us/108937> iOS 27.2
  has been public since 26 October 2026 (`MAC_SETUP.md` section 3).
- **Apple Pencil (USB-C) has no pressure sensitivity.** Apple's comparison table
  marks Pressure sensitivity as "Compatible with Apple Pencil Pro" and "Not
  compatible with Apple Pencil (USB-C)". It does have tilt: "Apple Pencil (USB‑C)
  provides pixel-perfect precision, low latency, and tilt sensitivity".
  <https://www.apple.com/apple-pencil/>
- Apple Pencil Pro is not listed as working with iPhone Duo on that support page.
  Only the USB-C model is.

Consequence for the design: Apple Pencil (USB-C) has tilt but no pressure, and on
iPhone Duo no hover. Inference: Apple does not say separately that tilt works on
iPhone Duo; hover is the only exception it lists for iPhone Duo, so tilt is
assumed and should be confirmed on the device. Any control that depends on
pressing harder is not possible. Drawing movement paths and precise taps only
need position, so they are unaffected.

## 2. Build pipeline and environment (brief 2.1)

This section records what Phase 0 found. `MAC_SETUP.md` has the fuller, later
research and the step-by-step plan for the Mac.

### 2.1 Xcode and macOS versions

Source: <https://developer.apple.com/xcode/system-requirements> (table "Latest
Xcode versions").

| Xcode | Requires | iOS SDK |
|---|---|---|
| 27.3 beta 2 | macOS Tahoe 26.6 or later | iOS 27.3 |
| 27.2 | macOS Tahoe 26.6 or later | iOS 27.2 |
| 27.1 | macOS Tahoe 26.6 or later | iOS 27.1 |
| 27 | macOS Tahoe 26.6 or later | iOS 27 |

- **Xcode 27.1 is the minimum for a full-screen iPhone Duo build.** Apps built
  with older SDKs still run ("Your app will work on iPhone Duo even if you
  haven't built it with the iOS 27 SDK."), but not edge to edge. Apple's tech
  talk: "When you build your app with the iOS 27.1 SDK, your app extends to the
  edge of the screen" and "To get the full-screen experience, download Xcode
  27.1. Choose the iPhone Duo simulator to run your app in Device Hub."
  <https://developer.apple.com/videos/play/tech-talks/111461/>
- All the fold APIs in section 3 are marked iOS 27.1.
- Recommendation: install **Xcode 27.2** (the current release). It includes the
  27.1 APIs and matches the iOS version that Pencil support needs.
- **The Mac must be an Apple silicon Mac on macOS Tahoe 26.6 or later.** Adam's
  Mac mini is the 2024 model with an M4 and 16 GB, and Apple lists it as
  compatible with macOS Tahoe 26 and macOS 27. Sources and detail:
  `MAC_SETUP.md` section 1.
- There is an iPhone Duo **simulator** with fold controls: "Use the control
  buttons at the bottom of the screen to open, close, rotate, or fold iPhone
  Duo." <https://developer.apple.com/videos/play/tech-talks/111461/> Simulators
  have limits: "simulators run within Device
  Hub on your Mac and don't replicate the performance or features of a physical
  device."
  <https://developer.apple.com/documentation/xcode/running-your-app-on-simulated-or-physical-devices>
  What the simulator cannot show is listed in `MAC_SETUP.md` section 6.

### 2.2 Apple account: free vs paid

Source: <https://developer.apple.com/help/account/basics/about-your-developer-account>

Free account (an Apple Account signed in to Xcode, shown as "Personal Team"):

- "To install and test your apps on a personal device, you'll need to sign in to
  your Apple Account in Xcode."
- "You can register up to 10 App IDs, which expire after 7 days."
- "You can register up to 3 devices, which expire after 7 days."
- "You can install up to 3 apps per device. Provisioning profiles that enable
  apps to be installed on a device will expire 7 days from issuance. You'll need
  to rebuild and reinstall your app to your device after expiration."

Paid Apple Developer Program:

- "The Apple Developer Program is 99 USD per membership year".
  <https://developer.apple.com/programs/whats-included/>
- TestFlight needs App Store Connect, which the account page's table marks only
  for program members. TestFlight allows "up to 100 members of your development
  team" as internal testers and "up to 10,000 external testers".
  <https://developer.apple.com/testflight/>
- Xcode Cloud: the program "includes 25 compute hours" a month.
  <https://developer.apple.com/xcode-cloud/> Apple's pages disagree on whether
  it can be used without the program. The Xcode updates page lists under June
  2026: "Configure Xcode Cloud for building and testing your app without joining
  the Apple Developer Program." <https://developer.apple.com/documentation/updates/xcode>
  Against that, a footnote on the Xcode Cloud page says "Xcode Cloud requires
  Apple Developer Program membership.", and the article the update note links to
  lists "Join the Apple Developer Program." among the things to do first.
  <https://developer.apple.com/documentation/xcode/getting-started-with-xcode-cloud>
  Whether a free account can use Xcode Cloud is **unverified**; trying to set it
  up in Xcode with the free account would settle it. The project does not depend
  on it: tests run in GitHub Actions.

What this means in practice:

- Inference: a **free account is enough for the vertical slice** (Phase 2, GATE
  3), provided the slice uses no program-only capability. The cost is that the
  provisioning profile expires "7 days from issuance" and the app must then be
  rebuilt and reinstalled from the Mac. The page does not say what an expired
  app does when opened; that it stops launching is an inference.
- **Game Center needs the paid program.** Apple's capability table marks Game
  Center for the paid program only, not for the free tier.
  <https://developer.apple.com/help/account/reference/supported-capabilities-ios>
  Detail in `MAC_SETUP.md` section 5.
- The paid program is needed for TestFlight, Game Center and App Store release.

### 2.3 Setup steps that need Adam present

The steps, in order and with Apple's wording for each, are in `MAC_SETUP.md`
section 3: install Claude Code, update macOS, install Xcode, sign in, allow
outside agents, create the project, connect Claude Code to Xcode, update the
phone, pair it, turn on Developer Mode, set up signing, trust the developer
certificate.

They are not all one-time. Apple says of pairing: "If you upgrade the operating
system later, you'll need to pair the device again."
<https://developer.apple.com/documentation/xcode/managing-your-simulated-and-physical-devices-in-device-hub>
With a free account the device registration and the provisioning profile also
expire after 7 days (2.2).

## 3. Foldable-specific development (brief 2.3)

Main sources:

- "Preparing your app for iPhone Duo":
  <https://developer.apple.com/documentation/technologyoverviews/preparing-your-app-for-iphone-duo>
- Tech talk "Prepare your app for iPhone Duo" (referred to below as tech talk
  111461): <https://developer.apple.com/videos/play/tech-talks/111461/>
- Tech talk "Strike a pose with adaptive layouts on iPhone Duo":
  <https://developer.apple.com/videos/play/tech-talks/111463/>
- Tech talk "Leverage multiple displays and scenes on iPhone Duo":
  <https://developer.apple.com/videos/play/tech-talks/111464/>
- UIKit and SwiftUI change lists, September 2026:
  <https://developer.apple.com/documentation/updates/uikit>,
  <https://developer.apple.com/documentation/updates/swiftui>

### 3.1 Moving between the displays

- Opening or closing the phone **resizes the running app**. It is treated like
  any other resize: "With iOS 27, people can resize your app larger than ever
  before using iPhone Mirroring on the Mac. Opening and closing iPhone Duo works
  the same way." Also: "your app will still resize when someone opens or closes
  their iPhone Duo." (tech talk 111461)
- Size classes differ by display. Outer: "regular vertical size class and compact
  horizontal size class in portrait, and compact vertical and horizontal size
  classes in landscape." Inner: "it has regular horizontal and vertical size
  classes." (tech talk 111461)
- **Orientation locking behaves differently on the inner display, and Apple's
  wording is not consistent.** Tech talk 111461
  (<https://developer.apple.com/videos/play/tech-talks/111461/>) says "The inner display doesn't
  honor your supported interface orientations." and later "iPhone Duo respects
  your supported interface orientations, but your app will scale on the inner
  display, including in Split View multitasking." The design guidance says of
  games: "You can choose to lock to either portrait or landscape orientation,
  but be sure to fill the screen as the device pose changes."
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-iphone-duo>
  Inference: an app that restricts its orientations is shown scaled on the inner
  display instead of being laid out at full size. What that looks like is
  **unverified**; running an orientation-locked build in the iPhone Duo
  simulator would settle it. The safe course is to lay out for whatever size
  arrives, including the open phone turned to portrait.
- Do not use `UIScreen.main`: "On a device with two displays, avoid referencing
  the main screen in your code. It's ambiguous and will be deprecated in a future
  release." <https://developer.apple.com/videos/play/tech-talks/111461/> The API
  reference already marks `UIScreen.main`
  as deprecated: "Apple discourages the use of this symbol. Use a UIScreen
  instance found through context instead."
  <https://developer.apple.com/documentation/uikit/uiscreen/main> Use the
  scene's bounds and the trait collection.
- Safe areas are uneven: "safe areas are often asymmetric. This is especially
  true on iPhone Duo." (tech talk 111461)
- The scene-based life cycle is mandatory: "Starting in iOS 27, apps built with
  the latest SDK must use the scene-based life cycle or they fail to launch."
  <https://developer.apple.com/documentation/updates/uikit>

Inference: because fold and unfold arrive as a resize of the same running app,
game state and camera position stay in memory. Meeting the brief's "no reload,
state kept, camera kept" requirement is then a matter of the game re-laying out
on a size change. None of the pages read states in so many words that the scene
object survives the display change; that must be confirmed in the simulator and
on the device (`MAC_SETUP.md` section 7). Mid-battle saves, already required,
cover the case where it does not.

### 3.2 Fold state and posture: exposed, with a dedicated API

The brief asked whether iOS 27 exposes fold state. It does, in iOS 27.1.

- UIKit: `UIHingeInteraction` delivers a `UIHinge` with `angle` ("The current
  angle of the hinge, in radians"
  <https://developer.apple.com/documentation/uikit/uihinge/angle>) and `status`.
  The UIKit change list: "Read the hinge's current angle and status, such as
  `.closed`, `.partiallyOpen`, or `.fullyOpen`, using UIHinge."
  <https://developer.apple.com/documentation/updates/uikit> The status type also
  has an unknown case.
  <https://developer.apple.com/documentation/uikit/uihinge/status-swift.enum>
- SwiftUI: "Observe changes to the state of the hinge on iPhone Duo using the
  onHingeChange(isEnabled:_:) modifier, which delivers updates through
  DeviceHingeContext." <https://developer.apple.com/documentation/updates/swiftui>
- Apple names games as a use: "Use hinge updates when your app treats the hinge
  as input, such as driving an animation that responds to granular hinge angle
  changes, controlling a game, or showing the current angle."
  <https://developer.apple.com/documentation/uikit/uihingeinteraction>
- Apple says **not** to use the hinge angle for layout: "Don't use hinge updates
  for layout. To adapt your layout to the fold, use UIArrangementViewController
  or UIView.ReservedRegion instead." (same page)

For layout, the fold is a "reserved region" of kind `.division`. Source for the
quotations in this list:
<https://developer.apple.com/documentation/uikit/uiview/reservedregion>

- "A division is active only when the device is partially open or closed. When
  iPhone Duo is fully open, the division is inactive". Apple's overview article
  says the opposite about the closed state, so that case needs checking on the
  Mac (`MAC_SETUP.md` section 7).
- Direction: "When you partially fold iPhone Duo like a book, the fold runs
  vertically, so your content sits side by side. When you partially fold it like
  a laptop, the fold runs horizontally, so your content rests above and below
  the fold." The app finds the direction by comparing the width and height of
  the division's frame.
- Apple's rule: "keep each view entirely on one side of the division", and "If
  your layout is a grid, use an even number of columns so your content divides
  cleanly at the fold."
- Ready-made container for two related views: "A split arrangement places the
  two views side by side or one above the other, and keeps them on separate
  sides of the fold." (`UIArrangementViewController` in UIKit, `ArrangementView`
  in SwiftUI.)

Result for hardware feature 3 (tabletop pose): **feasible with first-party
API.** Apple describes two arrangement styles. A split arrangement keeps two
views in separate spaces: "it places the primary view on top and the secondary
view below it when the containing view is taller than it is wide". An overlay
arrangement layers them when the phone is flat and separates them when it is
folded. Inference: the game wants the overlay style, with the controls as the
primary view and the map as the secondary, so the map fills the screen when
flat and sits above the controls when the phone is folded like a laptop. A
split would halve the map on the flat display. Detail in `MAC_SETUP.md`
section 7.
<https://developer.apple.com/documentation/technologyoverviews/preparing-your-app-for-iphone-duo>

### 3.3 Crease and cameras

- When the phone is flat, Apple gives no crease area to avoid: the division
  region "has a width of zero" when flat
  (<https://developer.apple.com/videos/play/tech-talks/111463/>) and is inactive
  when fully open.
- Cameras are `.occlusion` regions: "The inner front-facing camera can block your
  view when it's active, and the outer front-facing camera always occludes your
  view."
  <https://developer.apple.com/documentation/technologyoverviews/preparing-your-app-for-iphone-duo>
  The inner camera is under the display and "stays hidden when not in use".
  <https://www.apple.com/newsroom/2026/09/apple-unveils-iphone-duo/>
- Inference: the game does not use the camera, so the outer display's camera
  area is the one that must always be kept clear of controls. Whether the inner
  camera's region can become active while the game is on screen, because another
  app is using the camera, is **unverified**; reading the `.occlusion` regions
  at layout time covers both cases.

### 3.4 System bars on the side

On iPhone Duo the system puts navigation bars, toolbars and tab bars vertically
on the side "on the outer display when the device is closed, and for some views
in the leading or trailing position on the inner display when the device is
open."
<https://developer.apple.com/documentation/technologyoverviews/preparing-your-app-for-iphone-duo>
This affects any menu built from standard bars. Inference: a full-screen game
view with its own HUD has no standard bars to move, but system elements such as
the status bar and Dynamic Island still sit on the side, so the HUD must follow
the safe-area insets, which can be asymmetric (3.1), and the camera's occlusion
region (3.3).

### 3.5 Asset resolution and scaling

- The pixels-per-point scale factor of each display (@2x or @3x) was **not
  found** in the sources read. It can be read on the device or simulator from
  the trait collection's display scale.
  <https://developer.apple.com/documentation/uikit/uitraitcollection/displayscale>
  See 6.1.
- Pixel sizes are known (section 1). With the 16-tile side of a 16 × 12 map along
  the 2670-pixel axis of the inner display: 2670 / 16 = 166.9 and 1878 / 12 =
  156.5 pixels per tile, so a square tile of up to 156 pixels shows the whole
  map, with 174 pixels left over on the long axis. On the outer display the map
  kept the same way up gets 1398 / 16 = 87 pixels per tile; turned a
  quarter-turn it gets 2034 / 16 = 127 and 1398 / 12 = 116.5, so up to 116.
- These figures are in physical panel pixels and ignore safe areas and HUD
  space, so they are upper bounds for the on-panel tile size. They are not a
  safe bound for asset size on the inner display: App Store Connect lists
  inner-display screenshots at 2007 × 2853 pixels (6.1), and at that size the
  same map is 178 by 167 pixels per tile. Whether the inner display renders at
  that size is unverified (6.1).

## 4. Hardware feature feasibility

| # | Feature | Feasible? | Basis |
|---|---|---|---|
| 1 | Two screens, two modes, no interruption | Yes, to be confirmed on device | Fold and unfold resize the running app (3.1). Layout switches on size class |
| 2 | Apple Pencil: precise taps, drawn paths | Yes, with limits | Needs iOS 27.2. No pressure, no hover; tilt assumed (1.1). Pencil touches arrive as ordinary touch objects: "UIKit reports touches from Apple Pencil in the same way it reports touches from a person's fingers." <https://developer.apple.com/documentation/uikit/handling-input-from-apple-pencil> Their type is `UITouch.TouchType.pencil`. <https://developer.apple.com/documentation/uikit/uitouch/touchtype/pencil> Cannot be tried in the simulator |
| 3 | Tabletop / half-folded layout | Yes | Reserved regions and arrangement views (3.2) |
| 4 | 120Hz with lower rates when idle | Yes by API; 120 on the device to be confirmed | See below |
| 5 | Core Haptics | Yes on API level | Core Haptics is a current framework, iOS 13.0+. <https://developer.apple.com/documentation/corehaptics> The spec page lists Haptic Touch under Both displays but does not describe the haptic hardware; feel must be tuned on the device |
| 6 | Game controllers | Yes | Game Controller framework is current, iOS 7.0+. <https://developer.apple.com/documentation/gamecontroller> |
| 7 | Game Center / Games app | Yes, but only with the paid program | GameKit is current. <https://developer.apple.com/documentation/gamekit> Not available to a free account (2.2) |
| 8 | Neural Accelerators / Core ML | Not recommended for the slice | Inference: grid tactics AI on a 16 × 12 map is a small search problem that ordinary code handles; no source suggests a benefit. Revisit only if enemy AI proves weak |

ProMotion (feature 4) details, from
<https://developer.apple.com/documentation/quartzcore/optimizing-iphone-and-ipad-apps-to-support-promotion-displays>
and
<https://developer.apple.com/documentation/bundleresources/information-property-list/cadisableminimumframedurationonphone>:

- iPhones need an Info.plist key to exceed the default rate,
  `CADisableMinimumFrameDurationOnPhone`: "If you set this key to `YES`, your app
  can request any frame rate the display supports. If you set this key to `NO`,
  frame rates higher than the system default are unavailable."
- The app requests a rate; it cannot force one: "you can't force a ProMotion
  display to show your content at any specific rate."
- "ProMotion displays are capable of dynamically switching between frame rates
  ranging from 24Hz to 120Hz on iPad Pro, and from 10Hz to 120Hz on supported
  iPhone devices."
- That article's device list does not name iPhone Duo. It says "iPhone 17 and
  later"; whether Apple counts iPhone Duo under that phrase is not stated. The
  spec page does confirm 120Hz ProMotion on both displays (section 1).

## 5. Engine and framework options (brief 2.2)

### 5.1 The fact that decides most of this

The iPhone Duo APIs (hinge, reserved regions, arrangement views) are documented
by Apple as UIKit and SwiftUI API (section 3); no other framework for them was
found. A native Swift app calls them directly.

Neither engine offers them:

- Godot 4.7.2's changelog
  (<https://raw.githubusercontent.com/godotengine/godot/4.7.2-stable/CHANGELOG.md>)
  and iOS export page do not mention iPhone Duo, the hinge or reserved regions.
  Godot's unreleased development branch names the device and reads the hinge
  state, but only to choose a screen density value.
- Unity's release notes mention iPhone Duo once, for device identification
  only: "iOS: Added: Added iPhone 18 Pro, iPhone 18 Pro Max and iPhone Duo device
  generation enums and screen cutouts." (6000.3.28f1 and 6000.6.8f1)
  <https://unity.com/releases/editor/whats-new/6000.3.28f1> None mentions the
  hinge, reserved regions or arrangement views.

Inference: in both engines the hinge, reserved regions and arrangement layouts
would each need a native plugin written and built on the Mac.

### 5.2 SpriteKit (Apple native 2D)

- **Not deprecated.** The framework page lists iOS 7.0+ with no deprecation
  marker: "Add high-performance 2D content with smooth animations to your app,
  or create a game with a high-level set of 2D game-based tools."
  <https://developer.apple.com/documentation/spritekit>
- **No sign of active development (inference from absence; Apple has not said
  so).** There is no SpriteKit page among Apple's framework update lists
  (<https://developer.apple.com/documentation/updates>), and the string
  "SpriteKit" does not appear in the iOS & iPadOS 26 to 27.3 beta 2 release
  notes, the Xcode 26 to 27.3 beta 2 release notes, or any of the 260 WWDC25 and
  WWDC26 session pages. A research agent made this search on 2026-11-25 and an
  auditor repeated it on 2026-11-26.
- **Precedent to weigh:** Apple deprecated its 3D sibling in 2025. "SceneKit is
  now deprecated across all Apple platforms. Developers can continue to use
  SceneKit in their projects, but no new features or optimizations are coming to
  this framework."
  <https://developer.apple.com/documentation/xcode-release-notes/xcode-26-release-notes>
  None of the pages read says anything like this about SpriteKit, and none
  announces a 2D replacement.
- Apple's own getting-started page for games presents Metal and does not
  mention SpriteKit (5.3).
- Frame rate: `SKView.preferredFramesPerSecond`, default 60. "The actual frame
  rate chosen is usually a factor of the maximum refresh rate of the screen".
  <https://developer.apple.com/documentation/spritekit/skview/preferredframespersecond>
  Lowering it on menus and during enemy turns is a one-line change. Reaching
  120 on an iPhone needs the Info.plist key in section 4. That SpriteKit
  actually reaches 120 frames per second on iPhone Duo is **unverified**; it
  needs a device test.
- Tile maps: `SKTileMapNode` exists, with a limit: "A tile map does not expose
  its tiles as nodes, and therefore you cannot assign individual tiles with a
  different zPosition or physicsBody."
  <https://developer.apple.com/documentation/spritekit/sktilemapnode>
  Inference: overlays such as range highlights and consecrated ground would be
  separate nodes on top.
- Pencil, haptics, controllers, Game Center: all first-party frameworks, called
  directly.
- Off-Mac development: none of the rendering. SpriteKit is Apple-platform only.

### 5.3 Metal directly

- Apple's getting-started page for games presents Metal as its graphics
  framework: "Metal is a framework for drawing hardware-accelerated 2D and 3D
  graphics." and "Its low-overhead model gives you direct control over what
  tasks the GPU performs". <https://developer.apple.com/games/get-started/> The
  page does not mention SpriteKit. Inference: Metal is the low-level route. No
  page read says to write a 2D sprite game in Metal rather than SpriteKit.
- Inference: sprite batching, atlases, tile maps, animation and text would all
  have to be written by hand. For a turn-based game with a few dozen sprites
  there is no performance need.
- SpriteKit and Metal can be mixed: "When you want to mix SpriteKit content with
  your own Metal content, use SKRenderer".
  <https://developer.apple.com/documentation/spritekit/choosing-a-spritekit-scene-renderer>
  `SKRenderer` is itself part of SpriteKit, so it is not a way off SpriteKit.

### 5.4 SwiftUI + SpriteKit hybrid

- `SpriteView` is "A SwiftUI view that renders a SpriteKit scene", iOS 14.0+,
  not deprecated. Its fullest initialiser takes `preferredFramesPerSecond`,
  `isPaused` and a `shouldRender` callback.
  <https://developer.apple.com/documentation/spritekit/spriteview>
- Apple documents no limits for `SpriteView`; its pages have almost no
  discussion text. Touch routing (including Pencil touch type) and 120 Hz
  through `SpriteView` are **unverified**. The fallback is wrapping `SKView`
  with `UIViewRepresentable` ("A wrapper for a UIKit view that you use to
  integrate that view into your SwiftUI view hierarchy."
  <https://developer.apple.com/documentation/swiftui/uiviewrepresentable>).
  Inference: that gives the scene ordinary UIKit touch handling.
- The benefit: menus, HUD and unit panels in SwiftUI get the iPhone Duo
  behaviour from the system. `ArrangementView` gives the map/panel split and the
  tabletop layout; `onHingeChange` gives the hinge.

### 5.5 Godot 4.x

- Current stable is 4.7.2 (18 August 2026) per
  <https://godotengine.org/download/linux/>. MIT licensed
  (<https://godotengine.org/license/>).
- iOS export: "You must export for iOS from a computer running macOS with Xcode
  installed."
  <https://docs.godotengine.org/en/stable/tutorials/export/exporting_for_ios.html>
- **Foldable risk.** Godot's iOS export template hard-codes
  `UIRequiresFullScreen` = true and `UIApplicationSupportsMultipleScenes` =
  false.
  <https://raw.githubusercontent.com/godotengine/godot/4.7.2-stable/misc/dist/apple_embedded_xcode/godot_apple_embedded/godot_apple_embedded-Info.plist>
  Apple says: "iPhone Duo will continue to honor the UIRequiresFullScreen key,
  but your app will still resize when someone opens or closes their iPhone Duo."
  <https://developer.apple.com/videos/play/tech-talks/111461/> Inference: the
  key would not block the fold resize but may opt the game out of Split View
  resizing. Godot's view resizes its window on layout
  (<https://raw.githubusercontent.com/godotengine/godot/4.7.2-stable/drivers/apple_embedded/godot_view_apple_embedded.mm>),
  so fold and unfold may work, but nothing in Godot's docs covers iPhone Duo.
  **Unverified** end to end.
- Whether Godot 4.7.2 builds against the iOS 27 SDK with Xcode 27 is
  **unverified**; its changelog (linked in 5.1) mentions only Xcode 26.
- 120 Hz: the project setting `display/window/ios/allow_high_refresh_rate`
  allows "up to 120 frames per second"
  (<https://docs.godotengine.org/en/stable/classes/class_projectsettings.html>),
  and the export template already sets the Info.plist key.
- Haptics: only `Input.vibrate_handheld(duration_ms, amplitude)`.
  <https://docs.godotengine.org/en/stable/classes/class_input.html> Inference:
  distinct patterns for raise, holy damage and burning (hardware feature 5) need
  a native plugin.
- Pencil: pressure and tilt reach drag events, read from Godot's iOS source
  (linked above). Telling Pencil from finger is **unverified**.
- Controllers: "Controllers are supported on Windows, macOS, Linux, Android,
  iOS, and Web."
  <https://docs.godotengine.org/en/stable/tutorials/inputs/controllers_gamepads_joysticks.html>
- Off-Mac development: the best of all options. Inference: the whole game,
  including rendering, runs on Linux; only export, plugins and device behaviour
  need the Mac. Godot has no official unit-test framework that was found;
  community ones exist (not checked).
- Language is GDScript, so the rules module would not be Swift.

### 5.6 Unity

- Licence: Unity Personal is free up to $200,000: "Unity Pro is required if you
  have over $200,000 in total annual revenue and funding." The runtime fee is
  cancelled, and the splash screen is optional in Unity 6.
  <https://unity.com/products/pricing-updates>
- iOS builds: "Unity generates an Xcode project and then Xcode builds this
  project into the final application".
  <https://docs.unity3d.com/6000.4/Documentation/Manual/ios-environment-setup.html>
- **Unity recognises iPhone Duo; fold support is unverified.** The release notes
  for 6000.3.28f1 (6.3 LTS) and 6000.6.8f1, both dated 3 November 2026, add the
  device (quoted in 5.1). 6000.6.7f1 fixes a display bug "on iOS 27".
  <https://unity.com/releases/editor/whats-new/6000.6.7f1> No Unity 6000.3 to
  6000.7 release note mentions Xcode 27, the hinge or fold layout, so building
  with Xcode 27 and any fold-aware behaviour are **unverified**. Unity's 6.3 LTS
  manual was not reachable from this session.
- 2D tooling: Tilemap and Sprite Atlas (inference: mature). Stylus touches are
  reported as `TouchType.Stylus`; that Apple Pencil on iPhone Duo arrives this
  way is **unverified**. 120 Hz is a Player setting plus
  `Application.targetFrameRate`.
  <https://docs.unity3d.com/6000.4/Documentation/ScriptReference/Application-targetFrameRate.html>
- Core Haptics, Game Controller and GameKit come through Apple's own Unity
  plug-ins, which must be built separately.
  <https://raw.githubusercontent.com/apple/unityplugins/main/README.md>
- Off-Mac development: the editor runs on Ubuntu
  (<https://docs.unity3d.com/6000.4/Documentation/Manual/system-requirements.html>)
  and tests can run from the command line, but it is a heavy install and the
  project format is hard for an AI agent to edit outside the editor (inference).

### 5.7 Newer Apple game technology

- **Games app and Game Center**: "Your games will automatically display on the
  Games app". <https://developer.apple.com/games/> Challenges and activities
  are configured in Xcode (June 2025 update): "Use a GameKit Configuration file
  in Xcode to configure Game Activities and Challenges."
  <https://developer.apple.com/documentation/updates/gamekit> Relevant later,
  and only with the paid program; not for the slice.
- **Touch Controller framework** (iOS 26): "Integrate onscreen touch controls
  into your Metal-based games."
  <https://developer.apple.com/documentation/touchcontroller> Not relevant to a
  tap-driven tactics game.
- Metal 4, Game Porting Toolkit 4 (<https://developer.apple.com/games/whats-new/>)
  and Reality Composer Pro: 3D or porting tools. Not relevant.
- No new 2D framework appears on Apple's "What's new" page for games or in its
  framework update lists (checked 2026-11-26).

### 5.8 Comparison

Cells are summaries of the subsections above; anything not sourced there is an
inference or is marked unverified.

| | SwiftUI + SpriteKit | Raw Metal | Godot 4.7 | Unity 6 |
|---|---|---|---|---|
| Fold, hinge, tabletop layout | Direct first-party API | Direct (UIKit around a Metal view) | Native plugin needed; template sets `UIRequiresFullScreen`; unverified | Native plugin needed; unverified |
| Apple Pencil | Direct through UIKit touches; through `SpriteView` unverified (5.4) | Direct | Partial; Pencil vs finger unverified | Unverified; a stylus touch type exists |
| 120 Hz and lowering it | Yes by API; 120 on device unverified | Yes by API; 120 on device unverified | Yes by project setting; 120 on device unverified | Yes by Player setting; 120 on device unverified |
| Distinct haptics | Core Haptics directly | Core Haptics directly | Plugin needed | Apple plug-in |
| Controllers | Direct | Direct | Built in | Built in or Apple plug-in |
| Rules module testable on Linux | Yes, as a pure Swift package (`swift test`); done | Same | Yes, headless, with a community test plugin (not checked) | Yes, heavy |
| Rendering developable on Linux | No | No | Yes | Yes |
| Rendering code to write | Low | High | Low | Low |
| iOS 27 / Xcode 27 support | First-party SDK (inference: supported); behaviour on device untested | First-party SDK (inference: supported) | Unverified; changelog mentions only Xcode 26 | Partly: release notes add iPhone Duo device enums and an iOS 27 fix; Xcode 27 unverified |
| Main risk | No sign of active development (inference); could be deprecated one day | Large amount of work | Fold behaviour unverified; no hinge or fold-layout API in 4.7.2 | Fold behaviour unverified; heavy tooling |
| Cost | Free | Free | Free (MIT) | Free under $200k |

Swift on Linux, for the rules module: Swift publishes Linux toolchains
(<https://www.swift.org/install/linux/>) and "Swift Testing is included in
officially-supported Swift toolchains, including those for Apple platforms,
Linux, and Windows."
<https://raw.githubusercontent.com/swiftlang/swift-testing/main/README.md>

## 6. 2D sprite pipeline (brief 2.4)

### 6.1 Display scale and resolution

- iOS uses "@2x and @3x" assets: "A 2:1 density (called @2x) has a scale factor
  of 2, and a 3:1 density (called @3x) has a scale factor of 3."
  <https://developer.apple.com/design/human-interface-guidelines/images>
- **iPhone Duo's scale factor and point dimensions are unverified.** They are
  not in the HIG layout page, the HIG iPhone Duo page, or the developer article.
  They can be read at runtime in the simulator from the trait collection's
  display scale and the scene's bounds (3.5). Inference: the simulator reports
  the same values as the phone; confirm on the device.
- **Open discrepancy on the inner display.** App Store Connect asks for inner
  display screenshots at "2007 × 2853 pixels", while the hardware spec is
  1878 × 2670. The outer display matches its hardware spec (1398 × 2034).
  <https://developer.apple.com/help/app-store-connect/reference/app-information/screenshot-specifications>
  The pages read do not explain the difference. One possible cause is that the
  inner display renders at a larger size and scales down to the panel; that is a
  guess. What it means for us: **do not assume one rendered pixel equals one
  physical pixel on the inner display** until it is measured. This matters most
  for pixel art.

### 6.2 Pixel art vs high-resolution 2D

- Apple's game guidance prefers art that is not tied to one resolution: "Prefer
  resolution-independent textures and graphics. If creating
  resolution-independent assets isn't possible, match the resolution of your
  game to the resolution of the device."
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-games>
- Apple's iPhone Duo guidance for games: "Make your game playable in every
  device pose. You can choose to lock to either portrait or landscape
  orientation, but be sure to fill the screen as the device pose changes. When
  resizing, keep text and control sizes as consistent as possible. Prefer
  changing the aspect ratio over letterboxing or pillarboxing in games; if you
  can't avoid letterboxing or pillarboxing, add artwork to the padding area to
  help the experience feel full screen."
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-iphone-duo>
- Pixel art looks correct only at whole-number scale factors. Godot's docs put
  it this way: "since displays can only display "whole" pixels, this will lead
  to uneven pixel scaling which results in incorrect appearance of pixel art",
  and with integer scaling "The remaining space is filled with black bars on all
  four sides".
  <https://docs.godotengine.org/en/stable/tutorials/rendering/multiple_resolutions.html>
- In SpriteKit, pixel art needs nearest-neighbour filtering set per texture,
  because linear filtering is the default: "The default value is
  SKTextureFilteringMode.linear where each pixel is drawn by using a linear
  filter of multiple texels in the texture."
  <https://developer.apple.com/documentation/spritekit/sktexture/filteringmode>

Inference: two displays at 430 and 460 ppi, a possible non-1:1 inner display
(6.1), user-resizable Split View, and Apple's preference for changing the
aspect ratio over letterboxing all work against strict pixel-perfect pixel art.
The options are:

1. **High-resolution 2D** drawn large and scaled down with linear filtering.
   Scales cleanly to any size. Costs more to produce by hand.
2. **Pixel art at whole-number scale**, with the map showing more or fewer
   tiles or decorative margin to fill the leftover space. Keeps crisp pixels;
   needs care at each display size. Apple accepts artwork in the padding when
   letterboxing cannot be avoided.
3. **Pixel art scaled freely** with slight softness or uneven pixels. Simplest,
   looks worst.

Decided at GATE 2: sprites will be made with Google's image generation. The
choice between pixel art and high-resolution 2D is still open and should follow
the display measurements on the Mac. The slice uses placeholder art either way.

### 6.3 Tools

- **Xcode sprite atlases.** "inside the new asset catalog, add a new sprite
  atlas." "sprite atlases support app thinning".
  <https://developer.apple.com/documentation/spritekit/about-texture-atlases>
  "Texture atlases improve memory usage and rendering performance by reducing
  draw calls."
  <https://developer.apple.com/documentation/spritekit/sktextureatlas>
- **Aseprite** (pixel art editor). Command-line export of sprite sheets with a
  JSON description is documented in its docs repository, with the options
  `--sheet`, `--data` and `--format`.
  <https://raw.githubusercontent.com/aseprite/docs/main/cli.md> Its price was
  not confirmed from aseprite.org (host blocked); store listings found by
  search say $19.99.
- **TexturePacker**: not confirmed from its own site (host blocked). Not needed
  if Xcode atlases are used.

### 6.4 Placeholder art

- Plan: coloured shapes with a letter or icon per unit type, generated in code
  or as simple PNGs. No licence questions, and it makes unit type and side
  readable at a glance.
- Kenney's asset packs are reported as CC0 (public domain), but this was read
  only from search results and one of Kenney's GitHub READMEs, which labels its
  sprites and 3D models "CC0 licensed"
  (<https://raw.githubusercontent.com/KenneyNL/Starter-Kit-3D-Platformer/main/README.md>),
  not from kenney.nl itself. If a pack is used, the licence file inside the
  download is the authority.

## 7. Reference games (brief 2.5)

**Sourcing limit.** The publishers' and developers' sites (Nintendo, Subset
Games, Square Enix, App Store listings, TouchArcade) were blocked from this
session. Everything in 7.1 comes from search-result excerpts of those pages,
not from the pages themselves, so the wording may not be exact and none of it
is machine-checked. Items marked "from memory" have no source at all. Allowing
those hosts, or Adam checking the games directly, would firm this up. Apple's
guidance in 7.2 was read first-hand.

### 7.1 What each game does

**Updated 2026-12-13:** several rows below were re-checked against pages read
first-hand. Where section 9.1 and this table differ, 9.1 is the better source.

| Game | Finding | Source quality |
|---|---|---|
| Fire Emblem Heroes (mobile) | A unit is dragged onto its target to attack; the publisher describes easy touch and drag controls and maps that fit in the palm of the hand. | Excerpt of fire-emblem-heroes.com/en/system |
| | Map is 6 × 8 in portrait, so the whole battlefield is on screen with no scrolling. | Excerpt of a news article; no official source found |
| | Combat forecast appears while holding a dragged unit over an enemy, at the top of the screen, away from the finger. | Excerpt of the official guide |
| | Enemy attack range is a one-tap Danger Area toggle, with a setting to keep it always on. | Excerpt of the official guide |
| Fire Emblem on Switch (handheld) | Handheld mode supported. Touch control of the battle map: not found in any source. | Excerpt of Nintendo store page; touch unverified |
| Into the Breach (iOS, via Netflix) | Released on iOS and Android through Netflix in July 2022. Whether it is still available in November 2026 was not confirmed. | Excerpt of news coverage |
| | 8 × 8 board, whole board visible. Enemy actions for the next turn are always shown. | Excerpts (gamedeveloper.com, reviews) |
| | Moves can be undone freely; a full turn reset is limited to once per battle. | Excerpt of a review |
| | A gamedeveloper.com article title, as shown in a search excerpt, speaks of sacrificing cool ideas for the sake of clarity. Speaker and exact wording not confirmed. | Excerpt of an article title; attribution unverified |
| Advance Wars 1+2: Re-Boot Camp | Handheld mode supported. Reviews disagree on whether it has touch controls; no official statement found. | Conflicting excerpts; unverified |
| Final Fantasy Tactics: War of the Lions (iOS) | Exists on iOS with tap controls; controller support was added later. Reviews disagree on how good the touch controls are. | Excerpts |
| | The 2025 Ivalice Chronicles release lists Switch, PlayStation, Xbox and PC, with no mobile version. | Excerpt of Square Enix announcement |
| Legend of Keepers | Villain-side dungeon defence. Came to iOS and Android in May 2023 with an interface described as designed for mobile. | Excerpts |
| Iratus: Lord of the Dead | Necromancer protagonist. Windows, Linux, Mac only as far as sources show. | Excerpt of developer factsheet |

From memory, unsourced: Legend of Keepers and Iratus are not grid-movement
games (lane and rank combat), so they inform theme and the villain fantasy, not
touch grid controls. Final Fantasy Tactics uses an isometric map with height.

### 7.2 Apple's guidance (read first-hand)

- Touch target size: "Make sure frequently used controls are a minimum size of
  44x44 pt, and less important controls, such as menus, are a minimum size of
  28x28 pt to accommodate people's fingers."
  <https://developer.apple.com/design/human-interface-guidelines/game-controls>
- "consider letting players tap objects to select them instead of adding a
  virtual selection button."
  <https://developer.apple.com/design/human-interface-guidelines/game-controls>
- Controllers: "If you support game controllers, try to make sure there's a
  fallback for using the platform's default interaction method."
  <https://developer.apple.com/design/human-interface-guidelines/game-controls>
- Text: default 17 pt, minimum 11 pt on iOS.
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-games>
- "avoid relying solely on color to convey an important detail"
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-games>
  This applies to range overlays, the counter triangle and consecrated tiles.
- Fold: "In a grid-style layout, prefer an even number of columns so content
  divides cleanly."
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-iphone-duo>
- Continuity: "Keep functionality and the state of elements the same between
  displays."
  <https://developer.apple.com/design/human-interface-guidelines/designing-for-iphone-duo>
- Pencil: the HIG's Apple Pencil page is still iPad-only and says nothing about
  iPhone Duo. Inference: its general advice carries over: "ensure that your
  app's controls respond to Apple Pencil so people don't have to switch to using
  their finger".
  <https://developer.apple.com/design/human-interface-guidelines/apple-pencil-and-scribble>

### 7.3 Design conclusions (inference, for the GDD)

1. **A tile must be at least 44 pt** to be a comfortable finger target. How
   many tiles fit therefore depends on the point size of each display, which is
   unverified (6.1). If the displays are @3x, the outer display is about
   466 × 678 pt. With the closed phone in portrait and the map not turned,
   16 columns across 466 pt gives about 29 pt per tile: far under the guideline.
   Turned a quarter-turn, or with the closed phone held in landscape, a square
   tile is at most about 38 pt (466 / 12): still under it. The design document
   therefore shows part of the map on the outer display and scrolls (GDD 12.3,
   decided at GATE 2).
2. **Support both drag and tap-tap** for moving and attacking. Drag is fast for
   fingers; tap-tap is precise and suits the Pencil.
3. **Show the combat forecast away from the finger**, at a screen edge or in the
   side panel, never under the touch point.
4. **Free undo of the latest move, explicit confirmation of attacks and
   raises.** Mis-taps are the main touch risk.
5. **Enemy threat range as a one-tap toggle.** In this game the same idea
   extends to showing which corpses an enemy cleric or fire user can reach next
   turn, since corpse denial is the central tension.
6. **Even number of map columns across the fold**, so the fold lands between
   tiles when the phone is partly folded. 16 and 12 are both even.
7. **Flat top-down grid**, not isometric, for tap accuracy.
8. **Never rely on colour alone** for side, undead type or tile state.

### 7.4 Necromancy-specific references (added 2026-11-26)

Adam's updated brief names three more games. Their own sites (Steam, Square
Enix, Crate Entertainment) are blocked from this session, so, as in 7.1, these
findings come from search-result excerpts and are not machine-checked.

| Game | Finding | Source quality |
|---|---|---|
| The Necromancer's Tale (Psychic Software) | Released on Steam on 17 July 2025; console versions followed in June 2026. Story-led role-playing game with tactical turn-based combat that includes undead minions, and an option to resolve fights automatically. | Excerpts of press coverage and a press release. The Steam page named in the brief could not be opened |
| | A Trust system tracks how the townsfolk see the player and makes choices carry consequences. The brief adds that low trust can lead to a trial or a mob; that detail was not found in the excerpts. | Excerpts of press coverage; the last point is from the brief only |
| Tactics Ogre: Reborn | A defeated undead unit is not dead: it lies still for three turns and then gets up again at full health. It is destroyed for good only by an exorcism cast while it is down. Living units instead get a countdown during which they can be revived. | Excerpts of a guide site and news coverage; no official source opened |
| | This is the closest precedent for this game's corpse rules: a body on the field that will come back unless the enemy spends an action on it. Here the roles are reversed, since the player owns the undead and the enemy does the exorcising. | Inference |
| | Whether enemy necromancers interact with that system was not found. | Not found |
| Grim Dawn | The necromancer's skeleton summon limit grows with skill level and with equipment; player reports give totals of around ten to twelve. | Excerpts of a fan wiki and forum posts, which disagree on exact numbers |

### 7.5 What players say about necromancer classes (from the brief)

The brief summarises a Reddit thread (r/rpg_gamers, "Games that do necromancy the
best for gameplay?"). Adam describes it as one player's opinion, not data. Claude
has not read the thread: Reddit is not reachable from this session and no link
was given. The summary below is Adam's, recorded here because the design
principles in GDD section 2 rest on it.

- Praised: Grim Dawn (a large summon limit, minions strong enough to fight
  bosses), Last Epoch (a skill tree that strengthens minions, though they weaken
  late in the game), and Skyrim's detail of reviving real corpses.
- Criticised: Path of Exile (weak minions with poor AI), Divinity: Original Sin
  2 (one summon, then ordinary play), Guild Wars 2 (too few slots), Pathfinder:
  Wrath of the Righteous (skeletons that scale poorly), and Tactics Ogre (undead
  that are strong without a necromancer, so the necromancer feels like a tool).
- The overall complaint: necromancer classes do not scale, and the player is
  handed damage spells instead of an army that is the main source of power.

### 7.6 Fiction references: *Overlord* and *Solo Leveling* (added 2026-11-26)

Adam asked that the game draw inspiration from these two series, and that Claude
read about them on Wikipedia. Three pages were read on 2026-11-26:

- *Overlord*, the novel series and its anime: <https://en.wikipedia.org/wiki/Overlord_(novel_series)>
- Its character list: https://en.wikipedia.org/wiki/List_of_Overlord_characters
- *Solo Leveling*: https://en.wikipedia.org/wiki/Solo_Leveling

Limits of this source:

- Wikipedia is a secondary source that anyone can edit. It is used here only to
  describe two works of fiction, at Adam's direction. Claude has not read or
  watched either work in this session.
- Wikipedia itself flags the character section of the *Solo Leveling* article
  as possibly containing original research and as over-detailed.
- The quotations below were checked by script against the pages as fetched.
  That shows Wikipedia says it, not that it is true of the series.
- Both series are other people's work. This game takes ideas and mood only: no
  names, characters, places, plot, terms or designs. What the game does with
  these findings is in GDD section 15.

***Overlord***

| What the series does | Wikipedia's words | Page |
|---|---|---|
| The lead is an undead ruler with a stronghold | "continues to play as the guild leader, maintaining their headquarters in The Great Tomb of Nazarick" | <https://en.wikipedia.org/wiki/Overlord_(novel_series)> |
| Named lieutenants each hold one level of the stronghold | "The Guardian of Nazarick's Seventh Floor, who is in charge of its defenses" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| Lesser servants hold parts of a level under them | "NPCs that serve as mini-bosses for a specific portion of a floor" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| The lieutenants act on their own reading of what the ruler wants, and he ends up following them | "the NPCs believe that he is planning world domination and begin to formulate plans of their own" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| That is how the stronghold becomes a state | "This eventually leads to Nazarick becoming its own nation" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| A village he saved sides with him against its own kingdom | "willingly leave the kingdom when the crown prince attempts to force them to join the fight against him" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| He posts a servant to guard that village | "Ainz later assigns her to protect Carne Village" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| Raiders who come to the stronghold die to its undead | "they are ambushed and killed by a group of undead" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| A defeated enemy asks not to be brought back, and the ruler honours it | "he wishes not to be resurrected if he is defeated, which Ainz honors by casting a spell that nullifies resurrection" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| A servant's mercy to outsiders puts him at odds with the others | "he has a habit of trying to rescue those in need, which often brings him into conflict with other NPCs" | https://en.wikipedia.org/wiki/List_of_Overlord_characters |
| How a reviewer summed up the appeal | "magnificent power fantasy" | <https://en.wikipedia.org/wiki/Overlord_(novel_series)> |
| A turn-based game on iOS already carries the series' name | "a turn-based gacha video game, was released worldwide for iOS and Android devices on October 29, 2024" | <https://en.wikipedia.org/wiki/Overlord_(novel_series)> |

Not found on these pages, so still only Claude's recollection of the series and
unverified: that the outside world underestimates the ruler; that he seldom
fights in person; how raising the dead is shown; and his look beyond the word
"skeletal" (robes, gold, rich colour).

***Solo Leveling***

| What the series does | Wikipedia's words | Page |
|---|---|---|
| The lead starts as the weakest of his kind | "a notoriously weak E ranked hunter" | https://en.wikipedia.org/wiki/Solo_Leveling |
| He alone can grow | "the unique ability to level up in strength which is something no other hunter is able to do" | https://en.wikipedia.org/wiki/Solo_Leveling |
| He becomes a ruler of the dead | "who has absolute rule over the dead" | https://en.wikipedia.org/wiki/Solo_Leveling |
| His army is made of the dead he has raised | "An immortal race of soldiers resurrected by the power of the Shadow Monarch" | https://en.wikipedia.org/wiki/Solo_Leveling |
| Those soldiers improve, unlike other summoned creatures in that world | "Unlike summons from other hunters, they are capable of growth and speech" | https://en.wikipedia.org/wiki/Solo_Leveling |
| They hold ranks | "There are multiple grades of shadow soldiers, including basic grade, normal grade, elite grade, knight grade" | https://en.wikipedia.org/wiki/Solo_Leveling |
| Only the high ranks have a voice | "Only soldiers of commander/general grade can speak" | https://en.wikipedia.org/wiki/Solo_Leveling |
| A notable soldier is one particular defeated enemy, taken from its body and given a new name by the lead | "extracts Kim Chul's shadow from his corpse and named him Iron" | https://en.wikipedia.org/wiki/Solo_Leveling |
| That includes bosses | "an ant shadow that was extracted from the Ant King, a powerful S-Rank beast" | https://en.wikipedia.org/wiki/Solo_Leveling |
| And human enemies | "Following his death, he becomes one of Jin-woo's shadow soldiers" | https://en.wikipedia.org/wiki/Solo_Leveling |
| A soldier's rank tracks how strong it was | "As a Knight Grade Shadow, Tank is about as powerful as an A-Rank Hunter" | https://en.wikipedia.org/wiki/Solo_Leveling |
| He raises in the middle of a fight he could not otherwise win | "Knowing that he would have a hard time defeating Baruka with only Igris' help" | https://en.wikipedia.org/wiki/Solo_Leveling |
| One soldier is kept for use, not for fighting | "only good for flying and not fighting" | https://en.wikipedia.org/wiki/Solo_Leveling |
| The soldiers show loyalty and have rivalries | "He kneels before his master after battles" | https://en.wikipedia.org/wiki/Solo_Leveling |
| His enemies are rival rulers, each with a kind of its own | "The Monarchs also each govern a different race of monsters" | https://en.wikipedia.org/wiki/Solo_Leveling |
| What a reviewer found rewarding | "There is a great sense of reward as you get to see Jinwoo level up and the new problems that arise" | https://en.wikipedia.org/wiki/Solo_Leveling |
| The second anime season's subtitle | "subtitled Arise from the Shadow" | https://en.wikipedia.org/wiki/Solo_Leveling |
| There is already a game of it | "an action role-playing video game based on the series" | https://en.wikipedia.org/wiki/Solo_Leveling |

Not found on this page, so only Claude's recollection and unverified: whether
raising a body can fail; where the soldiers are kept and how they are called
out; how a destroyed soldier returns (Wikipedia says only "immortal"); the look
of the soldiers; and the word spoken at the raise.

### 7.7 Undead Horde, an existing necromancer game on the App Store (added 2026-11-26)

Adam sent the game's App Store page: https://apps.apple.com/us/app/undead-horde/id1388267373

The description is the developer's own (10tons Ltd), so it is a primary source
for what the game claims to be. The player reviews on the page are individual
opinions. Claude has not played the game. Quotations were checked by script
against the page as fetched on 2026-11-26.

| Finding | The page's words | Kind |
|---|---|---|
| It is an action game, played in real time, not a turn-based one | "Undead Horde is a necromantic action game with elements from action RPG, strategy and hack'n'slash" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer |
| The army is made from the enemies the player kills | "Re-animate your slain enemies and make them part of your undead army" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer |
| Nearly every enemy can be raised, and the army is large | "Re-animate almost any enemy and build an army of dozens of undead minions" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer |
| The necromancer levels up and is equipped with items | "Equip your necromancer with endless amounts of loot" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer |
| A player built for the largest army the game allows | "I went for a command build to have as many units as possible" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| The same player saw a strong lone necromancer as the other way to play | "I bet a juggernaut build where you solo with health and damage upgrades" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| The size of the army is what players praise | "My largest army tested the limits of my brand new iPad" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| A large army jams at narrow places | "blocks all my units from crossing the bridge" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| The developer changed maps for that reason | "Made bridges wider for better AI navigation" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer's release notes |
| Units placed on the map can get stuck | "Spawning units get trapped in houses" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| Progress carries into a new game | "restarting the game but keeping your XP" (https://apps.apple.com/us/app/undead-horde/id1388267373) | One review |
| It collects no data | "The developer does not collect any data from this app" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Developer's privacy label |
| Its age rating is the one expected for this game | "Age Rating 13+" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Apple's listing |
| It was released in 2019 | "Copyright © 2019 10tons Ltd" (https://apps.apple.com/us/app/undead-horde/id1388267373) | Apple's listing |

Also on the page: the price is $5.99, the category is Roleplaying, the size is
293 MB, and there are 188 ratings. The text of the page as fetched does not
mention in-app purchases. The star average was not in the text Claude could
read.

Adam owns this game and has it on his phone (he said so on 2026-11-26 and sent
its title screen). He is therefore the first-hand source on how it plays;
Claude still has not played it. What the title screen shows is noted in
`ART_PIPELINE.md` section 6.

What this means for the project (inference):

- A paid necromancer game with a large raised army exists on the App Store and
  is rated 13+. That supports the age rating expected in `ART_PIPELINE.md`
  section 4, and shows one working sales model: pay once, no data collected.
- It is not a direct competitor in kind. It is real-time action; this game is
  turn-based on a grid. No turn-based game with this premise was looked for in
  this session, so whether one exists is not known.
- The title of this game should stay clear of "Undead Horde" and of "Horde".
- What the game does with these findings is in GDD section 15.

## 8. Recommendation and GATE 1

GATE 1 was approved by Adam on 2026-11-25 (`DECISIONS.md`). This section is the
recommendation as presented, with the audit's corrections.

### 8.1 Engine: native Swift, with SwiftUI around a SpriteKit map

- **Rules:** a Swift package with no Apple-framework imports beyond Foundation.
  Grid, units, combat, raise, command cap, turn order, AI, save and load. Unit
  tested with `swift test` on Linux and in GitHub Actions. (Built; see
  `STATUS.md`.)
- **Map and sprites:** SpriteKit.
- **Menus, HUD, unit panels, layout across fold states:** SwiftUI, using
  `ArrangementView` and reserved regions.

Reasons:

1. iPhone Duo is the point of the project, and the fold APIs are first-party
   only. Every other engine puts a plugin between the game and the features the
   brief lists first.
2. Inference: native Swift does not wait on a third party to add iOS 27 and
   Xcode 27 support. SpriteKit's framework page lists no deprecation (5.2).
   Godot's and Unity's support is unverified (5.5, 5.6).
3. The rules module is plain Swift, so the work done on Linux moves to the Mac
   unchanged, as the brief requires.
4. Pencil, Core Haptics, Game Controller and GameKit need no bridging.
5. Inference: Swift source and the JSON Xcode project format
   (`MAC_SETUP.md` section 4) are straightforward for Claude Code to edit and
   build from the command line.

What it costs:

- No rendering work can happen until the Mac is available. On Linux the game
  can only be exercised through tests.
- Inference: SpriteKit does not appear to be under active development (5.2);
  Apple has not said so. If Apple deprecated it, the SceneKit precedent
  suggests existing code would keep building for a while, but nothing says for
  how long. Because rules are separate from rendering, only the map renderer
  would need replacing. Apple documents no path away from SpriteKit:
  `SKRenderer` is itself part of SpriteKit, so the replacement would be a
  hand-written Metal renderer (5.3) or another engine.

Runner-up: Godot, if developing the visuals on Linux mattered more than fold
support. It is not recommended, because its iPhone Duo fold behaviour is
unverified and it has no hinge or fold-layout API.

### 8.2 Build pipeline

- Mac mini on macOS Tahoe 26.6 or later, with Xcode 27.2.
- iPhone Duo on iOS 27.2 (Apple's wording for Pencil support is "with iPhone Duo
  with iOS 27.2", <https://support.apple.com/en-us/108937>; that later versions
  also work is an inference).
- A free Apple Account is enough through GATE 3, with 7-day reinstall. The paid
  program ($99 per year) is needed for TestFlight, the App Store and Game
  Center (2.2).
- GitHub Actions on Linux runs the rules tests on every push.

### 8.3 Hardware features

| Feature | Verdict |
|---|---|
| 1. Two screens, seamless | Feasible. Confirm in the simulator first |
| 2. Apple Pencil | Feasible for taps and drawn paths. No pressure, no hover. Needs iOS 27.2. Cannot be tried in the simulator |
| 3. Tabletop layout | Feasible with first-party API |
| 4. 120 Hz with idle throttling | Feasible by API. 120 on device to be confirmed |
| 5. Core Haptics | Feasible at API level. Confirm on the device |
| 6. Controllers | Feasible |
| 7. Game Center / Games app | Feasible later. Needs the paid Apple Developer Program: the Game Center capability is not available to a free account |
| 8. Core ML | Not recommended now |
| Extra: hinge as input | Available. Apple names games as a use. A possible flourish. Optional |

### 8.4 Open risks

1. **Fold transition and SpriteKit.** None of the SpriteKit pages read mentions
   iPhone Duo or folding. Inference: because a fold arrives as a resize (3.1),
   SpriteKit's documented resize handling should apply (`MAC_SETUP.md` section
   7). Unverified on iPhone Duo. First task on the Mac: the fold prototype.
2. **Inner display resolution discrepancy** (6.1) and unknown scale factors.
   Measure in the simulator before any art decisions.
3. **The 16 × 12 map on the outer display** puts tiles under the 44 pt minimum
   if shown whole (7.3). Decided at GATE 2: the outer display scrolls.
4. **SpriteKit's future** (5.2).
5. **`SpriteView` touch handling** for Pencil is not documented on the pages
   read; may need the `UIViewRepresentable` fallback.
6. **Simulator limits.** Apple: "When running apps in a simulator in Device Hub,
   some hardware-specific features might not be available."
   <https://developer.apple.com/documentation/xcode/running-your-app-on-simulated-or-physical-devices>
   Pencil cannot be simulated, and two-finger touches cannot be sent with a
   mouse in Xcode 27.2 (`MAC_SETUP.md` section 6). Haptics, real 120 Hz and hinge feel should be
   judged on the device.
7. **Mac mini.** Adam's M4 Mac mini (2024) is on Apple's compatibility lists.
   Still to check on the Mac: the installed macOS version and free disk space
   (`MAC_SETUP.md` section 1). The drive is probably 256 GB.
8. **Reference-game findings are weakly sourced** (section 7). Reduced on
   2026-12-13: see 9.1 and 9.7 for what is now read first-hand and what is not.
9. **Open portrait layout.** The open phone can be turned to portrait and
   orientation locking is unclear (3.1). The design has no layout for that pose
   yet.

### 8.5 Questions asked at GATE 1, and the answers

1. Engine: approved, native Swift (SwiftUI + SpriteKit).
2. Apple Developer account: none. A free Apple Account will be used.
3. Repository: stays in `necromancer-tactics/` inside `adamlee117097/apps`.
4. Mac mini: M4, 16 GB, 2024 model. macOS version still to be checked.
5. Apple Pencil and iOS version: not yet answered.
6. Firmer reference-game research: not requested at the gate. Done later, on
   2026-12-13, when Adam asked for more research (section 9).

## 9. Second research round (added 2026-12-13)

Adam asked for more research. This round did four things: replaced the weakly
sourced reference-game findings in 7.1 with pages read first-hand, searched the
App Store for games close to ours, read Apple's rules for an eventual App Store
release, and checked whether anything in sections 1 to 3 has gone stale.

Limits of this round, stated up front:

- Game facts come from **Wikipedia** and from each game's **App Store page**.
  Wikipedia is not a primary source; it is used for release facts and for
  design history it attributes to named interviews. The games themselves were
  not played.
- App Store pages were read on 2026-12-13 from the United States store. Prices,
  ratings and chart positions change.
- "No such game was found" means none appeared in the searches listed in 9.2.
  It is not proof that none exists.

### 9.1 Reference games, re-checked (replaces rows of 7.1)

| Game | Finding, with the words of the page | Page |
|---|---|---|
| Fire Emblem Heroes | "players control a team of up to four characters" on a small grid, and "The game strictly alternates between a player phase and an enemy phase every turn". A screenshot caption says the area highlighted in red shows "spaces within enemy attack range". This confirms the 7.1 rows on map size and the danger area. | <https://en.wikipedia.org/wiki/Fire_Emblem_Heroes> |
| | Still on the App Store: free with in-app purchases, 4.8 stars from 131K ratings, rated 13+. | <https://apps.apple.com/us/app/fire-emblem-heroes/id1181774280> |
| Into the Breach | "A version for iOS and Android mobile devices was published by Netflix in July 2022." The player responds to "enemy moves and actions that serve to telegraph their attacks". On pace: "Subset wanted each battle to be relatively short in terms of gameplay time" and "telegraphing the Vek's movements further helped to hasten the pace". | <https://en.wikipedia.org/wiki/Into_the_Breach> |
| | Still on the App Store on 2026-12-13, which 7.1 could not confirm. The page says "Available exclusively for Netflix members" and "Enemy attacks are telegraphed in minimalistic, turn-based battles". Its subtitle is "8 x 8 tactical warfare". 4.8 stars from 6K ratings, rated 9+. | <https://apps.apple.com/us/app/into-the-breach/id1616542180> |
| Advance Wars 1+2: Re-Boot Camp | Nintendo Switch only. Wikipedia reports that GameSpot "felt that lack of a rewind feature was a missed opportunity". Touch controls: still not established. | <https://en.wikipedia.org/wiki/Advance_Wars_1%2B2:_Re-Boot_Camp> |
| Final Fantasy Tactics: War of the Lions | On the App Store for iPhone at $13.99 with no in-app purchases shown, 3.8 stars from 1.6K ratings, rated 9+. It is the lowest-rated of the premium tactics games in 9.3. The page was not read for why. | <https://apps.apple.com/us/app/final-fantasy-tactics-wotl/id446760220> |
| Iratus: Lord of the Dead | A necromancer who makes "simple creatures, such as skeletons and zombies, from defeated foes". "The creatures gain experience in combat and special abilities are unlocked as they gain experience." Combat "is viewed from the side, as in". Living heroes "can be driven insane, at which point they may flee, turn against their teammates, or become more difficult to kill". Not found on the iPhone App Store (search "iratus"). | <https://en.wikipedia.org/wiki/Iratus:_Lord_of_the_Dead> |
| Legend of Keepers | On the App Store at $6.99 with in-app purchases, 4.8 stars from 481 ratings, rated 13+, sold by Playdigious. This confirms the 7.1 row that it reached iOS. | <https://apps.apple.com/us/app/legend-of-keepers/id6444660338> |
| Slay the Spire | "An iOS version was released in June 2020". On the App Store at $9.99 with no in-app purchases shown, 4.3 stars from 3.3K ratings. | <https://en.wikipedia.org/wiki/Slay_the_Spire> <https://apps.apple.com/us/app/slay-the-spire/id1491530147> |
| XCOM 2 | "An iOS version was released by Feral Interactive on November 5, 2020." On the App Store at $14.99, 4.4 stars from 1.2K ratings, 10.9 GB. | <https://en.wikipedia.org/wiki/XCOM_2> <https://apps.apple.com/us/app/xcom-2-collection/id1288508230> |

Other mechanics with a precedent, noted because the design touches them:

- **Bodies on the battlefield annoyed some players when they got in the way.**
  Darkest Dungeon added "corpses which affected combat positioning issues" in
  Early Access; "Some Early Access players were dissatisfied with these
  changes", and the studio "eventually opted to make them optional elements".
  <https://en.wikipedia.org/wiki/Darkest_Dungeon> In our rules a corpse pile
  does not block movement (GDD 3.3), so the complaint as described should not
  apply. Inference, not tested with players.
- **A cap that pushes towards a small army.** Warcraft III's upkeep meant that
  "producing units over certain amounts will decrease the amount of gold one
  can earn, compelling players to focus on playing with a limited number of
  units". <https://en.wikipedia.org/wiki/Warcraft_III:_Reign_of_Chaos> Our
  command cap must not read as that kind of penalty: design principle 2 is
  that it feels like an army.
- **Flanking.** In Triangle Strategy "two characters placed on opposite sides
  of an enemy will attack the unit from both sides during the same turn, while
  an attack from behind or above the enemy will result in increased damage
  dealt". <https://en.wikipedia.org/wiki/Triangle_Strategy> We have no facing
  or flanking rule. A pincer bonus would reward surrounding with many bodies,
  which suits an army. Idea only; not proposed for the vertical slice.
- **Troops attached to a leader.** Fire Emblem: Three Houses lets the player
  "hire Battalions, additional troops that can support a chosen unit".
  <https://en.wikipedia.org/wiki/Fire_Emblem:_Three_Houses> One way to show
  more bodies than there are units to move.
- **Permanent death.** "If these characters fall in combat, the character is
  considered dead for the remainder of the game."
  <https://en.wikipedia.org/wiki/Permadeath> Our undead reverse this: a fallen
  minion can be raised again (GDD 15.2).

### 9.2 Is there already a turn-based grid necromancer game on the iPhone?

**None was found.** Method: the App Store's own web search
(`https://apps.apple.com/us/iphone/search?term=...`) with these terms:
necromancer, necromancer tactics, necromancer strategy grid, necromancer
roguelike, necromancy turn based, undead army, undead tactics, skeleton army
tactics, raise the dead strategy, lich king strategy, dark lord tactics rpg,
dungeon keeper villain, overlord, iratus, necrosmith, the unliving, undead
horde 2, tactics rpg, turn-based tactics, grid strategy rpg premium. The store
pages of the closest results were then read.

Every necromancer game found is real-time action, an idle or auto-battler, or
a survival game:

| Game | What its page says it is | Price | Page |
|---|---|---|---|
| Undead Horde | Action, see 7.7 | $5.99 | <https://apps.apple.com/us/app/undead-horde/id1388267373> |
| Undead Horde 2: Necropolis | "a necromantic action game with elements from RPG, strategy and hack'n'slash"; "Command undead armies of over 100 units"; "Raise undead warriors of your choosing from enemy remains". 4.2 stars from 38 ratings. | $9.99 | <https://apps.apple.com/us/app/undead-horde-2-necropolis/id6446172317> |
| Necromancer: Undead Legion RPG | Real-time waves: "Raise a skeleton where it fell, or wait for the horde to close in and detonate it." Bosses can be bound and carried over. Released 2026, one developer. "Buy once and the whole game is yours" with optional purchases. | $4.19 | <https://apps.apple.com/us/app/necromancer-undead-legion-rpg/id6819219526> |
| NecromancerRPG | "Raise the monsters you defeat and lead them as your own undead army." Auto-attack battles. | Free, in-app purchases | <https://apps.apple.com/us/app/necromancerrpg/id1665659514> |
| Necromancer's Rise | "cinematic auto-battles"; "idle progression with a real tactical core". Front and back rows, no grid movement described. | Free, in-app purchases | <https://apps.apple.com/us/app/necromancers-rise/id6815154648> |
| NecroCrafter: Undead Roguelike | Action: "Your army tanks and kills. You stay weak on purpose". Bodies are harvested for bone, blood and flesh. | Free, in-app purchases | <https://apps.apple.com/us/app/necrocrafter-undead-roguelike/id6834069615> |
| Necro - Roguelike RPG | "Defeat various monsters in the game, resurrect them to form your own army". Timed stages. 4.5 stars from 661 ratings. | Free, in-app purchases | <https://apps.apple.com/us/app/necro-roguelike-rpg/id6504748079> |
| God of the Dead | "action-packed rogue-lite game" with waves. 2 ratings. | Free | <https://apps.apple.com/us/app/god-of-the-dead/id6670269822> |

Not read beyond their search listing: Idle Necromancer, Spiritbone: Idle
Necromancer, Necro Survival, Little Necromancer, Rise of Necromancer, Necro
Hero, Grave Rush, Necro-Smith, Necromancer: Frost and Flame. Their names and
subtitles describe idle, survival or action games. Unverified beyond that.

Turn-based grid tactics games do exist on the iPhone, but none found has a
necromancer lead or raising the dead as its core. The two closest in form are
recent, small and free to start:

- Dark Tactics: Pixel Battle: "a turn-based tactics game with pixel-art battles
  on a grid", and "Every attack shows its forecast first".
  <https://apps.apple.com/us/app/dark-tactics-pixel-battle/id6808929148>
- VeydraTactics: "Chapters 1–3 are free. A one-time in-app purchase unlocks
  chapters 4–40".
  <https://apps.apple.com/us/app/veydratactics-tactical-rpg/id6837956341>
- MELS: Zombie Tactics RPG has "Three fighters on a grid" and capturing enemies
  instead of killing them, but the player fights the zombies and cures them.
  <https://apps.apple.com/us/app/mels-zombie-tactics-rpg/id6751473055>

What this means (inference):

- The combination "necromancer + turn-based grid tactics" looks open on the
  iPhone. The theme itself is crowded with free action and idle games, so the
  name, icon and first screenshot must say *tactics* at a glance.
- "Raise the enemies you defeat" is a common selling line. It will not set us
  apart by itself. What none of the pages read claims: a fight over the bodies
  themselves, with an enemy that denies them. That is our stated core.
- Reviewers compare Undead Horde 2 to the *Overlord* games in their own words
  ("This game reminds me of the Overlord games",
  <https://apps.apple.com/us/app/undead-horde-2-necropolis/id6446172317>), so
  that comparison will be made about us too. It is one more reason to keep our names and look our own.

### 9.3 What premium turn-based games charge on the iPhone

Read from each store page on 2026-12-13 (United States store).

| Game | Price | In-app purchases shown | Stars (ratings) | Age | Page |
|---|---|---|---|---|---|
| XCOM 2 Collection | $14.99 | No | 4.4 (1.2K) | 18+ | <https://apps.apple.com/us/app/xcom-2-collection/id1288508230> |
| Final Fantasy Tactics: WotL | $13.99 | No | 3.8 (1.6K) | 9+ | <https://apps.apple.com/us/app/final-fantasy-tactics-wotl/id446760220> |
| Banner Saga | $9.99 | No | 4.8 (2.1K) | 13+ | <https://apps.apple.com/us/app/banner-saga/id911006986> |
| Slay the Spire | $9.99 | No | 4.3 (3.3K) | 13+ | <https://apps.apple.com/us/app/slay-the-spire/id1491530147> |
| Templar Battleforce Elite | $9.99 | No | 4.7 (74) | not noted | <https://apps.apple.com/us/app/templar-battleforce-elite/id991176888> |
| Undead Horde 2: Necropolis | $9.99 | No | 4.2 (38) | 13+ | <https://apps.apple.com/us/app/undead-horde-2-necropolis/id6446172317> |
| Ash of Gods: Redemption | $9.49 | No | 4.7 (26) | 13+ | <https://apps.apple.com/us/app/ash-of-gods-redemption/id6737623223> |
| Wargroove 2: Pocket Edition | $8.99 | No | 3.4 (66) | 9+ | <https://apps.apple.com/us/app/wargroove-2-pocket-edition/id6479699074> |
| Legend of Keepers | $6.99 | Yes | 4.8 (481) | 13+ | <https://apps.apple.com/us/app/legend-of-keepers/id6444660338> |
| Undead Horde | $5.99 | No | 4.5 (188) | 13+ | <https://apps.apple.com/us/app/undead-horde/id1388267373> |
| Warbits Plus | $4.99 | No | 4.8 (179) | not noted | <https://apps.apple.com/us/app/warbits-plus/id1477425198> |
| Hoplite | $3.99 | No | 4.7 (793) | not noted | <https://apps.apple.com/us/app/hoplite/id782438457> |

- Pay-once turn-based games on the iPhone sit between about $4 and $15. Games
  from one small studio cluster at $4 to $10.
- The free-to-start games have far more ratings (Fire Emblem Heroes 131K,
  Warhammer 40,000: Tacticus 49K
  <https://apps.apple.com/us/app/warhammer-40-000-tacticus/id1599937506>).
  Rating counts are not sales figures. No sales or revenue data was found, and
  none is claimed here.
- A middle route exists: free first chapters, one purchase to unlock the rest
  (VeydraTactics above).
- Being a paid game does not shield a studio from copies. Vampire Survivors'
  mobile versions "were fast-tracked for development in response to a number of
  clones that appeared on mobile app stores with stolen code and assets from
  the original game", and "the mobile versions are free-to-play with optional
  ads". <https://en.wikipedia.org/wiki/Vampire_Survivors>
- Players of Undead Horde 2 praise the pay-once model in reviews: "It doesn’t
  paywall you since it’s a paid game".
  <https://apps.apple.com/us/app/undead-horde-2-necropolis/id6446172317>

No price is recommended yet. That is a decision for after GATE 3, when there
is a game to judge.

### 9.4 A patent to stay clear of: enemies that remember the player

Our design has enemy heroes who are named, and lieutenants who remember
(GDD 14 and 15). *Middle-earth: Shadow of Mordor* has a well-known feature of
this kind, and it is patented.

- The patent is US 10,926,179 B2, "Nemesis characters, nemesis forts, social
  vendettas and followers in computer games", assigned to Warner Bros
  Entertainment Inc. Google Patents lists it as "Active , expires 2036-08-11"
  and warns that this status "is an assumption and is not a legal conclusion".
  <https://patents.google.com/patent/US10926179B2/en>
- Its first claim, in outline: a game with a player-controlled avatar and a
  first computer-controlled character that opposes it; "detecting, by the
  processor, occurrence of a predefined one of the game events involving an
  interaction between the avatar and the first non-player character"; then
  changing the parameters of a **second** computer-controlled opponent "based on
  the detecting"; and "outputting, to an output device, an indication of the
  second character parameters that are changed by the changing". (same page)
- Dependent claims add, among other things, a faction that "is a ranked
  hierarchy of the non-player characters in which ranks are positively
  correlated with game playing power", and "selecting dialog" for a character
  based on the event. (same page)
- The same page lists later filings in the same family (US 11,660,540 B2 and
  US 12,201,908 B2). They were not read.
- Wikipedia describes the feature as one that lets non-player characters
  "remember their prior interactions with Talion and react accordingly in
  subsequent encounters".
  <https://en.wikipedia.org/wiki/Middle-earth:_Shadow_of_Mordor>

**This is not legal advice, and no opinion is given on whether any design
would infringe.** Claude is not a lawyer and only the first claim and a few
dependent claims were read. What can be said plainly:

- The pattern the first claim describes is: something happens between the
  player and one enemy, and the game then changes a *different* enemy because
  of it and shows the player that change. An enemy hierarchy whose members are
  promoted after the player loses to one of them is the textbook case.
- Parts of our design do not have that shape: undead ranks belong to the
  player's own units, and a raised hero keeping its name is about a unit the
  player controls. The claims read are about characters that "automatically
  oppose" the player's avatar.
  <https://patents.google.com/patent/US10926179B2/en>
- Parts that should be put to a lawyer before a commercial release builds
  them, because enemies change in response to earlier events: "The enemy
  adapts" and "Factions remember" in GDD 14.6 (enemy parties change with a
  campaign score, and a faction's remaining forces fight differently after its
  dead are spared or raised), and the rival undead lord in GDD 15.2. Whether a
  change driven by a campaign-wide score falls inside or outside the claim is
  exactly the kind of question Claude cannot answer. None of these is in the
  vertical slice.
- Apple's rules point the same way: "Don’t use protected third-party material
  such as trademarks, copyrighted works, or patented ideas in your app without
  permission". <https://developer.apple.com/app-store/review/guidelines/>

Recommendation: build nothing differently now, since the slice has none of
this. Before the campaign layer in GDD 14.6 is built for a paid release, have
a patent lawyer look at it together with this patent and its two later family
members. The cheapest safe direction, if one is wanted without a lawyer, is to
let the world react through places and resources (villages held, bodies
available, ground blessed) and not through changes to enemy characters. That
is a design suggestion, not a legal finding.

### 9.5 What an App Store release will need (read from Apple)

None of this blocks the vertical slice. It is recorded so that the eventual
release (GATE 2 answer) holds no surprises.

**Membership and money**

- "The Apple Developer Program annual fee is 99 USD".
  <https://developer.apple.com/support/enrollment/>
- An individual's legal name is shown on the store: "If you’re an individual or
  sole proprietor/single-person business, your personal legal name will be
  listed as the seller on the App Store." (same page) A company name as seller
  needs an organisation enrolment, and "your organization must be a legal
  entity". (same page)
- Commission: the Small Business Program "features a reduced commission rate of
  15% on paid apps and Apple In-App Purchases". "Existing developers who made
  up to 1 million USD in proceeds in the prior calendar year for all their
  apps, as well as developers new to the App Store, can qualify".
  <https://developer.apple.com/app-store/small-business-program/> The page was
  not read for how to apply.
- Price: "Choose from up to 800 price points by default", and one base price
  can be used "as the basis for automatically generating prices across the
  other 174 storefronts and 43 currencies".
  <https://developer.apple.com/help/app-store-connect/manage-app-pricing/set-a-price>
- European Union: "Apps without trader status will be removed from the App
  Store in the European Union (EU) until trader status is provided and
  verified". <https://developer.apple.com/news/upcoming-requirements/> What
  trader status requires of an individual was not read.

**iPhone Duo on the store page**

Source: <https://developer.apple.com/help/app-store-connect/reference/app-information/screenshot-specifications>

- The page lists iPhone Duo screenshot sizes: 1398 × 2034 pixels for the outer
  display and 2007 × 2853 pixels for the inner display, each also in landscape.
  This is the same page and the same figure as in 6.1. The inner size still
  differs from the hardware spec, so risk 2 in 8.4 stays open until it is
  measured in the simulator.
- "Starting in April 2027, screenshots will be required for any app using the
  iOS 27.1 SDK or later."
- "When you submit iPhone Duo screenshots in App Store Connect, your App Store
  product page will display a badge to let people know your app is made for
  iPhone Duo."
- Screenshots must show the game: "Screenshots should show the app in use, and
  not merely the title art, login page, or splash screen."
  <https://developer.apple.com/app-store/review/guidelines/>

**Age rating**

Sources: <https://developer.apple.com/help/app-store-connect/reference/app-information/age-ratings-values-and-definitions>
and <https://developer.apple.com/help/app-store-connect/manage-app-information/set-an-app-age-rating>

- The rating is calculated from a questionnaire: "To determine the age rating
  of your app, respond to the age rating questionnaire in App Store Connect."
- The tiers are 4+, 9+, 13+, 16+ and 18+. The 9+ tier allows "Infrequent
  cartoon or fantasy violence" and "Infrequent horror or fear themes". The 13+
  tier allows "Frequent cartoon or fantasy violence" and "Frequent horror or
  fear themes".
- Apple defines the terms. Cartoon or fantasy violence is "Physical conflict or
  harm of an exaggerated or fantastical nature that can easily be distinguished
  from real life." Horror themes "May include: supernatural or psychological
  elements; body horror; or fear of the unknown, isolation, or death."
- Inference: a game about raising corpses and fighting every turn will most
  likely be rated **13+**, the same as both Undead Horde games (9.3). Burning
  bodies and holy executions drawn in gory detail could push it higher; that
  is a reason to keep the art stylised.
- Store images have a stricter rule than the game: screenshots and previews
  must "adhere to a 4+ age rating even if your app is rated higher", for
  example "select images that don’t depict a gruesome death".
  <https://developer.apple.com/app-store/review/guidelines/> Our marketing
  pictures cannot lean on gore.
- "An Unrated app can’t be published on the App Store."

**Privacy**

- Privacy answers are "required to submit new apps and app updates to the App
  Store", and they cover "third-party partners whose code you integrate into
  your app". <https://developer.apple.com/app-store/app-privacy-details/> Our
  rules package and app use no third-party code so far, which keeps this
  simple. Undead Horde's page declares that no data is collected (7.7); the
  same is achievable for us if we add no analytics.
- "All apps must include a link to their privacy policy in the App Store
  Connect metadata field and within the app in an easily accessible manner."
  <https://developer.apple.com/app-store/review/guidelines/> So a privacy
  policy page is needed even for a game that collects nothing.

**Accessibility labels**

Source: <https://developer.apple.com/help/app-store-connect/manage-app-accessibility/overview-of-accessibility-nutrition-labels>

- "The labels appear on the app product page and will help users understand if
  they can use a feature like VoiceOver or Larger Text to complete common tasks
  in the app."
- Voluntary now, mandatory later: "providing these labels will be voluntary to
  start", but "over time, you’ll be required to share accessibility support
  details to submit new apps".
- The bar for claiming a feature is high: "users must be able to complete all
  of the common tasks of your app using that feature."
- Inference: the labels most within reach for a turn-based game are
  Differentiate Without Color Alone, Sufficient Contrast, Reduced Motion and
  Larger Text, because nothing in a turn-based game depends on timing. The GDD
  already asks that team and state are never shown by colour alone. VoiceOver
  for a tactics grid is a large piece of work and is not promised.

**Testing and review**

- TestFlight needs the paid program (2.2). With it, "You can also invite up to
  10,000 external testers", after the first build is "approved by App Review
  for TestFlight". <https://developer.apple.com/testflight/>
- "Demos, betas, and trial versions of your app don’t belong on the App Store –
  use TestFlight instead."
  <https://developer.apple.com/app-store/review/guidelines/>
- Copying: "Don’t simply copy the latest popular app on the App Store, or make
  some minor changes to another app’s name or UI and pass it off as your own."
  (same page) Our references are inspiration only (GDD 15.6).
- If random paid items were ever added: "Apps offering “loot boxes” or other
  mechanisms that provide randomized virtual items for purchase must disclose
  the odds". (same page) None are planned.
- **AI-made art.** The words "AI" and "generative" were searched for in the
  App Review Guidelines as read on 2026-12-13. They appear in rules about apps
  that let *users* generate content and about sharing personal data with
  third-party AI. No rule was found there that requires a game to disclose
  that its own art was made with a generator. This covers that one page only;
  the Program License Agreement was not read. Google's terms for the generator
  are in `ART_PIPELINE.md`.

### 9.6 Freshness check (2026-12-13)

Source: <https://developer.apple.com/news/releases/>

- The newest entries are release candidates dated December 7, 2026: "Xcode
  27.3 RC (27C47)" and "iOS 27.3 RC (24C65)". A release candidate is not the
  final release, so **Xcode 27.2 is still the current release** and the
  recommendation in 2.1 stands. Xcode 27.3 will probably be final within days
  or weeks (inference from the RC label, no date is published on the page).
- The Xcode 27.3 notes were re-read. Two items matter to us, both already
  recorded in `MAC_SETUP.md` from the beta: "Previews now render correctly on
  iPhone Duo." and "`XCUIAutomation` supports setting the hinge angle on iPhone
  Duo with a new `XCUIHinge` class."
  <https://developer.apple.com/documentation/xcode-release-notes/xcode-27_3-release-notes>
  The page as read is still headed "beta 2", so whether the RC changed either
  item is unverified.
- When 27.3 is final it is the better choice for the Mac, because the second
  item gives a scripted way to fold the simulated phone in tests. Until then,
  27.2.
- The iOS 27.3 notes as read contain nothing about iPhone Duo, SpriteKit,
  folding or Apple Pencil.
  <https://developer.apple.com/documentation/ios-ipados-release-notes/ios-ipados-27_3-release-notes>
- Upload rule today: "Apps uploaded to App Store Connect must be built with
  Xcode 26 or later". <https://developer.apple.com/news/upcoming-requirements/>
  We are far ahead of it.

### 9.7 What this round changes

1. Risk 8 in 8.4 (weakly sourced reference games) is reduced: the map size,
   danger area, telegraphed enemy moves, Netflix availability and the iOS
   releases are now read first-hand. Still not established: touch controls on
   the Switch games, and Into the Breach's undo rules.
2. No direct competitor was found for the core idea (9.2).
3. A new caution on enemies that change because of earlier events (9.4),
   carried into GDD 15.6.
4. The likely age rating is 13+, store pictures must be free of gore, a privacy
   policy page will be needed, and iPhone Duo screenshots earn a badge (9.5).
5. Nothing found changes the engine choice, the rules or the vertical slice.
