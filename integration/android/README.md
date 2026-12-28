# Android source build — 1.0.9

The repository includes the Android Java/JNI/frontend sources and build script. No original data or generated game kernel is included. Build the game kernel locally from your own copy as described in ../../Documentation/Build-from-source.md. The shared observer/session headers live in ../windows and the shared runtime/import sources live in ../shared. jni_bridge.cpp defines GOAL_ACHIEVEMENTS; ordinary host harnesses without that define retain the previous GameSession layout/dependencies.

build.py compiles the pinned official SDK as C (RetroAchievements disabled) and links its objects into libgoal.so. Point --achievements-sdk at RecompAchievements commit e4646fba61fe46442ccbc87c1690a74dd9b73de5. It builds the ARM64 v1.0.9 APK and includes SDK source/licence notices. Source/header/flag hashes invalidate the SDK/JNI cache without recompiling an unchanged game kernel. The five achievement events and save/resume eligibility logic are shared with Windows. Supply your own signing identity through GOAL_KEYSTORE, GOAL_KEYSTORE_ALIAS, GOAL_KEYSTORE_PASSWORD and GOAL_KEY_PASSWORD; no signing key or password is included. The release APK remains signed with the maintainer's existing update certificate.

MainActivity validates RL_SESSION with AchievementSessionPolicy and passes it into native create. Session takes an explicit channel so Android does not depend on process environment variables or SDL. GameSession owns the SDK lifetime, observes original instructions/frames and reports only actual movement/fire after startup automation. resume and restored snapshots invalidate the match and report save-state/Casual signals. Custom data is Casual. No game memory or save format is changed by the observer.

The singleTask activity receives onNewIntent for a new launcher session. The game loop is stopped/joined before native rebind, then resumed according to the existing pause/focus rules. The already-running game is preserved but excluded from achievements after a session change. No session key is persisted or logged. INTERNET permission is for the SDK's loopback connection to the launcher on the same phone; no account or achievement-server requests are made by this game.

`AchievementSessionPolicyTest.java` is a pure Java host test and can be run with JDK 17:

```powershell
New-Item -ItemType Directory -Force D:\goal-private\tests\android | Out-Null
javac --release 8 -d D:\goal-private\tests\android `
  integration/android/src/de/edremix/goal/AchievementSessionPolicy.java `
  integration/android/AchievementSessionPolicyTest.java
java -cp D:\goal-private\tests\android de.edremix.goal.AchievementSessionPolicyTest
```

`test_android_owner.cpp` compiles the actual `GameSession` with `GOAL_ACHIEVEMENTS` and the real SDK on the Windows host, using local original test data; it checks per-field PCM, deterministic save/resume, absence of automated awards and safe disconnect without altering game state. These tests are not physical Android/launcher/TCP/toast tests. See ../../Documentation/Achievements-Preview.md for public activation status and limits.
