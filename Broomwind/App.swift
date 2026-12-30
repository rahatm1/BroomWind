import SwiftUI

/// SwiftUI owns the scene. The native render view handles multitouch and game time.
@main struct Broomwind: App {
    var body: some Scene {
        WindowGroup {
            FlightScreen()
                .ignoresSafeArea()
                .statusBarHidden(true)
                .persistentSystemOverlays(.hidden)
        }
    }
}

private struct FlightScreen: UIViewControllerRepresentable {
    func makeUIViewController(context: Context) -> BWFlightView {
        BWFlightView()
    }

    func updateUIViewController(_ controller: BWFlightView, context: Context) {}
}
