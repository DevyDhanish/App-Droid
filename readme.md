# Droidlet

### Android apps. Right at home on macOS.

Droidlet brings Android applications to macOS as standalone desktop windows.

Under the hood, Android applications run inside an Android emulator. Droidlet captures and streams the emulator's framebuffer, presenting each application through a clean, desktop-oriented interface that feels closer to a native macOS app.

The goal is to make Android apps feel like a natural part of your Mac workflow.

**Run Android apps on your Mac without having to interact with the emulator itself.**

---

## ✨ Features

- **Standalone App Windows**  
  Open Android applications in their own individual macOS windows.

- **macOS-Oriented Experience**  
  Designed to fit naturally into the Mac desktop workflow.

- **Framebuffer Streaming**  
  Display Android emulator output directly within Droidlet.

- **Background Android Emulator**  
  The emulator handles app execution behind the scenes.

- **Desktop Integration**  
  Keep Android applications alongside your everyday macOS apps.

- **Seamless App Access**  
  Launch and interact with Android applications without the traditional full-emulator experience.

> 🚧 Droidlet is currently under active development. Features and implementation details are subject to change.

---

## 🧠 How It Works

Droidlet uses an Android emulator as its underlying runtime while providing a macOS-oriented desktop experience.

Instead of exposing the complete emulator interface, Droidlet captures the Android framebuffer and renders the application inside its own desktop window.

```text
     Android Application
             │
             ▼
     Android Emulator
             │
             ▼
    Framebuffer Capture
             │
             ▼
      Frame Streaming
             │
             ▼
      Droidlet for macOS
             │
             ▼
    Standalone macOS Window
```

The Android emulator is responsible for running the application. Droidlet is responsible for making it feel at home on macOS.

---

## 🎯 Project Goals

- Bring Android applications into the macOS desktop environment.
- Make Android apps feel like independent desktop applications.
- Hide the complexity of the underlying emulator.
- Provide seamless interaction between Android apps and the Mac workflow.
- Explore efficient framebuffer streaming and native window rendering.

---

## 🖥️ Platform Support

| Platform | Support |
|---|---|
| macOS | Primary platform |
| Windows | Not currently supported |
| Linux | Not currently supported |

Droidlet is currently being developed specifically for macOS.

---

## 🗺️ Roadmap

- [ ] Android emulator integration
- [ ] Framebuffer capture and streaming
- [ ] Standalone macOS application windows
- [ ] Keyboard and mouse input forwarding
- [ ] Window resizing and display scaling
- [ ] Multiple Android apps running simultaneously
- [ ] Native macOS app launching experience
- [ ] Improved rendering performance
- [ ] App lifecycle management
- [ ] macOS packaging and distribution

---

## 💡 About

Droidlet is an experimental project exploring a more seamless way to use Android applications on macOS.

Instead of treating Android as a separate environment, Droidlet aims to bring Android apps directly into the Mac desktop experience.

**Android apps, without the emulator experience.**