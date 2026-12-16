<h1>simpleUI</h1>

<p>
    <a href="https://github.com/Ishakao/simpleUI"><img src="https://img.shields.io/badge/version-1.0.1-blue.svg" alt="Version"></a>
    <img src="https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey.svg" alt="Platform">
    <img src="https://img.shields.io/badge/license-MIT-green.svg" alt="License">
</p>


<p>A lightweight, high-performance, hardware-accelerated C++ user interface library built on top of OpenGL and glad for Windows and Linux systems. It features a complete hierarchical object tree, optimized text rendering, runtime texture atlases, an advanced event system, and a GPU-instanced batcher.</p>

<div align="center">
    <h6><i>Both scenes below are rendered natively in simpleUI</i></h6>
    <img src="https://github.com/user-attachments/assets/fc3a2650-113c-4b1c-be79-a1792416dc3d" alt="simpleUI preview" width="750" />
    <br><br>
    <img src="https://github.com/user-attachments/assets/da4fdeb0-603a-421c-8b16-c8b8a68ca5e1" alt="simpleUI preview" width="750">
</div>

<h2>Features</h2>
<ul>
    <li><strong>Hierarchical Object Tree:</strong> Complete parent-child instance management structure (<code>Instance</code> and <code>Object2D</code>).</li>
    <li><strong>Z-Index &amp; Layer Management:</strong> Strict control over rendering order and input handling priority.</li>
    <li><strong>Optimization:</strong> This library contains a huge number of optimizations, and even a large project can produce thousands of FPS.</li>
    <li><strong>Efficient Event System:</strong> Optimized detection and spatial filtering for interactive elements under the cursor.</li>
    <li><strong>Animations (including a lot of math functions), Changed Signals and Tasks.</li>
	<li><strong>Gradients with almost unlimited keyframes quantity.</li>
	<li><strong>Multicontextuality and embedded mode.</li>
	<li><strong>GL ES 3.0 support, android support</li>
</ul>

<h2>Dependencies</h2>
<ul>
    <li>C++20 compliant compiler or higher</li>
    <li>stb_image (included header implementation)</li>
    <li>stb_image_write (included header implementation)</li>
    <li>stb_rect_pack (included header implementation)</li>
	<li>glad + SDL</li>
    <li>FreeType</li>
    <li>HarfBuzz</li>
    <li>utf8proc</li>
</ul>
<h3>All dependencies will be downloaded and builded in your envieronment (check CMakeLists.txt and cmake/deps/CMakeLists.txt)</h3>

<h2>Quick Start</h2>
<p><code>simpleUI</code> is very simple to use. Include the "simpleUI.h" header file in your project to start using it.</p>
<p>Check examples/ folder to run and test common UI scenes<p>
<p>Example of Hello World with bounce animations and TextBox:</p>

```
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

<h2>Architecture Overview</h2>

<h3>Primary Classes</h3>
<ul>
    <li><strong><code>Instance</code></strong>: The base class responsible for managing the hierarchical tree structure and node relationships.</li>
    <li><strong><code>Object2D</code></strong>: Inherits from <code>Instance</code>. Represents interactive UI elements containing spatial attributes, visibility toggles, and Z-index values.</li>
    <li><strong><code>TextLabel</code></strong>: Inherits from <code>Object2D</code>. Can show UTF-8 text with a lot of features.</li>
    <li><strong><code>TextBox</code></strong>: Inherits from <code>Object2D</code>. Can receive input from user. Also have a lot of features.</li>
    <li><strong><code>ScrollFrame</code></strong>: Inherits from <code>Object2D</code>. Represents canvas with different directions.</li>
    <li><strong><code>ImageLabel</code></strong>: Inherits from <code>Object2D</code>. Represents object that can show images.</li>
    <li><strong><code>TextureLabel</code></strong>: Inherits from <code>Object2D</code>. Represents object that can show textures.</li>
</ul>
<h3>Additional classes from SUIextension.h</h3>
<ul>
    <li><strong><code>GraphBuilder</code></strong>: Graphs builder with linear and columnar styles.</li>
    <li><strong><code>ToggleSwitcher</code></strong>: Simple toggle button with roundness, borders and animations.</li>
    <li><strong><code>CheckBox</code></strong>: CheckBox/MultiBox object with toggle animations and left-right anchors.</li>
</ul>
<h4>Every object has a huge amount of customization which allow you to make the interface interesting and individual</h4>
