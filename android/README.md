# KHARAYO editor for Android

The web editor (`web/editor`) in a WebView, with the FM-1's USB MIDI handled by the app (`android.media.midi`) instead of the browser.
It connects on its own when the FM-1 is plugged in over USB-C, and again after an unplug.

Build: CI builds `app-debug.apk` (Actions > Android app > artifact). Install it on the phone (allow "install unknown apps").
Locally: `cd android && gradle assembleDebug` (Android SDK, Gradle 8.9, JDK 17).

Not yet: Listen (the FM-1's USB audio on the phone) and recording.
