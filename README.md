# simpleUI

<p>
    <a href="https://github.com/Ishakao/simpleUI"><img src="https://img.shields.io/badge/version-1.0.1-blue.svg" alt="Version"></a>
    <img src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20Android-lightgrey.svg" alt="Platform">
    <img src="https://img.shields.io/badge/license-MIT-green.svg" alt="License">
</p>

A lightweight, high-performance, hardware-accelerated C++ user interface library built on top of OpenGL and glad for Windows, Linux and Android systems. It features a complete hierarchical object tree, optimized text rendering, runtime texture atlases, an advanced event system, and a GPU-instanced batcher.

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

Example of Hello World with bounce animations and TextBox:

```cpp
#include <simpleUI.h>

int main() {
	int context = CreateSimpleUIContext();
	SetSimpleUIContext(context);

	Instance* Root = GetRoot();

	LoadImage("bg_image", "textures/test.jpg"); // add your path to the texture

	ImageLabel* Background = ImageLabel::New(Root);
	Background->Size = { 1,1 };
	Background->BackgroundColor = { 15, 24, 36, 255 };
	Background->SetImage("bg_image");
	Background->Overlay = IMAGE_STRETCH;
	Background->ImageTransparency = 0.9;

	TextLabel* Tryf1f2 = TextLabel::New(Background);
	Tryf1f2->AnchorPosition = { 0.5, 0 };
	Tryf1f2->Position = { 0.5, 0 };
	Tryf1f2->SizeOffset = { 500, 0 };
	Tryf1f2->Size.y = 0.07;
	Tryf1f2->Text = " Try F1 and F2 binds ";
	Tryf1f2->TextColor = { 224, 244, 244, 255 };
	Tryf1f2->TextTransparency = 0.7;
	Tryf1f2->BackgroundTransparency = 1;

	TextLabel* Hello = TextLabel::New(Background);
	Hello->AnchorPosition = { 0.5, 0.5 };
	Hello->Position = { 0.5, 0.5 };
	Hello->PositionOffset = { -200, 0 };
	Hello->SizeOffset = { 340, 80 };
	Hello->Text = " Hello ";
	Hello->Roundness = 0.2;
	Hello->Active = true;
	Hello->BorderThickness = 3;
	Hello->TextColor = { 224, 244, 244, 255 };
	Hello->BorderColor = { 0, 51, 25, 255 };
	Hello->BackgroundColor = { 0, 204, 0, 255 };
	Hello->AddEvent(MOUSE_ENTER, [Hello](Instance* th) {
		Animate::SafeAnimation::Create(Hello, &Hello->SizeOffset, 0.4, SpecialVector2{ 400, 100 }, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(Hello, &Hello->Roundness, 0.4, 1, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(Hello, &Hello->Rotation, 0.4, 10, Animate::Bounce, Animate::Out);
	});
	Hello->AddEvent(MOUSE_LEAVE, [Hello](Instance* th) {
		Animate::SafeAnimation::Create(Hello, &Hello->SizeOffset, 0.4, SpecialVector2{ 340, 80 }, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(Hello, &Hello->Roundness, 0.4, 0.2, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(Hello, &Hello->Rotation, 0.4, 0, Animate::Bounce, Animate::Out);
	});
	Hello->AddEvent(MOUSE_CLICK, [Hello](Instance* th) {
		for (int i = 0; i < 5; i++) {
			// Tasks::Task, task which will call lambda function on timer end. Can be canceled while timer > 0
			Tasks::Task::Create(0.1 * i, [Hello, i]() {
				Hello->Text += std::to_string(i+1);
			});
		}
	}, MOUSE_LEFT);
	Hello->AddEvent(TEXT_CHANGED, [Hello](Instance* th) { std::cout << Hello->Text.c_str() << std::endl; });

	TextBox* World = TextBox::New(Background);
	World->AnchorPosition = { 0.5, 0.5 };
	World->Position = { 0.5, 0.5 };
	World->PositionOffset = { 200, 0 };
	World->SizeOffset = { 340, 80 };
	World->Text = "";
	World->PlaceholderText = " World ";
	World->MaxSymbols = 10;
	World->CursorColor = { 0, 102, 102, 255 };
	World->Roundness = 0.2;
	World->Active = true;
	World->BorderThickness = 3;
	World->TextColor = { 224, 244, 244, 255 };
	World->BackgroundColor = { 0, 102, 204, 255 };
	World->BorderColor = { 0, 102, 102, 255 };
	World->AddEvent(MOUSE_ENTER, [World](Instance* th) {
		// SafeAnimation linked to object World. This animation will be deleted when World deletes
		Animate::SafeAnimation::Create(World, &World->SizeOffset, 0.4, SpecialVector2{ 400, 100 }, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(World, &World->Rotation, 0.4, -10, Animate::Bounce, Animate::Out);
	});
	World->AddEvent(MOUSE_LEAVE, [World](Instance* th) {
		Animate::SafeAnimation::Create(World, &World->SizeOffset, 0.4, SpecialVector2{ 340, 80 }, Animate::Bounce, Animate::Out);
		Animate::SafeAnimation::Create(World, &World->Rotation, 0.4, 0, Animate::Bounce, Animate::Out);
	});
	World->AddEvent(CHILD_ADDED, [](Instance* th, Instance* child) {
		std::cout << "Child added " << child->Name << std::endl;
	});
	World->AddEvent(TEXT_CHANGED, [World](Instance* th) { std::cout << !World->Text << std::endl; });

	GetCurrentContext()->ALLOW_FPS = true; // Allows to show FPS label on F1
	GetCurrentContext()->ALLOW_DEBUG = true; // Allows to show debug menu on F2

	GetCurrentContext()->SetMinimalWindowSize(600, 400);
	StartNewWindow(Root, { 1200, 800, -1 }, "Test program", "textures/test.jpg", FLAG_WINDOW_RESIZABLE);
	DeleteSimpleUIContext(context);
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
