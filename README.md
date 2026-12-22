# simpleUI

<p>
    <a href="https://github.com/Ishakao/simpleUI"><img src="https://img.shields.io/badge/version-1.0.1-blue.svg" alt="Version"></a>
    <img src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20Android-lightgrey.svg" alt="Platform">
    <img src="https://img.shields.io/badge/license-MIT-green.svg" alt="License">
</p>

A lightweight, high-performance, hardware-accelerated C++ user interface library built on top of OpenGL 4.6 (+ GL ES 3.0 additionally) and glad for Windows, Linux and Android systems. It features a complete hierarchical object tree, optimized text rendering, runtime texture atlases, an advanced event system, and a GPU-instanced batcher.

<div align="center">
    <sub><i>Both scenes below are rendered natively in simpleUI</i></sub>
    <br><br>
    <img src="https://github.com/user-attachments/assets/fc3a2650-113c-4b1c-be79-a1792416dc3d" alt="simpleUI preview" width="750">
    <br><br>
    <img src="https://github.com/user-attachments/assets/da4fdeb0-603a-421c-8b16-c8b8a68ca5e1" alt="simpleUI preview" width="750">
</div>

## Features

- **Hierarchical Object Tree:** complete parent-child instance management structure (`Instance` and `Object2D`).
- **Z-Index & Layer Management:** strict control over rendering order and input handling priority.
- **Optimization:** a huge number of optimizations, even a large project can produce thousands of FPS.
- **Efficient Event System:** optimized detection and spatial filtering for interactive elements under the cursor.
- **Animations, Changed Signals and Tasks:** animations include a lot of math functions.
- **Gradients:** almost unlimited keyframes quantity. Animate capability
- **Multicontextuality and embedded mode.**
- **GL ES 3.0 and Android support.**

## Dependencies

- C++20 compliant compiler or higher
- stb_image (included header implementation)
- stb_image_write (included header implementation)
- stb_rect_pack (included header implementation)
- glad + SDL
- FreeType
- HarfBuzz
- utf8proc

> All dependencies are downloaded and built automatically in your environment (see `CMakeLists.txt` and `cmake/deps/CMakeLists.txt`).

## Quick Start

`simpleUI` is very simple to use. Include the `simpleUI.h` header file in your project to start using it.

Check the `examples/` folder to run and test common UI scenes.

Example file of few widgets, animations and gradients

```cpp
#include <simpleUI.h>

using Palette = std::vector<std::pair<float, SIMPLEUI_CORE::Color>>;

const Palette Aurora = { {0.0f, {99, 102, 241, 255}}, {0.5f, {168, 85, 247, 255}}, {1.0f, {236, 72, 153, 255}} };
const Palette Ocean  = { {0.0f, {6, 182, 212, 255}},  {0.5f, {59, 130, 246, 255}}, {1.0f, {16, 185, 129, 255}} };

static void Spin(Object2D* obj) {
	obj->BackgroundGradientRotation = 0;
	Animate::SafeAnimation* anim = Animate::SafeAnimation::Create(obj, &obj->BackgroundGradientRotation, 6.0f, 360);
	anim->Completed = [obj]() {
		Tasks::Task::Create(0.0f, [obj]() { Spin(obj); });
	};
}

int main() {
	SetSimpleUIContext(CreateSimpleUIContext());

	Instance* root = GetRoot();
	int gradient = CreateGradient(Aurora);

	Object2D* background = Object2D::New(root);
	background->Size = { 1, 1 };
	background->BackgroundColor = { 15, 15, 23, 255 };

	Object2D* card = Object2D::New(background);
	card->AnchorPosition = { 0.5, 0.5 };
	card->Position = { 0.5, 0.5 };
	card->SizeOffset = { 460, 280 };
	card->Roundness = 0.15;
	card->BackgroundGradientIndex = gradient;
	Spin(card);

	TextLabel* title = TextLabel::New(card);
	title->Position = { 0, 0.1 };
	title->Size = { 1, 0.22 };
	title->Text = "simpleUI";
	title->TextColor = { 255, 255, 255, 255 };
	title->BackgroundTransparency = 1;

	TextLabel* button = TextLabel::New(card);
	button->AnchorPosition = { 0.5, 0.5 };
	button->Position = { 0.5, 0.55 };
	button->SizeOffset = { 200, 56 };
	button->Roundness = 0.5;
	button->BackgroundColor = { 255, 255, 255, 255 };
	button->TextColor = { 30, 27, 75, 255 };
	button->Text = "Click me";
	button->TextSize = 26;
	button->Active = true;

	button->AddEvent(MOUSE_ENTER, [button](Instance*) {
		Animate::SafeAnimation::Create(button, &button->SizeOffset, 0.4f, SpecialVector2{ 230, 64 }, Animate::Bounce, Animate::Out);
	});
	button->AddEvent(MOUSE_LEAVE, [button](Instance*) {
		Animate::SafeAnimation::Create(button, &button->SizeOffset, 0.4f, SpecialVector2{ 200, 56 }, Animate::Bounce, Animate::Out);
	});
	button->AddEvent(MOUSE_CLICK, [button, clicks = 0](Instance*) mutable {
		button->Text = "Clicks: " + std::to_string(++clicks);
	}, MOUSE_LEFT);

	ToggleSwitcher* toggle = ToggleSwitcher::New(card);
	toggle->AnchorPosition = { 0.5, 0.5 };
	toggle->Position = { 0.5, 0.82 };
	toggle->SizeOffset = { 72, 34 };
	toggle->Roundness = 1;
	toggle->BackgroundColor = { 30, 27, 75, 255 };
	toggle->SliderColor = { 255, 255, 255, 255 };
	toggle->Active = true;
	toggle->OnToggle([gradient](Instance*, bool on) {
		Animate::Gradients::Create(gradient, 0.8f, on ? Ocean : Aurora, Animate::Sine, Animate::Out);
	});

	StartNewWindow(root, { 800, 500, 0 }, "simpleUI demo");
}
```

## Architecture Overview

### Primary Classes

| Class | Inherits | Description |
| --- | --- | --- |
| `Instance` | — | Base class responsible for managing the hierarchical tree structure and node relationships. |
| `Object2D` | `Instance` | Interactive UI element with spatial attributes, visibility toggles and Z-index values. |
| `TextLabel` | `Object2D` | Shows UTF-8 text with a lot of features. |
| `TextBox` | `Object2D` | Receives input from the user. Also has a lot of features. |
| `ScrollFrame` | `Object2D` | Canvas with different scroll directions. |
| `ImageLabel` | `Object2D` | Shows images. |
| `TextureLabel` | `Object2D` | Shows textures. |

### Additional Classes from `SUIextension.h`

| Class | Description |
| --- | --- |
| `GraphBuilder` | Graph builder with linear and columnar styles. |
| `ToggleSwitcher` | Simple toggle button with roundness, borders and animations. |
| `CheckBox` | CheckBox/MultiBox object with toggle animations and left-right anchors. |

Every object has a huge amount of customization, which allows you to make the interface interesting and individual.
