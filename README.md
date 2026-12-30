# Broomwind

A landscape flight game for iPhone and iPad. Take off from a farm lane, overtake a steam train on a trestle bridge, then dive into a forest.

[Watch the 3D flight](https://raw.githubusercontent.com/rahatm1/BroomWind/main/Preview/Flight.mp4) · [Download the Xcode project](https://github.com/rahatm1/BroomWind/archive/refs/heads/main.zip)

![Farm lane at takeoff](Preview/0.jpg)

## Flying

Tap to launch. Drag anywhere in the scene to bank left or right and climb or dive. Release to drift back toward the route. Forward speed and the chase camera are automatic.

Catch 15 golden leaves for 100 points each. Flying low over the lane and staying beside the moving train earn extra points. The flight lasts about 30 seconds. Pause in the top right to resume or restart. Your best score stays on your device.

![Passing the train above a cloud bank](Preview/203.jpg)
![Descending through the pines](Preview/524.jpg)

## Run on iPhone or iPad

1. Open `Broomwind.xcodeproj` in Xcode on a Mac. The deployment target is iOS 16.
2. Choose the Broomwind scheme and a simulator, then press **⌘R**.
3. For a physical device, choose your team under **Signing & Capabilities**. Change the bundle identifier to a unique value if needed. Choose your device and run.

## Rendering and testing

SwiftUI hosts a GLKit view. The C++17 renderer uses OpenGL ES 3, a legacy Apple API. It builds the rider, broom, cat, buildings, railway and train from geometry. It combines textured terrain with painted sky and vegetation layers. The scene runs offline. No video is used in the game.

The pictures and movie above come from the same renderer using a Linux offscreen OpenGL ES context. The movie uses scripted steering at 24 fps and omits the iOS controls. It is silent. The files in Preview are excluded from the app bundle.

Run the control and scoring tests from the repository root.

```sh
c++ -std=c++17 Tests/FlightTests.cpp -o flight-tests
./flight-tests
```

To render frames on Linux with EGL, OpenGL ES 3, Mesa and the stb headers installed, use the distance along the course in metres.

```sh
c++ -std=c++17 -O2 Tests/Render.cpp -lEGL -lGLESv2 -o render
EGL_PLATFORM=surfaceless ./render 0 203 524
```
