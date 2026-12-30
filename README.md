# Broomwind

Fly a broom through a meadow, race a steam train and dive into a pine forest. Drag anywhere below the score bar to steer. Collect up to 45 stars and dodge red balloons. Finish the 48-second route with at least one of your three hearts left.

## Run on iPhone or iPad

1. Open `Broomwind.xcodeproj` in Xcode on a Mac. The deployment target is iOS 16.
2. Select the Broomwind scheme and an iPhone simulator, then press **⌘R**.
3. For a physical device, choose your development team under **Signing & Capabilities**. Change the bundle identifier to a unique value if needed, select your device and run.

The game uses SwiftUI Canvas and has no external package dependencies. Native iOS builds use haptic feedback and save your best score locally.

## Project map

- `App.swift` handles touch input, menus and the game loop.
- `Route.swift` defines the flight path, scoring and collision rules.
- `Ink.swift`, `Lettering.swift`, `Rider.swift` and `World.swift` draw the scene.

Gameplay was exercised in a SwiftUI WebAssembly preview. The native Xcode build, signing and device installation still need verification on macOS.
