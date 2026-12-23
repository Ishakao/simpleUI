//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//																												//
// simpleUI by Ishakao | https://github.com/Ishakao/simpleUI													//
// Current Version 1.0.1																						//
//																												//
// Description:																									//
// simpleUI is a library for simple creating a beautiful and fast retained user interfaces.						//
// Based on OpenGL + glad + SDL. Using FreeType and HarfBuzz for text raster and management						//
// simpleUI interfaces are based on a hierarchical structure of objects for convinient objects management		//	
//																												//
// Change Logs:																								    //
// Scene rendering management improves (AwakeRender, OneTimeAwakeRender, SleepRender)							//
// TextBox optimization, big quantity of Active children performance fix										//
// Added GetWindowPosition, GetWindowSize. Moved SetWindowIcon to SIMPLEUI_CONTEXT								//
// Advanced logging, headers cleanup																			//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////


/*

Use these cmake options to manage project behaviour:
-DGLES30=ON/OFF - swap between new 4.6 OpenGL and GL ES 3.0 for mobiles or Mac OS
-DEXCLUDE_SIMPLEUI_EXTENSION=ON/OFF - exclude extension with additional classes [check SUIextension.* files]
-DSIMPLEUI_TEST=ON/OFF - test mode for simpleui (runs tests on SUI work start)

*/

/*

Logging:
All library output goes through the SIMPLEUI_LOG namespace (SUIcore.h), nothing is printed directly.
Messages are built with std::ostringstream and passed to print() together with a level:

  SUI_LOG(SIMPLEUI_LOG::Info, "GL version: " << ver);

Levels (in ascending order): Debug, Info, Warn, Error.
By default the level is Debug, so all messages are shown. To silence the noise in a release build:

  SIMPLEUI_LOG::level() = SIMPLEUI_LOG::Warn;   // show only warn and error
  SIMPLEUI_LOG::level() = SIMPLEUI_LOG::Error;  // show only errors

Set it once, before creating any window/context - messages during startup will use the new level too.

Output is colorized per level (debug - gray, info - cyan, warn - yellow, error - red).
On Windows console ansi codes need ENABLE_VIRTUAL_TERMINAL_PROCESSING, the logger enables it
automatically on the first message. Colors can be disabled manually (e.g. when logs are piped to a file):

  SIMPLEUI_LOG::enableAnsiColors(false);

Or auto-detected from the environment (WT_SESSION / ConEmuANSI / ANSICON / TERM).

*/


//////////////////////////////////////////////////////////////
//															//
// TODO list												//
//															//
// Realize basic layout system								//
// Padding system											//
// Text Alignment											//
// Additional keybinds for TextBox (like Ctrl+A)			//
// Safe object handlers 									//
// Fast interface creating system (like fluent-interface)   //
// IME for TextBox									    	//
// Complete documentation about library (pdf + website)		//
//															//
//////////////////////////////////////////////////////////////

#pragma once

#include <cstdarg>
#include <cstring>
#include <SUIcore.h>

#include <iostream>
#include <vector>
#include <cmath>
#include <sstream>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <set>
#include <map>
#include <tuple>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <type_traits>
#include <atomic>
#include <cstddef>
#include <array>
#include <cassert>
#include <cfloat>
#include <stdexcept>

template<typename T, typename = void>
struct is_streamable : std::false_type {};

template<typename T>
struct is_streamable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type {};

template<typename T>
inline constexpr bool is_streamable_v = is_streamable<T>::value;

template<typename T>
void SIMPLEUI_THROW_WITH_INFO(const T v, long line, const char* file) {
	if constexpr (is_streamable_v<T>) {
		SUI_LOG(SIMPLEUI_LOG::Error, "Throw: _" << v << "_ on line " << line << " (" << file << ")");
	} else {
		SUI_LOG(SIMPLEUI_LOG::Error, "Throw (unstreamable | " << &v << " | size: " << sizeof(T) << ") on line " << line << " (" << file << ")");
	}

	throw std::runtime_error("SIMPLEUI_THROW");
}

class TextLabel;
class Instance;
class Object2D;
class TextBox;
class ImageLabel;
class ScrollFrame;
class TextureLabel;
class LineEx;
class Atlas;
class GradientData;
inline constexpr int SCROLLFRAME_GRID_SIZE = 256;
inline constexpr int DEFAULT_ATLAS_SIZE = 2048;

struct AtlasTexture;

void UpdateObject2DVector(Object2D*);

// Enter event condition enum, describes how enter/leave events will work with objects
enum SUI_EEC {
	EEC_DEFAULT = 0,			 // Entered if current object is highest by ZIndex on mouse
	EEC_EVERY_ENTER,			 // Entered if current object on mouse
	EEC_IF_DESCENDANT_HIGHER	 // Entered if current object is ancestor of highest ZIndex object on mouse
};

// Border placement enum, describes where border will be placed relatives on object
enum BorderPlacement {
	BORDER_INNER = 0,		// Border will be in rectangle area
	BORDER_MIDDLE,			// Half of border will be on area and other half will be out of area
	BORDER_OUTER			// Border will be out of area
};

// Types of event you can place on object by AddEvent method
enum EventType {
	TICK = 0, 				// [Instance*] calls function every frame

	MOUSE_ENTER = 10,		// [Object2D*] calls function when mouse enters the object (depends on ->EnterEventCondition and ->Active)
	MOUSE_LEAVE = 11,		// [Object2D*] calls function when mouse leaves the object (depends on ->EnterEventCondition and ->Active)
	MOUSE_CLICK = 12,		// [Object2D*] calls function when mouse clicked on object (depends on ->EnterEventCondition and ->Active)
	MOUSE_HOLD_START = 13,  // [Object2D*] calls function when mouse down started on object (depends on ->EnterEventCondition and ->Active)
	MOUSE_HOLD_END = 14,    // [Object2D*] calls function when mouse released on object (depends on ->EnterEventCondition and ->Active)

	CHILD_ADDED = 20,		// [Instance*] calls function for every child added to object (second parameter will be nullptr if removed child was deleted)
	CHILD_REMOVED = 21,		// [Instance*] calls function for every child removed to object (second parameter will be nullptr if removed child was deleted)

	TEXT_CHANGED = 30		// [TextBox and TextLabel] calls function when ->Text was changed
};

enum class TextAnchorEnum {
	N = 0,
	NE = 1,
	E = 2,
	SE = 3,
	S = 4,
	SW = 5,
	W = 6,
	NW = 7,
	CENTER = 8
};

enum InstanceType : int {
	INSTANCE = 0,

	OBJECT2D = 10,
	TEXTLABEL,
	TEXTBOX,
	IMAGELABEL,
	SCROLLFRAME,
	TEXTURELABEL,
	LINEEX,

	STRING_VALUE = 30,
	INT_VALUE,
	BOOL_VALUE,
	FLOAT_VALUE,
	OBJECT_VALUE,
	ADDRESS_VALUE,
	VECTOR2_VALUE,
	COLOR_VALUE,

	FOLDER = 50,

	// Additional classes from SUIextension.h
	GRAPHBUILDER = 100,
	TOGGLESWITCHER,
	CHECKBOX,
	//DROPBOX,
	//PROGRESSBAR
};

// TextBox type enum, describes how text will be displayed and managed
enum TextBoxType {
	TEXTBOX_RESIZING = 0,  // Text will be limited by size of container
	TEXTBOX_VIEWPORTED_X,  // Text will be unlimited length by X axis, but its size still depends from Y asix
	TEXTBOX_VIEWPORTED_Y,  // Text will be unlimited length by Y axis, but its size still depends from X asix
	TEXTBOX_VIEWPORTED_XY, // Text canvas was unlimited and depends only from TextSize
};

// TextBox next line enum, describes what user must to do for go over next line
enum TextBoxNextLine {
	TEXTBOX_NEXTLINE_NOT_ALLOWED = 0, // User can't go to next line
	TEXTBOX_NEXTLINE_ENTER,			  // User can go to next line by pressing enter
	TEXTBOX_NEXTLINE_CTRL_ENTER,	  // User can go to next line by pressing ctrl + enter
	TEXTBOX_NEXTLINE_SHIFT_ENTER	  // User can go to next line by pressing shift + enter
};

// Image overlay enum, describes how the image will be positioned in container
enum ImageOverlayFormat {
	IMAGE_STRETCH = 0,  // STRETCH ON FULL SIZE
	IMAGE_FIT, 			// FIT WITH ASPECT SAVING
	IMAGE_CROP, 		// CUT EXCESS 
};

enum WaitEventCondition {
	SKIP_NOT_VISIBLE = 0,
	SKIP_UNFOCUSED
};

struct TexturedTextLabelData {
	SIMPLEUI_CORE::Vector2 RealPos{};
	SIMPLEUI_CORE::Vector2 RealSize{};
	SIMPLEUI_CORE::Vector2 Origin{};
	float Rotation{};
	float Roundness{};
};

struct ImageLabelLoadWorker {
	std::mutex pendingMutex;
	SIMPLEUI_CORE::Image pending{};
	std::atomic<bool> decoding{false};
	std::thread worker;
	std::atomic<unsigned> generation{0};
};

struct OffsetScale {
	int Offset = 0; // value in pixels
	float Scale = 0; // relative value
};

struct Padding {
	OffsetScale upper = { 0,0 };
	OffsetScale lower = { 0,0 };
	OffsetScale left = { 0,0 };
	OffsetScale right = { 0,0 };
};

struct WindowData {
	int width = 1280;
	int height = 720;
	int FramerateCap = 0; // 0 - VSYNCED to current monitor, -1 - unlimited
};

using MouseButtonType = SIMPLEUI_CORE::MouseButton;

inline constexpr MouseButtonType MOUSE_NONE = SIMPLEUI_CORE::MOUSE_NONE;
inline constexpr MouseButtonType MOUSE_LEFT = SIMPLEUI_CORE::MOUSE_BUTTON_LEFT;
inline constexpr MouseButtonType MOUSE_RIGHT = SIMPLEUI_CORE::MOUSE_BUTTON_RIGHT;
inline constexpr MouseButtonType MOUSE_MIDDLE = SIMPLEUI_CORE::MOUSE_BUTTON_MIDDLE;

struct RoundRectData {
	// Base rectangle data
	SIMPLEUI_CORE::Vector2 Pos, Size;
	SIMPLEUI_CORE::Color Color, BorderColor;
	float Transparency, Roundness, BorderTransparency;
	int BorderThickness = 0;
	float Rotation = 0;
	SIMPLEUI_CORE::Vector2 Origin = { 0, 0 };

	// Texture data
	SIMPLEUI_CORE::Texture Texture;
	SIMPLEUI_CORE::Rectangle Source;
	SIMPLEUI_CORE::Rectangle Destination;
	// Texture color = Color

	BorderPlacement borderType;
	int BackgroundShape{};
	int GradientIndex = -1;
	int GradientRotation = 0;
};

struct SpecialVector2 {
	friend class Object2D;
	template <size_t Index>
	struct num {
		float n{};

		num() = default;
		explicit num(float v) : n(v) {}
		num(const num&) = delete;

		SpecialVector2* getOwner() {
			size_t offset = (Index == 0) ? offsetof(SpecialVector2, x) : offsetof(SpecialVector2, y);
			return reinterpret_cast<SpecialVector2*>(reinterpret_cast<char*>(this) - offset);
		}

		operator float() const { return n; }

		template <typename T, typename = std::enable_if_t<std::is_arithmetic_v<T>>>
		num& operator=(T val) {
			float new_val = static_cast<float>(val);
			if (n != new_val) {
				n = new_val;
				SpecialVector2* owner = getOwner();
				if (owner->alarmWhenChanged and owner->parentalObj) {
					UpdateObject2DVector(owner->parentalObj);
				}
			}
			return *this;
		}

		num& operator=(const num& other) {
			return *this = other.n;
		}

		num& operator+=(float val) { return *this = (n + val); }
		num& operator-=(float val) { return *this = (n - val); }
		num& operator*=(float val) { return *this = (n * val); }
		num& operator/=(float val) { return *this = (n / val); }
	};

	using num_x = num<0>;
	using num_y = num<1>;

// These field not for user change, These are public for compliance standard-layout rule to use offsetof in getOwner(). Please do not touch these fields
	Object2D* parentalObj = nullptr;
// These field not for user change, These are public for compliance standard-layout rule to use offsetof in getOwner(). Please do not touch these fields
	bool alarmWhenChanged = true;

	num_x x;
	num_y y;

	SpecialVector2() = default;
	SpecialVector2(float x_val, float y_val, Object2D* parental = nullptr);
	SpecialVector2(const SIMPLEUI_CORE::Vector2& other);
	SpecialVector2(const SpecialVector2& other);

	operator SIMPLEUI_CORE::Vector2() const;
	SpecialVector2& operator=(const SpecialVector2& other);
	bool operator==(const SpecialVector2& other) const;
};

static_assert(std::is_standard_layout_v<SpecialVector2>);

struct IChangedSignal {
	friend void Delete(Instance*);
	virtual ~IChangedSignal() = default;
	virtual void Update() = 0;
protected:
	bool deleted = false;

public:
	void Disconnect();
};

template<typename F>
struct function_traits : function_traits<decltype(&F::operator())> {};

template<typename R, typename... Args>
struct function_traits<R(Args...)> {
	using result_type = R;
	static constexpr std::size_t arity = sizeof...(Args);

	template<std::size_t N>
	using arg = std::tuple_element_t<N, std::tuple<Args...>>;
};

template<typename R, typename... Args>
struct function_traits<R(*)(Args...)> : function_traits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...)> : function_traits<R(Args...)> {};

template<typename C, typename R, typename... Args>
struct function_traits<R(C::*)(Args...) const> : function_traits<R(Args...)> {};

struct InstanceCallback {
	std::function<void(Instance*, Instance*)> func;

	InstanceCallback() = default;

	template<typename F, typename = std::enable_if_t<!std::is_same_v<std::decay_t<F>, InstanceCallback>>>
	InstanceCallback(F&& f) {
		if constexpr (std::is_invocable_v<F, Instance*, Instance*>) {
			func = std::forward<F>(f);
		} else if constexpr (std::is_invocable_v<F, Instance*>) {
			func = [f = std::forward<F>(f)](Instance* a, Instance*) mutable {
				f(a);
			};
		} else {
			std::string t = typeid(typename function_traits<std::decay_t<F>>::template arg<0>).name();
			SUI_LOG(SIMPLEUI_LOG::Error, "Can't create function (" << t << "), expected types: (Instance*, ?Instance*)");
		}
	}

	void operator()(Instance* a, Instance* b=nullptr) const;
};

namespace Animate {
	class Animation;
	class SafeAnimation;

	enum Function {
		Linear = 0,
		Quad,
		Cube,
		Sine,
		Circular,
		Exponential,
		Bounce
	};

	enum Ease {
		In = 0,
		Out,
	};

	namespace Gradients {
		struct GradientAnimationData {
			int id{};
			float currentTime{};
			float endTime{};
			Function func{};
			Ease ease{};
			std::vector<std::pair<float, float>> startT;
			std::vector<std::pair<float, float>> endT;
			std::vector<std::pair<float, SIMPLEUI_CORE::Color>> startC;
			std::vector<std::pair<float, SIMPLEUI_CORE::Color>> endC;

			bool Update();
		};
	}
}

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
class GraphBuilder;
#endif

namespace SIMPLEUI_GRAPHICS_WRAPS {
	void BeginShaderMode(SIMPLEUI_CORE::Shader shader);
	void EndShaderMode();
	void BeginTextureMode(SIMPLEUI_CORE::RenderTexture texture);
	void EndTextureMode();
	void BeginBlendMode(SIMPLEUI_CORE::BlendMode mode);
	void EndBlendMode();
	void StopClipping();
	void ResumeClipping();
	void DrawLineEx(SIMPLEUI_CORE::Vector2 s, SIMPLEUI_CORE::Vector2 e, 
		float t, SIMPLEUI_CORE::Color c, SIMPLEUI_CORE::Vector2 Pos,
		SIMPLEUI_CORE::Vector2 Origin, float Rotation, float Roundness
	);

	void DrawTexturePro(SIMPLEUI_CORE::Texture texture, 
		SIMPLEUI_CORE::Vector2 position, SIMPLEUI_CORE::Vector2 size, 
		SIMPLEUI_CORE::Rectangle source, SIMPLEUI_CORE::Rectangle destination, 
		SIMPLEUI_CORE::Vector2 origin, float rotation, SIMPLEUI_CORE::Color color, 
		float roundness, int ImgGradI=-1, int ImgGradR=0
	);

	void DrawTexturePro(AtlasTexture t, SIMPLEUI_CORE::Vector2 pos, 
		SIMPLEUI_CORE::Vector2 size, SIMPLEUI_CORE::Rectangle s, SIMPLEUI_CORE::Rectangle d, 
		SIMPLEUI_CORE::Vector2 o, float r, SIMPLEUI_CORE::Color c, float rou, 
		int ImgGradI=-1, int ImgGradR=0
	);
}

struct AtlasTexture {
	size_t id = 0;
	SIMPLEUI_CORE::Vector2 position = { 0,0 };
	SIMPLEUI_CORE::Vector2 size = { 0,0 };
	Atlas* currentAtlas = nullptr;

	SIMPLEUI_CORE::Rectangle rectIfFreeSpace = {-1,-1,-1,-1};
};

class Atlas {
	struct AtlasImpl;

	SIMPLEUI_CORE::RenderTexture tex;
	std::vector<AtlasTexture> textures;

	std::multimap<std::pair<int, int>, std::pair<int, int>> freeSpace;

	AtlasImpl* impl = nullptr;
	int padding;
	bool pleaseGenerateMipmaps = false;
public:
	bool loaded = false;
	const bool Mipmaped = false;
	float secondsBeforeDeleting = 0;

	SIMPLEUI_CORE::Rectangle checkFreeSpace(int, int);
	SIMPLEUI_CORE::Texture texture();
	SIMPLEUI_CORE::RenderTexture renderTexture();
	SIMPLEUI_CORE::Rectangle source(const AtlasTexture& t) const;
	void remove(AtlasTexture& t);
	void copyFrom(const AtlasTexture& t, const SIMPLEUI_CORE::Texture& src);
	void update(AtlasTexture& t, const SIMPLEUI_CORE::Image& img);
	AtlasTexture add(const SIMPLEUI_CORE::Image& img);
	AtlasTexture reserve(int w, int h);
	void write(const AtlasTexture& t, const unsigned char* rgba);
	SIMPLEUI_CORE::Rectangle rawSource(const AtlasTexture& t) const;
	AtlasTexture add(int width, int height);
	
	void queryDelete();
	void cancelDelete();

	Atlas(int size, bool m, int pad = 4);

	Atlas(const Atlas&) = delete;
	Atlas& operator=(const Atlas&) = delete;

	~Atlas();
};

bool BeginAtlasDraw(const AtlasTexture& t);
void EndAtlasDraw(const AtlasTexture& t);
void DrawFrame(Instance*);

namespace FT_TextManagement {
	struct Glyph {
		SIMPLEUI_CORE::Rectangle src{};
		float xoff = 0;
		float yoff = 0;
		float advance = 0;
		float scale = 1;
		bool color = false;
		Atlas* atlas = nullptr;
		AtlasTexture tex{};
	};

	AtlasTexture AllocGlyph(int w, int h);

	struct Shaped {
		int face;
		unsigned int gid;
		float x, y, adv;
	};

	struct Quad {
		SIMPLEUI_CORE::Rectangle src;
		float ox, oy, w, h;
		int col;
		bool color;
		Atlas* atlas = nullptr;
	};

	struct LineLayout {
		std::string text;
		std::vector<Quad> quads;
		float w = 0;
		int count = 0;
	};

	struct LineSpan {
		std::shared_ptr<const LineLayout> line;
		int quadStart;
		size_t begin;
	};

	struct Layout {
		std::string text;
		std::vector<Quad> quads;
		std::vector<LineSpan> lines;
		float baseLineH = 0;
	};

	class FT_Font {
		struct FT_FontImpl;

		friend void ::DrawFrame(Instance*);
		FT_FontImpl* impl = nullptr;
		std::vector<std::vector<unsigned char>> fontData_{};
		std::vector<int> activeSizes_{};
		std::vector<float> activeScales_{};
		std::vector<unsigned char> scratchRgba_{};
		int baseSize_ = 64;

		std::unordered_map<uint64_t, Glyph> glyphs_;
		float baseline_ = 0;
		float lineH_ = 0;
		bool metricsReady_ = false;

		float ApplySize(int faceIdx, int size);
		static uint64_t Key(int face, unsigned int gid);
		static bool Joins(int cp);
		static bool IsRI(int cp);
		int PickFace(int cp);
		int NextCluster(const int* cps, int count, int i, int& faceOut);
		Glyph Rasterize(int f, unsigned int gid);
	public:
		std::unordered_map<uint64_t, std::shared_ptr<LineLayout>> lineCache;
		std::unordered_map<uint64_t, Layout> bigLayouts;
		uint64_t lastBigKey = 0;
		std::unordered_map<uint64_t, Layout> layouts;
		std::vector<Shaped> shScratch;

		FT_Font(const std::vector<std::string>& paths, int size = 64);
		FT_Font(FT_Font&& o) noexcept;
		~FT_Font();
		FT_Font(const FT_Font&) = delete;
		FT_Font& operator=(const FT_Font&) = delete;
		bool AddFace(const std::string& path);
		void ShapeBase(const int* cps, int count, std::vector<Shaped>& out);
		bool Valid() const;
		float BaseBaseline();
		float BaseLineHeight();
		void InitMetrics();
		const Glyph& GetBase(int face, unsigned int gid);
		int BaseSize() const;
	};

	bool CreateFont(const std::string& name, const std::vector<std::string>& paths, int size = 64);
	std::shared_ptr<const FT_TextManagement::LineLayout> GetLine(FT_Font& font, std::string_view sv);
	const Layout& GetLayout(FT_Font& font, const char* text);
	SIMPLEUI_CORE::Vector2 MeasureTextEx(FT_Font& font, const char* text, float size, int spacing);

	void DrawTextEx(FT_Font& font, const char* text, SIMPLEUI_CORE::Vector2 pos, 
		float fontSize, int spacing, SIMPLEUI_CORE::Color tint, 
		std::vector<SIMPLEUI_CORE::Color>* c=nullptr, TexturedTextLabelData* textlabeldata=nullptr);
}

struct RectInstance {
	float x, y, w, h;
	float ox, oy, rot, z;
	float dx, dy, dw, dh;
	float u0, v0, u1, v1;
	unsigned char r, g, b, a;
	unsigned char br, bg, bb, ba;
	float inset;
	float clip;
	float shape;
	float gu0, gv0, gu1, gv1;
	float gradRot;
	float gradUse;
};

namespace Tasks {
	class Task;
}

struct SIMPLEUI_CONTEXT {
	friend void SetSimpleUIContext(int);
	friend void DeleteSimpleUIContext(int);
	friend int CreateSimpleUIContext();
	friend void AwakeRender(int);
	friend void OneTimeAwakeRender(int);
private:
	int CoreContextID = -1;

	SIMPLEUI_CONTEXT(int cid) : ContextID(cid) {
    	CoreContextID = SIMPLEUI_CORE::CreateCoreContext();
	}

	~SIMPLEUI_CONTEXT() {
    	SIMPLEUI_CORE::DeleteCoreContext(CoreContextID);
	}
public:	
	const int ContextID = -1;

	Instance* root = nullptr;

	float DeltaTime = 0;
	bool ALLOW_DEBUG = false;
	bool ALLOW_FPS = false;
	TextBox* FocusedTextBox = nullptr;
	Object2D* HigherObject = nullptr;
	Object2D* PreviousHigherObject = nullptr;

	std::vector<Tasks::Task*> ActiveTasks;

	std::unordered_map<int, Animate::Gradients::GradientAnimationData> ActiveGradientAnimations;
	std::unordered_map<void*, Animate::Animation*> ActiveAnimations;
	std::unordered_map<void*, Animate::SafeAnimation*> ActiveSafeAnimations;
	std::unordered_map<Instance*, std::vector<void*>> ActiveSafeAnimationsLinks;

	std::vector<IChangedSignal*> ActiveSignals;
	std::unordered_map<Instance*, std::vector<IChangedSignal*>> SafeActiveSignals;
	std::vector<IChangedSignal*> SignalsToDelete;

	std::vector<Instance*> WillDelete; // Objects which will be deleted after drawing current frame

	std::vector<std::tuple<Instance*, size_t, EventType, InstanceCallback, SIMPLEUI_CORE::MouseButton>> EventToAdd;
	std::vector<std::tuple<Instance*, size_t>> EventToRemove;

	int winWidth = 0;
	int winHeight = 0;
	int defaultSpacing = 0;
	bool changeWindowSizeB = false;
	bool windowSizeChanged = false;
	long accurateFPS = 0;
	bool programRunning = true;
	SIMPLEUI_CORE::Vector2 mousePosition;
	SIMPLEUI_CORE::Vector2 previousMousePosition = {};
	SIMPLEUI_CORE::Vector2 previousWinSize = { -1, -1 };
	SIMPLEUI_CORE::Vector2 windowMinimalSize = { 0,0 };
	SIMPLEUI_CORE::Vector2 changeWindowSize = { 0,0 };
	WaitEventCondition rcondition = WaitEventCondition::SKIP_NOT_VISIBLE;
	bool renderAlways = false;
	bool oneTimeNow = false;
	bool oneTimeFocused = false;
	bool mouseOnWindow;
	static constexpr const char* BASIC_FONT_NAME = "InterRegular";
	static constexpr const char* DEBUG_MENU_FONT_NAME = "RobotoMono";
	bool sceneDirty = false; // true in frame where any object hierarchy, size or position changed
	bool changedParentThisFrame = false;

	std::unordered_map<int, SIMPLEUI_CORE::Shader> shaders;
	int rectangleRoundnessShader = -1;
	SIMPLEUI_CORE::Shader shaderObject;
	bool locsReady = false;
	int mvpLoc = -1, diffuseLoc = -1;

	int currentCustomShader = -1;
	bool updateStaticShader = true;
	int shadersCur = 0;

	std::mutex imagesLoadingMtx;
	std::unordered_map<std::string, std::pair<SIMPLEUI_CORE::Image, AtlasTexture>> loadedImages;
	std::unordered_map<std::string, SIMPLEUI_CORE::Image> pendingImages;

	size_t framesSinceStart = 0;
	
	long long currentUniqueObjectID = 0;
	std::vector<uint8_t> deletedObjectsByID;
	std::vector<long long> freeIDs;

	std::vector<Atlas*> AtlasArray;
	std::unordered_set<Atlas*> AtlasesToDelete;
	size_t atlasTextureId = 1;
	SIMPLEUI_CORE::RenderTexture atlasScratch{};
	unsigned int currentBatchTexture = 0;
	Atlas* GlyphAtlas = nullptr;
	
	std::vector<RectInstance> insts;
	std::vector<FT_TextManagement::FT_Font> Fonts;
	std::unordered_map<std::string, int> FontsIndexes;

	SIMPLEUI_CORE::Color windowColor = { 255,255,255,255 };

	std::vector<std::tuple<std::string, std::string, int>> queuedFonts;
	std::vector<std::tuple<std::string, std::vector<std::string>, int>> queuedFontsV;

	void CollectDeadObjects();

	struct ClipData {
		float x, y, w, h;
		float roundness, rotation;
		SIMPLEUI_CORE::Vector2 origin;
	};

	struct ClipDesc {
		float cx, cy, hw, hh;
		float cosA, sinA, radius, parent;
	};

	const int MAX_CLIP_STACK_SIZE = 16384;
	bool clipping = true;
	std::vector<int> clipStack;
	std::vector<ClipDesc> clips;

	void PushClip(const ClipData& c);
	void PopClip();
	void UpdateSignals();

	void SetWindowSize(int newW, int newH);
	void SetWindowPosition(int newX, int newY);
	void SetWindowIcon(const std::string& name);
	void SetWindowIcon(const SIMPLEUI_CORE::Image& icon);
	SIMPLEUI_CORE::Vector2 GetWindowSize();
	SIMPLEUI_CORE::Vector2 GetWindowPosition();
	void SetMinimalWindowSize(int newX, int newY);
	void ChangeWindowColor(SIMPLEUI_CORE::Color c);
	void SetWindowRenderCondition(WaitEventCondition);

	int gradientsCurrentID = 0;
	GLuint currentBatchGradientAtlas = 0;
	std::unordered_map<int, GradientData*> gradients;


	// For debug
	double acc = 0;
	int frames = 0;

	int currentColor = 0;

	ScrollFrame* console = nullptr;
	std::vector<std::string> textQueue;

	Object2D* debugMenu = nullptr;
	bool animations = true; // SOON
	int currentFPSindex = 3;
	bool lowGraphicsMode = false; // SOON
	Object2D* treeFrame = nullptr;
	Instance* currentInstance = nullptr;

	bool fpsVisible = false;
	TextLabel* labelFPS = nullptr;
	Object2D* background = nullptr;

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
	GraphBuilder* msGRAPH = nullptr;
	size_t msSEQ = -1;
#endif

	std::vector<double> msBuffer;
	double msAccum = 0.0;
	double msFlushInterval = 0.1;
	size_t msMaxPoints = 1000;

	std::vector<Instance*> objects;
    std::vector<Instance*> objects2;
};

inline std::mutex _contextManagementMutex;
inline std::atomic<int> _currentIncrementalSimpleUIContextID = 0; 
inline std::unordered_map<int, SIMPLEUI_CONTEXT*> _simpleUIContexts;
thread_local inline SIMPLEUI_CONTEXT* _currentSimpleUIContextPointer = nullptr; // thread_local pointer to current simpleUI context
SIMPLEUI_CONTEXT* GetCurrentContext(); // Returns thread_local pointer to context (_currentSimpleUIContextPointer)
int CreateSimpleUIContext(); // Returns id of context (_simpleUIContexts.find() to get context by id)
void SetSimpleUIContext(int); // Sets thread_local context pointer (_currentSimpleUIContextPointer)
void DeleteSimpleUIContext(int); // Deleting context and sets _currentSimpleUIContextPointer to nullptr if _currentSimpleUIContextPointer is current context

namespace SIMPLEUI_GRAPHICS_WRAPS {
	void DrawTextEx(FT_TextManagement::FT_Font& font, const char* text, 
		SIMPLEUI_CORE::Vector2 pos, float fontSize, int spacing, SIMPLEUI_CORE::Color tint, 
		std::vector<SIMPLEUI_CORE::Color>* c=nullptr, TexturedTextLabelData* data=nullptr
	);
}

void AddFontToQueue(const char* name, std::string path, int size);
void CreateFont(const std::string& name, const std::string& path, int size=64);
void CreateFont(const std::string& name, const std::vector<std::string>& paths, int size=64);
AtlasTexture LoadTextureOnAtlas(const SIMPLEUI_CORE::Image& image, bool m, int sizeOfAtlas = DEFAULT_ATLAS_SIZE);
AtlasTexture LoadRenderTextureOnAtlas(int width, int height, bool m, int sizeOfAtlas = DEFAULT_ATLAS_SIZE);
void UnloadTextureFromAtlas(AtlasTexture& t);
void LoadImage(const std::string& name, const std::string& path);
void UnloadImage(const std::string& name);
std::pair<SIMPLEUI_CORE::Image, AtlasTexture> GetImage(const std::string& name);
int LoadNewShaderFromMemory(const char* vs, const char* fs);
SIMPLEUI_CORE::Shader GetShader(int id);
void UnloadShader(int id);
FT_TextManagement::FT_Font& getFont(int index);
int getFontIndex(const std::string& name);

namespace Animate{
	namespace Gradients{
		void Create(int gradientID, float seconds, const std::vector<std::pair<float, float>>&, Function func = Linear, Ease ease = In);
		void Create(int gradientID, float seconds, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, Function func = Linear, Ease ease = In);
		void Create(int gradientID, float seconds, const std::vector<std::pair<float, float>>&, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, Function func = Linear, Ease ease = In);

		void StopAnimation(int gradientID);
	}
};

class GradientData {
	friend int CreateGradient(
		const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, 
		const std::vector<std::pair<float, float>>&
	);
	friend void DrawFrame(Instance*);
	friend void ChangeGradientColors(int, std::vector<std::pair<float, SIMPLEUI_CORE::Color>>);
	friend void ChangeGradientTransparencies(int, std::vector<std::pair<float, float>>);
	friend void DestroyGradient(int);
	friend void SUI_CleanUp();
	friend void Animate::Gradients::Create(int, float, const std::vector<std::pair<float, float>>&, Function, Ease);
	friend void Animate::Gradients::Create(int, float, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, Function, Ease);
	friend void Animate::Gradients::Create(int, float, const std::vector<std::pair<float, float>>&, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, Function, Ease);
	friend bool Animate::Gradients::GradientAnimationData::Update();

	AtlasTexture tex{};
	std::vector<std::pair<float, SIMPLEUI_CORE::Color>> colors = {{0, {255,255,255,255}}, {1, {255,255,255,255}}};
	std::vector<std::pair<float, float>> transparencies = {{0, 0}, {1, 0}};
	bool needUpdate = true;

	GradientData() = delete;
	GradientData(const GradientData& other) = delete;
	GradientData(GradientData&& other) = delete;
	~GradientData();
	GradientData(std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC);
	GradientData(std::vector<std::pair<float, float>> keysT);
	GradientData(std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC, std::vector<std::pair<float, float>> keysT);

	static SIMPLEUI_CORE::Color LerpColor(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& k, float t);
	static float LerpTransparancies(const std::vector<std::pair<float, float>>& k, float t);
	std::vector<SIMPLEUI_CORE::Color> BuildPixels() const;
	void UpdateTexture();
public:
	const AtlasTexture& Texture();
};

void ChangeGradientColors(int id, std::vector<std::pair<float, SIMPLEUI_CORE::Color>> keysC);
void ChangeGradientTransparencies(int id, std::vector<std::pair<float, float>> keysT);

int CreateGradient(
	const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC={{0, {255,255,255,255}}, {1, {255,255,255,255}}}, 
	const std::vector<std::pair<float, float>>& keysT={{0, 0}, {1, 0}}
);

void DestroyGradient(int id);

class SUI_Text {
	std::string text;
	bool changed = false;
public:
	bool isChanged() const;
	const std::string& operator!() const;
	size_t size() const;
	void restate();
	bool empty() const;
	const char* c_str() const;
	std::string substr(size_t from, size_t count = ((size_t)0 - 1)) const;
	char operator[](size_t other) const;
	const SUI_Text& operator=(const std::string& other);
	const SUI_Text& operator=(const char* other);
	const SUI_Text& operator=(const SUI_Text& other);
	void operator+=(const std::string& other);
	bool operator==(const std::string& other);
	bool operator==(const char* other);
	bool operator!=(const char* other);
	bool operator!=(const std::string& other);
	bool operator==(const SUI_Text& other);
	operator std::string();
	SUI_Text(const SUI_Text& other);
	SUI_Text(const std::string& other);
	SUI_Text(const char* other);
};

std::vector<int> SUI_ClusterOffsets(const std::string& s);

namespace Tasks {
	class Task {
		Task(float TimeInSeconds, std::function<void(void)> f);
		Task() = delete;
		Task(const Task& o) = delete;
		void operator=(const Task& o) = delete;
	public:
		float TimeLeft{};
		std::function<void(void)> Callback{};
		void Cancel();
		~Task() {}
		static Task* Create(float TimeInSeconds, std::function<void(void)> f);
	};

	void UpdateTasks(float dt);
}

template <typename T>
class ChangedSignal : public IChangedSignal {
public:
	void Update();
private:
	T* SignalPTR = nullptr;
	T* LastValue;
	std::function<void(void)> Callback;

	ChangedSignal() = delete;
	ChangedSignal(T& p, std::function<void(void)> func);
	~ChangedSignal();
public:
	static ChangedSignal* New(T& p, std::function<void(void)> func);
};

template <typename T>
class SafeChangedSignal : public IChangedSignal {
	friend void SUI_RenderFrame(Instance*);
public:
	void Update();
private:
	T* SignalPTR = nullptr;
	T* LastValue;
	Instance* LinkedTo = nullptr;
	std::function<void(void)> Callback;

	SafeChangedSignal() = delete;
	SafeChangedSignal(Instance* linked, T& p, std::function<void(void)> func);
	~SafeChangedSignal();
public:
	static SafeChangedSignal* New(Instance* linked, T& p, std::function<void(void)> func);
};

template <typename T>
class AtomicChangedSignal : public IChangedSignal {
public:
	void Update();
private:
	std::atomic<T>& SignalPTR;
	std::atomic<T> LastValue;
	std::function<void(void)> Callback;

	AtomicChangedSignal() = delete;
	AtomicChangedSignal(std::atomic<T>& p, std::function<void(void)> func);
	~AtomicChangedSignal();
public:
	static AtomicChangedSignal* New(std::atomic<T>& p, std::function<void(void)> func);
};

namespace Animate {
	template <typename T, typename Y, typename = void>
	struct is_castable : std::false_type {};

	template <typename T, typename Y>
	struct is_castable<T, Y, std::void_t<decltype(static_cast<T>(std::declval<Y>()))>> : std::true_type {};

	template <typename T, typename Y>
	constexpr bool is_castable_v = is_castable<T, Y>::value;

	float GetTime(Function f, Ease e, float t);

	enum class AnimationType {
		INT = 0,
		FLOAT,
		COLOR,
		VECTOR2,
		NUMX,
		NUMY,
		NONE
	};

	template<typename T>
	AnimationType ConvertAnimationType();
	void StopAnimation(void* ptr);

	class Animation {
		void* ptr = nullptr;
		Function func = Linear;
		Ease ease = In;
		float currentTime = 0.0f;
		float endTime = 0.0f;

		int startValueI{};
		int endValueI{};
		float startValueF{};
		float endValueF{};
		SIMPLEUI_CORE::Color startValueC{};
		SIMPLEUI_CORE::Color endValueC{};
		float startValueNX{};
		float startValueNY{};
		float endValueNX{};
		float endValueNY{};
		SpecialVector2 startValueV{};
		SpecialVector2 endValueV{};

		AnimationType type = AnimationType::INT;

		void operator=(const Animation& o) = delete;
		Animation(const Animation& o) = delete;
		Animation() = delete;
		Animation(int* ptr, float time, int endValue, AnimationType type, Function func = Linear, Ease ease = In);
		Animation(float* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
		Animation(SIMPLEUI_CORE::Color* ptr, float time, SIMPLEUI_CORE::Color endValue, AnimationType type, Function func = Linear, Ease ease = In);
		Animation(SpecialVector2* ptr, float time, SpecialVector2 endValue, AnimationType type, Function func = Linear, Ease ease = In);
		Animation(SpecialVector2::num_x* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
		Animation(SpecialVector2::num_y* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
	public:
		std::function<void(void)> Completed = []() {};
		bool Update();

		template<typename T, typename Y>
		static Animation* Create(T* ptr, float time, Y endValue, Function func = Linear, Ease ease = In) {
			if (!is_castable_v<Y, T>) {
				SUI_LOG(SIMPLEUI_LOG::Error, "Animate, unacceptable types");
				return nullptr;
			}

			AnimationType type = ConvertAnimationType<T>();
			if (type == AnimationType::NONE) {
				SUI_LOG(SIMPLEUI_LOG::Error, "Animate, unacceptable type");
				return nullptr;
			}

			StopAnimation((void*)ptr);
			Animation* s = new Animation(ptr, time, endValue, type, func, ease);
			GetCurrentContext()->ActiveAnimations.insert({ ptr, s });
			return s;
		}
	};

	// Same as Animation but stops when object which data animating deleted
	class SafeAnimation {
		void* ptr = nullptr;
		Function func = Linear;
		Ease ease = In;
		float currentTime = 0.0f;
		float endTime = 0.0f;

		int startValueI{};
		int endValueI{};
		float startValueF{};
		float endValueF{};
		SIMPLEUI_CORE::Color startValueC{};
		SIMPLEUI_CORE::Color endValueC{};
		float startValueNX{};
		float startValueNY{};
		float endValueNX{};
		float endValueNY{};
		SpecialVector2 startValueV{};
		SpecialVector2 endValueV{};

		AnimationType type = AnimationType::INT;

		void operator=(const SafeAnimation& o) = delete;
		SafeAnimation(const SafeAnimation& o) = delete;
		SafeAnimation() = delete;
		SafeAnimation(Instance* l, int* ptr, float time, int endValue, AnimationType type, Function func = Linear, Ease ease = In);
		SafeAnimation(Instance* l, float* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
		SafeAnimation(Instance* l, SIMPLEUI_CORE::Color* ptr, float time, SIMPLEUI_CORE::Color endValue, AnimationType type, Function func = Linear, Ease ease = In);
		SafeAnimation(Instance* l, SpecialVector2* ptr, float time, SpecialVector2 endValue, AnimationType type, Function func = Linear, Ease ease = In);
		SafeAnimation(Instance* l, SpecialVector2::num_x* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
		SafeAnimation(Instance* l, SpecialVector2::num_y* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In);
	public:
		std::function<void(void)> Completed = []() {};
		const Instance* LinkedTo = nullptr;

		bool Update();

		template<typename T, typename Y>
		static SafeAnimation* Create(Instance* Link, T* ptr, float time, Y endValue, Function func = Linear, Ease ease = In) {
			if (!Link) {
				SUI_LOG(SIMPLEUI_LOG::Warn, "Animate, SafeAnimation requires Instance");
				return nullptr;
			}

			if (!is_castable_v<Y, T>) {
				SUI_LOG(SIMPLEUI_LOG::Error, "Animate, unacceptable types");
				return nullptr;
			}

			AnimationType type = ConvertAnimationType<T>();
			if (type == AnimationType::NONE) {
				SUI_LOG(SIMPLEUI_LOG::Error, "Animate, unacceptable type");
				return nullptr;
			}

			StopAnimation((void*)ptr);
			SafeAnimation* s = new SafeAnimation(Link, ptr, time, endValue, type, func, ease);

			GetCurrentContext()->ActiveSafeAnimations.insert({ ptr, s });

			auto an2 = GetCurrentContext()->ActiveSafeAnimationsLinks.find(Link);
			if (an2 != GetCurrentContext()->ActiveSafeAnimationsLinks.end()) {
				an2->second.push_back(ptr);
			} else {
				GetCurrentContext()->ActiveSafeAnimationsLinks.insert({ Link, { ptr } });
			}
			return s;
		}
	};

	void UpdateAnimations(float t);
};

SIMPLEUI_CORE::Vector2 GetTextOffset(TextAnchorEnum anchor);
SIMPLEUI_CORE::Vector3 GetTextCFrame(const char* text, FT_TextManagement::FT_Font& font, 
	SIMPLEUI_CORE::Rectangle rec, TextAnchorEnum anchor, int maxTextSize, int Spacing);

Instance* GetAncestorWhichParentIsScrollFrame(Instance* ptr);
void Delete(Instance* ptr);
void UpdateChildren(Instance*);

class ParentInstance {
	friend class Instance;
	void SetDirectly(Instance*);

	Instance* Parent = nullptr;
	Instance* This = nullptr;
public:
	template<class T>
	operator T*() const;
	Instance* operator->() const;

	template<class T, std::enable_if_t<std::is_pointer_v<T> and std::is_convertible_v<T, const Instance*>, int> = 0>
	bool operator==(T o) const {
		return Parent == o;
	}

	template<class T, std::enable_if_t<std::is_pointer_v<T> and std::is_convertible_v<T, const Instance*>, int> = 0>
	bool operator!=(T o) const {
		return Parent != o;
	}

	bool operator==(std::nullptr_t) const;
	bool operator!=(std::nullptr_t) const;
	explicit operator bool() const;
	void operator=(Instance* ptr);
	void operator=(const ParentInstance& o);
	ParentInstance(Instance* t);
};

class ChildrenInstance {
public:
	using const_iterator = std::vector<Instance*>::const_iterator;
	using const_reverse_iterator = std::vector<Instance*>::const_reverse_iterator;
	using iterator = std::vector<Instance*>::iterator;
private:
	friend class Instance;
	friend void Delete(Instance*);
	friend void UpdateChildren(Instance*);

	std::vector<Instance*> Children;

	void clear();
	void erase(std::vector<Instance*>::const_iterator it);
	void push_back(Instance* obj);
	ChildrenInstance() = default;
	ChildrenInstance(const ChildrenInstance& o);
	ChildrenInstance(const ChildrenInstance&& o) = delete;
	ChildrenInstance& operator=(const ChildrenInstance&) = delete;

	iterator mbegin();
	iterator mend();
public:

	const_iterator begin() const;
	const_iterator end() const;
	const_reverse_iterator rbegin() const;
	const_reverse_iterator rend() const;

	size_t size() const;
	size_t capacity() const;
	bool empty() const;
	Instance* const back() const;
	Instance* const front() const;
	Instance* operator[](size_t index) const;
	Instance* at(size_t index) const;
	const std::vector<Instance*>* operator->() const;
};

template<typename T>
class ConstValue {
	friend class Instance;
	T Value;
	const ConstValue& operator=(T v);
public:
	operator T() const;
	ConstValue() = delete;
	ConstValue(T v);
	ConstValue(const ConstValue<T>& o);
	ConstValue(const ConstValue<T>&& o);
};

class Instance {
	friend void UpdateChildren(Instance*);
	friend void SUI_RenderFrame(Instance*);
	friend class Object2D;
	friend class ScrollFrame;
	friend void Delete(Instance* ptr);
	friend void SIMPLEUI_CONTEXT::CollectDeadObjects();
	friend Instance* GetAncestorWhichParentIsScrollFrame(Instance*);
protected:
	size_t lastUpdateFrame = 0;
	bool DontSeekParent = false;
	bool DestroyCalled = false;
	bool updateChildrenZIndex = true;
	size_t currentEventID = 0;
	Instance* AncestorScrollFrame = nullptr;
	bool inSectorQueue = false;
public:
	ParentInstance Parent{nullptr};
	ChildrenInstance Children;
	ConstValue<long long> UniqueID = -1;
	InstanceType Class = InstanceType::INSTANCE;
protected:
	bool updateWhenWillBeVisible = true;
	bool __ParentObject{};
	std::vector<std::tuple<size_t, EventType, InstanceCallback, SIMPLEUI_CORE::MouseButton>> events;
public:
	std::string Name = "Instance";
protected:
	std::vector<std::pair<long, Instance*>> childrenAddedInFrame;
	std::vector<std::pair<long, Instance*>> childrenRemovedInFrame;

	virtual void SameUpdate();
	virtual void BasicCloneOperation(Instance* copyfrom);
	Instance(bool a);
	Instance(Instance* p);
	Instance() = delete;
	virtual ~Instance() {}
public:
	size_t AddEvent(EventType t, InstanceCallback f, SIMPLEUI_CORE::MouseButton m=MOUSE_NONE);
	void RemoveEvent(size_t id);
	virtual bool HasEvent(EventType t) const;
	void SetParent(Instance* ptr);
	Instance* FindChild(const std::string& name) const;
	Instance* FindChildOfClass(InstanceType cls);
	bool IsAncestorOf(Instance* other) const;
	Instance* FindFirstAncestorOfClass(InstanceType cls);
	Instance* FindFirstDescendantOfClass(InstanceType cls);
	Instance* FindFirstDescendant(const std::string& name);
	std::vector<Instance*> GetDescendants(const std::function<bool(Instance*)>& condition = [](Instance* _) { return true; });
	void DeleteAllChildren();
	bool IsDescendantOf(Instance* maybeAncestor) const;
	virtual void EventHandler();
	void SetSizePosUpdateFlag();
	virtual void Update(bool posOrSizeChanged);
	static Instance* New(Instance* parent = nullptr);
	void Destroy();
	virtual Instance* Clone() const;
};

void UpdateChildren(Instance* parent);

// Create or get root object. It always a default Instance named "Root"
Instance* GetRoot();
Instance* GetAncestorWhichParentIsScrollFrame(Instance* ptr);
bool Is2DInheritor(InstanceType type);
bool Is2DInheritor(Instance* obj);

class StringValue : public Instance {
	constexpr static const char* DefaultName = "StringValue";
	constexpr static InstanceType DefaultClass = STRING_VALUE;
protected:
	StringValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	StringValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	StringValue() = delete;
	~StringValue() override = default;
public:
	std::string Value = "";

	StringValue* Clone() const {
		StringValue* i = new StringValue(*this);
		i->BasicCloneOperation(const_cast<StringValue*>(this));

		return i;
	}

	static StringValue* New(Instance* parent = nullptr) {
		StringValue* i = new StringValue(parent);
		return i;
	}
};

class ObjectValue : public Instance {
	constexpr static const char* DefaultName = "ObjectValue";
	constexpr static InstanceType DefaultClass = OBJECT_VALUE;
protected:
	ObjectValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	ObjectValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	ObjectValue() = delete;
	~ObjectValue() override = default;
public:
	Instance* Value = nullptr;

	ObjectValue* Clone() const {
		ObjectValue* i = new ObjectValue(*this);
		i->BasicCloneOperation(const_cast<ObjectValue*>(this));

		return i;
	}

	static ObjectValue* New(Instance* parent = nullptr) {
		ObjectValue* i = new ObjectValue(parent);
		return i;
	}
};

template<typename T>
class AddressValue : public Instance {
	constexpr static const char* DefaultName = "AddressValue";
	constexpr static InstanceType DefaultClass = ADDRESS_VALUE;
protected:
	AddressValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	AddressValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	AddressValue() = delete;
	~AddressValue() override = default;
public:
	T* Value = nullptr;

	AddressValue* Clone() const {
		AddressValue* i = new AddressValue(*this);
		i->BasicCloneOperation(const_cast<AddressValue*>(this));

		return i;
	}

	static AddressValue* New(Instance* parent = nullptr) {
		AddressValue* i = new AddressValue(parent);
		return i;
	}
};

class BoolValue : public Instance {
	constexpr static const char* DefaultName = "BoolValue";
	constexpr static InstanceType DefaultClass = BOOL_VALUE;
protected:
	BoolValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	BoolValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	BoolValue() = delete;
	~BoolValue() override = default;
public:
	bool Value = 0;

	BoolValue* Clone() const {
		BoolValue* i = new BoolValue(*this);
		i->BasicCloneOperation(const_cast<BoolValue*>(this));

		return i;
	}

	static BoolValue* New(Instance* parent = nullptr) {
		BoolValue* i = new BoolValue(parent);
		return i;
	}
};

class IntValue : public Instance {
	constexpr static const char* DefaultName = "IntValue";
	constexpr static InstanceType DefaultClass = INT_VALUE;
protected:
	IntValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	IntValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	IntValue() = delete;
	~IntValue() override = default;
public:
	int Value = 0;

	IntValue* Clone() const {
		IntValue* i = new IntValue(*this);
		i->BasicCloneOperation(const_cast<IntValue*>(this));

		return i;
	}

	static IntValue* New(Instance* parent = nullptr) {
		IntValue* i = new IntValue(parent);
		return i;
	}
};

class FloatValue : public Instance {
	constexpr static const char* DefaultName = "FloatValue";
	constexpr static InstanceType DefaultClass = FLOAT_VALUE;
protected:
	FloatValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	FloatValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	FloatValue() = delete;
	~FloatValue() override = default;
public:
	float Value = 0.0f;

	FloatValue* Clone() const {
		FloatValue* i = new FloatValue(*this);
		i->BasicCloneOperation(const_cast<FloatValue*>(this));

		return i;
	}

	static FloatValue* New(Instance* parent = nullptr) {
		FloatValue* i = new FloatValue(parent);
		return i;
	}
};

class Vector2Value : public Instance {
	constexpr static const char* DefaultName = "Vector2Value";
	constexpr static InstanceType DefaultClass = VECTOR2_VALUE;
protected:
	Vector2Value(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	Vector2Value(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	Vector2Value() = delete;
	~Vector2Value() override = default;
public:
	SIMPLEUI_CORE::Vector2 Value = { 0,0 };

	Vector2Value* Clone() const {
		Vector2Value* i = new Vector2Value(*this);
		i->BasicCloneOperation(const_cast<Vector2Value*>(this));

		return i;
	}

	static Vector2Value* New(Instance* parent = nullptr) {
		Vector2Value* i = new Vector2Value(parent);
		return i;
	}
};

class ColorValue : public Instance {
	constexpr static const char* DefaultName = "ColorValue";
	constexpr static InstanceType DefaultClass = COLOR_VALUE;
protected:
	ColorValue(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	ColorValue(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	ColorValue() = delete;
	~ColorValue() override = default;
public:
	SIMPLEUI_CORE::Color Value = { 255,255,255,255 };

	ColorValue* Clone() const {
		ColorValue* i = new ColorValue(*this);
		i->BasicCloneOperation(const_cast<ColorValue*>(this));

		return i;
	}

	static ColorValue* New(Instance* parent = nullptr) {
		ColorValue* i = new ColorValue(parent);
		return i;
	}
};

class Folder : public Instance {
	constexpr static const char* DefaultName = "Folder";
	constexpr static InstanceType DefaultClass = FOLDER;
protected:
	Folder(bool a) : Instance(a) { Name = DefaultName; Class = DefaultClass; };
	Folder(Instance* p) : Instance(p) { Name = DefaultName; Class = DefaultClass; }

	Folder() = delete;
	~Folder() override = default;
public:
	Folder* Clone() const {
		Folder* i = new Folder(*this);
		i->BasicCloneOperation(const_cast<Folder*>(this));

		return i;
	}

	static Folder* New(Instance* parent = nullptr) {
		Folder* i = new Folder(parent);
		return i;
	}
};

namespace RectGPU {
	constexpr int MaxQuads = 65536;
	constexpr int RingMultiplier = 4;
	constexpr int RingCapacity = MaxQuads * RingMultiplier;

	thread_local inline GLuint vao = 0;
	thread_local inline GLuint cornersVbo = 0;
	thread_local inline GLuint vbo = 0;
	thread_local inline GLuint ebo = 0;
	thread_local inline int vboCursor = 0;
	thread_local inline GLuint gradientAtlasId = 0;
	#ifndef GLES30
		thread_local inline GLuint clipSsbo = 0;
		thread_local inline size_t clipSsboCapacity = 0;
	#else
		thread_local inline GLuint clipTex = 0;
		thread_local inline int clipTexHeight = 0;
	#endif

	void Init();
	void UploadClips(const void* data, size_t bytes);
	SIMPLEUI_CORE::Matrix Mul(const SIMPLEUI_CORE::Matrix& l, const SIMPLEUI_CORE::Matrix& r);
	
	struct QuadTex {
		SIMPLEUI_CORE::Rectangle dest = { 0, 0, 0, 0 };
		float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		float use = 0;
	};

	void PushInstance(SIMPLEUI_CORE::Vector2 pos, SIMPLEUI_CORE::Vector2 size, 
		float roundness, float thickness, float inset, SIMPLEUI_CORE::Color fill, 
		SIMPLEUI_CORE::Color border, float rotation, SIMPLEUI_CORE::Vector2 origin, 
		const QuadTex& t, float clip, float shape = 0, const QuadTex& grad = {}, 
		float gradRotation = 0);

	void Invalidate();
	void Release();
}

void DrawRoundRectBatch(const RoundRectData& r);
void FlushRectanglesBatch();
SIMPLEUI_CORE::Vector2 GetCanvasRealPos(Object2D*);

class Object2D : public Instance {
	friend void DrawFrame(Instance*);
	constexpr static const char* DefaultName = "Object2D";
	constexpr static InstanceType DefaultClass = OBJECT2D;

	bool startedOnObject1 = false;
	bool startedOnObject2 = false;
	bool startedOnObject3 = false;

	bool lastActive = false;
	int lastZIndex = 0;
protected:
	bool GPUdeadTexturedObjects = false;
	bool lastVisible = false;
	float lastRotation = 0;
	size_t lastFrameUpdatedRealProps = 0;
	bool posOrSizeChangedResult = false;

	void SameUpdate() override;
	void UpdateRealObject2Dsize();
	void UpdateRealObject2Dposition();

	bool EECenterAllowed();

	void EventHandler() override;
	void PosOrSizeChanged();
	void UpdateAncestorWhichParentIsScroll();

	// Updating parent pointer in SpecialVector2 (after cloning)
	void UpdateAllVectorPointers();

	int ClipIndex = -1;
	bool PointInClipChain(int idx, SIMPLEUI_CORE::Vector2 p);

	Object2D(bool a);
	Object2D(Instance* p);
	Object2D() = delete;
	~Object2D() override = default;
public:
	void VectorChanged() {
		PosOrSizeChanged();
	}

	SIMPLEUI_CORE::Vector2 RealSize{}; // Absolute size in pixels (not for changing from somewhere)
	SIMPLEUI_CORE::Vector2 RealPos{}; // Absolute position in pixels (not for changing from somewhere)
	float RealRotation{};
	SUI_EEC EnterEventCondition = SUI_EEC::EEC_DEFAULT;

	SpecialVector2 PositionOffset{ 0, 0, this };
	SpecialVector2 AnchorPositionOffset{ 0, 0, this };
	SpecialVector2 Position{ 0, 0, this };
	SpecialVector2 AnchorPosition{ 0, 0, this };

	SpecialVector2 Size{ 0, 0, this };
	SpecialVector2 SizeOffset{ 0, 0, this };

	float Rotation = 0;
	SpecialVector2 Origin = { 0.5,0.5, this };
	SpecialVector2 OriginOffset = { 0, 0, this };

	float BackgroundTransparency{};
	SIMPLEUI_CORE::Color BackgroundColor = { 255,255,255,255 };
	bool Visible = true;

	float Roundness = 0.0f;

	short BorderThickness{};
	float BorderTransparency{};
	SIMPLEUI_CORE::Color BorderColor{};
	BorderPlacement BorderType = BorderPlacement::BORDER_INNER;

	bool ClipDescendants = false;

	int ZIndex = 0;
	bool Active = false;

	bool MouseEntered = false; // works with MOUSE_ENTER MOUSE_LEAVE events only

	int BackgroundShape = 0; // 0 default builtin shape. change it to use your shapes (describe custom shape in SIMPLEUI_SHADER::rectangleRoundnessShaderFragmentBytes from src/SUIshader.cpp)

	int BackgroundGradientIndex = -1; // Index of GradientData which contains color and transparency sequences
	int BackgroundGradientRotation = 0;

	SIMPLEUI_CORE::Vector2 GetMousePosition();  // Get mouse position relative to the object position (in pixels)
	SIMPLEUI_CORE::Rectangle GetRotatedBounds(); // Get bounds of background (Requires calculated size and position)
	virtual void Draw();
	bool PointInObject(SIMPLEUI_CORE::Vector2 pos);
	void Update(bool posOrSizeChanged) override;
	Object2D* Clone() const override;
	static Object2D* New(Instance* parent = nullptr);
};

class LineEx : public Instance { // it cannot contain Object2D inheritors inside itself  |  only necessary for drawing lines  | Unstable
	// I think this object was not ready to be in any scene. I will fix it at all soon
	constexpr static const char* DefaultName = "LineEx";
	constexpr static InstanceType DefaultClass = LINEEX;

	std::pair<SIMPLEUI_CORE::Vector2, SIMPLEUI_CORE::Vector2> getRealObject2Dposition() {
		SIMPLEUI_CORE::Vector2 pos1 = { Position1.x, Position1.y };
		SIMPLEUI_CORE::Vector2 pos2 = { Position2.x, Position2.y };
		Instance* current = Parent;

		while (current) {
			Object2D* obj = dynamic_cast<Object2D*>(current);
			if (!obj) {
				if (current->Parent) {
					current = current->Parent;
					continue;
				}
				break;
			}

			SIMPLEUI_CORE::Vector2 parentPos = {
				obj->Position.x - obj->AnchorPosition.x * obj->Size.x,
				obj->Position.y - obj->AnchorPosition.y * obj->Size.y
			};

			if (obj->Class == SCROLLFRAME) {
				SIMPLEUI_CORE::Vector2 CanvasPosition = GetCanvasRealPos(obj);

				pos1.x = parentPos.x + (pos1.x - CanvasPosition.x);
				pos1.y = parentPos.y + (pos1.y - CanvasPosition.y);

				pos2.x = parentPos.x + (pos2.x - CanvasPosition.x);
				pos2.y = parentPos.y + (pos2.y - CanvasPosition.y);
			} else {
				pos1.x = parentPos.x + pos1.x * obj->Size.x;
				pos1.y = parentPos.y + pos1.y * obj->Size.y;

				pos2.x = parentPos.x + pos2.x * obj->Size.x;
				pos2.y = parentPos.y + pos2.y * obj->Size.y;
			}

			current = obj->Parent;
		}

		return { {pos1.x * GetCurrentContext()->winWidth, pos1.y * GetCurrentContext()->winHeight}, {pos2.x * GetCurrentContext()->winWidth, pos2.y * GetCurrentContext()->winHeight} };
	}
protected:
	LineEx(bool a) : Instance(a) {
		Name = DefaultName;
		Class = DefaultClass;
	};

	LineEx(Instance* p) : Instance(p) {
		Name = DefaultName;
		Class = DefaultClass;
	}

	LineEx() = delete;
	~LineEx() override = default;
public:
	SIMPLEUI_CORE::Vector2 Position1{};
	SIMPLEUI_CORE::Vector2 Position2{};
	SIMPLEUI_CORE::Color LineColor{};
	int Thickness = 5;
	int ZIndex = 0;
	bool Visible = true;

	void Draw() {
		if (Visible and Thickness) {
			auto [pos1, pos2] = getRealObject2Dposition();
			SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(pos1, pos2, Thickness, LineColor, { 0,0 }, { 0, 0 }, 0, 0);
		}
	}

	void Update(bool posOrSizeChanged) override {
		if (lastUpdateFrame == GetCurrentContext()->framesSinceStart) return;
		lastUpdateFrame = GetCurrentContext()->framesSinceStart;

		EventHandler();
		if (GetCurrentContext()->deletedObjectsByID[UniqueID]) return;
		Draw();
	}

	LineEx* Clone() const override {
		LineEx* i = new LineEx(*this);

		i->BasicCloneOperation(const_cast<LineEx*>(this));

		return i;
	}
private:
	static LineEx* New(Instance* parent = nullptr) {
		LineEx* i = new LineEx(parent);
		return i;
	}
};

class ScrollFrame : public Object2D {
	friend void Instance::DeleteAllChildren();
	constexpr static const char* DefaultName = "ScrollFrame";
	constexpr static InstanceType DefaultClass = SCROLLFRAME;
	constexpr static unsigned int GridSectorSize = SCROLLFRAME_GRID_SIZE;

	struct ScrollSector {
		int X = 0;
		int Y = 0;
		std::vector<std::pair<long, Instance*>> Objects;
		size_t lastFrameSorted = 0;
		bool needSort = false;
	};

	void SortSector(ScrollSector* s);

	std::unordered_map<int, std::unordered_map<int, ScrollSector*>> Grid;
	std::unordered_map<long, std::vector<ScrollSector*>> SectorsOnObject;
	std::unordered_map<long, std::array<int, 4>> SectorRectOnObject;

	std::vector<std::pair<long, Instance*>> Tick;
	std::unordered_map<long, Instance*> isTick;
public:
	std::vector<ScrollSector*> sectorsOnView;
private:
	void SectorsAddChild(Instance* child);
	void SectorsRemoveChild(long childID);
	static void AccumulateBounds(Instance* obj, float px, float py, float pw, float ph, float& minX, float& minY, float& maxX, float& maxY);
	bool GetSectorRect(Instance* generalObj, std::array<int, 4>& out) const;
	void AddObjToSector(Instance* obj, int x, int y);
private:
	SIMPLEUI_CORE::Vector2 lastFullSize{};
	SIMPLEUI_CORE::Vector2 lastCanvasFullPosition{};
	SIMPLEUI_CORE::Vector2 lastCanvasPos{};
	bool lastVisible = false;
	bool sectorsDirty = false;

	void CheckAndUpdateCurrentSectors(bool force = false);
	std::vector<std::pair<long, Instance*>> toUpdateSectors;
	void SecUpd(Instance* child);
protected:
	ScrollFrame(bool a);
	ScrollFrame(Instance* p);
	ScrollFrame() = delete;
	~ScrollFrame() override;
public:
	void UpdateSectors(Instance* child);
	void UpdateObjectTickState(Instance* child);

	SIMPLEUI_CORE::Vector2 CanvasSize = { 0,0 };
	SIMPLEUI_CORE::Vector2 CanvasPosition = { 0,0 };
	SIMPLEUI_CORE::Vector2 CanvasSizeOffset = { 0,0 };
	SIMPLEUI_CORE::Vector2 CanvasPositionOffset = { 0,0 };
	float ScrollSpeed = 0.25;
	float ScrollSpeedOffset = 0;
	SIMPLEUI_CORE::Color SliderColor = { 15,15,15,255 };
	float SliderTransparency = 0.5;
	float SliderRoundness = 1;
	unsigned int SliderSize = 5;
	char Direction = 'Y';
	bool ScrollEnabled = true;
	bool Animated = false;

	void Draw(bool posOrSizeChanged);
	void Update(bool posOrSizeChanged) override;
	ScrollFrame* Clone() const override;
	static ScrollFrame* New(Instance* parent = nullptr);
};

class TextLabel : public Object2D {
	friend void SUI_RenderFrame(Instance*);
	constexpr static float TextTextureUpdateAspect = 1.1f;
	constexpr static float MinRasterFont = 8.0f;
	constexpr static float MaxRasterFont = 128.0f;
	constexpr static float MeasureRefFont = 32.0f;
	constexpr static const char* DefaultName = "TextLabel";
	constexpr static InstanceType DefaultClass = TEXTLABEL;

	std::string visibleText = "";
	int lastMaxVisible = -1;
	bool lastMaxVisibleRight = false;
	bool rebuildVisible = true;
	bool allocFailed = false;
	AtlasTexture cachedText{};
	std::vector<int> charOffsets;

	SIMPLEUI_CORE::Vector2 textSizeOnTexture{};
	SIMPLEUI_CORE::Vector2 maxTextureSize{};
	SIMPLEUI_CORE::Rectangle whereDrawText{};
	float rasterFont = 0.0f;
	float targetSize = 0;
	float currentScale = 1.0f;
	SIMPLEUI_CORE::Vector2 refSize{};
	int lastSpacing = 0;
	TextAnchorEnum lastAnchor = TextAnchorEnum::CENTER;
	SIMPLEUI_CORE::Vector2 lastSize = {0,0};
	int lastTextured = false;

	int FontFaceIndex = 0;

	TexturedTextLabelData data{};

	std::vector<SIMPLEUI_CORE::Color> GlyphsColor;
	bool lastPerSymbol = false;

	void updateCharOffsets();
	void rebuildVisibleText();
	float rasterTarget() const;
	void updateLayout();
	void updateTexture();
protected:
	TextLabel(bool a);
	TextLabel(Instance* p);
	TextLabel() = delete;
	~TextLabel() override;
public:
	SUI_Text Text = "";
	SUI_Text FontFace = GetCurrentContext()->BASIC_FONT_NAME;
	float TextTransparency = 0.0f;
	TextAnchorEnum TextAnchor = TextAnchorEnum::CENTER;
	SIMPLEUI_CORE::Color TextColor = { 0,0,0,255 };
	int TextSize = -1;
	int Spacing = GetCurrentContext()->defaultSpacing;
	int MaxVisibleSymbols = -1;
	bool MaxVisibleRight = false;
	bool RoundText = true; // Cropping text which pixels placed out of rounded border
	bool Textured = false; // Text will bake into texture. (Not recommended by performance for sure It's here just for my childish stupidity)
	bool UsePerSymbolColor = false;

	// Set different color for every symbol.
	void SetPerSymbolColor(const std::vector<SIMPLEUI_CORE::Color>& c);
	void ClearPerSymbolColor();
	void Draw() override;
	TextLabel* Clone() const override;
	static TextLabel* New(Instance* parent = nullptr);
};

class TextBox : public Object2D {
	friend void SUI_RenderFrame(Instance*);
	constexpr static float TextTextureUpdateAspect = 1.3;
	constexpr static const char* DefaultName = "TextBox";
	constexpr static InstanceType DefaultClass = TEXTBOX;

	int CursorIndex = -1;
	float CursorCooldown = 0.5f;
	float CursorTime = 0.0f;
	bool CursorVisible = false;
	bool offsetsValid = false;
	bool deleteText = false;

	void rebuildLineStarts();
	void updateCursorLine();
	void updateCharOffsets();
	void patchOffsets(int bytePos, int removedBytes, int insertedBytes);
	void editText(int bytePos, int removed, const std::string& ins);
	std::vector<int> getCharOffsets(const std::string& text);
	int cursorFromByte(int byte) const;

	std::vector<int> charOffsets;
	int lines = 0;
	SIMPLEUI_CORE::Vector2 highlightedIndexes{ -1,-1 };
	SIMPLEUI_CORE::Vector3 textParams{};
	AtlasTexture cachedText;
	TextBox* lastFocused = nullptr;
	SIMPLEUI_CORE::Vector2 newSize{};
	SIMPLEUI_CORE::Vector2 lastRealSize{};
	SIMPLEUI_CORE::Vector3 lastParams{};
	char lastHideText = '\0';
	SIMPLEUI_CORE::Vector2 lastNewSize{};
	TextBoxType lastType = TextBoxType::TEXTBOX_RESIZING;
	int lastCursorIndex = -1;
	int lastViewCursor = -2;
	int lastViewFont = 0;
	SIMPLEUI_CORE::Vector2 lastViewSize{};
	int FontFaceIndex = 0;
	

	std::vector<SIMPLEUI_CORE::Color> GlyphsColor;
	bool lastPerSymbol = false;
	bool changedGlyphs = false;
	bool texturePushed = false;
	bool lastTextured = false;

	int cursorLine = 0;
	int cursorLineStartIdx = 0;
	int cursorLineCacheIdx = -1;
	float cachedLineH = 0;
	std::vector<int> lineStarts;

	TexturedTextLabelData data{};

	std::string visibleText = "";

	void updateTextParams();
	void updateVisible();
	void updateTexture();
	void updateViewportPosition();
	static bool clipSegmentToRect(SIMPLEUI_CORE::Vector2& a, SIMPLEUI_CORE::Vector2& b, float minX, float minY, float maxX, float maxY);
	std::string normalizeLine(const std::string& s);
protected:
	TextBox(bool a);
	TextBox(Instance* p);
	TextBox() = delete;
	~TextBox() override;

	static constexpr int MaxSymbolsCap = 4000000;
public:
	SIMPLEUI_CORE::Color CursorColor = { 0,0,0,255 };
	float CursorRoundness = 0;
	SUI_Text Text = "";
	SUI_Text FontFace = GetCurrentContext()->BASIC_FONT_NAME;
	SUI_Text PlaceholderText = "PlaceholderText";
	SIMPLEUI_CORE::Color PlaceholderTextColor = { 150, 150, 150, 255 };
	SIMPLEUI_CORE::Color TextColor = { 0,0,0,255 };
	TextAnchorEnum TextAnchor = TextAnchorEnum::CENTER;
	int TextSize = -1;
	int MaxSymbols = -1; // Set maximal symbols limit to input. Can be bypassed by directly Text changing (***->Text =). Also has an mechanical cap for 4.000.000 symbols (To avoid widget problems)
	float TextTransparency = 0;
	std::string AllowedSymbols = "";
	std::string DisallowedSymbols = "";
	int Spacing = GetCurrentContext()->defaultSpacing;
	char HideText = '\0';
	bool ClearOnClick = false;
	TextBoxNextLine EnterInputCondition = TextBoxNextLine::TEXTBOX_NEXTLINE_ENTER;
	bool ClipboardPasteAllowed = true;
	bool ClipboardCopyAllowed = true;
	std::function<bool(const std::string&)> ClipboardPasteCondition;
	bool TextHighlightAllowed = true;
	SIMPLEUI_CORE::Vector2 ViewportPosition{}; // Position of camera viewport in pixels for VIEWPORTED_** type TextBox
	bool CanType = true;
	bool CanClick = true;
	bool UsePerSymbolColor = false;
	bool Textured = false; // Text will bake into texture. (Not recommended by performance for sure It's here just for my childish stupidity)

	int VPScrollSpeed = -1; // Scroll speed of camera viewport in pixels for VIEWPORTED_** type TextBox. Basic speed -1 (-1 means speed will be same as TextSize)
	SIMPLEUI_CORE::Color VPSliderColor = { 15,15,15,255 };
	float VPSliderTransparency = 0.5;
	float VPSliderRoundness = 1;
	unsigned int VPSliderSize = 5;
	char VPDirection = 'B'; // Allows to scroll camera viewport by 'Y': Y axis, 'X': X axis and 'B': both axis
	bool VPScrollEnabled = true;
	bool VPAnimated = false;

	// Set different color for every symbol.
	void SetPerSymbolColor(const std::vector<SIMPLEUI_CORE::Color>& c);
	void ClearPerSymbolColor();

	int CursorSize = 2;
	TextBoxType Type = TextBoxType::TEXTBOX_RESIZING;

	void Draw() override;
	void InputHandler();
	void Update(bool posOrSizeChanged) override;
	size_t size(); // returns quantity of symbols (not byte size, a symbol size)
	TextBox* Clone() const override;
	static TextBox* New(Instance* parent = nullptr);
};

class ImageLabel : public Object2D {
	constexpr static const char* DefaultName = "ImageLabel";
	constexpr static InstanceType DefaultClass = IMAGELABEL;

	AtlasTexture tex{};
	SIMPLEUI_CORE::Image imageIfMemory{};
	std::string currentPair;
	SIMPLEUI_CORE::Vector2 sizeOnAtlas{};
	SIMPLEUI_CORE::Texture notAtlasTexture{};

	float imageNotFoundCooldown = 0;

	bool cleared = false;
	bool lastA = true;

	ImageLabelLoadWorker* loader = nullptr;

	void createLoader();
	void takePending();
	void updImg();
protected:
	ImageLabel(bool a);
	ImageLabel(Instance* p);
	ImageLabel() = delete;
	~ImageLabel() override;
public:
	ImageOverlayFormat Overlay = ImageOverlayFormat::IMAGE_FIT;
	float ImageTransparency = 0.0f;
	SIMPLEUI_CORE::Color ImageColor = { 255,255,255,255 };
	bool RoundImage = false;
	bool UseAtlas = true; // Using own Texture for Images which loaded from memory
	int ImageGradientIndex = -1;
	int ImageGradientRotation = 0;

	void SetImage(const std::string& name);
	void GenMipmaps();
	void ClearImage();
	void Draw() override;
	void UpdateImageFromMemory(const std::string& type, std::vector<unsigned char> data);
	ImageLabel* Clone() const override;
	static ImageLabel* New(Instance* parent = nullptr);
};

class TextureLabel : public Object2D {
	constexpr static const char* DefaultName = "TextureLabel";
	constexpr static InstanceType DefaultClass = TEXTURELABEL;

	SIMPLEUI_CORE::Image img{};
	bool imageLoadedWhileNotReady = false;
	SIMPLEUI_CORE::Texture texture{};
	bool owner = false;

	void SetSize(int w, int h);
protected:
	TextureLabel(bool a);
	TextureLabel(Instance* p);
	TextureLabel() = delete;
	~TextureLabel() override;
public:
	SIMPLEUI_CORE::Color TextureColor = { 255,255,255,255 };
	bool RoundTexture = false;

	void Draw() override;
	void UpdateWithType(const std::string& type, std::vector<unsigned char>& data);
	void UpdateData(std::vector<char>& data, int w, int h);
	void UpdateData(const void* rgba, int w, int h);
	TextureLabel* Clone() const override;
	static TextureLabel* New(Instance* parent = nullptr);
};

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
class GraphBuilder;
class ToggleSwitcher;
class CheckBox;
#include <SUIextension.h>
#endif

namespace SIMPLEUI_DEBUG {
	void ToggleDebug();
	void ToggleFrameTimeGraph();
	void ToggleFPS();
	void Print(const std::string& text);

	void updateGraph();
	int getCurrentMaxFPS();
	void initDebug();

	inline int typeFPS[4]{
		60,
		144,
		-1,
		0
	};

	inline SIMPLEUI_CORE::Color DefaultDebugColor = { 153, 204, 255, 255 };
	inline SIMPLEUI_CORE::Color typeColor[9] = {
		DefaultDebugColor,
		{255,255,255,255},
		{255,102,102,255},
		{204,102,0,255},
		{255,255,204,255},
		{153,255,153,255},
		{51,0,102,255},
		{153,153,255,255},
		{0,51,102,255}
	};
};

void UpdateHigher(Instance* StartInstance);

bool SUI_InitNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = 0);
void SUI_LoadPendings();
void SUI_RenderFrame(Instance* StartInstance);
void SUI_CleanUp();
void StartNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = 0);
void StartInCurrentWindow(Instance* StartInstance = nullptr);
bool SUI_InitEmbedded(SDL_Window* hostWindow = nullptr, int width = 0, int height = 0, GLADloadfunc glLoader = nullptr);
void SUI_ShutdownEmbedded();
void SetConsoleUTF8();

// Sets flag for rendering the scene even when it shouldn't render by WaitEventCondition
// If no parameter (contextID) then sets flag to GetCurrentContext()
void AwakeRender(int contextID = -1);

// Sets flag for rendering the scene even when it shouldn't render by WaitEventCondition
// Flag will be automatically removed after user unfocus/hide window
// If no parameter (contextID) then sets flag to GetCurrentContext()
void OneTimeAwakeRender(int contextID = -1);

// Removes flag for rendering the scene even when it shouldn't render by WaitEventCondition
// If no parameter (contextID) then removes flag from GetCurrentContext()
void SleepRender(int contextID = -1);



//!////////////////////////////////////////////////////////////
//!              TEMPLATED FUNCTIONS PART                    //
//!////////////////////////////////////////////////////////////





template <typename T>
void ChangedSignal<T>::Update() {
    if (*SignalPTR != *LastValue) {
        *LastValue = *SignalPTR;

        Callback();
    }
}

template <typename T>
ChangedSignal<T>::ChangedSignal(T& p, std::function<void(void)> func) : SignalPTR(&p), Callback(func) {
    GetCurrentContext()->ActiveSignals.push_back(this);
    LastValue = new T(p);
}

template <typename T>
ChangedSignal<T>::~ChangedSignal() {
    if (!LastValue) return;
    delete LastValue;
}

template <typename T>
ChangedSignal<T>* ChangedSignal<T>::New(T& p, std::function<void(void)> func) {
    return new ChangedSignal(p, func);
}

template <typename T>
void SafeChangedSignal<T>::Update() {
    if (*SignalPTR != *LastValue) {
        *LastValue = *SignalPTR;

        Callback();
    }
}

template <typename T>
SafeChangedSignal<T>::SafeChangedSignal(Instance* linked, T& p, std::function<void(void)> func) : SignalPTR(&p), Callback(func), LinkedTo(linked) {
    auto it = GetCurrentContext()->SafeActiveSignals.find(linked);
    if (it != GetCurrentContext()->SafeActiveSignals.end()) {
        it->second.push_back(this);
    } else {
        GetCurrentContext()->SafeActiveSignals.insert({linked, {this}});
    }

    LastValue = new T(p);
}

template <typename T>
SafeChangedSignal<T>::~SafeChangedSignal() {
    if (!LastValue) return;
    delete LastValue;
}

template <typename T>
SafeChangedSignal<T>* SafeChangedSignal<T>::New(Instance* linked, T& p, std::function<void(void)> func) {
    return new SafeChangedSignal(linked, p, func);
}

template <typename T>
void AtomicChangedSignal<T>::Update() {
    if (SignalPTR.load() != LastValue.load()) {
        Callback();
        LastValue.store(SignalPTR.load());
    }
}

template <typename T>
AtomicChangedSignal<T>::AtomicChangedSignal(std::atomic<T>& p, std::function<void(void)> func) : SignalPTR(p), Callback(func) {
    GetCurrentContext()->ActiveSignals.push_back(this);
    LastValue.store(p.load());
}

template <typename T>
AtomicChangedSignal<T>::~AtomicChangedSignal() { }

template <typename T>
AtomicChangedSignal<T>* AtomicChangedSignal<T>::New(std::atomic<T>& p, std::function<void(void)> func) {
    return new AtomicChangedSignal(p, func);
}

template<typename T>
Animate::AnimationType Animate::ConvertAnimationType() {
    if (std::is_same_v<T, int>) return Animate::AnimationType::INT;
    if (std::is_same_v<T, float>) return Animate::AnimationType::FLOAT;
    if (std::is_same_v<T, SIMPLEUI_CORE::Color>) return Animate::AnimationType::COLOR;
    if (std::is_same_v<T, SpecialVector2>) return Animate::AnimationType::VECTOR2;
    if (std::is_same_v<T, SpecialVector2::num_x>) return Animate::AnimationType::NUMX;
    if (std::is_same_v<T, SpecialVector2::num_y>) return Animate::AnimationType::NUMY;
    return Animate::AnimationType::NONE;
}

template<class T>
ParentInstance::operator T*() const {
	return static_cast<T*>(Parent);
}

template <typename T>
const ConstValue<T>& ConstValue<T>::operator=(T v) {
    Value = v;
    return *this;
}

template <typename T>
ConstValue<T>::operator T() const {
    return Value;
}

template <typename T>
ConstValue<T>::ConstValue(T v) : Value(v) {}

template <typename T>
ConstValue<T>::ConstValue(const ConstValue<T>& o) {
    Value = o.Value;
}

template <typename T>
ConstValue<T>::ConstValue(const ConstValue<T>&& o) {
    Value = std::move(o.Value);
}