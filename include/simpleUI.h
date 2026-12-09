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
// Better child event system																					//
// Text class for management TextLabel and TextBox (TEXT_CHANGED events optimization)							//
// Additional events for objects (like TEXT_CHANGED on text-objects)											//
// Textures RAM & VRAM optimization																				//
// A lot of CPU performance improvement																			//
// Spacial Grid optimization for ScrollFrame (millions of objects with thousands of FPS)					    //
// TextBox input can be on any language (any UTF-8 character)													//
// FreeType support (CJK, emoji, UTF-8)																			//
// TextBox now supports clipboard and Y viewport																//
// Optimizated position and size calculate functions															//
// Self rectangles batcher and shaders. Now rounded rectangles are so optimized (minimal CPU overload)			//
// Textures atlassing (excluding TextureLabel)																	//
// Improved performance on big quantity of rectangles															//
// Several architecture changes. ODR fix, ::New(), ::Destroy(), GetRoot() to get singleton root Instance		//
// Textures draw optimization. Batching for textures and rectangles												//
// Rotation and Origin support																					//
// Added SafeChangedSignal which works like SafeAnimation (destroys when linked object deletes)					//
// Added roundness clipping and ClipDescendants for every 2D object												//
// Added user-made shapes for 2D objects background																//
// Per-Symbol coloring (UsePerSymbolColor, SetPerSymbolColor, ClearPerSymbolColor) for TextLabel and TextBox	//
// Upgraded secure objects management (protected Children and Parent fields, UniqueID is const now)				//
//																												//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////
//															//
// TODO list												//
//															//
// 3 Realize basic layout system							//
// 5 Padding system											//
// 2 Context state to contain unlimited quantity of windows	//
// 6 Text Alignment											//
// 7 Additional keybinds for TextBox (like Ctrl+A)			//
// 1 Safe object handlers 									//
// 8 SDL_WaitEvent for static windows					    //
// 9 Fast interface creating system (like fluent-interface) //
// 4 Split main header to .h + .cpp							//
// 10 IME for TextBox									    //
//															//
//////////////////////////////////////////////////////////////

#pragma once

#include <cstdarg>
#include <cstring>


#define INCLUDE_SIMPLEUI_EXTENSION // Extension for simpleUI. Contains additional unnecesary 2D objects (GraphBuilder, ToggleSwitcher, CheckBox, !ProgressBar, !DropdownBox)
// IF YOU DON'T NEED SIMPLEUI EXTENSION THEN USE "#define EXCLUDE_SIMPLEUI_EXTENSION" BEFORE INCLUDING simpleUI.h

#ifndef SIMPLEUI_SAFE_OBJECTS_MANAGEMENT
/* !!!Will be added soon!!!
Define "SIMPLEUI_SAFE_OBJECTS_MANAGEMENT" to use objects handlers instead of raw pointers

Description: 
Instead of pointers to objects you will recieve InstanceHandler, AnimationHandler, SignalHandler and TaskHandler.
Handler contains ID of objects and to get linked object you must use .get() method, which returns pointer to object if it still alive.
Otherwise (if object already deleted) .get() will return nullptr. It allows avoid use-after-free in callback functions.
Also handlers has bool operator to check object alive state [ like if (handler) {...} ]

*/ 

#endif

#include <freetype2/ft2build.h>
#include FT_FREETYPE_H
#include <harfbuzz/hb.h>
#include <harfbuzz/hb-ft.h>

// use #define SIMPLEUI_IMPLEMENTATION before including simpleUI.h for stb implementation
#ifdef SIMPLEUI_IMPLEMENTATION
	#define STB_IMAGE_WRITE_IMPLEMENTATION
	#define STB_IMAGE_IMPLEMENTATION
	#define STB_RECT_PACK_IMPLEMENTATION
#endif

#include <stb_image_write.h>
#include <stb_rect_pack.h>

#include <SUIcore.h>

using SIMPLEUI_CORE::Vector2;
using SIMPLEUI_CORE::Shader;
using SIMPLEUI_CORE::Image;
using SIMPLEUI_CORE::Texture;
using SIMPLEUI_CORE::Color;
using SIMPLEUI_CORE::Rectangle;
using SIMPLEUI_CORE::Vector3;
using SIMPLEUI_CORE::Vector4;
using SIMPLEUI_CORE::RenderTexture;

using SIMPLEUI_CORE::SetMouseCursor;
using SIMPLEUI_CORE::SetTargetFPS;
using SIMPLEUI_CORE::SetWindowPosition;
using SIMPLEUI_CORE::SetWindowMinSize;
using SIMPLEUI_CORE::SetConfigFlags;
using SIMPLEUI_CORE::SetWindowSize;
using SIMPLEUI_CORE::InitWindow;
using SIMPLEUI_CORE::CloseWindow;
using SIMPLEUI_CORE::CodepointToUTF8;
using SIMPLEUI_CORE::GetWindowPosition;
using SIMPLEUI_CORE::GetWindowWidth;
using SIMPLEUI_CORE::GetWindowHeight;
using SIMPLEUI_CORE::GetFrameTime;
using SIMPLEUI_CORE::GetMousePosition;
using SIMPLEUI_CORE::GetMonitorRefreshRate;
using SIMPLEUI_CORE::GetCurrentMonitor;
using SIMPLEUI_CORE::GetMouseWheelMoveX;
using SIMPLEUI_CORE::GetMouseWheelMoveY;
using SIMPLEUI_CORE::GetCharPressed;
using SIMPLEUI_CORE::GetClipboardText;
using SIMPLEUI_CORE::IsKeyDown;
using SIMPLEUI_CORE::IsKeyPressed;
using SIMPLEUI_CORE::IsKeyRepeated;
using SIMPLEUI_CORE::IsMouseButtonPressed;
using SIMPLEUI_CORE::IsMouseButtonReleased;
using SIMPLEUI_CORE::IsWindowMaximized;
using SIMPLEUI_CORE::IsWindowReady;
using SIMPLEUI_CORE::IsWindowFullscreen;
using SIMPLEUI_CORE::IsCursorOnWindow;
using SIMPLEUI_CORE::WindowShouldClose;
using SIMPLEUI_CORE::ToggleFullscreen;
using SIMPLEUI_CORE::MaximizeWindow;
using SIMPLEUI_CORE::MinimizeWindow;
using SIMPLEUI_CORE::RestoreWindow;

using enum SIMPLEUI_CORE::ConfigFlags;
using enum SIMPLEUI_CORE::KeyboardKey;

#include "SUIutils.h"
#include <iostream>
#include <vector>
#include <cmath>
#include <sstream>
#include <functional>
#include <unordered_map>
#include <set>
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
#include <stdexcept>
#include <utf8proc.h>

#ifndef RED_ANSI
	#define RED_ANSI "\033[31m"
#endif

#ifndef GREEN_ANSI
	#define GREEN_ANSI "\033[32m"
#endif

#ifndef YELLOW_ANSI
	#define YELLOW_ANSI "\033[33m"
#endif

#ifndef BLUE_ANSI
	#define BLUE_ANSI "\033[36m"
#endif

#ifndef DEFAULT_ANSI
	#define DEFAULT_ANSI "\033[0m"
#endif

#ifndef SCROLLFRAME_GRID_SIZE
	#define SCROLLFRAME_GRID_SIZE 256
#endif

#ifndef MAX_TEXTURE_LIMIT
	#ifdef GLES30
		#define MAX_TEXTURE_LIMIT 4096
	#else
		#define MAX_TEXTURE_LIMIT 16384
	#endif
#endif

#ifndef DEFAULT_ATLAS_SIZE
	#define DEFAULT_ATLAS_SIZE 2048
#endif

#ifndef FLT_MAX
	#define FLT_MAX          3.402823466e+38F        // max value  (from float.h)
#endif

template<typename T, typename = void>
struct is_streamable : std::false_type {};

template<typename T>
struct is_streamable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type {};

template<typename T>
inline constexpr bool is_streamable_v = is_streamable<T>::value;

template<typename T>
void SIMPLEUI_THROW_WITH_INFO(const T v, long line, const char* file) {
	if constexpr (is_streamable_v<T>) {
		std::cout << RED_ANSI << "Throw: _" << v << "_ on line " << line << " (" << file << ")" << DEFAULT_ANSI << std::endl;
	} else {
		std::cout << RED_ANSI << "Throw (unstreamable | " << &v << " | size: " << sizeof(T) << ") on line " << line << " (" << file << ")" << DEFAULT_ANSI << std::endl;
	}
	
	throw std::runtime_error("SIMPLEUI_THROW");
}

#define SIMPLEUI_THROW(x) SIMPLEUI_THROW_WITH_INFO(x, __LINE__, __FILE__);

class TextLabel;
class Instance;
class Object2D;
class TextBox;
class ImageLabel;
class ScrollFrame;
class TextureLabel;
class LineEx;
class Atlas;

inline void FlushRectanglesBatch();
inline void updateObject2DVector(Object2D*);

enum SUI_EEC {
	EEC_DEFAULT = 0,			 // Entered if current object is highest by ZIndex on mouse
	EEC_EVERY_ENTER,			 // Entered if current object on mouse
	EEC_IF_DESCENDANT_HIGHER	 // Entered if current object is ancestor of highest ZIndex object on mouse
};

enum BorderPlacement {
	BORDER_INNER = 0,		// Border will be in rectangle area
	BORDER_MIDDLE,			// Half of border will be on area and other half will be out of area
	BORDER_OUTER			// Border will be out of area
};

struct RoundRectData {
	// Base rectangle data
	Vector2 Pos, Size;
	Color Color, BorderColor;
	float Transparency, Roundness, BorderTransparency;
	int BorderThickness = 0;
	float Rotation = 0;
	Vector2 Origin = { 0, 0 };

	// Texture data
	Texture Texture;
	Rectangle Source;
	Rectangle Destination;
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
					updateObject2DVector(owner->parentalObj);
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

// These two fields not for user change, These are public for compliance standard-layout rule to use offsetof in getOwner(). Please do not touch these fields
	Object2D* parentalObj = nullptr;
// These two fields not for user change, These are public for compliance standard-layout rule to use offsetof in getOwner(). Please do not touch these fields
	bool alarmWhenChanged = true;

	num_x x;
	num_y y;

	SpecialVector2() = default;
	SpecialVector2(float x_val, float y_val, Object2D* parental = nullptr) : parentalObj(parental), x(x_val), y(y_val) {}
	SpecialVector2(const Vector2& other) : x(other.x), y(other.y) {}
	SpecialVector2(const SpecialVector2& other) : x(other.x.n), y(other.y.n) {}

	operator Vector2() const {
		return { x.n, y.n };
	}

	SpecialVector2& operator=(const SpecialVector2& other) {
		if (alarmWhenChanged and (x.n != other.x.n or y.n != other.y.n)) {
			alarmWhenChanged = false;
			x = other.x;
			y = other.y;
			alarmWhenChanged = true;

			if (parentalObj) {
				updateObject2DVector(parentalObj);
			}
		} else {
			x.n = other.x.n;
			y.n = other.y.n;
		}

		return *this;
	}

	bool operator==(const SpecialVector2& other) const {
		return other.x.n == x.n and other.y.n == y.n;
	}
};

static_assert(std::is_standard_layout_v<SpecialVector2>);

struct AtlasTexture;

struct IChangedSignal {
	friend inline void Delete(Instance*);
	virtual ~IChangedSignal() = default;
	virtual void Update() = 0;
protected:
	bool deleted = false;

public:
	void Disconnect();
};

class GradientData;

namespace SIMPLEUI_CONTEXT {
	inline int winWidth = 0;
	inline int winHeight = 0;
	inline int defaultSpacing = 0;
	inline float DeltaTime = 0;
	inline Vector2 changeWindowSize = { 0,0 };
	inline bool changeWindowSizeB = false;
	inline bool windowSizeChanged = false;
	inline long accurateFPS = 0;
	inline bool programRunning = true;
	inline Vector2 mousePosition;
	inline bool mouseOnWindow;
	inline constexpr const char* BASIC_FONT_NAME = "InterRegular";
	inline constexpr const char* DEBUG_MENU_FONT_NAME = "RobotoMono";
	inline std::unordered_map<int, Shader> Shaders;
	inline bool UpdateStaticShader = true;
	inline int ShadersCur = 0;
	inline long long currentUniqueObjectID = 0;
	inline bool sceneDirty = false; // true in frame where any object hierarchy, size or position changed

	inline Vector2 windowMinimalSize = { 0,0 };
	inline bool ALLOW_DEBUG = false;
	inline bool ALLOW_FPS = false;

	#ifdef GLES30
		#define SUI_GLSL_HEADER "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n"
	#else
		#define SUI_GLSL_HEADER "#version 460 core\n"
	#endif

	#ifdef GLES30
		inline const char* RectangleRoundnessShaderVertexBytes = SUI_GLSL_HEADER R"(
			layout(location = 0) in vec2 corner;
			layout(location = 1) in vec4 iGradUV;
			layout(location = 2) in vec2 iGradParams;
			layout(location = 6) in vec4 iPosSize;
			layout(location = 7) in vec4 iOriginRotZ;
			layout(location = 8) in vec4 iDest;
			layout(location = 9) in vec4 iUV;
			layout(location = 10) in vec4 iColor;
			layout(location = 11) in vec4 iBorderColor;
			layout(location = 12) in float iInset;
			layout(location = 13) in float iClip;
			layout(location = 14) in float iShape;

			uniform mat4 mvp;

			out vec2 fragLocal;
			out vec2 fragUV;
			out vec4 fragColor;
			out vec2 fragWorld;
			flat out vec4 fragBorderColor;
			flat out float fragUseTex;
			flat out vec2 fragSDBounds;
			flat out float fragRadius;
			flat out float fragBorderThickness;
			flat out float fragInset;
			flat out float fragClip;
			flat out float fragShape;
			flat out vec4 fragGradUV;
			flat out vec2 fragGradParams;

			void main() {
				vec2 halfSize = iPosSize.zw * 0.5;
				vec2 center = iPosSize.xy + halfSize;
				vec2 org = iPosSize.xy + iOriginRotZ.xy;
				float useTex = iDest.z > 0.0 ? 1.0 : 0.0;

				vec2 mn = useTex > 0.5 ? iDest.xy - center : -halfSize - 1.0;
				vec2 mx = useTex > 0.5 ? mn + iDest.zw : halfSize + 1.0;
				vec2 l = mix(mn, mx, corner);

				vec2 d = center + l - org;
				float s = sin(iOriginRotZ.z);
				float co = cos(iOriginRotZ.z);
				vec2 p = org + vec2(d.x * co - d.y * s, d.x * s + d.y * co);

				float z = iOriginRotZ.w;
				float b = floor(z);
				fragBorderThickness = b;
				float roundness = clamp((z - b) / 0.99, 0.0, 1.0);
				fragRadius = min(halfSize.x, halfSize.y) * roundness;
				fragSDBounds = halfSize - vec2(fragRadius);

				fragLocal = l;
				fragUV = mix(iUV.xy, iUV.zw, corner);
				fragUseTex = useTex;
				fragColor = iColor;
				fragBorderColor = iBorderColor;
				fragInset = iInset;
				fragWorld = p;
				fragClip = iClip;
				fragShape = iShape;
				fragGradUV = iGradUV;
				fragGradParams = iGradParams;

				gl_Position = mvp * vec4(p, 0.0, 1.0);
			}
		)";

		inline const char* RectangleRoundnessShaderFragmentBytes = SUI_GLSL_HEADER R"(
			in vec2 fragLocal;
			in vec2 fragUV;
			in vec4 fragColor;
			in vec2 fragWorld;
			flat in vec4 fragBorderColor;
			flat in float fragUseTex;
			flat in vec2 fragSDBounds;
			flat in float fragRadius;
			flat in float fragBorderThickness;
			flat in float fragInset;
			flat in float fragClip;
			flat in float fragShape;
			flat in vec4 fragGradUV;
			flat in vec2 fragGradParams;

			uniform sampler2D texture0;
			uniform sampler2D gradientTex;
			uniform sampler2D clipTex;

			layout(location = 0) out vec4 finalColor;

			vec4 fetchClip(int i) {
				return texelFetch(clipTex, ivec2(i & 1023, i >> 10), 0);
			}

			float sdRoundBox(vec2 p, vec2 hb, float r) {
				vec2 q = abs(p) - hb;
				return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
			}

			float clipSDF(vec2 p, vec4 a, vec4 b) {
				vec2 q = p - a.xy;
				q = vec2(b.x * q.x + b.y * q.y, -b.y * q.x + b.x * q.y);
				vec2 d = abs(q) - a.zw + b.z;
				return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - b.z;
			}

			float clipCoverage(vec2 p, float idxf) {
				if (idxf < 0.0) return 1.0;
				int idx = int(idxf + 0.5);
				float d = -1e9;
				for (int i = 0; i < 32 && idx >= 0; i++) {
					vec4 a = fetchClip(idx * 2);
					vec4 b = fetchClip(idx * 2 + 1);
					d = max(d, clipSDF(p, a, b));
					idx = int(b.w);
				}
				return clamp(0.5 - d, 0.0, 1.0);
			}

			void main() {
				int shape = int(fragShape + 0.5);

				if (shape == 0) { // default shape for rectangles
					vec2 outerHalf = fragSDBounds + vec2(fragRadius);
					float outerMin = min(outerHalf.x, outerHalf.y);
					float roundness = outerMin > 0.0 ? fragRadius / outerMin : 0.0;

					bool hasB = fragBorderThickness > 0.5;
					float dOut = sdRoundBox(fragLocal, fragSDBounds, fragRadius);

					vec2 innerHalf = max(outerHalf - vec2(fragInset), vec2(0.0));
					float innerR = min(innerHalf.x, innerHalf.y) * roundness;
					float dIn = sdRoundBox(fragLocal, innerHalf - vec2(innerR), innerR);
					float fillCov = 1.0 - smoothstep(-0.5, 0.5, dIn - (hasB ? 1.0 : 0.0));

					float ringCov = 0.0;
					float outerCov = 1.0;
					if (hasB) {
						ringCov = smoothstep(-0.5, 0.5, dOut + fragBorderThickness);
						outerCov = 1.0 - smoothstep(-0.5, 0.5, dOut);
					}

					vec4 fc = fragColor;
					if (fragUseTex > 0.5) fc *= texture(texture0, fragUV);

					if (fragGradParams.y > 0.5) {
						vec2 dir = vec2(cos(fragGradParams.x), sin(fragGradParams.x));
						float extent = abs(dir.x) * outerHalf.x * 2.0 + abs(dir.y) * outerHalf.y * 2.0;
						float t = clamp(dot(fragLocal, dir) / max(extent, 1e-5) + 0.5, 0.0, 1.0);
						vec2 guv = vec2(mix(fragGradUV.x, fragGradUV.z, t), (fragGradUV.y + fragGradUV.w) * 0.5);
						fc *= texture(gradientTex, guv);
					}

					float fa = fc.a * fillCov;
					float ba = fragBorderColor.a * ringCov;
					float oa = ba + fa * (1.0 - ba);
					if (oa <= 0.0) discard;
					vec3 rgb = (fragBorderColor.rgb * ba + fc.rgb * fa * (1.0 - ba)) / oa;
					oa *= outerCov;
					oa *= clipCoverage(fragWorld, fragClip);
					if (oa <= 0.0) discard;
					finalColor = vec4(rgb, oa);
				} // add here your shapes
			}
		)";
	#else
		inline const char* RectangleRoundnessShaderVertexBytes = SUI_GLSL_HEADER R"(
			layout(location = 0) in vec2 corner;
			layout(location = 1) in vec4 iGradUV;
			layout(location = 2) in vec2 iGradParams;
			layout(location = 6) in vec4 iPosSize;
			layout(location = 7) in vec4 iOriginRotZ;
			layout(location = 8) in vec4 iDest;
			layout(location = 9) in vec4 iUV;
			layout(location = 10) in vec4 iColor;
			layout(location = 11) in vec4 iBorderColor;
			layout(location = 12) in float iInset;
			layout(location = 13) in float iClip;
			layout(location = 14) in float iShape;

			uniform mat4 mvp;

			layout(location = 0) out vec2 fragLocal;
			layout(location = 1) out vec2 fragUV;
			layout(location = 2) out vec4 fragColor;
			layout(location = 3) out vec2 fragWorld;
			layout(location = 4) flat out vec4 fragBorderColor;
			layout(location = 5) flat out float fragUseTex;
			layout(location = 6) flat out vec2 fragSDBounds;
			layout(location = 7) flat out float fragRadius;
			layout(location = 8) flat out float fragBorderThickness;
			layout(location = 9) flat out float fragInset;
			layout(location = 10) flat out float fragClip;
			layout(location = 11) flat out float fragShape;
			layout(location = 12) flat out vec4 fragGradUV;
			layout(location = 13) flat out vec2 fragGradParams;

			void main() {
				vec2 halfSize = iPosSize.zw * 0.5;
				vec2 center = iPosSize.xy + halfSize;
				vec2 org = iPosSize.xy + iOriginRotZ.xy;
				float useTex = iDest.z > 0.0 ? 1.0 : 0.0;

				vec2 mn = useTex > 0.5 ? iDest.xy - center : -halfSize - 1.0;
				vec2 mx = useTex > 0.5 ? mn + iDest.zw : halfSize + 1.0;
				vec2 l = mix(mn, mx, corner);

				vec2 d = center + l - org;
				float s = sin(iOriginRotZ.z);
				float co = cos(iOriginRotZ.z);
				vec2 p = org + vec2(d.x * co - d.y * s, d.x * s + d.y * co);

				float z = iOriginRotZ.w;
				float b = floor(z);
				fragBorderThickness = b;
				float roundness = clamp((z - b) / 0.99, 0.0, 1.0);
				fragRadius = min(halfSize.x, halfSize.y) * roundness;
				fragSDBounds = halfSize - vec2(fragRadius);

				fragLocal = l;
				fragUV = mix(iUV.xy, iUV.zw, corner);
				fragUseTex = useTex;
				fragColor = iColor;
				fragBorderColor = iBorderColor;
				fragInset = iInset;
				fragWorld = p;
				fragClip = iClip;
				fragShape = iShape;
				fragGradUV = iGradUV;
				fragGradParams = iGradParams;

				gl_Position = mvp * vec4(p, 0.0, 1.0);
			}
		)";

		inline const char* RectangleRoundnessShaderFragmentBytes = SUI_GLSL_HEADER R"(
			layout(location = 0) in vec2 fragLocal;
			layout(location = 1) in vec2 fragUV;
			layout(location = 2) in vec4 fragColor;
			layout(location = 3) in vec2 fragWorld;
			layout(location = 4) flat in vec4 fragBorderColor;
			layout(location = 5) flat in float fragUseTex;
			layout(location = 6) flat in vec2 fragSDBounds;
			layout(location = 7) flat in float fragRadius;
			layout(location = 8) flat in float fragBorderThickness;
			layout(location = 9) flat in float fragInset;
			layout(location = 10) flat in float fragClip;
			layout(location = 11) flat in float fragShape;
			layout(location = 12) flat in vec4 fragGradUV;
			layout(location = 13) flat in vec2 fragGradParams;

			layout(binding = 1) uniform sampler2D gradientTex;
			
			layout(binding = 0) uniform sampler2D texture0;

			layout(std430, binding = 0) readonly buffer ClipBuffer {
				vec4 clips[];
			};

			layout(location = 0) out vec4 finalColor;

			float sdRoundBox(vec2 p, vec2 hb, float r) {
				vec2 q = abs(p) - hb;
				return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
			}

			float clipSDF(vec2 p, vec4 a, vec4 b) {
				vec2 q = p - a.xy;
				q = vec2(b.x * q.x + b.y * q.y, -b.y * q.x + b.x * q.y);
				vec2 d = abs(q) - a.zw + b.z;
				return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - b.z;
			}

			float clipCoverage(vec2 p, float idxf) {
				if (idxf < 0.0) return 1.0;
				int idx = int(idxf + 0.5);
				float d = -1e9;
				for (int i = 0; i < 32 && idx >= 0; i++) {
					vec4 a = clips[idx * 2];
					vec4 b = clips[idx * 2 + 1];
					d = max(d, clipSDF(p, a, b));
					idx = int(b.w);
				}
				return clamp(0.5 - d, 0.0, 1.0);
			}

			void main() {
				int shape = int(fragShape + 0.5);

				if (shape == 0) { // default shape for rectangles
					vec2 outerHalf = fragSDBounds + vec2(fragRadius);
					float outerMin = min(outerHalf.x, outerHalf.y);
					float roundness = outerMin > 0.0 ? fragRadius / outerMin : 0.0;

					bool hasB = fragBorderThickness > 0.5;
					float dOut = sdRoundBox(fragLocal, fragSDBounds, fragRadius);

					vec2 innerHalf = max(outerHalf - vec2(fragInset), vec2(0.0));
					float innerR = min(innerHalf.x, innerHalf.y) * roundness;
					float dIn = sdRoundBox(fragLocal, innerHalf - vec2(innerR), innerR);
					float fillCov = 1.0 - smoothstep(-0.5, 0.5, dIn - (hasB ? 1.0 : 0.0));

					float ringCov = 0.0;
					float outerCov = 1.0;
					if (hasB) {
						ringCov = smoothstep(-0.5, 0.5, dOut + fragBorderThickness);
						outerCov = 1.0 - smoothstep(-0.5, 0.5, dOut);
					}

					vec4 fc = fragColor;
					if (fragUseTex > 0.5) fc *= texture(texture0, fragUV);

					if (fragGradParams.y > 0.5) {
						vec2 dir = vec2(cos(fragGradParams.x), sin(fragGradParams.x));
						float extent = abs(dir.x) * outerHalf.x * 2.0 + abs(dir.y) * outerHalf.y * 2.0;
						float t = clamp(dot(fragLocal, dir) / max(extent, 1e-5) + 0.5, 0.0, 1.0);
						vec2 guv = vec2(mix(fragGradUV.x, fragGradUV.z, t), (fragGradUV.y + fragGradUV.w) * 0.5);
						fc *= texture(gradientTex, guv);
					}

					float fa = fc.a * fillCov;
					float ba = fragBorderColor.a * ringCov;
					float oa = ba + fa * (1.0 - ba);
					if (oa <= 0.0) discard;
					vec3 rgb = (fragBorderColor.rgb * ba + fc.rgb * fa * (1.0 - ba)) / oa;
					oa *= outerCov;
					oa *= clipCoverage(fragWorld, fragClip);
					if (oa <= 0.0) discard;
					finalColor = vec4(rgb, oa);
				} // add here your shapes
			}
		)";
	#endif

	inline int RectangleRoundnessShader = -1;
	inline int CurrentCustomShader = -1;
	inline std::vector<RoundRectData> CurrentRectanglesBatch;

	inline std::mutex ImagesLoadingMtx;
	inline std::unordered_map<std::string, std::pair<Image, AtlasTexture>> loadedImages;
	inline std::unordered_map<std::string, Image> pendingImages;

	inline size_t framesSinceStart = 0;

	inline TextBox* FocusedTextBox = nullptr;
	inline Object2D* PreviousHigherObject = nullptr;
	inline Object2D* higherObject = nullptr;

	inline std::vector<uint8_t> deletedObjectsByID;

	inline std::vector<Atlas*> AtlasArray;
	inline size_t AtlasTextureId = 1;
	inline RenderTexture AtlasScratch{};
	inline unsigned int CurrentBatchTexture = 0;

	inline std::vector<TextLabel*> TextLabelsToUpdateTexture;

	inline Color WindowColor = { 255,255,255,255 };

	inline std::vector<std::tuple<std::string, std::string, int>> queuedFonts;
	inline std::vector<std::tuple<std::string, std::vector<std::string>, int>> queuedFontsV;

	inline std::vector<IChangedSignal*> ActiveSignals;
	inline std::unordered_map<Instance*, std::vector<IChangedSignal*>> SafeActiveSignals;

	inline std::vector<Instance*> WillDelete;
	inline void CollectDeadObjects();

	struct ClipData {
		float x, y, w, h;
		float roundness, rotation;
		Vector2 origin;
	};

	struct ClipDesc {
		float cx, cy, hw, hh;
		float cosA, sinA, radius, parent;
	};

	inline constexpr int MAX_CLIP_STACK_SIZE = 16384;
	inline bool clipping = true;
	inline std::vector<int> clipStack;
	inline std::vector<ClipDesc> clips;

	inline void PushClip(const ClipData& c) {
		if (clips.size() >= MAX_CLIP_STACK_SIZE) {
			clipStack.push_back(clipStack.empty() ? -1 : clipStack.back());
			return;
		}

		float a = c.rotation * DEG2RAD;
		float ca = cosf(a), sa = sinf(a);

		float lx = c.w * 0.5f - c.origin.x;
		float ly = c.h * 0.5f - c.origin.y;

		ClipDesc d;
		d.cx = c.x + c.origin.x + lx * ca - ly * sa;
		d.cy = c.y + c.origin.y + lx * sa + ly * ca;
		d.hw = c.w * 0.5f;
		d.hh = c.h * 0.5f;
		d.cosA = ca;
		d.sinA = sa;
		d.radius = c.roundness * std::min(c.w, c.h) * 0.5f;
		d.parent = clipStack.empty() ? -1.0f : (float)clipStack.back();

		clips.push_back(d);
		clipStack.push_back((int)clips.size() - 1);
	}

	inline void PopClip() { clipStack.pop_back(); }

	inline bool changedParentThisFrame = false;

	inline void UpdateSignals() {
		for (auto sig : SIMPLEUI_CONTEXT::ActiveSignals) {
			sig->Update();
		}

		for (auto& [link, signals] : SIMPLEUI_CONTEXT::SafeActiveSignals) {
			for (auto sig : signals) {
				sig->Update();
			}
		}
	}

	inline void SetWindowSize(int newW, int newH) {
		SIMPLEUI_CONTEXT::changeWindowSize = Vector2{ (float)newW, (float)newH };
		SIMPLEUI_CONTEXT::changeWindowSizeB = true;
	}

	inline void SetWindowPosition(int newX, int newY) {
		SIMPLEUI_CORE::SetWindowPosition(newX, newY);
	}

	inline void SetMinimalWindowSize(int newX, int newY) {
		SIMPLEUI_CONTEXT::windowMinimalSize = Vector2{ (float)newX, (float)newY };
	}

	inline void ChangeWindowColor(Color c) {
		SIMPLEUI_CONTEXT::WindowColor = c;
	}

	inline int GradientsCurrentID = 0;
	inline GLuint CurrentBatchGradientAtlas = 0;
	inline std::unordered_map<int, GradientData*> Gradients;
}

inline void DrawRoundRectBatch(const RoundRectData&);

namespace SIMPLEUI_GRAPHICS_WRAPS {
	inline void BeginShaderMode(Shader shader) {
		SIMPLEUI_CONTEXT::CurrentCustomShader = shader.id;
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginShaderMode(shader);
	}

	inline void EndShaderMode() {
		FlushRectanglesBatch();
		SIMPLEUI_CONTEXT::CurrentCustomShader = -1;
		SIMPLEUI_CORE::EndShaderMode();
	}

	inline void BeginTextureMode(RenderTexture texture) {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginTextureMode(texture);
	}

	inline void EndTextureMode() {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::EndTextureMode();
	}

	inline void BeginBlendMode(SIMPLEUI_CORE::BlendMode mode) {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::BeginBlendMode(mode);
	}

	inline void EndBlendMode() {
		FlushRectanglesBatch();
		SIMPLEUI_CORE::EndBlendMode();
	}

	inline void StopClipping() {
		SIMPLEUI_CONTEXT::clipping = false;
	}

	inline void ResumeClipping() {
		SIMPLEUI_CONTEXT::clipping = true;
	}

	inline void DrawLineEx(Vector2 s, Vector2 e, float t, Color c, Vector2 Pos, Vector2 Origin, float Rotation, float Roundness) {
		float rad = Rotation * DEG2RAD;
		float cs = cosf(rad);
		float sn = sinf(rad);
		float ox = Pos.x + Origin.x;
		float oy = Pos.y + Origin.y;

		auto rot = [&](Vector2 p) {
			float dx = p.x - ox;
			float dy = p.y - oy;
			return Vector2{ ox + dx * cs - dy * sn, oy + dx * sn + dy * cs };
		};

		Vector2 a = rot(s);
		Vector2 b = rot(e);

		float dx = b.x - a.x;
		float dy = b.y - a.y;
		float len = sqrtf(dx * dx + dy * dy);
		if (len <= 0.0f or t <= 0.0f or !c.a) return;

		RoundRectData rec = {
			{ a.x, a.y - t * 0.5f }, { len, t },
			c, c,
			0.0f, Roundness, 0.0f,
			0,
			atan2f(dy, dx) * RAD2DEG,
			{ 0.0f, t * 0.5f }
		};

		DrawRoundRectBatch(rec);
	}

	inline void DrawTexturePro(Texture texture, Vector2 position, Vector2 size, Rectangle source, Rectangle destination, Vector2 origin, float rotation, Color color, float roundness, int ImgGradI=-1, int ImgGradR=0) {
		RoundRectData rec = {
			position,
			size,
			color, {255,255,255,255},
			0.0f, roundness, 1.0f,
			0,
			rotation,
			origin,
			texture,
			source,
			destination
		};

		rec.GradientIndex = ImgGradI;
		rec.GradientRotation = ImgGradR;

		DrawRoundRectBatch(rec);
	}
}

struct TexturedTextLabelData {
	Vector2 RealPos{};
	Vector2 RealSize{};
	Vector2 Origin{};
	float Rotation{};
	float Roundness{};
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

struct AtlasTexture {
	size_t id = 0;
	Vector2 position = { 0,0 };
	Vector2 size = { 0,0 };
	Atlas* currentAtlas = nullptr;
};

class Atlas {
	RenderTexture tex;
	std::vector<AtlasTexture> textures;
	std::vector<stbrp_node> nodes;
	stbrp_context ctx;
	int padding;
	bool pleaseGenerateMipmaps = false;
public:
	bool loaded = false;

	Texture texture() {
		if (pleaseGenerateMipmaps) {
			SIMPLEUI_CORE::GenTextureMipmaps(tex);
			pleaseGenerateMipmaps = false;
		}
		return tex.texture;
	}

	RenderTexture renderTexture() {
		if (pleaseGenerateMipmaps) {
			SIMPLEUI_CORE::GenTextureMipmaps(tex);
			pleaseGenerateMipmaps = false;
		}
		return tex;
	}

	Rectangle source(const AtlasTexture& t) const {
		return {
			t.position.x,
			(float)tex.texture.height - t.position.y - t.size.y,
			t.size.x,
			-t.size.y
		};
	}

	void remove(AtlasTexture& t) {
		for (int i = 0; i < textures.size(); i++) {
			if (textures[i].id == t.id) {
				textures.erase(textures.begin() + i);
				t.currentAtlas = nullptr;
				break;
			}
		}

		if (textures.size() == 0) {
			delete this;
		}
	}

	void copyFrom(const AtlasTexture& t, const Texture& src) {
		#ifndef GLES30
			if (t.currentAtlas != this or !t.id or !src.id) return;
			glCopyImageSubData(
				src.id, GL_TEXTURE_2D, 0, 0, 0, 0,
				tex.texture.id, GL_TEXTURE_2D, 0,
				static_cast<GLint>(t.position.x), static_cast<GLint>(t.position.y), 0,
				static_cast<GLsizei>(t.size.x), static_cast<GLsizei>(t.size.y), 1
			);
			pleaseGenerateMipmaps = true;
		#else
			if (t.currentAtlas != this or !t.id or !src.id) return;
			SIMPLEUI_CORE::CopyTextureRegion(
				src.id, tex.texture.id,
				static_cast<int>(t.position.x), static_cast<int>(t.position.y),
				static_cast<int>(t.size.x), static_cast<int>(t.size.y)
			);
			pleaseGenerateMipmaps = true;
		#endif
	}

	void update(AtlasTexture& t, const Image& img) {
		if (t.currentAtlas != this or !img.data) return;
		if (img.width <= 0 or img.height <= 0) return;
		if (img.width > t.size.x or img.height > t.size.y) return;

		SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { t.position.x, t.position.y, static_cast<float>(img.width), static_cast<float>(img.height) }, img.data);
		pleaseGenerateMipmaps = true;
	}

	AtlasTexture add(Image img) {
		if (!img.data or img.width <= 0 or img.height <= 0) return { 0 };
		stbrp_rect r{};
		r.w = img.width + padding * 2;
		r.h = img.height + padding * 2;
		if (!stbrp_pack_rects(&ctx, &r, 1)) return { 0 };

		int x = r.x + padding;
		int y = r.y + padding;

		SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { static_cast<float>(x), static_cast<float>(y), static_cast<float>(img.width), static_cast<float>(img.height) }, img.data);
		pleaseGenerateMipmaps = true;

		AtlasTexture att{ SIMPLEUI_CONTEXT::AtlasTextureId++, { static_cast<float>(x), static_cast<float>(y) }, { static_cast<float>(img.width), static_cast<float>(img.height) }, this };
		textures.push_back(att);
		return att;
	}

	AtlasTexture reserve(int w, int h) {
		if (w <= 0 or h <= 0) return { 0 };
		if (w + padding * 2 > tex.texture.width or h + padding * 2 > tex.texture.height) return { 0 };
		stbrp_rect r{};
		r.w = w + padding * 2;
		r.h = h + padding * 2;
		if (!stbrp_pack_rects(&ctx, &r, 1)) return { 0 };
		AtlasTexture att{ SIMPLEUI_CONTEXT::AtlasTextureId++, { static_cast<float>(r.x + padding), static_cast<float>(r.y + padding) }, { static_cast<float>(w), static_cast<float>(h) }, this };
		textures.push_back(att);
		return att;
	}

	void write(const AtlasTexture& t, const unsigned char* rgba) {
		SIMPLEUI_CORE::UpdateTextureRec(tex.texture, { t.position.x, t.position.y, t.size.x, t.size.y }, rgba);
		pleaseGenerateMipmaps = true;
	}

	Rectangle rawSource(const AtlasTexture& t) const {
		return { t.position.x, t.position.y, t.size.x, t.size.y };
	}

	AtlasTexture add(int width, int height) {
		if (width <= 0 or height <= 0) return { 0 };
		stbrp_rect r{};
		r.w = width + padding * 2;
		r.h = height + padding * 2;
		if (!stbrp_pack_rects(&ctx, &r, 1)) return { 0 };

		int x = r.x + padding;
		int y = r.y + padding;

		AtlasTexture att{ SIMPLEUI_CONTEXT::AtlasTextureId++, { static_cast<float>(x), static_cast<float>(y) }, { static_cast<float>(width), static_cast<float>(height) }, this };
		textures.push_back(att);
		return att;
	}

	Atlas(int size = DEFAULT_ATLAS_SIZE, int pad = 4) : padding(pad) {
		tex = SIMPLEUI_CORE::LoadRenderTexture(size, size);
		if (tex.id) {
			loaded = true;
			nodes.resize(size);
			SIMPLEUI_CORE::SetTextureFilter(tex.texture, SIMPLEUI_CORE::FILTER_BILINEAR);
			SIMPLEUI_CORE::SetTextureWrap(tex.texture, SIMPLEUI_CORE::WRAP_CLAMP);
			std::cout << BLUE_ANSI << "Loaded new render texture for atlas (" << size << "x" << size << ")" << DEFAULT_ANSI << std::endl;
			stbrp_init_target(&ctx, size, size, nodes.data(), (int)nodes.size());
			SIMPLEUI_CONTEXT::AtlasArray.push_back(this);
		} else {
			std::cout << RED_ANSI << "Cannot load atlas with size " << size << "x" << size << DEFAULT_ANSI << std::endl;
		}
	}

	Atlas(const Atlas&) = delete;
	Atlas& operator=(const Atlas&) = delete;

	~Atlas() {
		std::cout << YELLOW_ANSI << "Unloaded atlas [" << tex.id << "] (" << tex.texture.width << "x" << tex.texture.height << ")" << DEFAULT_ANSI << std::endl;

		SIMPLEUI_CORE::UnloadRenderTexture(tex);

		for (int i = 0; i < SIMPLEUI_CONTEXT::AtlasArray.size(); i++) {
			if (SIMPLEUI_CONTEXT::AtlasArray[i] == this) {
				SIMPLEUI_CONTEXT::AtlasArray.erase(SIMPLEUI_CONTEXT::AtlasArray.begin() + i);
				break;
			}
		}
	}
};

inline bool BeginAtlasDraw(const AtlasTexture& t) {
	if (!t.id or !t.currentAtlas or t.size.x <= 0.0f or t.size.y <= 0.0f) return false;

	int reqW = static_cast<int>(std::ceilf(t.size.x));
	int reqH = static_cast<int>(std::ceilf(t.size.y));

	auto& scratch = SIMPLEUI_CONTEXT::AtlasScratch;
	if (!scratch.id or scratch.texture.width < reqW or scratch.texture.height < reqH) {
		int newW = std::max(reqW, scratch.texture.width);
		int newH = std::max(reqH, scratch.texture.height);
		if (scratch.id) SIMPLEUI_CORE::UnloadRenderTexture(scratch);
		scratch = SIMPLEUI_CORE::LoadRenderTexture(newW, newH);
		if (!scratch.id) return false;
	}

	SIMPLEUI_GRAPHICS_WRAPS::StopClipping();
	SIMPLEUI_GRAPHICS_WRAPS::BeginTextureMode(scratch);

	glEnable(GL_SCISSOR_TEST);
	glScissor(0, 0, reqW, reqH);
	SIMPLEUI_CORE::ClearBackground(SIMPLEUI_CORE::BLANK);
	return true;
}

inline void EndAtlasDraw(const AtlasTexture& t) {
	FlushRectanglesBatch();
	glDisable(GL_SCISSOR_TEST);
	SIMPLEUI_GRAPHICS_WRAPS::EndTextureMode();
	SIMPLEUI_GRAPHICS_WRAPS::ResumeClipping();

	if (t.id and t.currentAtlas and SIMPLEUI_CONTEXT::AtlasScratch.id) {
		t.currentAtlas->copyFrom(t, SIMPLEUI_CONTEXT::AtlasScratch.texture);
	}
}

inline void DrawFrame(Instance*);

namespace FT_TextManagement {
	struct Glyph {
		Rectangle src{};
		float xoff = 0;
		float yoff = 0;
		float advance = 0;
		float scale = 1;
		bool color = false;
		Atlas* atlas = nullptr;
		AtlasTexture tex{};
	};

	inline Atlas* GlyphAtlas = nullptr;

	inline AtlasTexture AllocGlyph(int w, int h) {
		if (GlyphAtlas) {
			AtlasTexture t = GlyphAtlas->reserve(w, h);
			if (t.id) return t;
		}
		for (Atlas* a : SIMPLEUI_CONTEXT::AtlasArray) {
			AtlasTexture t = a->reserve(w, h);
			if (t.id) { GlyphAtlas = a; return t; }
		}
		Atlas* a = new Atlas();
		if (!a->loaded) { delete a; return { 0 }; }
		GlyphAtlas = a;
		return a->reserve(w, h);
	}

	struct Shaped {
		int face;
		FT_UInt gid;
		float x, y, adv;
	};

	struct Quad {
		Rectangle src;
		float ox, oy, w, h;
		int col;
		bool color;
		Atlas* atlas = nullptr;
	};

	struct LineSpan {
		float baseW;
		int count;
		int quadStart;
	};

	struct LineLayout {
		std::string text;
		std::vector<Quad> quads;
		float w = 0;
		int count = 0;
	};

	struct Layout {
		std::string text;
		std::vector<Quad> quads;
		std::vector<LineSpan> lines;
		float baseLineH = 0;
	};

	class FT_Font {
		friend inline void ::DrawFrame(Instance*);
		FT_Library lib_ = nullptr;
		hb_buffer_t* buf_ = nullptr;
		std::vector<hb_font_t*> hb_;
		std::vector<FT_Face> faces_{};
		std::vector<std::vector<unsigned char>> fontData_{};
		std::vector<int> activeSizes_{};
		std::vector<float> activeScales_{};
		std::vector<unsigned char> scratchRgba_{};
		int baseSize_ = 64;

		std::unordered_map<uint64_t, Glyph> glyphs_;
		float baseline_ = 0;
		float lineH_ = 0;
		bool metricsReady_ = false;

		float ApplySize(int faceIdx, int size) {
			if (activeSizes_[faceIdx] == size) {
				return activeScales_[faceIdx];
			}

			FT_Face face = faces_[faceIdx];
			float scale = 1.0f;

			if (FT_IS_SCALABLE(face)) {
				FT_Set_Pixel_Sizes(face, 0, (FT_UInt)size);
			} else if (face->num_fixed_sizes > 0) {
				int best = 0;
				float bestDiff = 1e9f;
				for (int i = 0; i < face->num_fixed_sizes; i++) {
					float d = std::fabs(face->available_sizes[i].y_ppem / 64.0f - size);
					if (d < bestDiff) { bestDiff = d; best = i; }
				}
				FT_Select_Size(face, best);
				float ppem = (float)face->size->metrics.y_ppem;
				scale = ppem > 0 ? size / ppem : 1.0f;
			}

			hb_ft_font_changed(hb_[faceIdx]);
			activeSizes_[faceIdx] = size;
			activeScales_[faceIdx] = scale;
			return scale;
		}

		static uint64_t Key(int face, FT_UInt gid) {
			return ((uint64_t)face << 32) | gid;
		}

		static bool Joins(int cp) {
			return (cp >= 0x1F3FB and cp <= 0x1F3FF) or cp == 0x200D or cp == 0xFE0F or cp == 0xFE0E or cp == 0x20E3 or (cp >= 0xE0020 and cp <= 0xE007F);
		}

		static bool IsRI(int cp) { return cp >= 0x1F1E6 and cp <= 0x1F1FF; }

		int PickFace(int cp) {
			for (size_t i = 0; i < faces_.size(); i++)
				if (FT_Get_Char_Index(faces_[i], (FT_ULong)cp)) return (int)i;
			return 0;
		}

		int NextCluster(const int* cps, int count, int i, int& faceOut) {
			faceOut = PickFace(cps[i]);
			int j = i + 1;
			while (j < count and (Joins(cps[j]) or cps[j - 1] == 0x200D or (IsRI(cps[i]) and j == i + 1 and IsRI(cps[j])))) j++;
			return j;
		}

		Glyph Rasterize(int f, FT_UInt gid) {
			FT_Face face = faces_[f];
			float scale = ApplySize(f, baseSize_);
			int flags = FT_LOAD_RENDER;
			if (FT_HAS_COLOR(face)) flags |= FT_LOAD_COLOR;
			if (FT_Load_Glyph(face, gid, flags)) return {};

			FT_GlyphSlot slot = face->glyph;
			FT_Bitmap& bm = slot->bitmap;

			Glyph g;
			g.scale = scale;
			g.advance = (slot->advance.x / 64.0f) * scale;
			g.xoff = slot->bitmap_left * scale;
			g.yoff = -slot->bitmap_top * scale;

			int w = (int)bm.width;
			int h = (int)bm.rows;
			if (w == 0 or h == 0) return g;

			bool bgra = bm.pixel_mode == FT_PIXEL_MODE_BGRA;
			if (!bgra and bm.pixel_mode != FT_PIXEL_MODE_GRAY) return g;
			g.color = bgra;

			AtlasTexture at = AllocGlyph(w, h);
			if (!at.id) return g;

			size_t needed = (size_t)w * h * 4;
			if (scratchRgba_.size() < needed) scratchRgba_.resize(needed);

			int pitch = std::abs(bm.pitch);
			for (int y = 0; y < h; y++) {
				const unsigned char* row = bm.buffer + (size_t)y * pitch;
				unsigned char* out = scratchRgba_.data() + (size_t)y * w * 4;
				for (int x = 0; x < w; x++) {
					if (bgra) {
						unsigned char alpha = row[x * 4 + 3];
						out[x * 4 + 0] = alpha ? (unsigned char)std::min(255, row[x * 4 + 2] * 255 / alpha) : 0;
						out[x * 4 + 1] = alpha ? (unsigned char)std::min(255, row[x * 4 + 1] * 255 / alpha) : 0;
						out[x * 4 + 2] = alpha ? (unsigned char)std::min(255, row[x * 4 + 0] * 255 / alpha) : 0;
						out[x * 4 + 3] = alpha;
					} else {
						out[x * 4 + 0] = 255;
						out[x * 4 + 1] = 255;
						out[x * 4 + 2] = 255;
						out[x * 4 + 3] = row[x];
					}
				}
			}

			Atlas* atlas = at.currentAtlas;
			atlas->write(at, scratchRgba_.data());

			g.atlas = atlas;
			g.tex = at;
			g.src = atlas->rawSource(at);
			return g;
		}

	public:
		std::unordered_map<uint64_t, LineLayout> lineCache;
		std::unordered_map<uint64_t, Layout> bigLayouts;
		std::unordered_map<uint64_t, Layout> layouts;
		std::vector<Shaped> shScratch;

		FT_Font(const std::vector<std::string>& paths, int size = 64) : baseSize_(size) {
			FT_Error ft_err = FT_Init_FreeType(&lib_);
			if (ft_err != FT_Err_Ok) throw std::runtime_error("Failed to initialize FreeType");

			buf_ = hb_buffer_create();
			layouts.reserve(4096);
			for (const std::string& p : paths) AddFace(p);
		}

		FT_Font(FT_Font&& o) noexcept : lib_(o.lib_), buf_(o.buf_), hb_(std::move(o.hb_)), faces_(std::move(o.faces_)),
			fontData_(std::move(o.fontData_)),
			activeSizes_(std::move(o.activeSizes_)), activeScales_(std::move(o.activeScales_)),
			scratchRgba_(std::move(o.scratchRgba_)),
			baseSize_(o.baseSize_),
			glyphs_(std::move(o.glyphs_)),
			baseline_(o.baseline_), lineH_(o.lineH_), metricsReady_(o.metricsReady_),
			layouts(std::move(o.layouts)), shScratch(std::move(o.shScratch)) {
				o.lib_ = nullptr;
				o.buf_ = nullptr;
				o.faces_.clear();
				o.hb_.clear();
		}

		~FT_Font() {
			for (auto f : hb_) hb_font_destroy(f);
			if (buf_) hb_buffer_destroy(buf_);
			for (FT_Face f : faces_) FT_Done_Face(f);
			if (lib_) FT_Done_FreeType(lib_);
		}

		FT_Font(const FT_Font&) = delete;
		FT_Font& operator=(const FT_Font&) = delete;

		bool AddFace(const std::string& path) {
			std::vector<unsigned char> data;
			if (!SIMPLEUI_CORE::ReadAsset(path, data)) return false;
			FT_Face face;
			if (FT_New_Memory_Face(lib_, data.data(), (FT_Long)data.size(), 0, &face)) return false;
			fontData_.push_back(std::move(data));
			faces_.push_back(face);
			activeSizes_.push_back(-1);
			activeScales_.push_back(1.0f);
			hb_font_t* h = hb_ft_font_create_referenced(face);
			hb_ft_font_set_load_flags(h, FT_LOAD_DEFAULT | FT_LOAD_COLOR);
			hb_.push_back(h);
			return true;
		}

		void ShapeBase(const int* cps, int count, std::vector<Shaped>& out) {
			if (count <= 0) return;
			int i = 0;
			while (i < count) {
				int face = 0;
				int j = NextCluster(cps, count, i, face);
				while (j < count) {
					int nextFace = 0;
					int nextJ = NextCluster(cps, count, j, nextFace);
					if (nextFace != face) break;
					j = nextJ;
				}

				float scale = ApplySize(face, baseSize_);

				hb_buffer_clear_contents(buf_);
				hb_buffer_add_codepoints(buf_, (const uint32_t*)cps, count, i, j - i);
				hb_buffer_guess_segment_properties(buf_);
				hb_shape(hb_[face], buf_, nullptr, 0);

				unsigned n;
				hb_glyph_info_t* inf = hb_buffer_get_glyph_infos(buf_, &n);
				hb_glyph_position_t* ps = hb_buffer_get_glyph_positions(buf_, &n);
				for (unsigned k = 0; k < n; k++) {
					out.push_back({
						face,
						inf[k].codepoint,
						(ps[k].x_offset / 64.0f) * scale,
						-(ps[k].y_offset / 64.0f) * scale,
						(ps[k].x_advance / 64.0f) * scale
					});
				}
				i = j;
			}
		}

		bool Valid() const { return !faces_.empty(); }
		float BaseBaseline() { InitMetrics(); return baseline_; }
		float BaseLineHeight() { InitMetrics(); return lineH_; }

		void InitMetrics() {
			if (metricsReady_ or faces_.empty()) return;
			float s = ApplySize(0, baseSize_);
			baseline_ = (faces_[0]->size->metrics.ascender / 64.0f) * s;
			lineH_ = (faces_[0]->size->metrics.height / 64.0f) * s;
			metricsReady_ = true;
		}

		const Glyph& GetBase(int face, FT_UInt gid) {
			uint64_t k = Key(face, gid);
			auto it = glyphs_.find(k);
			if (it != glyphs_.end()) return it->second;
			return glyphs_.emplace(k, Rasterize(face, gid)).first->second;
		}

		int BaseSize() const { return baseSize_; }
	};

	inline std::vector<FT_Font> Fonts;
	inline std::unordered_map<std::string, int> FontsIndexes;

	inline bool CreateFont(const std::string& name, const std::vector<std::string>& paths, int size = 64) {
		if (FontsIndexes.find(name) != FontsIndexes.end()) return false;

		Fonts.emplace_back(paths, size);
		if (!Fonts.back().Valid()) {
			Fonts.pop_back();
			std::cout << RED_ANSI << "Font \"" << name << "\" failed to load" << DEFAULT_ANSI << std::endl;
			return false;
		}

		FontsIndexes.insert({ name, (int)Fonts.size() - 1 });
		return true;
	}

	inline void UnloadFonts() { Fonts.clear(); }

	inline const LineLayout& GetLine(FT_Font& font, std::string_view sv) {
		uint64_t h = std::hash<std::string_view>{}(sv);
		auto& m = font.lineCache;
		auto it = m.find(h);
		if (it != m.end() and it->second.text == sv) return it->second;

		if (m.size() > 65536) m.clear();

		LineLayout& ln = m[h];
		ln.text.assign(sv.data(), sv.size());
		ln.quads.clear();
		ln.w = 0;
		ln.count = 0;

		std::string tmp(sv);
		int count = 0;
		int* cps = SIMPLEUI_CORE::LoadCodepoints(tmp.c_str(), &count);
		float base = font.BaseBaseline();
		std::vector<Shaped>& sh = font.shScratch;

		sh.clear();
		if (count > 0) font.ShapeBase(cps, count, sh);

		ln.quads.reserve(sh.size());
		float x = 0;
		int col = 0;
		for (const Shaped& s : sh) {
			const Glyph& g = font.GetBase(s.face, s.gid);
			if (g.src.width > 0 and g.atlas) {
				ln.quads.push_back({
					g.src,
					x + s.x + g.xoff,
					base + s.y + g.yoff,
					g.src.width * g.scale,
					g.src.height * g.scale,
					col,
					g.color,
					g.atlas
				});
			}
			x += s.adv;
			col++;
		}
		ln.w = x;
		ln.count = (int)sh.size();

		SIMPLEUI_CORE::UnloadCodepoints(cps);
		return ln;
	}

	inline const Layout& GetLayout(FT_Font& font, const char* text) {
		std::string_view sv(text ? text : "");
		uint64_t h = std::hash<std::string_view>{}(sv);

		bool big = sv.size() > 4096;
		auto& m = big ? font.bigLayouts : font.layouts;
		auto it = m.find(h);
		if (it != m.end() and it->second.text == sv) return it->second;

		if (big) {
			if (m.size() >= 8) m.erase(m.begin());
		} else if (m.size() > 32768) {
			m.clear();
		}

		Layout& L = m[h];
		L.text.assign(sv.data(), sv.size());
		L.quads.clear();
		L.lines.clear();
		L.baseLineH = font.BaseLineHeight();
		L.quads.reserve(sv.size());

		float y = 0;
		size_t start = 0;
		while (true) {
			size_t end = sv.find('\n', start);
			if (end == std::string_view::npos) end = sv.size();

			const LineLayout& ln = GetLine(font, sv.substr(start, end - start));
			int quadStart = (int)L.quads.size();
			for (const Quad& q : ln.quads) {
				Quad c = q;
				c.oy += y;
				L.quads.push_back(c);
			}
			L.lines.push_back({ ln.w, ln.count, quadStart });

			y += L.baseLineH;
			if (end >= sv.size()) break;
			start = end + 1;
		}
		return L;
	}

	inline Vector2 MeasureTextEx(FT_Font& font, const char* text, float size, int spacing) {
		const Layout& L = GetLayout(font, text);
		float s = (float)size / (float)font.BaseSize();
		float maxW = 0.0f;
		for (const LineSpan& line : L.lines) {
			float w = line.count > 0 ? (line.baseW * s + (float)(line.count - 1) * spacing) : 0.0f;
			if (w > maxW) maxW = w;
		}
		return { maxW, (float)L.lines.size() * L.baseLineH * s };
	}

	inline void DrawTextEx(FT_Font& font, const char* text, Vector2 pos, float fontSize, int spacing, Color tint, std::vector<Color>* c=nullptr, TexturedTextLabelData* textlabeldata=nullptr) {
		const Layout& L = GetLayout(font, text);
		Color colorTint = { 255, 255, 255, tint.a };
		float s = fontSize / (float)font.BaseSize();

		size_t qBegin = 0;
		size_t qEnd = L.quads.size();

		if (textlabeldata and textlabeldata->Rotation == 0.0f and !L.lines.empty()) {
			float lh = L.baseLineH * s;
			if (lh > 0) {
				float top = textlabeldata->RealPos.y;
				float bottom = top + textlabeldata->RealSize.y;
				int n = (int)L.lines.size();
				int first = std::max(0, (int)std::floor((top - pos.y) / lh) - 1);
				int last = std::min(n - 1, (int)std::floor((bottom - pos.y) / lh) + 1);
				if (first > last) return;
				qBegin = (size_t)L.lines[first].quadStart;
				qEnd = last + 1 < n ? (size_t)L.lines[last + 1].quadStart : L.quads.size();
			}
		}

		size_t i = qBegin;

		Atlas* last = nullptr;
		Texture tex{};
		for (size_t qi = qBegin; qi < qEnd; qi++) {
			const Quad& q = L.quads[qi];
			if (q.atlas != last) { last = q.atlas; tex = last->texture(); }

			Rectangle dst = {
				pos.x + q.ox * s + (float)q.col * spacing,
				pos.y + q.oy * s,
				q.w * s,
				q.h * s
			};

			Color symbolColor = tint;

			if (c) {
				if (i < c->size()) {
					symbolColor = (*c)[i];
					i++;
				} else if (q.color) symbolColor = colorTint;
			} else if (q.color) symbolColor = colorTint;

			if (textlabeldata) {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, textlabeldata->RealPos, textlabeldata->RealSize, q.src, dst, textlabeldata->Origin, textlabeldata->Rotation, symbolColor, textlabeldata->Roundness);
			} else {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, { dst.x, dst.y }, { dst.width, dst.height }, q.src, dst, { 0, 0 }, 0, symbolColor, 0);
			}
		}
	}
}

namespace SIMPLEUI_GRAPHICS_WRAPS {
	inline void DrawTextEx(FT_TextManagement::FT_Font& font, const char* text, Vector2 pos, float fontSize, int spacing, Color tint, std::vector<Color>* c=nullptr, TexturedTextLabelData* data=nullptr) {
		FT_TextManagement::DrawTextEx(font, text, pos, fontSize, spacing, tint, c, data);
	}
}

namespace SIMPLEUI_GRAPHICS_WRAPS {
	inline void DrawTexturePro(AtlasTexture t, Vector2 pos, Vector2 size, Rectangle s, Rectangle d, Vector2 o, float r, Color c, float rou, int ImgGradI=-1, int ImgGradR=0) {
		if (!t.currentAtlas) return;

		Texture tex = t.currentAtlas->texture();
		Rectangle src = { t.position.x + s.x, t.position.y + s.y, s.width, s.height };

		SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, pos, size, src, d, o, r, c, rou, ImgGradI, ImgGradR);
	}
}

inline AtlasTexture LoadTextureOnAtlas(const Image& image, int sizeOfAtlas = DEFAULT_ATLAS_SIZE) {
	for (Atlas* atlas : SIMPLEUI_CONTEXT::AtlasArray) {
		AtlasTexture t = atlas->add(image);
		if (t.id) return t;
	}

	for (int size = sizeOfAtlas; size <= MAX_TEXTURE_LIMIT; size *= 2) {
		if (size < image.width or size < image.height) continue;
		Atlas* atlas = new Atlas(size);
		AtlasTexture t = atlas->add(image);
		if (t.id) return t;

		std::cout << YELLOW_ANSI << "Image cannot be placed on atlas " << size << "x" << size << "." << DEFAULT_ANSI << std::endl;
		delete atlas;
	}

	return {};
}

inline AtlasTexture LoadRenderTextureOnAtlas(int width, int height, int sizeOfAtlas = DEFAULT_ATLAS_SIZE) {
	if (sizeOfAtlas > MAX_TEXTURE_LIMIT) return {};

	for (Atlas* atlas : SIMPLEUI_CONTEXT::AtlasArray) {
		AtlasTexture t = atlas->add(width, height);
		if (t.id) return t;
	}

	for (int size = sizeOfAtlas; size <= MAX_TEXTURE_LIMIT; size *= 2) {
		if (size < width or size < height) continue;
		Atlas* atlas = new Atlas(size);
		if (!atlas->loaded) {
			std::cout << RED_ANSI << "Atlas cannot be created with size " << size << "x" << size << "." << DEFAULT_ANSI << std::endl;
			delete atlas;
			return {};
		}

		AtlasTexture t = atlas->add(width, height);
		if (t.id) return t;

		std::cout << YELLOW_ANSI << "Image cannot be placed on atlas " << sizeOfAtlas << "x" << sizeOfAtlas << "." << DEFAULT_ANSI << std::endl;
		delete atlas;
	}

	return {};
}

inline void UnloadTextureFromAtlas(AtlasTexture& t) {
	if (t.currentAtlas and t.id) {
		t.currentAtlas->remove(t);
		t.currentAtlas = nullptr;
		t.id = 0;
	}
}

inline void LoadImage(const std::string& name, const std::string& path) {
	SIMPLEUI_CONTEXT::ImagesLoadingMtx.lock();

	if (SIMPLEUI_CORE::IsWindowReady()) {
		Image img = SIMPLEUI_CORE::LoadImage(path.c_str());
		AtlasTexture tex = LoadTextureOnAtlas(img);
		SIMPLEUI_CONTEXT::loadedImages.insert({ name, {img, tex} });
	} else {
		if (SIMPLEUI_CONTEXT::pendingImages.find(name) != SIMPLEUI_CONTEXT::pendingImages.end()) {
			SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
			std::cout << YELLOW_ANSI << "Image: " << name << " already exists" << DEFAULT_ANSI << std::endl;
			return;
		}

		Image img = SIMPLEUI_CORE::LoadImage(path.c_str());
		if (!img.data) {
			SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
			std::cout << YELLOW_ANSI << "Image: " << name << " error while loading" << DEFAULT_ANSI << std::endl;
			return;
		}

		SIMPLEUI_CONTEXT::pendingImages.insert({ name, img });
	}

	SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
}

inline void UnloadImage(const std::string& name) {
	SIMPLEUI_CONTEXT::ImagesLoadingMtx.lock();

	auto it = SIMPLEUI_CONTEXT::loadedImages.find(name);
	if (it != SIMPLEUI_CONTEXT::loadedImages.end()) {
		SIMPLEUI_CORE::UnloadImage(it->second.first);
		UnloadTextureFromAtlas(it->second.second);
		SIMPLEUI_CONTEXT::loadedImages.erase(it);
	}

	auto it1 = SIMPLEUI_CONTEXT::pendingImages.find(name);
	if (it1 != SIMPLEUI_CONTEXT::pendingImages.end()) {
		SIMPLEUI_CORE::UnloadImage(it1->second);
		SIMPLEUI_CONTEXT::pendingImages.erase(it1);
	}

	SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
}

inline std::pair<Image, AtlasTexture> getImage(const std::string& name) {
	if (name == "") { return {}; }

	SIMPLEUI_CONTEXT::ImagesLoadingMtx.lock();
	auto it = SIMPLEUI_CONTEXT::loadedImages.find(name);
	if (it != SIMPLEUI_CONTEXT::loadedImages.end()) {
		SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
		return it->second;
	}

	auto it1 = SIMPLEUI_CONTEXT::pendingImages.find(name);
	if (it1 != SIMPLEUI_CONTEXT::pendingImages.end()) {
		SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();
		return { it1->second, AtlasTexture{} };
	}
	SIMPLEUI_CONTEXT::ImagesLoadingMtx.unlock();

	return {};
}

inline int LoadNewShaderFromMemory(const char* vs, const char* fs) {
	SIMPLEUI_CONTEXT::Shaders.emplace(SIMPLEUI_CONTEXT::ShadersCur, SIMPLEUI_CORE::LoadShaderFromMemory(vs, fs));
	return SIMPLEUI_CONTEXT::ShadersCur++;
}

inline Shader GetShader(int id) {
	auto it = SIMPLEUI_CONTEXT::Shaders.find(id);
	if (it == SIMPLEUI_CONTEXT::Shaders.end()) {
		std::cout << YELLOW_ANSI << "Shader: " << id << " was not found" << DEFAULT_ANSI << std::endl;
		throw std::runtime_error("GetShader runtime error");
	}
	return it->second;
}

inline void UnloadShader(int id) {
	Shader sh = GetShader(id);
	SIMPLEUI_CORE::UnloadShader(sh);
}

class GradientData {
	friend inline int CreateGradient(
		const std::vector<std::pair<float, Color>>&, 
		const std::vector<std::pair<float, float>>&
	);
	friend inline void DrawFrame(Instance*);
	friend inline void ChangeGradientColors(int, const std::vector<std::pair<float, Color>>&);
	friend inline void ChangeGradientTransparencies(int, const std::vector<std::pair<float, float>>&);
	friend inline void DestroyGradient(int);
	friend inline void SUI_CleanUp();

	AtlasTexture tex{};
	std::vector<std::pair<float, Color>> colors = {{0, {255,255,255,255}}, {1, {255,255,255,255}}};
	std::vector<std::pair<float, float>> transparencies = {{0, 0}, {1, 0}};
	bool needUpdate = true;

	GradientData() = delete;
	GradientData(const GradientData& other) = delete;
	GradientData(GradientData&& other) = delete;

	~GradientData() {
		if (tex.id and tex.currentAtlas) {
			UnloadTextureFromAtlas(tex);
		}
	}

	GradientData(const std::vector<std::pair<float, Color>>& keysC) : colors(keysC) {}
	GradientData(const std::vector<std::pair<float, float>>& keysT) : transparencies(keysT) {}
	GradientData(const std::vector<std::pair<float, Color>>& keysC, const std::vector<std::pair<float, float>>& keysT) : colors(keysC), transparencies(keysT) {}

	static Color lerpColor(const std::vector<std::pair<float, Color>>& k, float t) {
		if (k.empty()) return Color{255, 255, 255, 255};
		if (t <= k.front().first) return k.front().second;
		if (t >= k.back().first) return k.back().second;
		size_t i = 1;
		while (k[i].first < t) i++;
		const auto& [t0, c0] = k[i - 1];
		const auto& [t1, c1] = k[i];
		float f = (t - t0) / (t1 - t0);
		auto mix = [f](uint8_t a, uint8_t b) {
			return static_cast<uint8_t>(a + (b - a) * f + 0.5f);
		};
		return Color{mix(c0.r, c1.r), mix(c0.g, c1.g), mix(c0.b, c1.b), mix(c0.a, c1.a)};
	}

	static float lerpAlpha(const std::vector<std::pair<float, float>>& k, float t) {
		if (k.empty()) return 0.0f;
		if (t <= k.front().first) return k.front().second;
		if (t >= k.back().first) return k.back().second;
		size_t i = 1;
		while (k[i].first < t) i++;
		const auto& [t0, a0] = k[i - 1];
		const auto& [t1, a1] = k[i];
		return a0 + (a1 - a0) * (t - t0) / (t1 - t0);
	}

	std::vector<Color> buildPixels() const {
		const size_t n = std::max(colors.size(), transparencies.size());
		std::vector<Color> px(n);
		for (size_t i = 0; i < n; i++) {
			float t = n > 1 ? static_cast<float>(i) / (n - 1) : 0.0f;
			Color c = lerpColor(colors, t);
			float tr = std::clamp(lerpAlpha(transparencies, t), 0.0f, 1.0f);
			c.a = static_cast<uint8_t>(c.a * (1.0f - tr) + 0.5f);
			px[i] = c;
		}
		return px;
	}

	void updateTexture() {
		needUpdate = false;
		std::vector<Color> px = buildPixels();
		Image img{};
		img.data = px.data();
		img.width = (int)px.size();
		img.height = 1;

		if (tex.id and tex.currentAtlas) {
			if (tex.size.x < img.width or tex.size.y < img.height) {
				UnloadTextureFromAtlas(tex);
				tex = LoadTextureOnAtlas(img);
			} else {
				tex.currentAtlas->update(tex, img);
			}
		} else {
			tex = LoadTextureOnAtlas(img);
		}
	}
public:
	const AtlasTexture& texture() {
		if (needUpdate) updateTexture();
		return tex;
	}
};

inline void ChangeGradientColors(int id, const std::vector<std::pair<float, Color>>& keysC) {
	auto it = SIMPLEUI_CONTEXT::Gradients.find(id);
	if (it != SIMPLEUI_CONTEXT::Gradients.end()) {
		it->second->colors = keysC;
		it->second->needUpdate = true;
	}
}

inline void ChangeGradientTransparencies(int id, const std::vector<std::pair<float, float>>& keysT) {
	auto it = SIMPLEUI_CONTEXT::Gradients.find(id);
	if (it != SIMPLEUI_CONTEXT::Gradients.end()) {
		it->second->transparencies = keysT;
		it->second->needUpdate = true;
	}
}

inline int CreateGradient(
	const std::vector<std::pair<float, Color>>& keysC={{0, {255,255,255,255}}, {1, {255,255,255,255}}}, 
	const std::vector<std::pair<float, float>>& keysT={{0, 0}, {1, 0}}
) {
	
	GradientData* gr = nullptr;
	while (true) {
		auto it = SIMPLEUI_CONTEXT::Gradients.find(SIMPLEUI_CONTEXT::GradientsCurrentID);
		if (it != SIMPLEUI_CONTEXT::Gradients.end()) {
			SIMPLEUI_CONTEXT::GradientsCurrentID++;
		} else {
			gr = new GradientData(keysC, keysT);
			SIMPLEUI_CONTEXT::Gradients.insert({SIMPLEUI_CONTEXT::GradientsCurrentID, gr});
			break;
		}
	}

	return SIMPLEUI_CONTEXT::GradientsCurrentID++;
}

inline void DestroyGradient(int id) {
	auto it = SIMPLEUI_CONTEXT::Gradients.find(id);
	if (it != SIMPLEUI_CONTEXT::Gradients.end()) {
		delete it->second;
		SIMPLEUI_CONTEXT::Gradients.erase(it);
	}
}

inline Color mulColor(Color other, float t) {
	return Color{
		(unsigned char)(other.r * t),
		(unsigned char)(other.g * t),
		(unsigned char)(other.b * t),
		other.a
	};
}

inline float FloatLerp(float a, float b, float t) {
	return a + (b - a) * t;
}

inline void AddFontToQueue(const char* name, std::string path, int size) {
	SIMPLEUI_CONTEXT::queuedFonts.emplace_back(name, path, size);
}

inline void CreateFont(const std::string& name, const std::string& path, int size=64) {
	if (SIMPLEUI_CORE::IsWindowReady()) {
		FT_TextManagement::CreateFont(name, {path}, size);
	} else {
		SIMPLEUI_CONTEXT::queuedFonts.emplace_back(name, path, size);
	}
}

inline void CreateFont(const std::string& name, const std::vector<std::string>& paths, int size=64) {
	if (paths.empty()) return;

	if (IsWindowReady()) {
		FT_TextManagement::CreateFont(name, paths, size);
	} else {
		SIMPLEUI_CONTEXT::queuedFontsV.emplace_back(name, paths, size);
	}
}

class SUI_Text {
	std::string text;
	bool changed = false;
public:
	bool isChanged() const {
		return changed;
	}

	const std::string& operator!() const {
		return text;
	}

	size_t size() const {
		return text.size();
	}

	void restate() {
		changed = false;
	}

	bool empty() const {
		return text.empty();
	}

	const char* c_str() const {
		return text.c_str();
	}

	std::string substr(size_t from, size_t count = ((size_t)0 - 1)) const {
		return text.substr(from, count);
	}

	char operator[](size_t other) const {
		return text[other];
	}

	const SUI_Text& operator=(const std::string& other) {
		if (text != other) {
			text = other;
			changed = true;
		}
		return *this;
	}

	const SUI_Text& operator=(const char* other) {
		std::string_view st = other;

		if (text.size() != st.size()) {
			changed = true;
		} else {
			changed = changed or (text != st);
		}

		text = st;
		return *this;
	}

	const SUI_Text& operator=(const SUI_Text& other) {
		if (text.size() != other.size()) {
			changed = true;
		} else {
			changed = changed or (text != !other);
		}

		text = !other;
		return *this;
	}

	void operator+=(const std::string& other) {
		text += other;

		if (other.size()) {
			changed = true;
		}
	}

	bool operator==(const std::string& other) {
		if (text.size() != other.size()) {
			return false;
		} else {
			return text == other;
		}
	}

	bool operator==(const char* other) {
		return !strcmp(text.c_str(), other);
	}

	bool operator!=(const char* other) {
		return strcmp(text.c_str(), other);
	}

	bool operator!=(const std::string& other) {
		if (text.size() == other.size()) {
			return text != other;
		} else {
			return true;
		}
	}

	bool operator==(const SUI_Text& other) {
		if (text.size() != other.size()) {
			return false;
		} else {
			return text == !other;
		}
	}

	operator std::string() {
		return text;
	}

	SUI_Text(const SUI_Text& other) {
		text = !other;
		changed = true;
	}

	SUI_Text(const std::string& other) {
		text = other;
		changed = true;
	}

	SUI_Text(const char* other) {
		text = other;
		changed = true;
	}
};

inline std::vector<int> SUI_ClusterOffsets(const std::string& s) {
	std::vector<int> out;
	const utf8proc_uint8_t* p = reinterpret_cast<const utf8proc_uint8_t*>(s.data());
	utf8proc_ssize_t n = static_cast<utf8proc_ssize_t>(s.size());
	utf8proc_ssize_t i = 0;
	utf8proc_int32_t prev = -1;
	utf8proc_int32_t state = 0;

	while (i < n) {
		utf8proc_int32_t cp = 0;
		utf8proc_ssize_t len = utf8proc_iterate(p + i, n - i, &cp);
		if (len < 1) { cp = 0xFFFD; len = 1; }
		if (prev < 0 or utf8proc_grapheme_break_stateful(prev, cp, &state)) {
			out.push_back(static_cast<int>(i));
		}
		prev = cp;
		i += len;
	}

	out.push_back(static_cast<int>(s.size()));
	return out;
}

namespace Tasks {
	class Task;
	inline std::vector<Task*> ActiveTasks;

	class Task {
		Task(float TimeInSeconds, std::function<void(void)> f) : TimeLeft(TimeInSeconds), Callback(f) {
			ActiveTasks.push_back(this);
		}

		Task() = delete;
		Task(const Task& o) = delete;
		void operator=(const Task& o) = delete;
	public:
		float TimeLeft{};
		std::function<void(void)> Callback{};

		void Cancel() {
			if (TimeLeft <= 0) return;

			auto obj = find(ActiveTasks.begin(), ActiveTasks.end(), this);
			if (obj != ActiveTasks.end()) {
				ActiveTasks.erase(obj);
			}
			delete this;
		}

		~Task() {}

		static Task* Create(float TimeInSeconds, std::function<void(void)> f) {
			Task* t = new Task(TimeInSeconds, f);

			return t;
		}
	};

	inline void UpdateTasks(float dt) {
		for (int i = 0; i < ActiveTasks.size();) {
			if (ActiveTasks[i]->TimeLeft <= 0) {
				Task* t = ActiveTasks[i];
				ActiveTasks.erase(ActiveTasks.begin() + i);

				t->Callback();
				delete t;
			} else {
				ActiveTasks[i]->TimeLeft -= dt;
				i++;
			}
		}
	}
}

namespace SIMPLEUI_CONTEXT {
	inline std::vector<IChangedSignal*> SignalsToDelete;
}

inline void IChangedSignal::Disconnect() {
	if (deleted) return;
	deleted = true;
	SIMPLEUI_CONTEXT::SignalsToDelete.push_back(this);
}

template <typename T>
class ChangedSignal : public IChangedSignal {
public:
	void Update() {
		if (*SignalPTR != *LastValue) {
			*LastValue = *SignalPTR;

			Callback();
		}
	}
private:
	T* SignalPTR = nullptr;
	T* LastValue;
	std::function<void(void)> Callback;

	ChangedSignal() = delete;
	ChangedSignal(T& p, std::function<void(void)> func) : SignalPTR(&p), Callback(func) {
		SIMPLEUI_CONTEXT::ActiveSignals.push_back(this);
		LastValue = new T(p);
	}
	~ChangedSignal() {
		if (!LastValue) return;
		delete LastValue;
	}
public:
	static ChangedSignal* New(T& p, std::function<void(void)> func) {
		return new ChangedSignal(p, func);
	}
};

template <typename T>
class SafeChangedSignal : public IChangedSignal {
	friend inline void SUI_RenderFrame(Instance*);
public:
	void Update() {
		if (*SignalPTR != *LastValue) {
			*LastValue = *SignalPTR;

			Callback();
		}
	}
private:
	T* SignalPTR = nullptr;
	T* LastValue;
	Instance* LinkedTo = nullptr;
	std::function<void(void)> Callback;

	SafeChangedSignal() = delete;
	SafeChangedSignal(Instance* linked, T& p, std::function<void(void)> func) : SignalPTR(&p), Callback(func), LinkedTo(linked) {
		auto it = SIMPLEUI_CONTEXT::SafeActiveSignals.find(linked);
		if (it != SIMPLEUI_CONTEXT::SafeActiveSignals.end()) {
			it->second.push_back(this);
		} else {
			SIMPLEUI_CONTEXT::SafeActiveSignals.insert({linked, {this}});
		}

		LastValue = new T(p);
	}
	~SafeChangedSignal() {
		if (!LastValue) return;
		delete LastValue;
	}
public:
	static SafeChangedSignal* New(Instance* linked, T& p, std::function<void(void)> func) {
		return new SafeChangedSignal(linked, p, func);
	}
};

template <typename T>
class AtomicChangedSignal : public IChangedSignal {
public:
	void Update() {
		if (SignalPTR.load() != LastValue.load()) {
			Callback();
			LastValue.store(SignalPTR.load());
		}
	}
private:
	std::atomic<T>& SignalPTR;
	std::atomic<T> LastValue;
	std::function<void(void)> Callback;

	AtomicChangedSignal() = delete;
	AtomicChangedSignal(std::atomic<T>& p, std::function<void(void)> func) : SignalPTR(p), Callback(func) {
		SIMPLEUI_CONTEXT::ActiveSignals.push_back(this);
		LastValue.store(p.load());
	}
	~AtomicChangedSignal() { }
public:
	static AtomicChangedSignal* New(std::atomic<T>& p, std::function<void(void)> func) {
		return new AtomicChangedSignal(p, func);
	}
};

enum EventType {
	TICK = 0,

	MOUSE_ENTER = 10,
	MOUSE_LEAVE = 11,
	MOUSE_CLICK = 12,
	MOUSE_HOLD_START = 13,
	MOUSE_HOLD_END = 14,

	CHILD_ADDED = 20,
	CHILD_REMOVED = 21,

	TEXT_CHANGED = 30
};

#define MOUSE_NONE SIMPLEUI_CORE::MOUSE_NONE
#define MOUSE_LEFT SIMPLEUI_CORE::MOUSE_BUTTON_LEFT
#define MOUSE_RIGHT SIMPLEUI_CORE::MOUSE_BUTTON_RIGHT
#define MOUSE_MIDDLE SIMPLEUI_CORE::MOUSE_BUTTON_MIDDLE

using MouseButtonType = SIMPLEUI_CORE::MouseButton;

namespace Animate {
	template <typename T, typename Y, typename = void>
	struct is_castable : std::false_type {};

	template <typename T, typename Y>
	struct is_castable<T, Y, std::void_t<decltype(static_cast<T>(std::declval<Y>()))>> : std::true_type {};

	template <typename T, typename Y>
	constexpr bool is_castable_v = is_castable<T, Y>::value;

	enum Function {
		Linear,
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

	inline float getTime(Function f, Ease e, float t) {
		t = std::clamp(t, 0.0f, 1.0f);

		if (f == Linear) { return t; }

		if (f == Quad) {
			if (e == In) { return t * t; } else { float a = 1.0f - t; return 1.0f - a * a; }
		}

		if (f == Cube) {
			if (e == In) { return t * t * t; } else { float a = 1.0f - t; return 1.0f - a * a * a; }
		}

		if (f == Exponential) {
			const float k = 3.0f;

			if (e == In) {
				return (expf(k * t) - 1.0f) / (expf(k) - 1.0f);
			} else {
				return 1.0f - (expf(k * (1.0f - t)) - 1.0f) / (expf(k) - 1.0f);
			}
		}

		if (f == Sine) {
			if (e == In) { return 1.0f - cosf((PI * t) / 2.0f); } else { return sinf((PI * t) / 2.0f); }
		}

		if (f == Circular) {
			if (e == In) { return 1.0f - sqrtf(1.0f - t * t); } else { float a = t - 1.0f; return sqrtf(1.0f - a * a); }
		}

		if (f == Bounce) {
			auto bounceOut = [](float x) -> float {
				const float n1 = 7.5625f;
				const float d1 = 2.75f;

				if (x < 1.0f / d1) return n1 * x * x;
				else if (x < 2.0f / d1) { x -= 1.5f / d1; return n1 * x * x + 0.75f; } else if (x < 2.5f / d1) { x -= 2.25f / d1; return n1 * x * x + 0.9375f; } else { x -= 2.625f / d1; return n1 * x * x + 0.984375f; }
			};

			if (e == In) {
				return 1.0f - bounceOut(1.0f - t);
			} else {
				return bounceOut(t);
			}
		}

		return t;
	}

	class Animation;
	inline std::unordered_map<void*, Animation*> ActiveAnimations;

	class SafeAnimation;
	inline std::unordered_map<void*, SafeAnimation*> ActiveSafeAnimations;
	inline std::unordered_map<Instance*, std::vector<void*>> ActiveSafeAnimationsLinks;

	inline void deleteCurrent(void* ptr);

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
	AnimationType ConvertAnimationType() {
		if (std::is_same_v<T, int>) return AnimationType::INT;
		if (std::is_same_v<T, float>) return AnimationType::FLOAT;
		if (std::is_same_v<T, Color>) return AnimationType::COLOR;
		if (std::is_same_v<T, SpecialVector2>) return AnimationType::VECTOR2;
		if (std::is_same_v<T, SpecialVector2::num_x>) return AnimationType::NUMX;
		if (std::is_same_v<T, SpecialVector2::num_y>) return AnimationType::NUMY;
		return AnimationType::NONE;
	}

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
		Color startValueC{};
		Color endValueC{};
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
		Animation(int* ptr, float time, int endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueI(*ptr), endValueI(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		Animation(float* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueF(*ptr), endValueF(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		Animation(Color* ptr, float time, Color endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueC(*ptr), endValueC(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		Animation(SpecialVector2* ptr, float time, SpecialVector2 endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueV(*ptr), endValueV(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		Animation(SpecialVector2::num_x* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueNX(*ptr), endValueNX(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		Animation(SpecialVector2::num_y* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : type(type), startValueNY(*ptr), endValueNY(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
	public:
		std::function<void(void)> Completed = []() {};
		bool Update() {
			currentTime += SIMPLEUI_CONTEXT::DeltaTime;
			if (currentTime >= endTime) {
				if (type == AnimationType::INT) { *(int*)ptr = endValueI; }
				else if (type == AnimationType::FLOAT) { *(float*)ptr = endValueF; }
				else if (type == AnimationType::COLOR) { *(Color*)ptr = endValueC; }
				else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = endValueV; }
				else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = endValueNX; }
				else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = endValueNY; }
				return true;
			}
			if (type == AnimationType::INT) { *(int*)ptr = FloatLerp(startValueI, endValueI, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::FLOAT) { *(float*)ptr = FloatLerp(startValueF, endValueF, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::COLOR) { *(Color*)ptr = ColorLerp(startValueC, endValueC, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = SpecialVector2{ FloatLerp(startValueV.x, endValueV.x, getTime(func, ease, currentTime / endTime)), FloatLerp(startValueV.y, endValueV.y, getTime(func, ease, currentTime / endTime)) }; }
			else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = FloatLerp(startValueNX, endValueNX, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = FloatLerp(startValueNY, endValueNY, getTime(func, ease, currentTime / endTime)); }
			return false;
		}

		template<typename T, typename Y>
		static Animation* Create(T* ptr, float time, Y endValue, Function func = Linear, Ease ease = In) {
			if (!is_castable_v<Y, T>) {
				std::cout << RED_ANSI << "Animate, unacceptable types" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			deleteCurrent((void*)ptr);
			AnimationType type = ConvertAnimationType<T>();
			Animation* s = new Animation(ptr, time, endValue, type, func, ease);
			ActiveAnimations.insert({ ptr, s });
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
		Color startValueC{};
		Color endValueC{};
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
		SafeAnimation(Instance* link, int* ptr, float time, int endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueI(*ptr), endValueI(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		SafeAnimation(Instance* link, float* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueF(*ptr), endValueF(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		SafeAnimation(Instance* link, Color* ptr, float time, Color endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueC(*ptr), endValueC(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		SafeAnimation(Instance* link, SpecialVector2* ptr, float time, SpecialVector2 endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueV(*ptr), endValueV(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		SafeAnimation(Instance* link, SpecialVector2::num_x* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueNX(*ptr), endValueNX(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
		SafeAnimation(Instance* link, SpecialVector2::num_y* ptr, float time, float endValue, AnimationType type, Function func = Linear, Ease ease = In) : LinkedTo(link), type(type), startValueNY(*ptr), endValueNY(endValue), ptr(ptr), func(func), ease(ease), endTime(time) {}
	public:
		std::function<void(void)> Completed = []() {};
		const Instance* LinkedTo = nullptr;

		bool Update() {
			currentTime += SIMPLEUI_CONTEXT::DeltaTime;
			if (currentTime >= endTime) {
				if (type == AnimationType::INT) { *(int*)ptr = endValueI; }
				else if (type == AnimationType::FLOAT) { *(float*)ptr = endValueF; }
				else if (type == AnimationType::COLOR) { *(Color*)ptr = endValueC; }
				else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = endValueV; }
				else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = endValueNX; }
				else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = endValueNY; }
				return true;
			}
			if (type == AnimationType::INT) { *(int*)ptr = FloatLerp(startValueI, endValueI, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::FLOAT) { *(float*)ptr = FloatLerp(startValueF, endValueF, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::COLOR) { *(Color*)ptr = ColorLerp(startValueC, endValueC, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::VECTOR2) { *(SpecialVector2*)ptr = SpecialVector2{ FloatLerp(startValueV.x, endValueV.x, getTime(func, ease, currentTime / endTime)), FloatLerp(startValueV.y, endValueV.y, getTime(func, ease, currentTime / endTime)) }; }
			else if (type == AnimationType::NUMX) { *(SpecialVector2::num_x*)ptr = FloatLerp(startValueNX, endValueNX, getTime(func, ease, currentTime / endTime)); }
			else if (type == AnimationType::NUMY) { *(SpecialVector2::num_y*)ptr = FloatLerp(startValueNY, endValueNY, getTime(func, ease, currentTime / endTime)); }
			return false;
		}

		template<typename T, typename Y>
		static SafeAnimation* Create(Instance* Link, T* ptr, float time, Y endValue, Function func = Linear, Ease ease = In) {
			if (!Link) {
				std::cout << YELLOW_ANSI << "Animate, SafeAnimation requires Instance" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			if (!is_castable_v<Y, T>) {
				std::cout << RED_ANSI << "Animate, unacceptable types" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			deleteCurrent((void*)ptr);
			AnimationType type = ConvertAnimationType<T>();
			SafeAnimation* s = new SafeAnimation(Link, ptr, time, endValue, type, func, ease);

			ActiveSafeAnimations.insert({ ptr, s });

			auto an2 = ActiveSafeAnimationsLinks.find(Link);
			if (an2 != ActiveSafeAnimationsLinks.end()) {
				an2->second.push_back(ptr);
			} else {
				ActiveSafeAnimationsLinks.insert({ Link, { ptr } });
			}
			return s;
		}
	};

	inline void UpdateAnimations(float t) {
		std::vector<Animation*> doneA;
		for (auto it = ActiveAnimations.begin(); it != ActiveAnimations.end();) {
			if (it->second->Update()) {
				doneA.push_back(it->second);
				it = ActiveAnimations.erase(it);
			} else {
				it++;
			}
		}

		std::vector<std::pair<void*, SafeAnimation*>> doneS;
		for (auto it = ActiveSafeAnimations.begin(); it != ActiveSafeAnimations.end();) {
			if (it->second->Update()) {
				doneS.emplace_back(it->first, it->second);
				it = ActiveSafeAnimations.erase(it);
			} else {
				it++;
			}
		}

		for (auto& [key, sa] : doneS) {
			auto link = ActiveSafeAnimationsLinks.find(const_cast<Instance*>(sa->LinkedTo));
			if (link != ActiveSafeAnimationsLinks.end()) {
				auto& v = link->second;
				v.erase(std::remove(v.begin(), v.end(), key), v.end());
			}
		}

		for (Animation* a : doneA) {
			a->Completed();
			delete a;
		}
		for (auto& [key, sa] : doneS) {
			sa->Completed();
			delete sa;
		}
	}

	inline void deleteCurrent(void* ptr) {
		auto an = ActiveAnimations.find(ptr);
		if (an != ActiveAnimations.end()) {
			delete an->second;
			ActiveAnimations.erase(an);
		}

		auto an2 = ActiveSafeAnimations.find(ptr);
		if (an2 != ActiveSafeAnimations.end()) {

			SafeAnimation* animation = an2->second;

			auto it = ActiveSafeAnimationsLinks.find(const_cast<Instance*>(animation->LinkedTo));
			if (it != ActiveSafeAnimationsLinks.end()) {
				for (int i = 0; i < it->second.size(); i++) {
					if (it->second[i] == ptr) {
						it->second.erase(it->second.begin() + i);
						break;
					}
				}
			}

			delete animation;
			ActiveSafeAnimations.erase(an2);
		}
	}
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
	CENTER = 8,
};

inline Vector2 getTextOffset(TextAnchorEnum anchor) {
	float offsetX{};
	float offsetY{};

	switch (anchor) {
	case TextAnchorEnum::N: { offsetX = 0.5; offsetY = 0; break; }
	case TextAnchorEnum::NE: { offsetX = 1; offsetY = 0; break; }
	case TextAnchorEnum::E: { offsetX = 1; offsetY = 0.5; break; }
	case TextAnchorEnum::SE: { offsetX = 1; offsetY = 1; break; }
	case TextAnchorEnum::S: { offsetX = 0.5; offsetY = 1; break; }
	case TextAnchorEnum::SW: { offsetX = 0; offsetY = 1; break; }
	case TextAnchorEnum::W: { offsetX = 0; offsetY = 0.5; break; }
	case TextAnchorEnum::NW: { offsetX = 0; offsetY = 0; break; }
	default: { offsetX = 0.5; offsetY = 0.5; };
	}

	return { offsetX, offsetY };
}

inline Vector3 getTextCFrame(const char* text, FT_TextManagement::FT_Font& font, Rectangle rec, TextAnchorEnum anchor, int maxTextSize, int Spacing) {
	if (maxTextSize < 0 or maxTextSize > rec.height) maxTextSize = rec.height;

	int endX{};
	int endY{};
	float endSize = 1;
	float sizeMax = maxTextSize;
	SpecialVector2 textSize{};

	while (endSize < sizeMax) {
		float middle = (endSize + sizeMax + 1) / 2;
		textSize = MeasureTextEx(font, text, middle, Spacing);
		if (textSize.x <= rec.width and textSize.y <= rec.height) endSize = middle;
		else sizeMax = middle - 1;
	}

	if (endSize > maxTextSize) endSize = maxTextSize;
	Vector2 ofst = getTextOffset(anchor);
	float offsetX = ofst.x;
	float offsetY = ofst.y;

	endX = offsetX * (rec.width - textSize.x); if (endX < 0) endX = 0;
	endY = offsetY * (rec.height - textSize.y);  if (endY < 0) endY = 0;

	return { (float)endX, (float)endY, (float)endSize };
}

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
	DROPBOX,
	PROGRESSBAR
};

inline Instance* getAncestorWhichParentIsScrollFrame(Instance* ptr);
inline void Delete(Instance* ptr);
inline void UpdateChildren(Instance*);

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
			std::cout << RED_ANSI << "Can't create function (" << t << "), expected types: (Instance*, ?Instance*)" << DEFAULT_ANSI << std::endl;
		}
	}

	void operator()(Instance* a, Instance* b = nullptr) const {
		if (func) {
			func(a, b);
		}
	}
};

class ParentInstance {
	friend class Instance;
	void SetDirectly(Instance*);

	Instance* Parent = nullptr;
	Instance* This = nullptr;
public:
	template<class T>
	operator T*() const;

	Instance* operator->() const {
		return Parent;
	}

	template<class T, std::enable_if_t<std::is_pointer_v<T> and std::is_convertible_v<T, const Instance*>, int> = 0>
	bool operator==(T o) const {
		return Parent == o;
	}

	template<class T, std::enable_if_t<std::is_pointer_v<T> and std::is_convertible_v<T, const Instance*>, int> = 0>
	bool operator!=(T o) const {
		return Parent != o;
	}

	bool operator==(std::nullptr_t) const { return Parent == nullptr; }
	bool operator!=(std::nullptr_t) const { return Parent != nullptr; }

	explicit operator bool() const {
		return Parent != nullptr;
	}

	void operator=(Instance* ptr);
	void operator=(const ParentInstance& o) { *this = static_cast<Instance*>(o.Parent); }
	ParentInstance(Instance* t) : This(t) {}
};

class ChildrenInstance {
	friend class Instance;
	friend inline void Delete(Instance*);
	friend inline void UpdateChildren(Instance*);

	std::vector<Instance*> Children;

	void clear() {
		Children.clear();
	}

	void erase(std::vector<Instance*>::const_iterator it) {
		Children.erase(it);
	}

	void push_back(Instance* obj) {
		Children.push_back(obj);
	}

	auto mbegin() { return Children.begin(); }
	auto mend() { return Children.end(); }

	ChildrenInstance() = default;
	ChildrenInstance(const ChildrenInstance& o) {
		Children = o.Children;
	}
	ChildrenInstance(const ChildrenInstance&& o) = delete;
	ChildrenInstance& operator=(const ChildrenInstance&) = delete;
public:
	auto begin() const { return Children.cbegin(); }
	auto end() const { return Children.cend(); }
	auto rbegin() const { return Children.crbegin(); }
	auto rend() const { return Children.crend(); }

	size_t size() const {
		return Children.size();
	}

	size_t capacity() const {
		return Children.capacity();
	}

	bool empty() const {
		return Children.empty();
	}

	Instance* const back() const {
		return Children.back();
	}

	Instance* const front() const {
		return Children.front();
	}

	Instance* operator[](size_t index) const {
		assert(index < Children.size() and "operator[] out of bounds in children");
		return Children[index];
	}

	Instance* at(size_t index) const {
		assert(index < Children.size() and "operator[] out of bounds in children");
		return Children[index];
	}

	const std::vector<Instance*>* operator->() const {
		return &Children;
	}
};

template<typename T>
class ConstValue {
	friend class Instance;
	T Value;
	const ConstValue& operator=(T v) {
		Value = v;
		return *this;
	}
public:
	operator T() const {
		return Value;
	}

	ConstValue() = delete;
	ConstValue(T v) : Value(v) {}
	ConstValue(const ConstValue<T>& o) {
		Value = o.Value;
	}
	ConstValue(const ConstValue<T>&& o) {
		Value = std::move(o.Value);
	}
};

class Instance {
	friend void UpdateChildren(Instance*);
	friend void SUI_RenderFrame(Instance*);
	friend class Object2D;
	friend class ScrollFrame;
	friend void Delete(Instance* ptr);
	friend void SIMPLEUI_CONTEXT::CollectDeadObjects();
	friend Instance* getAncestorWhichParentIsScrollFrame(Instance*);
protected:
	size_t lastUpdateFrame = 0;
	bool DontSeekParent = false;
	bool DestroyCalled = false;
	bool updateChildrenZIndex = true;
	int currentEventID = 0;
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
	std::vector<std::tuple<int, EventType, InstanceCallback, SIMPLEUI_CORE::MouseButton>> events;
public:
	std::string Name = "Instance";
protected:
	std::vector<std::pair<long, Instance*>> childsAddedInFrame;
	std::vector<std::pair<long, Instance*>> childsRemovedInFrame;

	virtual void SameUpdate() {
		childsAddedInFrame.clear();
		childsRemovedInFrame.clear();
	}

	virtual void basicCloneOperation(Instance* copyfrom) {
		this->Parent.This = this;
		this->Parent.SetDirectly(nullptr);
		this->Children.clear();

		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart - 1;

		updateWhenWillBeVisible = true;
		SIMPLEUI_CONTEXT::sceneDirty = true;

		this->UniqueID = SIMPLEUI_CONTEXT::currentUniqueObjectID++;
		SIMPLEUI_CONTEXT::deletedObjectsByID.push_back(0);

		if (!copyfrom) return;

		for (Instance* c : copyfrom->Children) {
			c->Clone()->SetParent(this);
		}
	}

	Instance(bool a) : UniqueID(SIMPLEUI_CONTEXT::currentUniqueObjectID++), __ParentObject(true) {
		SIMPLEUI_CONTEXT::deletedObjectsByID.push_back(0);
	}

	Instance(Instance* p);
	Instance() = delete;
	virtual ~Instance() {}
public:
	int AddEvent(EventType t, InstanceCallback f, SIMPLEUI_CORE::MouseButton m);
	void RemoveEvent(int id);

	virtual bool HasEvent(EventType t) const {
		for (auto& [id, type, _, __] : events) {
			if (type == t) {
				return true;
			}
		}
		return false;
	}

	void SetParent(Instance* ptr);

	Instance* FindChild(const std::string& name) const {
		for (auto obj : Children) {
			if (obj->Name == name) {
				return obj;
			}
		}
		return nullptr;
	}

	Instance* FindChildOfClass(InstanceType cls) {
		for (Instance* obj : Children) {
			if (obj->Class == cls) {
				return obj;
			}
		}
		return nullptr;
	}

	bool IsAncestorOf(Instance* other) const {
		Instance* ptr = other;
		while (ptr->Parent != nullptr and !ptr->__ParentObject) {
			if (ptr->Parent == this) return true;
			ptr = ptr->Parent;
		}
		return false;
	}

	Instance* FindFirstAncestorOfClass(InstanceType cls) {
		Instance* ptr = this;
		while (ptr->Parent != nullptr and !ptr->__ParentObject) {
			if (ptr->Parent->Class == cls) return ptr->Parent;
			ptr = ptr->Parent;
		}
		return nullptr;
	}

	Instance* FindFirstDescendantOfClass(InstanceType cls) {
		std::function<Instance* (Instance*)> l = [&](Instance* ptr) -> Instance* {
			for (Instance* child : ptr->Children) {
				if (child->Class == cls) {
					return child;
				}
				Instance* res = l(child);
				if (res) {
					return res;
				}
			}
			return nullptr;
		};
		return l(this);
	}

	Instance* FindFirstDescendant(const std::string& name) {
		std::function<Instance* (Instance*)> l = [&](Instance* ptr) -> Instance* {
			for (Instance* child : ptr->Children) {
				if (child->Name == name) {
					return child;
				}
				Instance* res = l(child);
				if (res) {
					return res;
				}
			}
			return nullptr;
		};
		return l(this);
	}

	std::vector<Instance*> GetDescendants(const std::function<bool(Instance*)>& condition = [](Instance* _) { return true; }) {
		std::vector<Instance*> out;
		std::function<void(Instance*)> l = [&](Instance* ptr) {
			for (Instance* child : ptr->Children) {
				if (condition(child)) {
					out.push_back(child);
				}
				l(child);
			}
		};
		l(this);
		return out;
	}

	void DeleteAllChildren();

	bool IsDescendantOf(Instance* maybeAncestor) const {
		const Instance* ptr = this;
		while (ptr->Parent != nullptr and !ptr->__ParentObject) {
			if (ptr->Parent == maybeAncestor) return true;
			ptr = ptr->Parent;
		}
		return false;
	}

	virtual void EventHandler() {
		if (events.empty()) return;

		for (const auto& [id, type, func, _] : events) {
			if (type == TICK) {
				func(this);
			} else if (type == CHILD_ADDED) {
				for (auto& [id, ptr] : childsAddedInFrame) {
					func(this, (SIMPLEUI_CONTEXT::deletedObjectsByID[id] ? nullptr : ptr));
				}
			} else if (type == CHILD_REMOVED) {
				for (auto& [id, ptr] : childsRemovedInFrame) {
					func(this, (SIMPLEUI_CONTEXT::deletedObjectsByID[id] ? nullptr : ptr));
				}
			}
		}
	}

	void SetSizePosUpdateFlag() {
		updateWhenWillBeVisible = true;
	}

	virtual void Update(bool posOrSizeChanged) {
		if (lastUpdateFrame == SIMPLEUI_CONTEXT::framesSinceStart) return;
		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart;

		SameUpdate();

		if (updateChildrenZIndex) {
			UpdateChildren(this);
		}

		EventHandler();
		if (SIMPLEUI_CONTEXT::deletedObjectsByID[UniqueID]) return;

		for (int i = 0; i < Children.size(); i++) {
			Instance* child = Children[i];
			child->Update(posOrSizeChanged or updateWhenWillBeVisible);
		}

		updateWhenWillBeVisible = false;
	}

	static Instance* New(Instance* parent = nullptr) {
		Instance* i = new Instance(parent);
		return i;
	}

	void Destroy() {
		Delete(this);
	}

	virtual Instance* Clone() const {
		Instance* i = new Instance(*this);
		i->basicCloneOperation(const_cast<Instance*>(this));
		return i;
	}
};

inline void ParentInstance::SetDirectly(Instance* ptr) {
	Parent = ptr;
}

template<class T>
inline ParentInstance::operator T*() const {
	return static_cast<T*>(Parent);
}

inline void ParentInstance::operator=(Instance* ptr) {
	if (This) {
		This->SetParent(ptr);
	}
}

// Create or get root object. It always a default Instance named "Root"
inline Instance* GetRoot() {
	static Instance* root = nullptr;
	if (!root) {
		root = Instance::New(nullptr);
		root->Name = "Root";
	}
	return root;
}

inline Instance* getAncestorWhichParentIsScrollFrame(Instance* ptr) {
	if (!SIMPLEUI_CONTEXT::changedParentThisFrame) return ptr->AncestorScrollFrame;

	while (ptr->Parent != nullptr) {
		if (ptr->Parent->Class == SCROLLFRAME) {
			ptr->AncestorScrollFrame = ptr;
			return ptr;
		}
		ptr = ptr->Parent;
	}

	ptr->AncestorScrollFrame = nullptr;

	return nullptr;
}

inline bool Is2DInheritor(InstanceType type) {
	if (type == INSTANCE or
		type == LINEEX or
		type == STRING_VALUE or
		type == BOOL_VALUE or
		type == VECTOR2_VALUE or
		type == INT_VALUE or
		type == FLOAT_VALUE or
		type == OBJECT_VALUE or
		type == ADDRESS_VALUE or
		type == COLOR_VALUE or
		type == FOLDER
		) {
		return false;
	}

	return true;
}

inline bool Is2DInheritor(Instance* obj) {
	return Is2DInheritor(obj->Class);
}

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
		i->basicCloneOperation(const_cast<StringValue*>(this));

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
		i->basicCloneOperation(const_cast<ObjectValue*>(this));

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
		i->basicCloneOperation(const_cast<AddressValue*>(this));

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
		i->basicCloneOperation(const_cast<BoolValue*>(this));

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
		i->basicCloneOperation(const_cast<IntValue*>(this));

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
		i->basicCloneOperation(const_cast<FloatValue*>(this));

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
	Vector2 Value = { 0,0 };

	Vector2Value* Clone() const {
		Vector2Value* i = new Vector2Value(*this);
		i->basicCloneOperation(const_cast<Vector2Value*>(this));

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
	Color Value = { 255,255,255,255 };

	ColorValue* Clone() const {
		ColorValue* i = new ColorValue(*this);
		i->basicCloneOperation(const_cast<ColorValue*>(this));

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
		i->basicCloneOperation(const_cast<Folder*>(this));

		return i;
	}

	static Folder* New(Instance* parent = nullptr) {
		Folder* i = new Folder(parent);
		return i;
	}
};

inline Vector2 getCanvasRealPos(Object2D*);
inline Vector2 getObject2DRS(Instance*);
inline Vector2 getObject2DRP(Instance*);

inline void FlushRectanglesBatch();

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

namespace RectGPU {
	constexpr int MaxQuads = 65536;
	constexpr int RingMultiplier = 4;
	constexpr int RingCapacity = MaxQuads * RingMultiplier;

	inline GLuint vao = 0;
	inline GLuint cornersVbo = 0;
	inline GLuint vbo = 0;
	inline GLuint ebo = 0;
	#ifndef GLES30
		inline GLuint clipSsbo = 0;
		inline size_t clipSsboCapacity = 0;
	#else
		inline GLuint clipTex = 0;
		inline int clipTexHeight = 0;
	#endif
	inline int vboCursor = 0;
	inline std::vector<RectInstance> insts;
	inline GLuint gradientAtlasId = 0;

	inline void Init() {
		float corners[8] = { 0, 0, 0, 1, 1, 1, 1, 0 };
		unsigned short idx[6] = { 0, 1, 3, 1, 2, 3 };

		#ifndef GLES30
			glCreateVertexArrays(1, &vao);

			glCreateBuffers(1, &cornersVbo);
			glNamedBufferStorage(cornersVbo, sizeof(corners), corners, 0);

			glCreateBuffers(1, &ebo);
			glNamedBufferStorage(ebo, sizeof(idx), idx, 0);

			glCreateBuffers(1, &vbo);
			glNamedBufferStorage(vbo, (GLsizeiptr)RingCapacity * sizeof(RectInstance), nullptr, GL_DYNAMIC_STORAGE_BIT);

			glCreateBuffers(1, &clipSsbo);

			glVertexArrayVertexBuffer(vao, 0, cornersVbo, 0, 2 * sizeof(float));
			glVertexArrayVertexBuffer(vao, 1, vbo, 0, sizeof(RectInstance));
			glVertexArrayElementBuffer(vao, ebo);

			glEnableVertexArrayAttrib(vao, 0);
			glVertexArrayAttribFormat(vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
			glVertexArrayAttribBinding(vao, 0, 0);

			struct Attr { GLuint loc; GLint size; GLenum type; GLboolean norm; GLuint offset; };
			const Attr attrs[] = {
				{ 6, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, x) },
				{ 7, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, ox) },
				{ 8, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, dx) },
				{ 9, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, u0) },
				{ 10, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, r) },
				{ 11, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, br) },
				{ 12, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, inset) },
				{ 13, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, clip) },
				{ 14, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, shape) },
				{ 1, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gu0) },
				{ 2, 2, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gradRot) },
			};
			for (const Attr& a : attrs) {
				glEnableVertexArrayAttrib(vao, a.loc);
				glVertexArrayAttribFormat(vao, a.loc, a.size, a.type, a.norm, a.offset);
				glVertexArrayAttribBinding(vao, a.loc, 1);
			}
			glVertexArrayBindingDivisor(vao, 1, 1);
		#else
			glGenVertexArrays(1, &vao);
			glBindVertexArray(vao);

			glGenBuffers(1, &cornersVbo);
			glBindBuffer(GL_ARRAY_BUFFER, cornersVbo);
			glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
			glEnableVertexAttribArray(0);
			glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (const void*)0);

			glGenBuffers(1, &ebo);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

			glGenBuffers(1, &vbo);
			glBindBuffer(GL_ARRAY_BUFFER, vbo);
			glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)RingCapacity * sizeof(RectInstance), nullptr, GL_DYNAMIC_DRAW);

			struct Attr { GLuint loc; GLint size; GLenum type; GLboolean norm; GLuint offset; };
			const Attr attrs[] = {
				{ 6, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, x) },
				{ 7, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, ox) },
				{ 8, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, dx) },
				{ 9, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, u0) },
				{ 10, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, r) },
				{ 11, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLuint)offsetof(RectInstance, br) },
				{ 12, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, inset) },
				{ 13, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, clip) },
				{ 14, 1, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, shape) },
				{ 1, 4, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gu0) },
				{ 2, 2, GL_FLOAT, GL_FALSE, (GLuint)offsetof(RectInstance, gradRot) },
			};
			for (const Attr& a : attrs) {
				glEnableVertexAttribArray(a.loc);
				glVertexAttribPointer(a.loc, a.size, a.type, a.norm, sizeof(RectInstance), (const void*)(uintptr_t)a.offset);
				glVertexAttribDivisor(a.loc, 1);
			}

			glBindVertexArray(0);
			glBindBuffer(GL_ARRAY_BUFFER, 0);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

			glGenTextures(1, &clipTex);
			glBindTexture(GL_TEXTURE_2D, clipTex);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glBindTexture(GL_TEXTURE_2D, 0);
		#endif
	}

	inline void UploadClips(const void* data, size_t bytes) {
		if (bytes == 0) return;
		#ifndef GLES30
			if (bytes > clipSsboCapacity) {
				clipSsboCapacity = std::max(bytes, clipSsboCapacity * 2);
				glNamedBufferData(clipSsbo, (GLsizeiptr)clipSsboCapacity, nullptr, GL_DYNAMIC_DRAW);
			}
			glNamedBufferSubData(clipSsbo, 0, (GLsizeiptr)bytes, data);
			glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, clipSsbo);
		#else
			int vec4Count = (int)(bytes / (4 * sizeof(float)));
			int rows = (vec4Count + 1023) / 1024;

			glActiveTexture(GL_TEXTURE2);
			glBindTexture(GL_TEXTURE_2D, clipTex);

			if (rows > clipTexHeight) {
				clipTexHeight = std::max(rows, clipTexHeight * 2);
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 1024, clipTexHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
			}

			int fullRows = vec4Count / 1024;
			int rem = vec4Count & 1023;
			const float* ptr = (const float*)data;

			if (fullRows > 0) {
				glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1024, fullRows, GL_RGBA, GL_FLOAT, ptr);
			}
			if (rem > 0) {
				glTexSubImage2D(GL_TEXTURE_2D, 0, 0, fullRows, rem, 1, GL_RGBA, GL_FLOAT, ptr + fullRows * 1024 * 4);
			}
		#endif
	}

	inline SIMPLEUI_CORE::Matrix Mul(const SIMPLEUI_CORE::Matrix& l, const SIMPLEUI_CORE::Matrix& r) {
		SIMPLEUI_CORE::Matrix out;
		const float* a = &l.m0;
		const float* b = &r.m0;
		float* o = &out.m0;
		for (int i = 0; i < 4; i++) {
			for (int j = 0; j < 4; j++) {
				o[4 * i + j] = a[4 * i] * b[j] + a[4 * i + 1] * b[4 + j] + a[4 * i + 2] * b[8 + j] + a[4 * i + 3] * b[12 + j];
			}
		}
		return out;
	}

	struct QuadTex {
		Rectangle dest = { 0, 0, 0, 0 };
		float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		float use = 0;
	};

	inline void PushInstance(Vector2 pos, Vector2 size, float roundness, float thickness, float inset, Color fill, Color border, float rotation, Vector2 origin, const QuadTex& t, float clip, float shape = 0, const QuadTex& grad = {}, float gradRotation = 0) {
		float z = floorf(thickness) + std::clamp(roundness, 0.0f, 1.0f) * 0.99f;
		float dw = t.use > 0.5f ? t.dest.width : 0.0f;
		insts.emplace_back(
			pos.x, pos.y, size.x, size.y,
			origin.x, origin.y, rotation * DEG2RAD, z,
			t.dest.x, t.dest.y, dw, t.dest.height,
			t.u0, t.v0, t.u1, t.v1,
			fill.r, fill.g, fill.b, fill.a,
			border.r, border.g, border.b, border.a,
			inset,
			clip,
			shape,
			grad.u0, grad.v0, grad.u1, grad.v1,
			gradRotation * DEG2RAD,
			grad.use > 0.5f ? 1.0f : 0.0f
		);
	}

	inline void Invalidate() {
		vao = 0;
		cornersVbo = 0;
		vbo = 0;
		ebo = 0;
		vboCursor = 0;
		gradientAtlasId = 0;
		#ifndef GLES30
			clipSsbo = 0;
			clipSsboCapacity = 0;
		#else
			clipTex = 0;
			clipTexHeight = 0;
		#endif
	}
}

inline void DrawRoundRectBatch(const RoundRectData& r) {
    SIMPLEUI_CONTEXT::CurrentCustomShader = SIMPLEUI_CONTEXT::RectangleRoundnessShader;
    if (r.Texture.id) {
        auto& cur = SIMPLEUI_CONTEXT::CurrentBatchTexture;
        if (cur and cur != r.Texture.id) FlushRectanglesBatch();
        cur = r.Texture.id;
    }

    RectGPU::QuadTex qt{};
    if (r.Texture.id) {
        Rectangle s = r.Source;
        if (s.width < 0) s.x -= s.width;
        if (s.height < 0) s.y -= s.height;
        float tw = (float)r.Texture.width;
        float th = (float)r.Texture.height;
        qt.dest = r.Destination;
        qt.u0 = s.x / tw;
        qt.v0 = s.y / th;
        qt.u1 = (s.x + s.width) / tw;
        qt.v1 = (s.y + s.height) / th;
        qt.use = 1.0f;
    }

    unsigned char fillA = (unsigned char)(r.Color.a * (1 - r.Transparency));
    unsigned char borderA = (unsigned char)(r.BorderColor.a * (1 - r.BorderTransparency));
    bool hasBorder = r.BorderThickness > 0 and borderA;
    if (!fillA and !hasBorder) return;

    float off = 0.0f;
    if (hasBorder) {
        float k = (r.borderType == BorderPlacement::BORDER_INNER) ? 0.0f : ((r.borderType == BorderPlacement::BORDER_MIDDLE) ? 0.5f : 1.0f);
        off = std::roundf(r.BorderThickness * k);
    }

    RectGPU::QuadTex gq{};
    if (r.GradientIndex != -1) {
        auto it = SIMPLEUI_CONTEXT::Gradients.find(r.GradientIndex);
        if (it != SIMPLEUI_CONTEXT::Gradients.end()) {
            const AtlasTexture& g = it->second->texture();
            if (g.id) {
				GLuint atlasId = g.currentAtlas->texture().id;
				auto& curG = SIMPLEUI_CONTEXT::CurrentBatchGradientAtlas;
				if (curG and curG != atlasId) FlushRectanglesBatch();
				curG = atlasId;
				RectGPU::gradientAtlasId = atlasId;

                float aw = (float)g.currentAtlas->texture().width;
                float ah = (float)g.currentAtlas->texture().height;
                gq.u0 = (g.position.x + 0.5f) / aw;
                gq.u1 = (g.position.x + g.size.x - 0.5f) / aw;
                gq.v0 = (g.position.y + 0.5f) / ah;
                gq.v1 = (g.position.y + g.size.y - 0.5f) / ah;
                gq.use = 1.0f;
            }
        }
    }

    RectGPU::PushInstance(
        { r.Pos.x - off, r.Pos.y - off },
        { r.Size.x + off * 2, r.Size.y + off * 2 },
        r.Roundness, hasBorder ? (float)r.BorderThickness : 0.0f, off,
        { r.Color.r, r.Color.g, r.Color.b, fillA },
        { r.BorderColor.r, r.BorderColor.g, r.BorderColor.b, borderA },
        r.Rotation, { r.Origin.x + off, r.Origin.y + off }, qt,
        ((SIMPLEUI_CONTEXT::clipping and !SIMPLEUI_CONTEXT::clipStack.empty()) ? SIMPLEUI_CONTEXT::clipStack.back() : -1),
        r.BackgroundShape,
        gq,
        r.GradientRotation
    );
}

inline void FlushRectanglesBatch() {
	auto& v = RectGPU::insts;
	if (v.empty()) return;

	#ifdef SIMPLEUI_MOBILE
		if (SIMPLEUI_CORE::g.inBackground) {
			v.clear();
			return;
		}

		if (!RectGPU::vao) RectGPU::Init();
	#endif

	static Shader shader = GetShader(SIMPLEUI_CONTEXT::RectangleRoundnessShader);
	static int mvpLoc = -1, diffuseLoc = -1;
	static bool locsReady = false;

	if (SIMPLEUI_CONTEXT::UpdateStaticShader) {
		shader = GetShader(SIMPLEUI_CONTEXT::RectangleRoundnessShader);
		locsReady = false;
	}

	if (!RectGPU::vao) RectGPU::Init();

	glUseProgram(shader.id);

	if (!locsReady) {
		mvpLoc = glGetUniformLocation(shader.id, "mvp");
		diffuseLoc = glGetUniformLocation(shader.id, "colDiffuse");
#ifdef GLES30
		int tex0Loc = glGetUniformLocation(shader.id, "texture0");
		int gradLoc = glGetUniformLocation(shader.id, "gradientTex");
		int clipLoc = glGetUniformLocation(shader.id, "clipTex");
		if (tex0Loc >= 0) glUniform1i(tex0Loc, 0);
		if (gradLoc >= 0) glUniform1i(gradLoc, 1);
		if (clipLoc >= 0) glUniform1i(clipLoc, 2);
#endif
		locsReady = true;
	}
	SIMPLEUI_CONTEXT::UpdateStaticShader = false;

	if (!SIMPLEUI_CONTEXT::clips.empty()) {
		size_t bytes = SIMPLEUI_CONTEXT::clips.size() * sizeof(SIMPLEUI_CONTEXT::clips[0]);
		RectGPU::UploadClips(SIMPLEUI_CONTEXT::clips.data(), bytes);
	}

	GLuint texId = SIMPLEUI_CONTEXT::CurrentBatchTexture ? SIMPLEUI_CONTEXT::CurrentBatchTexture : SIMPLEUI_CORE::g.white.id;
	GLuint gradId = RectGPU::gradientAtlasId ? RectGPU::gradientAtlasId : SIMPLEUI_CORE::g.white.id;

#ifndef GLES30
	glProgramUniformMatrix4fv(shader.id, mvpLoc, 1, GL_FALSE, SIMPLEUI_CORE::g.mvp);
	if (diffuseLoc >= 0) glProgramUniform4f(shader.id, diffuseLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	glBindTextureUnit(0, texId);
	glBindTextureUnit(1, gradId);

	glBindVertexArray(RectGPU::vao);

	size_t done = 0;
	while (done < v.size()) {
		int n = (int)std::min<size_t>(RectGPU::MaxQuads, v.size() - done);
		if (RectGPU::vboCursor + n > RectGPU::RingCapacity) RectGPU::vboCursor = 0;

		glNamedBufferSubData(RectGPU::vbo, (GLintptr)RectGPU::vboCursor * sizeof(RectInstance), (GLsizeiptr)n * sizeof(RectInstance), v.data() + done);
		glDrawElementsInstancedBaseInstance(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, n, (GLuint)RectGPU::vboCursor);

		RectGPU::vboCursor += n;
		done += n;
	}

	glBindVertexArray(0);
#else
	glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, SIMPLEUI_CORE::g.mvp);
	if (diffuseLoc >= 0) glUniform4f(diffuseLoc, 1.0f, 1.0f, 1.0f, 1.0f);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texId);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, gradId);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, RectGPU::clipTex);

	glBindVertexArray(RectGPU::vao);
	glBindBuffer(GL_ARRAY_BUFFER, RectGPU::vbo);

	size_t done = 0;
	while (done < v.size()) {
		int n = (int)std::min<size_t>(RectGPU::MaxQuads, v.size() - done);

		glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)RectGPU::MaxQuads * sizeof(RectInstance), nullptr, GL_DYNAMIC_DRAW);
		glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)n * sizeof(RectInstance), v.data() + done);
		glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr, n);

		done += n;
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glActiveTexture(GL_TEXTURE0);
#endif

	v.clear();
	SIMPLEUI_CONTEXT::CurrentBatchTexture = 0;
	SIMPLEUI_CONTEXT::CurrentBatchGradientAtlas = 0;
	RectGPU::gradientAtlasId = 0;
}

class Object2D : public Instance {
	friend inline void DrawFrame(Instance*);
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

	void SameUpdate() override {
		if (Active != lastActive or lastZIndex != ZIndex) {
			lastActive = Active;
			lastZIndex = ZIndex;

			if (Parent) {
				Parent->updateChildrenZIndex = true;
			}
		}

		childsAddedInFrame.clear();
		childsRemovedInFrame.clear();

		ClipIndex = SIMPLEUI_CONTEXT::clipStack.empty() ? -1 : SIMPLEUI_CONTEXT::clipStack.back();
	}

	void updateRealObject2Dsize() {
		float accScaleX = Size.x;
		float accScaleY = Size.y;
		float accOffsetX = std::roundf(SizeOffset.x);
		float accOffsetY = std::roundf(SizeOffset.y);

		Instance* current = Parent;
		Vector2 baseSizePx = {
			std::roundf(static_cast<float>(SIMPLEUI_CONTEXT::winWidth)),
			std::roundf(static_cast<float>(SIMPLEUI_CONTEXT::winHeight))
		};

		while (current) {
			if (!Is2DInheritor(current->Class)) {
				current = current->Parent;
				continue;
			}

			Object2D* parent2D = static_cast<Object2D*>(current);

			if (parent2D->__ParentObject) {
				break;
			}

			if (parent2D->lastFrameUpdatedRealProps == SIMPLEUI_CONTEXT::framesSinceStart) {
				baseSizePx = {
					std::roundf(parent2D->RealSize.x),
					std::roundf(parent2D->RealSize.y)
				};
				break;
			}

			accOffsetX = std::roundf(std::roundf(parent2D->SizeOffset.x * accScaleX) + accOffsetX);
			accOffsetY = std::roundf(std::roundf(parent2D->SizeOffset.y * accScaleY) + accOffsetY);
			accScaleX *= parent2D->Size.x;
			accScaleY *= parent2D->Size.y;

			current = parent2D->Parent;
		}

		RealSize = {
			std::roundf(baseSizePx.x * accScaleX + accOffsetX),
			std::roundf(baseSizePx.y * accScaleY + accOffsetY)
		};
	}

	void updateRealObject2Dposition() {
		Vector2 mySizePx = {
			std::roundf(RealSize.x),
			std::roundf(RealSize.y)
		};

		Vector2 myOriginPx = {
			std::roundf(mySizePx.x * Origin.x + OriginOffset.x),
			std::roundf(mySizePx.y * Origin.y + OriginOffset.y)
		};

		Vector2 trackedPoint = myOriginPx;
		float totalRot = Rotation;

		Object2D* child = this;
		Instance* curr = Parent;

		while (curr) {
			if (!Is2DInheritor(curr)) {
				curr = curr->Parent;
				continue;
			}

			Object2D* parent = static_cast<Object2D*>(curr);

			Vector2 parentSizePx = {
				std::roundf(parent->RealSize.x),
				std::roundf(parent->RealSize.y)
			};

			Vector2 childSizePx = {
				std::roundf(child->RealSize.x),
				std::roundf(child->RealSize.y)
			};

			Vector2 childAnchorPx = {
				std::roundf(childSizePx.x * child->AnchorPosition.x + child->AnchorPositionOffset.x),
				std::roundf(childSizePx.y * child->AnchorPosition.y + child->AnchorPositionOffset.y)
			};

			Vector2 childLocalTopLeft = {
				std::roundf(parentSizePx.x * child->Position.x + child->PositionOffset.x - childAnchorPx.x),
				std::roundf(parentSizePx.y * child->Position.y + child->PositionOffset.y - childAnchorPx.y)
			};

			if (parent->Class == SCROLLFRAME) {
				Vector2 canvasPx = getCanvasRealPos(parent);
				childLocalTopLeft.x = std::roundf(childLocalTopLeft.x - std::roundf(canvasPx.x));
				childLocalTopLeft.y = std::roundf(childLocalTopLeft.y - std::roundf(canvasPx.y));
			}

			Vector2 pointInParent = {
				std::roundf(childLocalTopLeft.x + trackedPoint.x),
				std::roundf(childLocalTopLeft.y + trackedPoint.y)
			};

			Vector2 parentOriginPx = {
				std::roundf(parentSizePx.x * parent->Origin.x + parent->OriginOffset.x),
				std::roundf(parentSizePx.y * parent->Origin.y + parent->OriginOffset.y)
			};

			float dx = std::roundf(pointInParent.x - parentOriginPx.x);
			float dy = std::roundf(pointInParent.y - parentOriginPx.y);

			if (parent->lastFrameUpdatedRealProps == SIMPLEUI_CONTEXT::framesSinceStart) {
				float cosA = 1.0f;
				float sinA = 0.0f;
				if (parent->RealRotation != 0.0f) {
					float rad = parent->RealRotation * (3.1415926535f / 180.0f);
					cosA = std::cos(rad);
					sinA = std::sin(rad);
				}
				float rotX = std::roundf(dx * cosA - dy * sinA);
				float rotY = std::roundf(dx * sinA + dy * cosA);

				Vector2 worldOrigin = {
					std::roundf(std::roundf(parent->RealPos.x) + parentOriginPx.x + rotX),
					std::roundf(std::roundf(parent->RealPos.y) + parentOriginPx.y + rotY)
				};

				RealPos = {
					std::roundf(worldOrigin.x - myOriginPx.x),
					std::roundf(worldOrigin.y - myOriginPx.y)
				};
				RealRotation = totalRot + parent->RealRotation;
				return;
			}

			float cosA = 1.0f;
			float sinA = 0.0f;
			if (parent->Rotation != 0.0f) {
				float rad = parent->Rotation * (3.1415926535f / 180.0f);
				cosA = std::cos(rad);
				sinA = std::sin(rad);
			}

			float rotX = std::roundf(dx * cosA - dy * sinA);
			float rotY = std::roundf(dx * sinA + dy * cosA);

			trackedPoint = {
				std::roundf(parentOriginPx.x + rotX),
				std::roundf(parentOriginPx.y + rotY)
			};

			totalRot += parent->Rotation;

			child = parent;
			curr = curr->Parent;
		}

		Vector2 rootSizePx = {
			std::roundf(static_cast<float>(SIMPLEUI_CONTEXT::winWidth)),
			std::roundf(static_cast<float>(SIMPLEUI_CONTEXT::winHeight))
		};

		Vector2 childSizePx = {
			std::roundf(child->RealSize.x),
			std::roundf(child->RealSize.y)
		};

		Vector2 childAnchorPx = {
			std::roundf(childSizePx.x * child->AnchorPosition.x + child->AnchorPositionOffset.x),
			std::roundf(childSizePx.y * child->AnchorPosition.y + child->AnchorPositionOffset.y)
		};

		Vector2 rootTopLeft = {
			std::roundf(rootSizePx.x * child->Position.x + child->PositionOffset.x - childAnchorPx.x),
			std::roundf(rootSizePx.y * child->Position.y + child->PositionOffset.y - childAnchorPx.y)
		};

		Vector2 worldOrigin = {
			std::roundf(rootTopLeft.x + trackedPoint.x),
			std::roundf(rootTopLeft.y + trackedPoint.y)
		};

		RealPos = {
			std::roundf(worldOrigin.x - myOriginPx.x),
			std::roundf(worldOrigin.y - myOriginPx.y)
		};
		RealRotation = totalRot;
	}

	bool EECenterAllowed() {
		return 
		(EnterEventCondition == SUI_EEC::EEC_DEFAULT ? this == SIMPLEUI_CONTEXT::higherObject :
			(EnterEventCondition == SUI_EEC::EEC_EVERY_ENTER ? true :
				EnterEventCondition == SUI_EEC::EEC_IF_DESCENDANT_HIGHER ? 
				(
					(SIMPLEUI_CONTEXT::higherObject == this and SIMPLEUI_CONTEXT::higherObject != nullptr) or (SIMPLEUI_CONTEXT::higherObject and SIMPLEUI_CONTEXT::higherObject != this and SIMPLEUI_CONTEXT::higherObject->IsDescendantOf(this))
				) : false)
			);
	}

	void EventHandler() override;
	void PosOrSizeChanged();
	void updateAncestorWhichParentIsScroll();

	// Updating parent pointer in SpecialVector2 (after cloning)
	void UpdateAllVectorPointers() {
		PositionOffset.parentalObj = this;
		AnchorPositionOffset.parentalObj = this;
		Position.parentalObj = this;
		AnchorPosition.parentalObj = this;
		Size.parentalObj = this;
		SizeOffset.parentalObj = this;
	}

	int ClipIndex = -1;

	inline bool PointInClipChain(int idx, Vector2 p) {
		while (idx >= 0) {
			const SIMPLEUI_CONTEXT::ClipDesc& d = SIMPLEUI_CONTEXT::clips[idx];
			float dx = p.x - d.cx;
			float dy = p.y - d.cy;
			float lx = fabsf(dx * d.cosA + dy * d.sinA);
			float ly = fabsf(-dx * d.sinA + dy * d.cosA);
			if (lx > d.hw or ly > d.hh) return false;
			if (d.radius > 0.0f) {
				float qx = lx - (d.hw - d.radius);
				float qy = ly - (d.hh - d.radius);
				if (qx > 0.0f and qy > 0.0f and qx * qx + qy * qy > d.radius * d.radius) return false;
			}
			idx = (int)d.parent;
		}
		return true;
	}

	Object2D(bool a) : Instance(a) {
		Name = DefaultName;
		Class = DefaultClass;

		updateAncestorWhichParentIsScroll();
	};

	Object2D(Instance* p) : Instance(p) {
		Name = DefaultName;
		Class = DefaultClass;

		updateAncestorWhichParentIsScroll();
	}

	Object2D() = delete;
	~Object2D() override = default;
public:
	void VectorChanged() {
		PosOrSizeChanged();
	}

	Vector2 RealSize{}; // Absolute size in pixels (not for changing from somewhere)
	Vector2 RealPos{}; // Absolute position in pixels (not for changing from somewhere)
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
	Color BackgroundColor = { 255,255,255,255 };
	bool Visible = true;

	float Roundness = 0.0f;

	short BorderThickness{};
	float BorderTransparency{};
	Color BorderColor{};
	BorderPlacement BorderType = BorderPlacement::BORDER_INNER;

	bool ClipDescendants = false;

	int ZIndex = 0;
	bool Active = false;

	int BackgroundShape = 0; // 0 default builtin shape. change it to use your shapes (describe custom shape in SIMPLEUI_CONTEXT::RectangleRoundnessShaderFragmentBytes on ~400 line in simpleUI.h)

	int BackgroundGradientIndex = -1; // Index of GradientData which contains color and transparency sequences
	int BackgroundGradientRotation = 0;

	Vector2 GetMousePosition() {
		Vector2 mousePos = SIMPLEUI_CONTEXT::mousePosition;
		return { (mousePos.x - RealPos.x) / RealSize.x, (mousePos.y - RealPos.y) / RealSize.y };
	}

	// Get bounds of background (Requires calculated size and position)
	Rectangle GetRotatedBounds() {
		Vector2 pos = RealPos;
		Vector2 size = RealSize;
		if (RealRotation == 0.0f) return { pos.x, pos.y, size.x, size.y };

		float sn = sinf(RealRotation * DEG2RAD);
		float cs = cosf(RealRotation * DEG2RAD);
		float ox = pos.x + Origin.x * size.x + OriginOffset.x;
		float oy = pos.y + Origin.y * size.y + OriginOffset.y;

		float xs[4] = { pos.x, pos.x + size.x, pos.x + size.x, pos.x };
		float ys[4] = { pos.y, pos.y, pos.y + size.y, pos.y + size.y };

		float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;

		for (int i = 0; i < 4; i++) {
			float dx = xs[i] - ox;
			float dy = ys[i] - oy;
			float rx = ox + dx * cs - dy * sn;
			float ry = oy + dx * sn + dy * cs;
			minX = std::min(minX, rx);
			maxX = std::max(maxX, rx);
			minY = std::min(minY, ry);
			maxY = std::max(maxY, ry);
		}

		return { minX, minY, maxX - minX, maxY - minY };
	}

	virtual void Draw() {
		if (!Visible) return;
		if (BackgroundTransparency >= 1.0f and (BorderThickness == 0 or BorderTransparency >= 1.0f)) return;

		float bt = (float)BorderThickness;
		if (RealRotation == 0.0f) {
			if (RealPos.x + RealSize.x + bt < 0 or RealPos.x - bt > SIMPLEUI_CONTEXT::winWidth or RealPos.y + RealSize.y + bt < 0 or RealPos.y - bt > SIMPLEUI_CONTEXT::winHeight) return;
		} else {
			Rectangle b = GetRotatedBounds();
			if (b.x + b.width + bt < 0 or b.x - bt > SIMPLEUI_CONTEXT::winWidth or b.y + b.height + bt < 0 or b.y - bt > SIMPLEUI_CONTEXT::winHeight) return;
		}

		RoundRectData rec = {
			RealPos, RealSize,
			BackgroundColor, BorderColor,
			BackgroundTransparency, Roundness, BorderTransparency,
			BorderThickness,
			RealRotation,
			{Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
		};

		rec.borderType = BorderType;
		rec.BackgroundShape = BackgroundShape;
		rec.GradientIndex = BackgroundGradientIndex;
		rec.GradientRotation = BackgroundGradientRotation;

		DrawRoundRectBatch(rec);
	}

	bool PointInObject(Vector2 pos) {
		if (!SIMPLEUI_CONTEXT::mouseOnWindow) return false;

		if (!PointInClipChain(ClipIndex, pos)) return false;

		float px = pos.x;
		float py = pos.y;

		if (RealRotation != 0.0f) {
			float ox = RealPos.x + Origin.x * RealSize.x + OriginOffset.x;
			float oy = RealPos.y + Origin.y * RealSize.y + OriginOffset.y;
			float sn = sinf(RealRotation * DEG2RAD);
			float cs = cosf(RealRotation * DEG2RAD);
			float dx = pos.x - ox;
			float dy = pos.y - oy;
			px = ox + dx * cs + dy * sn;
			py = oy - dx * sn + dy * cs;
		}

		return px >= RealPos.x and px <= RealPos.x + RealSize.x and
			py >= RealPos.y and py <= RealPos.y + RealSize.y;
	}

	bool MouseEntered = false; // works with MOUSE_ENTER MOUSE_LEAVE events only

	void Update(bool posOrSizeChanged) override {
		if (lastUpdateFrame == SIMPLEUI_CONTEXT::framesSinceStart) return;
		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart;

		if (lastVisible != Visible) {
			SIMPLEUI_CONTEXT::sceneDirty = true;
			lastVisible = Visible;
		}

		if (!Visible) {
			if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true;
			return;
		}

		EventHandler();
		if (SIMPLEUI_CONTEXT::deletedObjectsByID[UniqueID]) return;

		SameUpdate();

		if (updateChildrenZIndex) {
			UpdateChildren(this);
		}

		bool dirty = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;

		if (dirty) {
			lastRotation = Rotation;
			updateRealObject2Dsize();
			updateRealObject2Dposition();
			lastFrameUpdatedRealProps = SIMPLEUI_CONTEXT::framesSinceStart;
		}

		Draw();

		bool tempRes = dirty;
		posOrSizeChangedResult = false;
		updateWhenWillBeVisible = false;

		bool c = ClipDescendants;

		if (c) {
			SIMPLEUI_CONTEXT::ClipData clip = {
				RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
				Roundness, RealRotation, 
				{Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
			};

			SIMPLEUI_CONTEXT::PushClip(clip);
		}
		for (int i = 0; i < Children.size(); i++) {
			Instance* child = Children[i];
			child->Update(tempRes);
		}

		if (c) SIMPLEUI_CONTEXT::PopClip();
	}

	Object2D* Clone() const override {
		Object2D* i = new Object2D(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;

		i->basicCloneOperation(const_cast<Object2D*>(this));

		return i;
	}

	static Object2D* New(Instance* parent = nullptr) {
		Object2D* i = new Object2D(parent);
		return i;
	}
};

inline void updateObject2DVector(Object2D* o) {
	o->VectorChanged();
}

class LineEx : public Instance { // it cannot contain Object2D inheritors inside itself  |  only necessary for drawing lines  | Unstable
	constexpr static const char* DefaultName = "LineEx";
	constexpr static InstanceType DefaultClass = LINEEX;

	std::pair<Vector2, Vector2> getRealObject2Dposition() {
		Vector2 pos1 = { Position1.x, Position1.y };
		Vector2 pos2 = { Position2.x, Position2.y };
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

			Vector2 parentPos = {
				obj->Position.x - obj->AnchorPosition.x * obj->Size.x,
				obj->Position.y - obj->AnchorPosition.y * obj->Size.y
			};

			if (obj->Class == SCROLLFRAME) {
				Vector2 CanvasPosition = getCanvasRealPos(obj);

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

		return { {pos1.x * SIMPLEUI_CONTEXT::winWidth, pos1.y * SIMPLEUI_CONTEXT::winHeight}, {pos2.x * SIMPLEUI_CONTEXT::winWidth, pos2.y * SIMPLEUI_CONTEXT::winHeight} };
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
	Vector2 Position1{};
	Vector2 Position2{};
	Color LineColor{};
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
		if (lastUpdateFrame == SIMPLEUI_CONTEXT::framesSinceStart) return;
		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart;

		EventHandler();
		if (SIMPLEUI_CONTEXT::deletedObjectsByID[UniqueID]) return;
		Draw();
	}

	LineEx* Clone() const override {
		LineEx* i = new LineEx(*this);

		i->basicCloneOperation(const_cast<LineEx*>(this));

		return i;
	}

	static LineEx* New(Instance* parent = nullptr) {
		LineEx* i = new LineEx(parent);
		return i;
	}
};

inline void UpdateChildren(Instance* parent) {
	if (!parent) return;
	parent->updateChildrenZIndex = false;
	std::stable_sort(parent->Children.mbegin(), parent->Children.mend(), [](Instance* a, Instance* b) {
		int zA = 0;
		int zB = 0;

		if (Is2DInheritor(a->Class)) {
			zA = static_cast<Object2D*>(a)->ZIndex;
		}

		if (Is2DInheritor(b->Class)) {
			zB = static_cast<Object2D*>(b)->ZIndex;
		}

		return zA < zB;
	});
}

inline FT_TextManagement::FT_Font& getFont(int index) {
	if (index < 0 or index >= FT_TextManagement::Fonts.size()) index = 0;
	return FT_TextManagement::Fonts[index];
}

inline int getFontIndex(const std::string& name) {
	auto it = FT_TextManagement::FontsIndexes.find(name);
	if (it != FT_TextManagement::FontsIndexes.end())
		return it->second;

	return FT_TextManagement::FontsIndexes.find(SIMPLEUI_CONTEXT::BASIC_FONT_NAME)->second;
}

class ScrollFrame : public Object2D {
	friend inline void Instance::DeleteAllChildren();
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

	void sortSector(ScrollSector* s) {
		std::stable_sort(s->Objects.begin(), s->Objects.end(), [](std::pair<long, Instance*> a, std::pair<long, Instance*> b) {
			int zA = 0;
			int zB = 0;

			if (Is2DInheritor(a.second->Class)) {
				zA = static_cast<Object2D*>(a.second)->ZIndex;
			}

			if (Is2DInheritor(b.second->Class)) {
				zB = static_cast<Object2D*>(b.second)->ZIndex;
			}

			return zA < zB;
		});
	} 

	std::unordered_map<int, std::unordered_map<int, ScrollSector*>> Grid;
	std::unordered_map<long, std::vector<ScrollSector*>> SectorsOnObject;
	std::unordered_map<long, std::array<int, 4>> SectorRectOnObject;

	std::vector<std::pair<long, Instance*>> Tick;
	std::unordered_map<long, Instance*> isTick;
public:
	std::vector<ScrollSector*> sectorsOnView;
private:
	void SectorsAddChild(Instance* child) {
		if (!child) return;

		UpdateSectors(child);

		if (child->HasEvent(TICK)) {
			Tick.push_back({child->UniqueID, child});
			isTick.insert({ child->UniqueID, child });
		}
	}

	void SectorsRemoveChild(long childID) {
		if (childID == -1) return;

		auto it = SectorsOnObject.find(childID);
		if (it != SectorsOnObject.end()) {
			for (ScrollSector* sector : it->second) {
				for (int i = 0; i < sector->Objects.size(); i++) {
					if (sector->Objects[i].first == childID) {
						sector->Objects.erase(sector->Objects.begin() + i);
						break;
					}
				}
			}
			SectorsOnObject.erase(it);
			SectorRectOnObject.erase(childID);
		}

		auto it2 = isTick.find(childID);
		if (it2 != isTick.end()) {
			Instance* ptr = it2->second;
			isTick.erase(it2);
			for (int i = 0; i < Tick.size(); i++) {
				if (Tick[i].second == ptr) {
					Tick.erase(Tick.begin() + i);
					break;
				}
			}
		}
	}

	static void accumulateBounds(Instance* obj, float px, float py, float pw, float ph, float& minX, float& minY, float& maxX, float& maxY) {
		float cx = px;
		float cy = py;
		float cw = pw;
		float ch = ph;

		bool next = true;

		if (Is2DInheritor(obj)) {
			Object2D* o = static_cast<Object2D*>(obj);

			float w = std::roundf(pw * o->Size.x + o->SizeOffset.x);
			float h = std::roundf(ph * o->Size.y + o->SizeOffset.y);

			float ax = std::roundf(w * o->AnchorPosition.x + o->AnchorPositionOffset.x);
			float ay = std::roundf(h * o->AnchorPosition.y + o->AnchorPositionOffset.y);

			float x = px + std::roundf(pw * o->Position.x + o->PositionOffset.x - ax);
			float y = py + std::roundf(ph * o->Position.y + o->PositionOffset.y - ay);

			minX = std::min(minX, x);
			minY = std::min(minY, y);
			maxX = std::max(maxX, x + w);
			maxY = std::max(maxY, y + h);

			cx = x;
			cy = y;
			cw = w;
			ch = h;

			if (o->ClipDescendants) next = false;
		}

		if (next) {
			for (Instance* child : obj->Children) {
				accumulateBounds(child, cx, cy, cw, ch, minX, minY, maxX, maxY);
			}
		}
	}

	bool getSectorRect(Instance* generalObj, std::array<int, 4>& out) const {
		float minX = FLT_MAX;
		float minY = FLT_MAX;
		float maxX = -FLT_MAX;
		float maxY = -FLT_MAX;

		Vector2 base = {
			std::max(RealSize.x, CanvasSize.x * RealSize.x + CanvasSizeOffset.x),
			std::max(RealSize.y, CanvasSize.y * RealSize.y + CanvasSizeOffset.y)
		};
		accumulateBounds(generalObj, 0, 0, base.x, base.y, minX, minY, maxX, maxY);

		if (minX > maxX or minY > maxY) return false;

		out[0] = (int)std::floor(minX / GridSectorSize);
		out[1] = (int)std::floor(maxX / GridSectorSize);
		out[2] = (int)std::floor(minY / GridSectorSize);
		out[3] = (int)std::floor(maxY / GridSectorSize);
		return true;
	}

	void addObjToSector(Instance* obj, int x, int y) {
		ScrollSector* sector = nullptr;
		auto it1 = Grid.find(x);
		bool founded = false;

		if (it1 != Grid.end()) {
			auto it2 = it1->second.find(y);
			if (it2 != it1->second.end()) {
				sector = it2->second;
				founded = true;
			}
		} else {
			Grid[x] = {};
		}

		if (not founded) {
			sector = new ScrollSector();
			sector->X = x;
			sector->Y = y;

			Grid[x][y] = sector;
			sectorsDirty = true;
		}

		sector->Objects.push_back({ obj->UniqueID, obj });
		sector->needSort = true;

		auto it3 = SectorsOnObject.find(obj->UniqueID);

		if (it3 == SectorsOnObject.end()) {
			SectorsOnObject[obj->UniqueID] = { sector };
		} else {
			SectorsOnObject[obj->UniqueID].push_back(sector);
		}
	}
private:
	Vector2 lastFullSize{};
	Vector2 lastCanvasFullPosition{};
	Vector2 lastCanvasPos{};
	bool lastVisible = false;
	bool sectorsDirty = false;

	void checkAndUpdateCurrentSectors(bool force = false) {
		Vector2 fullSize = RealSize;
		Vector2 fullPos = { CanvasPosition.x * RealSize.x + CanvasPositionOffset.x, CanvasPosition.y * RealSize.y + CanvasPositionOffset.y };

		if (force or lastVisible != Visible or SIMPLEUI_CONTEXT::windowSizeChanged or lastFullSize.x != fullSize.x or lastFullSize.y != fullSize.y or
			lastCanvasFullPosition.x != fullPos.x or lastCanvasFullPosition.y != fullPos.y or sectorsDirty) {
			lastFullSize = fullSize;
			lastCanvasFullPosition = fullPos;
			lastVisible = Visible;
			sectorsDirty = false;
			sectorsOnView.clear();
			Vector2 pos = fullPos;
			Vector2 lastpos = { fullPos.x + fullSize.x, fullPos.y + fullSize.y };

			Vector2 start = {
				std::floor(pos.x / GridSectorSize),
				std::floor(pos.y / GridSectorSize)
			};

			Vector2 end = {
				std::ceil(lastpos.x / GridSectorSize),
				std::ceil(lastpos.y / GridSectorSize)
			};

			for (int i = start.x; i <= end.x; i++) {
				for (int j = start.y; j <= end.y; j++) {
					ScrollSector* s = nullptr;
					auto f = Grid.find(i);
					if (f == Grid.end()) {
						continue;
					}

					auto f2 = f->second.find(j);

					if (f2 == f->second.end()) {
						continue;
					} else {
						s = f2->second;
					}

					sectorsOnView.push_back(s);
				}
			}
		}
	}

	std::vector<std::pair<long, Instance*>> toUpdateSectors;

	void secUpd(Instance* child) {
		if (!child) return;

		std::array<int, 4> rect;
		bool hasRect = getSectorRect(child, rect);

		auto checkIt = SectorsOnObject.find(child->UniqueID);
		if (checkIt == SectorsOnObject.end()) {
			checkIt = SectorsOnObject.insert({ child->UniqueID, {} }).first;
		} else {
			auto rc = SectorRectOnObject.find(child->UniqueID);
			if (hasRect and rc != SectorRectOnObject.end() and rc->second == rect) return;

			for (ScrollSector* sector : checkIt->second) {
				for (int i = 0; i < sector->Objects.size(); i++) {
					if (sector->Objects[i].first == child->UniqueID) {
						sector->Objects.erase(sector->Objects.begin() + i);
						break;
					}
				}
			}

			checkIt->second.clear();
		}

		if (!hasRect) {
			SectorRectOnObject.erase(child->UniqueID);
			return;
		}

		SectorRectOnObject[child->UniqueID] = rect;

		for (int i = rect[0]; i <= rect[1]; i++) {
			for (int j = rect[2]; j <= rect[3]; j++) {
				addObjToSector(child, i, j);
			}
		}
	}
protected:
	ScrollFrame(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; EnterEventCondition = EEC_IF_DESCENDANT_HIGHER; Active = true; ClipDescendants = true; };
	ScrollFrame(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; EnterEventCondition = EEC_IF_DESCENDANT_HIGHER; Active = true; ClipDescendants = true; }

	ScrollFrame() = delete;
	~ScrollFrame() override {
		for (auto& _ : Grid) {
			for (auto& [_, s] : _.second) {
				delete s;
			}
		}
	}
public:
	void UpdateSectors(Instance* child) {
		if (child->inSectorQueue) return;
		child->inSectorQueue = true;
		toUpdateSectors.push_back({ child->UniqueID, child });
	}

	void UpdateObjectTickState(Instance* child) {
		auto it = isTick.find(child->UniqueID);
		bool hasTick = child->HasEvent(TICK);

		if (hasTick and it == isTick.end()) {
			isTick.insert({ child->UniqueID, child });
			Tick.push_back({child->UniqueID, child});
		} else if (!hasTick and it != isTick.end()) {
			isTick.erase(it);
			for (int i = 0; i < Tick.size(); i++) {
				if (Tick[i].second == child) {
					Tick.erase(Tick.begin() + i);
					break;
				}
			}
		}
	}

	Vector2 CanvasSize = { 0,0 };
	Vector2 CanvasPosition = { 0,0 };
	Vector2 CanvasSizeOffset = { 0,0 };
	Vector2 CanvasPositionOffset = { 0,0 };
	float ScrollSpeed = 0.25;
	float ScrollSpeedOffset = 0;
	Color SliderColor = { 15,15,15,255 };
	float SliderTransparency = 0.5;
	float SliderRoundness = 1;
	unsigned int SliderSize = 5;
	char Direction = 'Y';
	bool ScrollEnabled = true;
	bool Animated = false;

	void Draw(bool posOrSizeChanged) {
		Object2D::Draw();

		bool tempRes = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;
		lastRotation = Rotation;
		posOrSizeChangedResult = false;
		updateWhenWillBeVisible = false;

		if (ClipDescendants) {
			SIMPLEUI_CONTEXT::ClipData clip = {
				RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
				Roundness, RealRotation, 
				{Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
			};
			
			SIMPLEUI_CONTEXT::PushClip(clip);

			for (auto& [id, ptr] : toUpdateSectors) {
				if (SIMPLEUI_CONTEXT::deletedObjectsByID[id]) continue;
				ptr->inSectorQueue = false;
				if (ptr->Parent != this) continue;
				secUpd(ptr);
			}

			toUpdateSectors.clear();

			checkAndUpdateCurrentSectors();

			for (ScrollSector* s : sectorsOnView) {
				if (s->lastFrameSorted < SIMPLEUI_CONTEXT::framesSinceStart and s->needSort) {
					s->needSort = false;
					s->lastFrameSorted = SIMPLEUI_CONTEXT::framesSinceStart;
					sortSector(s);
				}
				
				for (auto& [id, ptr] : s->Objects) {
					if (SIMPLEUI_CONTEXT::deletedObjectsByID[id]) continue;
					ptr->Update(tempRes);
				}
			}

			for (auto& [id, ptr] : Tick) {
				if (SIMPLEUI_CONTEXT::deletedObjectsByID[id]) continue;
				ptr->Update(tempRes);
			}

			SIMPLEUI_CONTEXT::PopClip();
		} else {
			for (Instance* child : Children) {
				child->Update(tempRes);
			}
		}

		if (SliderTransparency != 1 and SliderSize != 0) {
			if (CanvasSize.y > 1 or CanvasSizeOffset.y > RealSize.y) {
				if (Direction == 'Y' or Direction == 'B') {
					float totalContentHeight = CanvasSizeOffset.y + CanvasSize.y * RealSize.y;
					if (totalContentHeight < RealSize.y) totalContentHeight = RealSize.y;

					float sliderHeight = RealSize.y * (RealSize.y / totalContentHeight);
					if (sliderHeight > RealSize.y) sliderHeight = RealSize.y;

					float maxScrollY = totalContentHeight - RealSize.y;
					float currentScrollY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;

					float sliderY = RealPos.y;
					if (maxScrollY > 0) {
						sliderY += (RealSize.y - sliderHeight) * (currentScrollY / maxScrollY);
					}

					Vector2 firstPoint = { RealPos.x + RealSize.x - SliderSize * 0.6f, sliderY };
					Vector2 secondPoint = { firstPoint.x, sliderY + sliderHeight };
					Vector2 o = {
						Origin.x * RealSize.x + OriginOffset.x,
						Origin.y * RealSize.y + OriginOffset.y
					};
					SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(firstPoint, secondPoint, SliderSize, { SliderColor.r, SliderColor.g, SliderColor.b, (unsigned char)(SliderColor.a * (1 - SliderTransparency)) }, RealPos, o, RealRotation, SliderRoundness);
				}
			}

			if (CanvasSize.x > 1 or CanvasSizeOffset.x > RealSize.x) {
				if (Direction == 'X' or Direction == 'B') {
					float totalContentWidth = CanvasSizeOffset.x + CanvasSize.x * RealSize.x;
					if (totalContentWidth < RealSize.x) totalContentWidth = RealSize.x;

					float sliderWidth = RealSize.x * (RealSize.x / totalContentWidth);
					if (sliderWidth > RealSize.x) sliderWidth = RealSize.x;

					float maxScrollX = totalContentWidth - RealSize.x;
					float currentScrollX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;

					float sliderX = RealPos.x;
					if (maxScrollX > 0) {
						sliderX += (RealSize.x - sliderWidth) * (currentScrollX / maxScrollX);
					}

					Vector2 o = {
						  Origin.x * RealSize.x + OriginOffset.x,
						  Origin.y * RealSize.y + OriginOffset.y
					};

					Vector2 firstPoint = { sliderX, RealPos.y + RealSize.y - SliderSize * 0.6f };
					Vector2 secondPoint = { sliderX + sliderWidth, firstPoint.y };
					SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(firstPoint, secondPoint, SliderSize, { SliderColor.r, SliderColor.g, SliderColor.b, (unsigned char)(SliderColor.a * (1 - SliderTransparency)) }, RealPos, o, RealRotation, SliderRoundness);
				}
			}
		}
	}

	void Update(bool posOrSizeChanged) override {
		if (lastUpdateFrame == SIMPLEUI_CONTEXT::framesSinceStart) return;
		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart;

		if (CanvasSize.x < 0) CanvasSize.x = 0; if (CanvasSize.y < 0) CanvasSize.y = 0;
		if (Direction != 'X' and Direction != 'Y' and Direction != 'B') {
			Direction = 'Y';
		}

		EventHandler();
		if (SIMPLEUI_CONTEXT::deletedObjectsByID[UniqueID]) return;

		if (lastVisible != Visible) {
			SIMPLEUI_CONTEXT::sceneDirty = true;
			lastVisible = Visible;
		}

		if (!Visible) {
			if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true;
			return;
		}

		if (posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation) {
			updateRealObject2Dsize();
			updateRealObject2Dposition();
			lastFrameUpdatedRealProps = SIMPLEUI_CONTEXT::framesSinceStart;

			for (Instance* obj : Children) {
				obj->SetSizePosUpdateFlag();
				UpdateSectors(obj);
			}
		}

		for (auto& [id, ptr] : childsAddedInFrame) {
			if (SIMPLEUI_CONTEXT::deletedObjectsByID[id]) continue;
			SectorsAddChild(ptr);
		}

		for (auto& [id, ptr] : childsRemovedInFrame) {
			SectorsRemoveChild(id);
		}

		SameUpdate();

		if (updateChildrenZIndex) {
			UpdateChildren(this);
		}

		float maxScrollX = std::max(0.0f, (float)(CanvasSize.x * RealSize.x + CanvasSizeOffset.x - RealSize.x));
		float maxScrollY = std::max(0.0f, (float)(CanvasSize.y * RealSize.y + CanvasSizeOffset.y - RealSize.y));

		CanvasPositionOffset.x = std::max(0.0f, (float)CanvasPositionOffset.x);
		CanvasPositionOffset.y = std::max(0.0f, (float)CanvasPositionOffset.y);
		CanvasPosition.x = std::max(0.0f, (float)CanvasPosition.x);
		CanvasPosition.y = std::max(0.0f, (float)CanvasPosition.y);

		float currentScrollX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;
		if (currentScrollX > maxScrollX) {
			CanvasPosition.x = std::floor(maxScrollX / RealSize.x);
			CanvasPositionOffset.x = maxScrollX - (RealSize.x * CanvasPosition.x);
		}

		float currentScrollY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;
		if (currentScrollY > maxScrollY) {
			CanvasPosition.y = std::floor(maxScrollY / RealSize.y);
			CanvasPositionOffset.y = maxScrollY - (RealSize.y * CanvasPosition.y);
		}

		if (ScrollEnabled) {
			Vector2 WheelMove = {GetMouseWheelMoveX(), GetMouseWheelMoveY()};
			if (WheelMove.x != 0 or WheelMove.y != 0) {
				bool entered = false;

				bool enterAllowed = EECenterAllowed();

				if (Visible and ((SIMPLEUI_CONTEXT::higherObject == this and SIMPLEUI_CONTEXT::PreviousHigherObject != this) or enterAllowed)) {
					entered = true;
				}

				bool IsXAble = IsKeyDown(KEY_LEFT_SHIFT);

				if (entered) {
					float dx = WheelMove.x;
					float dy = WheelMove.y;
					if (IsXAble and dx == 0 and Direction != 'Y') { dx = dy; dy = 0; }

					bool isY = dy != 0 and (Direction == 'Y' or Direction == 'B');
					bool isX = dx != 0 and (Direction == 'X' or Direction == 'B');

					if (isY) {
						float currentY = (RealSize.y * CanvasPosition.y) + CanvasPositionOffset.y;
						float totalStep = (RealSize.y * ScrollSpeed) + ScrollSpeedOffset;
						float newTotalY = currentY - (dy * totalStep);

						newTotalY = std::clamp(newTotalY, 0.0f, maxScrollY);

						float newY1 = std::floor(newTotalY / RealSize.y);
						float newY = newTotalY - (RealSize.y * newY1);

						if (Animated) {
							Animate::SafeAnimation::Create(this, &CanvasPositionOffset.y, 0.125f, newY);
							Animate::SafeAnimation::Create(this, &CanvasPosition.y, 0.125f, newY1);
						} else {
							CanvasPositionOffset.y = newY;
							CanvasPosition.y = newY1;
						}
					}
					
					if (isX) {
						float currentX = (RealSize.x * CanvasPosition.x) + CanvasPositionOffset.x;
						float totalStep = (RealSize.x * ScrollSpeed) + ScrollSpeedOffset;
						float newTotalX = currentX - (dx * totalStep);

						newTotalX = std::clamp(newTotalX, 0.0f, maxScrollX);

						float newX1 = std::floor(newTotalX / RealSize.x);
						float newX = newTotalX - (RealSize.x * newX1);

						if (Animated) {
							Animate::SafeAnimation::Create(this, &CanvasPositionOffset.x, 0.125f, newX);
							Animate::SafeAnimation::Create(this, &CanvasPosition.x, 0.125f, newX1);
						} else {
							CanvasPositionOffset.x = newX;
							CanvasPosition.x = newX1;
						}
					}
				}
			}
		}

		bool canvasPosChanged = lastCanvasPos.x == (CanvasPosition.x * RealSize.x + CanvasPositionOffset.x) and
			lastCanvasPos.y == (CanvasPosition.y * RealSize.y + CanvasPositionOffset.y);

		lastCanvasPos = { (CanvasPosition.x * RealSize.x + CanvasPositionOffset.x), (CanvasPosition.y * RealSize.y + CanvasPositionOffset.y) };

		Draw(posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or !canvasPosChanged);
	}

	ScrollFrame* Clone() const override {
		ScrollFrame* i = new ScrollFrame(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;

		i->Grid.clear();
		i->SectorsOnObject.clear();
		i->Tick.clear();
		i->isTick.clear();
		i->sectorsOnView.clear();
		i->toUpdateSectors.clear();
		i->SectorRectOnObject.clear();
		i->lastFullSize.x = -123123;

		i->basicCloneOperation(const_cast<ScrollFrame*>(this));

		return i;
	}

	static ScrollFrame* New(Instance* parent = nullptr) {
		ScrollFrame* i = new ScrollFrame(parent);
		return i;
	}
};

inline void Object2D::updateAncestorWhichParentIsScroll() {
	Instance* scrollChild = ((this->Parent and this->Parent->Class == SCROLLFRAME) ? this : getAncestorWhichParentIsScrollFrame(this));

	if (scrollChild) {
		static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
	}
}

inline Vector2 getCanvasRealPos(Object2D* obj) {
	if (obj->Class == SCROLLFRAME) {
		ScrollFrame* scra = static_cast<ScrollFrame*>(obj);
		return
		{
			scra->CanvasPosition.x * scra->RealSize.x + scra->CanvasPositionOffset.x,
			scra->CanvasPosition.y * scra->RealSize.y + scra->CanvasPositionOffset.y
		};
	}
	return { 0,0 };
}

inline Vector2 getObject2DRS(Instance* sc) {
	if (Is2DInheritor(sc)) {
		Object2D* obj = static_cast<Object2D*>(sc);
		return obj->RealSize;
	}

	return { 0,0 };
}
inline Vector2 getObject2DRP(Instance* sc) {
	if (Is2DInheritor(sc)) {
		Object2D* obj = static_cast<Object2D*>(sc);
		return obj->RealPos;
	}

	return { 0,0 };
}

class TextLabel : public Object2D {
	friend inline void SUI_RenderFrame(Instance*);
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
	bool queued = false;
	AtlasTexture cachedText{};
	std::vector<int> charOffsets;

	Vector2 textSizeOnTexture{};
	Vector2 maxTextureSize{};
	Rectangle whereDrawText{};
	float rasterFont = 0.0f;
	float targetSize = 0;
	float currentScale = 1.0f;
	Vector2 refSize{};
	int lastSpacing = 0;
	TextAnchorEnum lastAnchor = TextAnchorEnum::CENTER;
	Vector2 lastSize = {0,0};
	int lastTextured = false;

	int FontFaceIndex = 0;

	TexturedTextLabelData data{};

	std::vector<Color> GlyphsColor;
	bool lastPerSymbol = false;


	void updateCharOffsets() {
		charOffsets.clear();
		for (int i = 0; i < Text.size();) {
			charOffsets.push_back(i);
			unsigned char c = Text[i];
			if (c < 0x80) i += 1;
			else if ((c & 0xE0) == 0xC0) i += 2;
			else if ((c & 0xF0) == 0xE0) i += 3;
			else if ((c & 0xF8) == 0xF0) i += 4;
			else i += 1;
		}
		charOffsets.push_back(Text.size());
	}

	void rebuildVisibleText() {
		updateCharOffsets();

		if (MaxVisibleSymbols > 0 and MaxVisibleSymbols < (int)charOffsets.size()) {
			if (MaxVisibleRight) {
				size_t idx = charOffsets[std::max(3, (int)(charOffsets.size() - MaxVisibleSymbols)) - 3];
				visibleText = "...";
				visibleText += Text.substr(idx);
			} else {
				size_t idx = charOffsets[std::max(3, MaxVisibleSymbols) - 3];
				visibleText = Text.substr(0, idx);
				visibleText += "...";
			}
		} else {
			visibleText = Text;
		}

		lastPerSymbol = UsePerSymbolColor;
		lastMaxVisible = MaxVisibleSymbols;
		lastMaxVisibleRight = MaxVisibleRight;
		rebuildVisible = false;
		refSize = MeasureTextEx(getFont(FontFaceIndex), visibleText.c_str(), MeasureRefFont, Spacing);
	}

	float rasterTarget() const {
		if (visibleText.empty() or RealSize.x <= 0.0f or RealSize.y <= 0.0f) return 0.0f;
		if (refSize.x <= 0.0f or refSize.y <= 0.0f) return 0.0f;
		float fit = MeasureRefFont * std::min(RealSize.x / refSize.x, RealSize.y / refSize.y);
		if (TextSize > 0) fit = std::min(fit, (float)TextSize);
		return std::clamp(std::floor(fit), (Textured ? MinRasterFont : 1), (Textured ? MaxRasterFont : 1024));
	}

	void updateLayout() {
		if (rasterFont <= 0.0f or textSizeOnTexture.x <= 0.0f or textSizeOnTexture.y <= 0.0f) {
			whereDrawText = {};
			currentScale = 1.0f;
			return;
		}

		if (Textured) {
			float scale = std::min(RealSize.x / textSizeOnTexture.x, RealSize.y / textSizeOnTexture.y);
			if (TextSize > 0) scale = std::min(scale, TextSize / rasterFont);
			currentScale = scale;

			Vector2 f = getTextOffset(TextAnchor);
			float w = textSizeOnTexture.x * scale;
			float h = textSizeOnTexture.y * scale;
			whereDrawText = { (RealSize.x - w) * f.x, (RealSize.y - h) * f.y, w, h };
		} else {
			Vector3 f = getTextCFrame(Text.c_str(), getFont(FontFaceIndex), {RealPos.x, RealPos.y, RealSize.x, RealSize.y}, TextAnchor, TextSize, Spacing);
			targetSize = f.z;
			whereDrawText = { f.x, f.y };
		}
	}

	void updateTexture() {
		queued = false;
		rasterFont = rasterTarget();
		if (rasterFont <= 0.0f) {
			textSizeOnTexture = {};
			return;
		}
		textSizeOnTexture = MeasureTextEx(getFont(FontFaceIndex), visibleText.c_str(), rasterFont, Spacing);

		bool noTexture = cachedText.id == 0 or !cachedText.currentAtlas;
		bool tooSmall = textSizeOnTexture.x > maxTextureSize.x or textSizeOnTexture.y > maxTextureSize.y;
		bool tooBig = textSizeOnTexture.x * TextTextureUpdateAspect * 2.0f < maxTextureSize.x and textSizeOnTexture.y * TextTextureUpdateAspect * 2.0f < maxTextureSize.y;

		if (noTexture or tooSmall or tooBig) {
			if (cachedText.id != 0) {
				UnloadTextureFromAtlas(cachedText);
				cachedText = {};
			}
			maxTextureSize = {};

			if (Text.size()) {
				float w = std::ceil(textSizeOnTexture.x * TextTextureUpdateAspect);
				float h = std::ceil(textSizeOnTexture.y * TextTextureUpdateAspect);
				cachedText = LoadRenderTextureOnAtlas(w, h);
				if (cachedText.id == 0 or !cachedText.currentAtlas) {
					allocFailed = true;
				} else {
					maxTextureSize = { w, h };
				}
			}
		}

		if (BeginAtlasDraw(cachedText)) {
			SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { 0.0f, 0.0f }, rasterFont, Spacing, { 255, 255, 255, 255 }, ((GlyphsColor.empty() or !UsePerSymbolColor ? nullptr : &GlyphsColor)));
			EndAtlasDraw(cachedText);
		}
	}
protected:
	TextLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
	TextLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }

	TextLabel() = delete;
	~TextLabel() override {
		if (cachedText.id != 0) {
			UnloadTextureFromAtlas(cachedText);
		}
	}
public:
	SUI_Text Text = "";
	SUI_Text FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
	float TextTransparency = 0.0f;
	TextAnchorEnum TextAnchor = TextAnchorEnum::CENTER;
	Color TextColor = { 0,0,0,255 };
	int TextSize = -1;
	int Spacing = SIMPLEUI_CONTEXT::defaultSpacing;
	int MaxVisibleSymbols = -1;
	bool MaxVisibleRight = false;
	bool RoundText = true; // Cropping text which pixels placed out of rounded border
	bool Textured = false; // Text will bake into texture. (Not recommended by performance for sure It's here just for my childish stupidity)
	bool UsePerSymbolColor = false;

	void SetPerSymbolColor(const std::vector<Color>& c) { // Set different color for every symbol.
		GlyphsColor = c;
		if (Textured) {
			rebuildVisible = true;
		}
	}

	void ClearPerSymbolColor() {
		GlyphsColor.clear();
		if (Textured) {
			rebuildVisible = true;
		}
	}

	void Draw() override {
		if (Visible) {
			Object2D::Draw();

			Rectangle b = GetRotatedBounds();
			if (b.x + b.width + BorderThickness < 0
				or b.x - BorderThickness > SIMPLEUI_CONTEXT::winWidth
				or b.y + b.height + BorderThickness < 0
				or b.y - BorderThickness > SIMPLEUI_CONTEXT::winHeight) {
				return;
			}

			if (!Textured) {
				textSizeOnTexture = refSize;
			}

			Vector2 o = {
				Origin.x * RealSize.x + OriginOffset.x,
				Origin.y * RealSize.y + OriginOffset.y
			};

			bool dirty = Text.isChanged() or FontFace.isChanged();

			if (FontFace.isChanged()) {
				FontFaceIndex = getFontIndex(FontFace);
			}

			Text.restate();
			FontFace.restate();

			bool spacingDirty = lastSpacing != Spacing;
			lastSpacing = Spacing;

			if (Textured) {
				updateLayout();
			}

			if (dirty) {
				rebuildVisible = true;
				allocFailed = false;
			}

			if (lastMaxVisible != MaxVisibleSymbols or lastMaxVisibleRight != MaxVisibleRight or spacingDirty or (Textured and lastTextured != Textured) or lastPerSymbol != UsePerSymbolColor) {
				rebuildVisible = true;
			}

			#ifdef SIMPLEUI_MOBILE
				if (GPUdeadTexturedObjects) {
					cachedText.id = 0;
					GPUdeadTexturedObjects = false;
				}
			#endif

			if (Textured) {
				if (allocFailed and rasterTarget() != rasterFont) allocFailed = false;

				bool hasTexture = cachedText.id != 0 and cachedText.currentAtlas;
				bool needRaster = rebuildVisible;
				if (!needRaster and !hasTexture and !allocFailed and Text.size() and rasterTarget() > 0.0f) needRaster = true;
				if (!needRaster and hasTexture and rasterFont > 0.0f and (currentScale > TextTextureUpdateAspect or currentScale < 0.5f) and rasterTarget() != rasterFont) needRaster = true;

				if ((needRaster and !queued)) {
					if (rebuildVisible) rebuildVisibleText();
					queued = true;
					SIMPLEUI_CONTEXT::TextLabelsToUpdateTexture.push_back(this);
				}

				if (rasterFont > 1 and cachedText.id != 0) {
					Rectangle sourceRec = { 0.0f, 0.0f, textSizeOnTexture.x, textSizeOnTexture.y };
					Rectangle destRec = { std::floorf(RealPos.x + whereDrawText.x), std::floorf(RealPos.y + whereDrawText.y), whereDrawText.width, whereDrawText.height };

					SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(cachedText, RealPos, RealSize, sourceRec, destRec, o, RealRotation, { TextColor.r, TextColor.g, TextColor.b, (unsigned char)(TextColor.a * (1 - TextTransparency)) }, (RoundText ? Roundness : 0));
				} else {
					rebuildVisible = true;
				}
			} else {
				if (rebuildVisible or rasterFont < 1) rebuildVisibleText();

				if (spacingDirty or dirty or lastAnchor != TextAnchor or lastSize.x != RealSize.x or lastSize.y != RealSize.y or targetSize < 1) {
					lastSize = RealSize;
					lastAnchor = TextAnchor;
					
					updateLayout();
				}

				rasterFont = rasterTarget();
				data.Origin = o;
				data.Rotation = RealRotation;
				data.RealPos = RealPos;
				data.RealSize = RealSize;
				data.Roundness = Roundness;

				Rectangle destRec = { std::floorf(RealPos.x + whereDrawText.x), std::floorf(RealPos.y + whereDrawText.y), whereDrawText.width, whereDrawText.height };
				if (targetSize > 1) {
					SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { destRec.x, destRec.y }, targetSize, Spacing, TextColor, (GlyphsColor.empty() or !UsePerSymbolColor ? nullptr : &GlyphsColor), &data);
				}
			}

			lastTextured = Textured;
		}
	}

	TextLabel* Clone() const override {
		TextLabel* i = new TextLabel(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;

		i->basicCloneOperation(const_cast<TextLabel*>(this));

		i->cachedText = {};
		i->maxTextureSize = {};
		i->rebuildVisible = true;
		i->allocFailed = false;
		i->textSizeOnTexture={0,0};
		SIMPLEUI_CONTEXT::TextLabelsToUpdateTexture.push_back(i);
		i->queued = true;

		return i;
	}

	static TextLabel* New(Instance* parent = nullptr) {
		TextLabel* i = new TextLabel(parent);
		return i;
	}
};

enum TextBoxType {
	TEXTBOX_RESIZING = 0,
	TEXTBOX_VIEWPORTED_X,
	TEXTBOX_VIEWPORTED_Y,
	TEXTBOX_VIEWPORTED_XY,
};

enum TextBoxNextLine {
	TEXTBOX_NEXTLINE_NOT_ALLOWED = 0,
	TEXTBOX_NEXTLINE_ENTER,
	TEXTBOX_NEXTLINE_CTRL_ENTER,
	TEXTBOX_NEXTLINE_SHIFT_ENTER
};

class TextBox : public Object2D {
	friend inline void SUI_RenderFrame(Instance*);
	constexpr static float TextTextureUpdateAspect = 1.3;
	constexpr static const char* DefaultName = "TextBox";
	constexpr static InstanceType DefaultClass = TEXTBOX;

	int CursorIndex = -1;
	float CursorCooldown = 0.5f;
	float CursorTime = 0.0f;
	bool CursorVisible = false;
	bool offsetsValid = false;
	bool deleteText = false;

	void rebuildLineStarts() {
		lineStarts.clear();
		lineStarts.push_back(0);
		for (int i = 0; i + 1 < (int)charOffsets.size(); i++) {
			if (Text[charOffsets[i]] == '\n') lineStarts.push_back(i + 1);
		}
		cursorLineCacheIdx = -1;
	}

	void updateCursorLine() {
		if (cursorLineCacheIdx == CursorIndex) return;
		if (lineStarts.empty()) rebuildLineStarts();
		auto it = std::upper_bound(lineStarts.begin(), lineStarts.end(), CursorIndex);
		cursorLine = (int)(it - lineStarts.begin()) - 1;
		cursorLineStartIdx = lineStarts[cursorLine];
		cursorLineCacheIdx = CursorIndex;
	}

	void updateCharOffsets() {
		charOffsets = SUI_ClusterOffsets(Text);
		rebuildLineStarts();
	}

	void patchOffsets(int bytePos, int removedBytes, int insertedBytes) {
		int delta = insertedBytes - removedBytes;

		size_t lo = std::lower_bound(charOffsets.begin(), charOffsets.end(), bytePos) - charOffsets.begin();
		size_t a = lo > 4 ? lo - 4 : 0;

		size_t hi = std::lower_bound(charOffsets.begin(), charOffsets.end(), bytePos + removedBytes) - charOffsets.begin();
		size_t b = std::min(charOffsets.size() - 1, hi + 4);

		int byteA = charOffsets[a];
		int byteB = charOffsets[b] + delta;

		std::string window = Text.substr(byteA, byteB - byteA);
		std::vector<int> local = SUI_ClusterOffsets(window);
		local.pop_back();

		int localN = (int)local.size();
		int cdelta = localN - (int)(b - a);

		std::vector<int> fresh;
		for (int j = 0; j < localN; j++) {
			if (Text[byteA + local[j]] == '\n') fresh.push_back((int)a + j + 1);
		}

		auto first = std::upper_bound(lineStarts.begin(), lineStarts.end(), (int)a);
		auto last = std::upper_bound(lineStarts.begin(), lineStarts.end(), (int)b);
		for (auto p = last; p != lineStarts.end(); ++p) *p += cdelta;
		auto pos = lineStarts.erase(first, last);
		lineStarts.insert(pos, fresh.begin(), fresh.end());

		std::vector<int> merged;
		merged.reserve(charOffsets.size() + local.size());
		merged.insert(merged.end(), charOffsets.begin(), charOffsets.begin() + a);
		for (int v : local) merged.push_back(byteA + v);
		for (size_t i = b; i < charOffsets.size(); i++) merged.push_back(charOffsets[i] + delta);
		charOffsets.swap(merged);

		cursorLineCacheIdx = -1;
	}

	void editText(int bytePos, int removed, const std::string& ins) {
		std::string t = Text;
		t.replace(bytePos, removed, ins);
		Text = t;
		patchOffsets(bytePos, removed, (int)ins.size());
		offsetsValid = true;
	}

	std::vector<int> getCharOffsets(const std::string& text) {
		return SUI_ClusterOffsets(text);
	}

	int cursorFromByte(int byte) const {
		auto it = std::lower_bound(charOffsets.begin(), charOffsets.end(), byte);
		return static_cast<int>(it - charOffsets.begin());
	}

	std::vector<int> charOffsets;
	int lines = 0;
	Vector2 highlightedIndexes{ -1,-1 };
	Vector3 textParams{};
	AtlasTexture cachedText;
	TextBox* lastFocused = nullptr;
	Vector2 newSize{};
	Vector2 lastRealSize{};
	Vector3 lastParams = Vector3{};
	char lastHideText = '\0';
	Vector2 lastNewSize{};
	TextBoxType lastType = TextBoxType::TEXTBOX_RESIZING;
	int lastCursorIndex = -1;
	int lastViewCursor = -2;
	int lastViewFont = 0;
	Vector2 lastViewSize{};
	int FontFaceIndex = 0;
	

	std::vector<Color> GlyphsColor;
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

	void updateTextParams() {
		if (Type != TextBoxType::TEXTBOX_RESIZING) {
			textParams.y = 0;
			textParams.x = 0;
			textParams.z = getTextCFrame("|", getFont(FontFaceIndex), { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, TextAnchor, TextSize, Spacing).z;
		} else {
			textParams = getTextCFrame(visibleText.c_str(), getFont(FontFaceIndex), { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, TextAnchor, TextSize, Spacing);
		}

		cachedLineH = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;
		if (cachedLineH <= 0.0f) cachedLineH = textParams.z;
	}

	void updateVisible() {
		if (Text != "") {
			lines = 1;

			if (HideText == '\0') {
				visibleText = Text;
			} else {
				visibleText = "";
				for (int i = 0; i < charOffsets.size() - 1; i++) {
					visibleText += HideText;
				}
			}

			for (char c : visibleText) {
				if (c == '\n') lines++;
			}
		} else {
			visibleText = PlaceholderText;
			lines = 1;
		}
	}

	void updateTexture() {
		float reqX = (Type != TextBoxType::TEXTBOX_RESIZING) ? std::max(newSize.x, RealSize.x) : newSize.x;
		float reqY = (Type != TextBoxType::TEXTBOX_RESIZING) ? std::max(newSize.y, RealSize.y) : newSize.y;

		if (lastNewSize.x < reqX or lastNewSize.y < reqY or !cachedText.currentAtlas) {
			if (cachedText.id != 0) {
				UnloadTextureFromAtlas(cachedText);
			}
			cachedText = LoadRenderTextureOnAtlas(reqX * TextTextureUpdateAspect, reqY * TextTextureUpdateAspect);
			lastNewSize = Vector2{ reqX * TextTextureUpdateAspect, reqY * TextTextureUpdateAspect };
		}

		if (!cachedText.currentAtlas) {
			std::cout << RED_ANSI << "Atlas was nullptr" << DEFAULT_ANSI << std::endl;
			return;
		}

		if (BeginAtlasDraw(cachedText)) {
			if (visibleText != "") {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), { 0.0f, 0.0f }, textParams.z, Spacing, { 255, 255, 255, 255 }, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr));
			} else if (CursorIndex == -1 or SIMPLEUI_CONTEXT::FocusedTextBox != this) {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), { 0.0f, 0.0f }, textParams.z, Spacing, { 255, 255, 255, 255 }, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr));
			}
			EndAtlasDraw(cachedText);
		}
	}

	void updateViewportPosition() {
		bool changed = lastViewCursor != CursorIndex
			or lastViewFont != textParams.z
			or lastViewSize.x != RealSize.x
			or lastViewSize.y != RealSize.y
			or Text.isChanged()
			or FontFace.isChanged();
		if (!changed) return;

		if (lastViewFont > 0.0f and textParams.z > 0.0f and lastViewFont != textParams.z) {
			float k = textParams.z / lastViewFont;
			ViewportPosition.x *= k;
			ViewportPosition.y *= k;
		}

		lastViewCursor = CursorIndex;
		lastViewFont = textParams.z;
		lastViewSize = RealSize;

		bool calcX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY);
		bool calcY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY);

		if (Text.empty() or charOffsets.empty()) {
			ViewportPosition = { 0.0f, 0.0f };
			return;
		}

		if (CursorIndex >= 0) {
			int idx = std::min(CursorIndex, (int)charOffsets.size() - 1);
			int s = 0;
			for (int i = idx - 1; i >= 0; i--) {
				if (Text[charOffsets[i]] == '\n') {
					s = charOffsets[i + 1];
					break;
				}
			}

			std::string beforeOnLine = Text.substr(s, charOffsets[idx] - s);
			float cx = MeasureTextEx(getFont(FontFaceIndex), beforeOnLine.c_str(), textParams.z, Spacing).x;
			float lineH = cachedLineH > 0.0f ? cachedLineH : textParams.z;
			int line = 0;
			for (int i = 0; i < idx; i++) {
				if (Text[charOffsets[i]] == '\n') line++;
			}
			float cy = line * lineH;

			if (calcX) {
				if (cx - ViewportPosition.x > RealSize.x) ViewportPosition.x = cx - RealSize.x;
				else if (cx < ViewportPosition.x) ViewportPosition.x = cx;
			}

			if (calcY) {
				if (cy + lineH - ViewportPosition.y > RealSize.y) ViewportPosition.y = cy + lineH - RealSize.y;
				else if (cy < ViewportPosition.y) ViewportPosition.y = cy;
			}
		}

		Vector2 full = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);
		ViewportPosition.x = calcX ? std::clamp(ViewportPosition.x, 0.0f, std::max(0.0f, full.x - RealSize.x)) : 0.0f;
		ViewportPosition.y = calcY ? std::clamp(ViewportPosition.y, 0.0f, std::max(0.0f, full.y - RealSize.y)) : 0.0f;
	}

	static bool clipSegmentToRect(Vector2& a, Vector2& b, float minX, float minY, float maxX, float maxY) {
		float dx = b.x - a.x;
		float dy = b.y - a.y;
		float t0 = 0.0f;
		float t1 = 1.0f;

		auto clip = [&](float p, float q) {
			if (p == 0.0f) return q >= 0.0f;
			float r = q / p;
			if (p < 0.0f) {
				if (r > t1) return false;
				if (r > t0) t0 = r;
			} else {
				if (r < t0) return false;
				if (r < t1) t1 = r;
			}
			return true;
		};

		if (!clip(-dx, a.x - minX) or !clip(dx, maxX - a.x) or !clip(-dy, a.y - minY) or !clip(dy, maxY - a.y)) return false;

		Vector2 na = { a.x + t0 * dx, a.y + t0 * dy };
		Vector2 nb = { a.x + t1 * dx, a.y + t1 * dy };
		a = na;
		b = nb;
		return true;
	}

	inline std::string normalizeLine(const std::string& s) {
		std::string out;
		out.reserve(s.size());
		for (size_t i = 0; i < s.size(); ) {
			unsigned char c = static_cast<unsigned char>(s[i]);
			if (c == '\r') {
				if (i + 1 < s.size() and s[i + 1] == '\n') i++;
				out.push_back('\n');
				i++;
			} else if (c == '\t') {
				out.append("    ");
				i++;
			} else if (c == 0x0B or c == 0x0C) {
				out.push_back('\n');
				i++;
			} else if (c == 0xC2 and i + 1 < s.size() and static_cast<unsigned char>(s[i + 1]) == 0x85) {
				out.push_back('\n');
				i += 2;
			} else if (c == 0xE2 and i + 2 < s.size() and static_cast<unsigned char>(s[i + 1]) == 0x80 and
					(static_cast<unsigned char>(s[i + 2]) == 0xA8 or static_cast<unsigned char>(s[i + 2]) == 0xA9)) {
				out.push_back('\n');
				i += 3;
			} else {
				out.push_back(s[i]);
				i++;
			}
		}
		return out;
	}
protected:
	TextBox(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; Active = true; }
	TextBox(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; Active = true; }

	TextBox() = delete;
	~TextBox() override {
		if (cachedText.id != 0) {
			UnloadTextureFromAtlas(cachedText);
		}
	}

	static constexpr int MaxSymbolsCap = 4000000;
public:
	Color CursorColor = { 0,0,0,255 };
	float CursorRoundness = 0;
	SUI_Text Text = "";
	SUI_Text FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
	SUI_Text PlaceholderText = "PlaceholderText";
	Color PlaceholderTextColor = { 150, 150, 150, 255 };
	Color TextColor = { 0,0,0,255 };
	TextAnchorEnum TextAnchor = TextAnchorEnum::CENTER;
	int TextSize = -1;
	int MaxSymbols = -1; // Set maximal symbols limit to input. Can be bypassed by directly Text changing (***->Text =). Also has an mechanical cap for 4.000.000 symbols (To avoid widget problems)
	float TextTransparency = 0;
	std::string AllowedSymbols = "";
	std::string DisallowedSymbols = "";
	int Spacing = SIMPLEUI_CONTEXT::defaultSpacing;
	char HideText = '\0';
	bool ClearOnClick = false;
	TextBoxNextLine EnterInputCondition = TextBoxNextLine::TEXTBOX_NEXTLINE_ENTER;
	bool ClipboardPasteAllowed = true;
	bool ClipboardCopyAllowed = true;
	std::function<bool(const std::string&)> ClipboardPasteCondition;
	bool TextHighlightAllowed = true;
	Vector2 ViewportPosition{}; // Position of camera viewport in pixels for VIEWPORTED_** type TextBox
	bool CanType = true;
	bool CanClick = true;
	bool UsePerSymbolColor = false;
	bool Textured = false; // Text will bake into texture. (Not recommended by performance for sure It's here just for my childish stupidity)

	int VPScrollSpeed = -1; // Scroll speed of camera viewport in pixels for VIEWPORTED_** type TextBox. Basic speed -1 (-1 means speed will be same as TextSize)
	Color VPSliderColor = { 15,15,15,255 };
	float VPSliderTransparency = 0.5;
	float VPSliderRoundness = 1;
	unsigned int VPSliderSize = 5;
	char VPDirection = 'B'; // Allows to scroll camera viewport by 'Y': Y axis, 'X': X axis and 'B': both axis
	bool VPScrollEnabled = true;
	bool VPAnimated = false;

	void SetPerSymbolColor(const std::vector<Color>& c) { // Set different color for every symbol.
		GlyphsColor = c;
		changedGlyphs = true;
	}

	void ClearPerSymbolColor() {
		GlyphsColor.clear();
		changedGlyphs = true;
	}

	int CursorSize = 2;
	TextBoxType Type = TextBoxType::TEXTBOX_RESIZING;

	void Draw() override {
		if (!Visible) return;

		Object2D::Draw();

		Rectangle b = GetRotatedBounds();
		if (b.x + b.width + BorderThickness < 0
			or b.x - BorderThickness > SIMPLEUI_CONTEXT::winWidth
			or b.y + b.height + BorderThickness < 0
			or b.y - BorderThickness > SIMPLEUI_CONTEXT::winHeight) {
			return;
		}

		bool updateCondition1 = PlaceholderText.isChanged() or FontFace.isChanged() or Text.isChanged();
		bool updateCondition2 = lastTextured != Textured
		or lastType != Type
		or (Textured and cachedText.id == 0)
		or lastHideText != HideText
		or lastParams.z != textParams.z
		or ((SIMPLEUI_CONTEXT::FocusedTextBox == this and lastFocused != this) or (lastFocused == this and SIMPLEUI_CONTEXT::FocusedTextBox != this));

		lastFocused = SIMPLEUI_CONTEXT::FocusedTextBox;

		if (FontFace.isChanged()) {
			FontFaceIndex = getFontIndex(FontFace);
		}

		if (Text.isChanged()) {
			if (offsetsValid) offsetsValid = false;
			else updateCharOffsets();
			int maxIndex = static_cast<int>(charOffsets.size()) - 1;
			if (CursorIndex > maxIndex) CursorIndex = maxIndex;
		}

		Text.restate();
		FontFace.restate();
		PlaceholderText.restate();
		lastTextured = Textured;

		if (updateCondition1 or updateCondition2 or lastPerSymbol != UsePerSymbolColor or changedGlyphs or lastRealSize.x != RealSize.x or lastRealSize.y != RealSize.y) {
			updateVisible();
			updateTextParams();

			if (Textured) {
				if (Text == "") {
					newSize = MeasureTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), textParams.z, Spacing);
				} else {
					newSize = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);
				}

				updateTexture();
			} else {
				if (cachedText.id and cachedText.currentAtlas) {
					UnloadTextureFromAtlas(cachedText);
				}
			}
		}

		updateViewportPosition();

		lastParams = textParams;
		lastRealSize = RealSize;
		lastHideText = HideText;
		lastType = Type;
		changedGlyphs = false;
		lastPerSymbol = UsePerSymbolColor;

		float viewX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.x : 0.0f;
		float viewY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.y : 0.0f;

		Vector2 o = {
			Origin.x * RealSize.x + OriginOffset.x,
			Origin.y * RealSize.y + OriginOffset.y
		};

		#ifdef SIMPLEUI_MOBILE
			if (GPUdeadTexturedObjects) {
				cachedText.id = 0;
				GPUdeadTexturedObjects = false;
			}
		#endif

		if (Textured) {
			if (cachedText.id != 0 and !(Text.empty() and SIMPLEUI_CONTEXT::FocusedTextBox == this)) {
				Vector2 sizeToDraw = (Type != TextBoxType::TEXTBOX_RESIZING) ? RealSize : newSize;

				Rectangle sourceRec = {
					std::floorf(viewX),
					std::floorf(viewY),
					std::floorf(sizeToDraw.x),
					std::floorf(sizeToDraw.y)
				};

				Rectangle destRec = { std::floorf(RealPos.x + textParams.x), std::floorf(RealPos.y + textParams.y), std::floorf(sizeToDraw.x), std::floorf(sizeToDraw.y) };

				Color clr;
				if (Text == "") {
					clr = { PlaceholderTextColor.r, PlaceholderTextColor.g, PlaceholderTextColor.b, (unsigned char)(PlaceholderTextColor.a * (1 - TextTransparency)) };
				} else {
					clr = { TextColor.r, TextColor.g, TextColor.b, (unsigned char)(TextColor.a * (1 - TextTransparency)) };
				}

				SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(cachedText, RealPos, RealSize, sourceRec, destRec, o, RealRotation, clr, 0);
			}
		} else if (textParams.z > 1 and !(Text.empty() and SIMPLEUI_CONTEXT::FocusedTextBox == this)) {
			data.Origin = o;
			data.Rotation = RealRotation;
			data.RealPos = RealPos;
			data.RealSize = RealSize;
			data.Roundness = Roundness;

			Vector2 destPos = RealPos;
			destPos.x += textParams.x; destPos.y += textParams.y;
			destPos.x -= viewX; destPos.y -= viewY;

			if (visibleText != "") {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), visibleText.c_str(), destPos, textParams.z, Spacing, TextColor, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr), &data);
			} else if (CursorIndex == -1 or SIMPLEUI_CONTEXT::FocusedTextBox != this) {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTextEx(getFont(FontFaceIndex), PlaceholderText.c_str(), destPos, textParams.z, Spacing, TextColor, (UsePerSymbolColor and !GlyphsColor.empty() ? &GlyphsColor : nullptr), &data);
			}
		}

		float clipMinX = RealPos.x + CursorSize * 0;
		float clipMaxX = RealPos.x + RealSize.x - CursorSize * 0;
		float clipMinY = RealPos.y;
		float clipMaxY = RealPos.y + RealSize.y;

		if (Text.empty()) {
			if (CursorVisible and SIMPLEUI_CONTEXT::FocusedTextBox == this) {
				if (textParams.z > 1) {
					float sizeY = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;

					Vector2 a = { RealPos.x + (Type == TEXTBOX_RESIZING ? getTextOffset(TextAnchor).x : 0) * RealSize.x - viewX + 1, RealPos.y + textParams.y - viewY };
					Vector2 b = { a.x, a.y + sizeY };

					if (clipSegmentToRect(a, b, clipMinX, clipMinY, clipMaxX, clipMaxY)) {
						SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(a, b, CursorSize, CursorColor, RealPos, o, RealRotation, CursorRoundness);
					}
				}
			}
		}

		if (CursorIndex >= 0 and CursorVisible and !Text.empty() and textParams.z > 1) {
			updateCursorLine();
			int currentLine = cursorLine;
			int startIndex = cursorLineStartIdx;

			int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
			int start = charOffsets[startIndex];

			std::string before;
			if (HideText != '\0') before.assign(CursorIndex - startIndex, HideText);
			else before = Text.substr(start, bytePos - start);

			float lineH = cachedLineH > 0.0f ? cachedLineH : textParams.z;
			Vector2 size = { 0, lineH };
			if (!before.empty()) size.x = MeasureTextEx(getFont(FontFaceIndex), before.c_str(), textParams.z, Spacing).x;

			float yOffset = currentLine * lineH;

			Vector2 a = { RealPos.x + textParams.x + size.x - viewX, RealPos.y + textParams.y + yOffset - viewY };
			Vector2 b = { a.x, a.y + size.y };

			if (clipSegmentToRect(a, b, clipMinX, clipMinY, clipMaxX, clipMaxY)) {
				SIMPLEUI_GRAPHICS_WRAPS::DrawLineEx(a, b, CursorSize, CursorColor, RealPos, o, RealRotation, CursorRoundness);
			}
		}
	}

	void inputHandler() {
		if (SIMPLEUI_CONTEXT::FocusedTextBox == this and deleteText and ClearOnClick) {
			Text = "";
			CursorIndex = 0;
			deleteText = false;
			updateCharOffsets();
		}

		CursorTime += SIMPLEUI_CONTEXT::DeltaTime;
		if (CursorTime >= CursorCooldown) { CursorVisible = !CursorVisible; CursorTime = 0.0f; }

		/* ⬇️ Mouse Inputs ⬇️ */

		if (IsMouseButtonPressed(MOUSE_LEFT) and CanClick) {
			if (PointInObject(SIMPLEUI_CONTEXT::mousePosition) and SIMPLEUI_CONTEXT::FocusedTextBox != this and SIMPLEUI_CONTEXT::higherObject == this and ClearOnClick) {
				Text = "";
			}
			if (SIMPLEUI_CONTEXT::higherObject != this and SIMPLEUI_CONTEXT::higherObject) {
				if (SIMPLEUI_CONTEXT::higherObject->Class == TEXTBOX) {
					SIMPLEUI_CONTEXT::FocusedTextBox = static_cast<TextBox*>(SIMPLEUI_CONTEXT::higherObject);
				} else {
					SIMPLEUI_CONTEXT::FocusedTextBox = nullptr;
				}
			} else if (not SIMPLEUI_CONTEXT::higherObject) {
				SIMPLEUI_CONTEXT::FocusedTextBox = nullptr;
			} else if (PointInObject(SIMPLEUI_CONTEXT::mousePosition) and SIMPLEUI_CONTEXT::higherObject == this) {
				CursorTime = 0.0f;
				CursorVisible = true;
				SIMPLEUI_CONTEXT::FocusedTextBox = this;

				std::string text = "";
				if (HideText != '\0') {
					for (int i = 0; i < charOffsets.size(); i++) {
						text += HideText;
					}
				} else {
					text = !Text;
				}

				//updateTextParams();
				std::string textBeforeCursor = "";
				if (HideText != '\0') {
					for (int i = 0; i < Text.size(); i++) {
						textBeforeCursor += HideText;
					}
				} else {
					textBeforeCursor = !Text;
				}

				float viewX = (Type == TextBoxType::TEXTBOX_VIEWPORTED_X or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.x : 0.0f;
				float viewY = (Type == TextBoxType::TEXTBOX_VIEWPORTED_Y or Type == TextBoxType::TEXTBOX_VIEWPORTED_XY) ? ViewportPosition.y : 0.0f;

				Vector2 o = {
					Origin.x * RealSize.x + OriginOffset.x,
					Origin.y * RealSize.y + OriginOffset.y
				};

				float rad = -RealRotation * DEG2RAD;
				float cs = cosf(rad);
				float sn = sinf(rad);
				float px = RealPos.x + o.x;
				float py = RealPos.y + o.y;
				float mdx = SIMPLEUI_CONTEXT::mousePosition.x - px;
				float mdy = SIMPLEUI_CONTEXT::mousePosition.y - py;
				Vector2 localMouse = { px + mdx * cs - mdy * sn, py + mdx * sn + mdy * cs };

				float textStartX = RealPos.x + textParams.x;
				float textStartY = RealPos.y + textParams.y;
				float clickX = localMouse.x - textStartX + viewX;
				float clickY = localMouse.y - textStartY + viewY;

				float singleH = MeasureTextEx(getFont(FontFaceIndex), "|", textParams.z, Spacing).y;
				float lineStep = MeasureTextEx(getFont(FontFaceIndex), "|\n|", textParams.z, Spacing).y - singleH;
				if (lineStep <= 0.0f) lineStep = textParams.z;

				int totalLines = 1;
				for (int i = 0; i < (int)charOffsets.size(); i++) {
					if (Text[charOffsets[i]] == '\n') totalLines++;
				}

				int currentLine = std::clamp((int)std::floor(clickY / lineStep), 0, totalLines - 1) + 1;

				CursorIndex = 0;

				if (!Text.empty() and !charOffsets.empty()) {
					int startIdx = 0;
					int currentL = 1;

					for (int i = 0; i < (int)charOffsets.size(); i++) {
						if (currentL == currentLine) {
							startIdx = i;
							break;
						}
						if (Text[charOffsets[i]] == '\n') {
							currentL++;
						}
					}

					if (currentL == currentLine) {
						int endIdx = startIdx;
						while (endIdx < (int)charOffsets.size() and Text[charOffsets[endIdx]] != '\n' and Text[charOffsets[endIdx]] != '\0') {
							endIdx++;
						}

						int byteStart = charOffsets[startIdx];
						//int byteEnd = (endIdx < (int)charOffsets.size()) ? charOffsets[endIdx] : Text.size();

						CursorIndex = endIdx;

						for (int i = startIdx; i <= endIdx; i++) {
							int currentByte = (i < (int)charOffsets.size()) ? charOffsets[i] : Text.size();
							float widthCurr = MeasureTextEx(getFont(FontFaceIndex), Text.substr(byteStart, currentByte - byteStart).c_str(), textParams.z, Spacing).x;

							int prevByte = (i > startIdx) ? charOffsets[i - 1] : byteStart;
							float widthPrev = (i > startIdx) ? MeasureTextEx(getFont(FontFaceIndex), Text.substr(byteStart, prevByte - byteStart).c_str(), textParams.z, Spacing).x : 0.0f;

							if (clickX < (widthPrev + widthCurr) / 2.0) {
								CursorIndex = (i > startIdx) ? i - 1 : startIdx;
								break;
							}
						}
					} else if (currentLine > currentL) {
						CursorIndex = charOffsets.size() - 1;
					}
				}
			}
		}

		if (Type != TextBoxType::TEXTBOX_RESIZING) {
			if (VPScrollEnabled) {
				Vector2 WheelMove = {GetMouseWheelMoveX(), GetMouseWheelMoveY()};
				if (WheelMove.x != 0 or WheelMove.y != 0) {
					bool entered = false;

					bool enterAllowed = EECenterAllowed();

					if (Visible and ((SIMPLEUI_CONTEXT::higherObject == this and SIMPLEUI_CONTEXT::PreviousHigherObject != this) or enterAllowed)) {
						entered = true;
					}

					bool IsXAble = IsKeyDown(KEY_LEFT_SHIFT);

					if (entered) {
						float dx = WheelMove.x;
						float dy = WheelMove.y;
						if (IsXAble and dx == 0 and VPDirection != 'Y') { dx = dy; dy = 0; }

						bool isY = dy != 0 and (VPDirection == 'Y' or VPDirection == 'B');
						bool isX = dx != 0 and (VPDirection == 'X' or VPDirection == 'B');

						Vector2 full = MeasureTextEx(getFont(FontFaceIndex), Text.c_str(), textParams.z, Spacing);

						float maxScrollX = std::max(0.0f, full.x - RealSize.x);
						float maxScrollY = std::max(0.0f, full.y - RealSize.y);

						if (isY) {
							float currentY = ViewportPosition.y;
							float totalStep = (VPScrollSpeed >= 0 ? VPScrollSpeed : TextSize);
							float newTotalY = currentY - (dy * totalStep);

							newTotalY = std::clamp(newTotalY, 0.0f, maxScrollY);

							if (VPAnimated) {
								Animate::SafeAnimation::Create(this, &ViewportPosition.y, 0.125f, newTotalY);
							} else {
								ViewportPosition.y = newTotalY;
							}
						}
						
						if (isX) {
							float currentX = ViewportPosition.x;
							float totalStep = (VPScrollSpeed >= 0 ? VPScrollSpeed : TextSize);
							float newTotalX = currentX - (dx * totalStep);

							newTotalX = std::clamp(newTotalX, 0.0f, maxScrollX);

							if (VPAnimated) {
								Animate::SafeAnimation::Create(this, &ViewportPosition.x, 0.125f, newTotalX);
							} else {
								ViewportPosition.x = newTotalX;
							}
						}
					}
				}
			}
		}

		/* ⬇️ Keyboard Inputs ⬇️ */

		if (SIMPLEUI_CONTEXT::FocusedTextBox == this and Visible and CanType) {
			if (MaxSymbols >= charOffsets.size() - 1 or MaxSymbols < 0) {
				int symbolsLeft = (MaxSymbols < 0 ? MaxSymbolsCap : MaxSymbols) - static_cast<int>(charOffsets.size()) + 1;
				int addedSymbols = 0;
				std::string buf;

				int key = GetCharPressed();
				while (key > 0) {
					if (symbolsLeft > 0 or MaxSymbols < 0) {
						int bytes = 0;
						const char* utf8 = CodepointToUTF8(key, &bytes);
						if (utf8 and bytes > 0) {
							std::string_view utf8View(utf8, bytes);

							bool allowed = (AllowedSymbols.size() ? AllowedSymbols.find(utf8View) != std::string::npos : true);
							bool disallowed = (DisallowedSymbols.size() ? DisallowedSymbols.find(utf8View) != std::string::npos : false);

							if (allowed and not disallowed) {
								symbolsLeft--;
								addedSymbols++;
								buf.append(utf8, bytes);
							}
						}
					}
					key = GetCharPressed();
				}

				if (addedSymbols > 0) {
					int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
					editText(bytePos, 0, buf);
					CursorIndex = cursorFromByte(bytePos + (int)buf.size());
					CursorVisible = true; CursorTime = 0.0f;
				}
			}
		}

		if (SIMPLEUI_CONTEXT::FocusedTextBox == this and Visible and CanType) {
			if (IsKeyPressed(KEY_BACKSPACE) or IsKeyRepeated(KEY_BACKSPACE)) {
				if (IsKeyDown(KEY_LEFT_CONTROL)) {
					if (CursorIndex > 0) {
						int start = CursorIndex;
						while (start > 0) {
							unsigned char c = Text[charOffsets[start - 1]];

							if (c != ' ')
								break;

							start--;
						}

						if (start > 0) {
							unsigned char c = Text[charOffsets[start - 1]];

							if (c == '.' or c == ',' or c == ':' or
								c == ';' or c == '?' or c == '!' or
								c == '/' or c == '\\' or c == '\'' or
								c == '\"' or c == '\n') {
								start--;
							} else {
								while (start > 0) {
									c = Text[charOffsets[start - 1]];

									if (c == ' ' or c == '.' or c == ',' or
										c == ':' or c == ';' or c == '?' or
										c == '!' or c == '/' or c == '\\' or
										c == '\'' or c == '\"' or c == '\n')
									{
										break;
									}

									start--;
								}
							}
						}

						int a = charOffsets[start];
						int b = charOffsets[CursorIndex];
						editText(a, b - a, "");
						CursorIndex = start;
					}
				} else {
					if (CursorIndex > 0) {
						int a = charOffsets[CursorIndex - 1];
						int b = charOffsets[CursorIndex];
						editText(a, b - a, "");
						CursorIndex--;
					}
				}

				CursorVisible = true;
				CursorTime = 0.0f;
			}

			if (IsKeyPressed(KEY_DELETE)) {
				if (CursorIndex < (int)charOffsets.size() - 1) {
					int a = charOffsets[CursorIndex];
					int b = charOffsets[CursorIndex + 1];
					editText(a, b - a, "");
				}

				CursorVisible = true;
				CursorTime = 0.0f;
			}

			if (IsKeyPressed(KEY_LEFT) or IsKeyRepeated(KEY_LEFT)) {
				if (IsKeyDown(KEY_LEFT_CONTROL)) {
					while (CursorIndex > 0) {
						unsigned char c = Text[charOffsets[CursorIndex - 1]];

						if (c == ' ' or c == '.' or c == ',' or
							c == ':' or c == ';' or c == '?' or
							c == '!' or c == '/' or c == '\\' or
							c == '\'' or c == '\"' or c == '\n')
						{
							break;
						}

						CursorIndex--;
					}

					CursorIndex--;
				} else {
					CursorIndex--;
				}

				if (CursorIndex < 0)
					CursorIndex = 0;

				CursorVisible = true;
				CursorTime = 0.0f;
			}

			if (IsKeyPressed(KEY_RIGHT) or IsKeyRepeated(KEY_RIGHT)) {
				int maxIndex = (int)charOffsets.size() - 1;

				if (IsKeyDown(KEY_LEFT_CONTROL)) {
					CursorIndex++;

					while (CursorIndex < maxIndex) {
						unsigned char c = Text[charOffsets[CursorIndex]];

						if (c == ' ' or c == '.' or c == ',' or
							c == ':' or c == ';' or c == '?' or
							c == '!' or c == '/' or c == '\\' or
							c == '\'' or c == '\"' or c == '\n')
						{
							break;
						}

						CursorIndex++;
					}
				} else {
					CursorIndex++;
				}

				if (CursorIndex > maxIndex)
					CursorIndex = maxIndex;

				CursorVisible = true;
				CursorTime = 0.0f;
			}

			if (IsKeyDown(KEY_LEFT_CONTROL) and (IsKeyPressed(KEY_V) or IsKeyRepeated(KEY_V)) and ClipboardPasteAllowed) {
				std::string clipboardText = normalizeLine(GetClipboardText());

				if (!clipboardText.empty()) {
					std::vector<int> offsets = getCharOffsets(clipboardText);
					int symbolsLeft = (MaxSymbols < 0 ? MaxSymbolsCap : MaxSymbols) - static_cast<int>(charOffsets.size()) + 1;

					if (symbolsLeft > 0 or MaxSymbols < 0) {
						int b = (symbolsLeft >= (int)offsets.size()) ? (int)clipboardText.size() : offsets[symbolsLeft];
						std::string toPaste = clipboardText.substr(0, b);
						
						bool allowed = true;
						if (ClipboardPasteCondition and !ClipboardPasteCondition(toPaste)) allowed = false;

						if (allowed) {
							int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
							editText(bytePos, 0, toPaste);
							CursorIndex = cursorFromByte(bytePos + (int)toPaste.size());
							CursorVisible = true; CursorTime = 0.0f;
						}
					}
				}
			}

			if (EnterInputCondition != TextBoxNextLine::TEXTBOX_NEXTLINE_NOT_ALLOWED and (MaxSymbols > charOffsets.size() - 1 or MaxSymbols < 0)) {
				bool enter = IsKeyPressed(KEY_ENTER) or IsKeyRepeated(KEY_ENTER);

				if (enter) {
					bool ctrl = IsKeyDown(KEY_LEFT_CONTROL);
					bool shift = IsKeyDown(KEY_LEFT_SHIFT);

					bool allowed = false;

					if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_ENTER) allowed = true;
					if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_CTRL_ENTER and ctrl) allowed = true;
					if (EnterInputCondition == TextBoxNextLine::TEXTBOX_NEXTLINE_SHIFT_ENTER and shift) allowed = true;

					if (allowed) {
						int bytePos = (CursorIndex < (int)charOffsets.size()) ? charOffsets[CursorIndex] : (int)Text.size();
						editText(bytePos, 0, "\n");
						CursorIndex = cursorFromByte(bytePos + 1);
						CursorVisible = true; CursorTime = 0.0f;
					}
				}
			}

			if (IsKeyPressed(KEY_UP) or IsKeyRepeated(KEY_UP)) {
				int s = -1;
				int s1 = -1;
				int charI = -1;
				int charI1 = -1;
				for (int i = CursorIndex - 1; i >= 0; i--) {
					if (Text[charOffsets[i]] == '\n') {
						if (s == -1) {
							s = charOffsets[i + 1];
							charI = i + 1;
						} else {
							s1 = charOffsets[i + 1];
							charI1 = i + 1;
							break;
						}
					}

					if (i == 0) {
						if (s == -1) s = 0;
						if (s1 == -1) s1 = 0;
					}
				}

				if (s == -1 or s1 == -1) return;

				std::string textBeforeCursorOnLine = (s == -1 ? "" : Text.substr(s, charOffsets[CursorIndex] - s));
				std::string textBeforeCursorOnPreviousLine = (s1 == -1 ? "" : Text.substr(s1, ((s - s1 > 0) ? (s - s1 - 1) : 0)));

				float currentX = MeasureTextEx(getFont(FontFaceIndex), textBeforeCursorOnLine.c_str(), textParams.z, Spacing).x;

				int left = charI1;
				int right = (charI > 0) ? charI - 1 : charI1;
				int targetCharI = left;

				while (left <= right) {
					int mid = left + (right - left) / 2;
					std::string prefix = Text.substr(s1, charOffsets[mid] - s1);
					float midX = MeasureTextEx(getFont(FontFaceIndex), prefix.c_str(), textParams.z, Spacing).x;

					if (midX <= currentX) {
						targetCharI = mid;
						left = mid + 1;
					} else {
						right = mid - 1;
					}
				}

				if (targetCharI < ((charI > 0) ? charI - 1 : charI1)) {
					std::string prefix1 = Text.substr(s1, charOffsets[targetCharI] - s1);
					float x1 = MeasureTextEx(getFont(FontFaceIndex), prefix1.c_str(), textParams.z, Spacing).x;

					std::string prefix2 = Text.substr(s1, charOffsets[targetCharI + 1] - s1);
					float x2 = MeasureTextEx(getFont(FontFaceIndex), prefix2.c_str(), textParams.z, Spacing).x;

					if ((x2 - currentX) < (currentX - x1)) {
						targetCharI++;
					}
				}
				if (targetCharI == -1) return;
				CursorIndex = targetCharI;
				CursorVisible = true;
				CursorTime = 0.0f;
			}

			if (IsKeyPressed(KEY_DOWN) or IsKeyRepeated(KEY_DOWN)) {
				int s = -1;
				int s1 = -1;
				int s2 = -1;
				int charI = -1;
				int charI1 = -1;
				int charI2 = -1;

				for (int i = CursorIndex - 1; i >= 0; i--) {
					if (Text[charOffsets[i]] == '\n') {
						s = charOffsets[i + 1];
						charI = i + 1;
						break;
					}
				}

				if (s == -1) {
					s = 0;
					charI = 0;
				}

				for (size_t i = CursorIndex; i < charOffsets.size(); i++) {
					if (charOffsets[i] >= Text.size()) {
						if (s1 != -1 and s2 == -1) {
							s2 = Text.size();
							charI2 = i;
						}
						break;
					}

					if (Text[charOffsets[i]] == '\n') {
						if (s1 == -1) {
							s1 = charOffsets[i + 1];
							charI1 = i + 1;
						} else {
							s2 = charOffsets[i];
							charI2 = i;
							break;
						}
					}
				}

				if (s1 == -1) return;

				if (s2 == -1) {
					s2 = Text.size();
					charI2 = charOffsets.size() - 1;
				}

				std::string textBeforeCursorOnLine = Text.substr(s, charOffsets[CursorIndex] - s);
				float currentX = MeasureTextEx(getFont(FontFaceIndex), textBeforeCursorOnLine.c_str(), textParams.z, Spacing).x;

				int left = charI1;
				int right = charI2;
				int targetCharI = left;

				while (left <= right) {
					int mid = left + (right - left) / 2;
					std::string prefix = Text.substr(s1, charOffsets[mid] - s1);
					float midX = MeasureTextEx(getFont(FontFaceIndex), prefix.c_str(), textParams.z, Spacing).x;

					if (midX <= currentX) {
						targetCharI = mid;
						left = mid + 1;
					} else {
						right = mid - 1;
					}
				}

				if (targetCharI < charI2) {
					std::string prefix1 = Text.substr(s1, charOffsets[targetCharI] - s1);
					float x1 = MeasureTextEx(getFont(FontFaceIndex), prefix1.c_str(), textParams.z, Spacing).x;

					std::string prefix2 = Text.substr(s1, charOffsets[targetCharI + 1] - s1);
					float x2 = MeasureTextEx(getFont(FontFaceIndex), prefix2.c_str(), textParams.z, Spacing).x;

					if ((x2 - currentX) < (currentX - x1)) {
						targetCharI++;
					}
				}

				CursorIndex = targetCharI;
				CursorVisible = true;
				CursorTime = 0.0f;
			}
		}
	}

	void Update(bool posOrSizeChanged) override {
		if (lastUpdateFrame == SIMPLEUI_CONTEXT::framesSinceStart) return;
		lastUpdateFrame = SIMPLEUI_CONTEXT::framesSinceStart;

		if (SIMPLEUI_CONTEXT::FocusedTextBox != this) { CursorIndex = -1; CursorVisible = false; deleteText = true; }
		
		if (lastVisible != Visible) {
			SIMPLEUI_CONTEXT::sceneDirty = true;
			lastVisible = Visible;
		}

		if (!Visible) { CursorIndex = -1; CursorVisible = false; deleteText = true; if (posOrSizeChanged or posOrSizeChangedResult or Rotation != lastRotation) updateWhenWillBeVisible = true; return; }

		if (MaxSymbols > MaxSymbolsCap) MaxSymbols = MaxSymbolsCap;

		inputHandler();

		EventHandler();
		if (SIMPLEUI_CONTEXT::deletedObjectsByID[UniqueID]) return;

		if (posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation) {
			lastRotation = Rotation;
			updateRealObject2Dsize();
			updateRealObject2Dposition();
			lastFrameUpdatedRealProps = SIMPLEUI_CONTEXT::framesSinceStart;
		}

		SameUpdate();

		if (updateChildrenZIndex) {
			UpdateChildren(this);
		}

		Draw();

		bool tempRes = posOrSizeChanged or posOrSizeChangedResult or updateWhenWillBeVisible or Rotation != lastRotation;
		lastRotation = Rotation;
		posOrSizeChangedResult = false;
		updateWhenWillBeVisible = false;

		bool c = ClipDescendants;

		if (c) {
			SIMPLEUI_CONTEXT::ClipData clip = {
				RealPos.x, RealPos.y, RealSize.x, RealSize.y, 
				Roundness, RealRotation, 
				{Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y}
			};
			
			SIMPLEUI_CONTEXT::PushClip(clip);
		}

		for (int i = 0; i < Children.size(); i++) {
			Instance* child = Children[i];
			child->Update(tempRes);
		}

		if (c) SIMPLEUI_CONTEXT::PopClip();
	};

	size_t size() {
		updateCharOffsets();
		return charOffsets.size();
	}

	TextBox* Clone() const override {
		TextBox* i = new TextBox(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;

		i->basicCloneOperation(const_cast<TextBox*>(this));

		i->cachedText.id = 0;
		i->cachedText.currentAtlas = nullptr;

		return i;
	}

	static TextBox* New(Instance* parent = nullptr) {
		TextBox* i = new TextBox(parent);
		return i;
	}
};

enum ImageOverlayFormat {
	IMAGE_STRETCH = 0, // STRETCH ON FULL SIZE
	IMAGE_FIT, // FIT WITH ASPECT SAVING
	IMAGE_CROP, // CUT EXCESS
};

struct ImageLabelLoadWorker {
	std::mutex pendingMutex;
	Image pending{};
	std::atomic<bool> decoding{false};
	std::thread worker;
	std::atomic<unsigned> generation{0};
};

class ImageLabel : public Object2D {
	constexpr static const char* DefaultName = "ImageLabel";
	constexpr static InstanceType DefaultClass = IMAGELABEL;

	AtlasTexture tex{};
	Image imageIfMemory{};
	std::string currentPair;
	Vector2 sizeOnAtlas{};
	Texture notAtlasTexture{};

	float imageNotFoundCooldown = 0;

	bool cleared = false;
	bool lastA = true;

	ImageLabelLoadWorker* loader = nullptr;

	void createLoader() {
		if (loader) delete loader;
		loader = new ImageLabelLoadWorker();
	}

	void takePending() {
		if (!loader) createLoader();
		if (cleared) return;
		Image img{};
		{
			std::lock_guard<std::mutex> lk(loader->pendingMutex);
			img = loader->pending;
			loader->pending = Image{};
		}
		if (!img.data) return;

		if (imageIfMemory.data) SIMPLEUI_CORE::UnloadImage(imageIfMemory);
		imageIfMemory = img;
		currentPair = "";

		if (!UseAtlas and notAtlasTexture.id
			and notAtlasTexture.width == img.width
			and notAtlasTexture.height == img.height) {
			SIMPLEUI_CORE::UpdateTexture(notAtlasTexture, img.data);
		} else {
			updImg();
		}
	}

	void updImg() {
		if (UseAtlas and lastA != UseAtlas) {
			if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
			notAtlasTexture.id = 0;
		} else if (!UseAtlas and lastA != UseAtlas) {
			if (tex.id and tex.currentAtlas) tex.currentAtlas->remove(tex);
		}

		if (UseAtlas) {
			if (tex.id == 0 and imageIfMemory.data and currentPair.empty()) {
				tex = LoadTextureOnAtlas(imageIfMemory);
				sizeOnAtlas = tex.size;
			} else if (tex.id != 0 and imageIfMemory.data and currentPair.empty()) {
				if ((sizeOnAtlas.x < imageIfMemory.width or sizeOnAtlas.y < imageIfMemory.height)) {
					UnloadTextureFromAtlas(tex);

					tex = LoadTextureOnAtlas(imageIfMemory);
					sizeOnAtlas = tex.size;
				} else {
					if (tex.currentAtlas) {
						tex.currentAtlas->update(tex, imageIfMemory);
						sizeOnAtlas = {(float)(imageIfMemory.width), (float)(imageIfMemory.height)};
					}
				}
			}
		} else {
			if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
			if (imageIfMemory.data) notAtlasTexture = SIMPLEUI_CORE::LoadTextureFromImage(imageIfMemory);
		}
	}
protected:
	ImageLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
	ImageLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }

	ImageLabel() = delete;

	~ImageLabel() override {
		if (loader) {
			if (loader->worker.joinable()) loader->worker.join();
			if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
			delete loader;
		}
		if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
		if (tex.id != 0 and imageIfMemory.data) UnloadTextureFromAtlas(tex);
		if (imageIfMemory.data) SIMPLEUI_CORE::UnloadImage(imageIfMemory);
	}
public:
	ImageOverlayFormat Overlay = ImageOverlayFormat::IMAGE_FIT;
	float ImageTransparency = 0.0f;
	Color ImageColor = { 255,255,255,255 };
	bool RoundImage = false;
	bool UseAtlas = true; // Using own Texture for Images which loaded from memory
	int ImageGradientIndex = -1;
	int ImageGradientRotation = 0;

	void SetImage(const std::string& name = "") {
		if (imageIfMemory.data) {
			SIMPLEUI_CORE::UnloadImage(imageIfMemory);
			imageIfMemory = Image{};
			UnloadTextureFromAtlas(tex);
		}

		auto pair = getImage(name);
		if (!pair.first.data) {
			if (imageNotFoundCooldown > 0.5f) {
				imageNotFoundCooldown = 0;
				std::cout << "Image \"" << name << "\" was not found (" << Name << " | " << this << ")" << std::endl;
			}

			imageNotFoundCooldown += SIMPLEUI_CONTEXT::DeltaTime;
		}

		tex = pair.second;
		sizeOnAtlas = tex.size;
		currentPair = name;

		if (loader) {
			std::lock_guard<std::mutex> lk(loader->pendingMutex);
			++loader->generation;
			if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
			loader->pending = Image{};
		}

		cleared = false;
	}

	void GenMipmaps() {
		if (!UseAtlas and notAtlasTexture.id) {
			SIMPLEUI_CORE::GenTextureMipmaps(notAtlasTexture);
		} 
	}

	void ClearImage() {
		if (currentPair.empty() and imageIfMemory.data) {
			if (UseAtlas) {
				if (tex.id and tex.currentAtlas) tex.currentAtlas->remove(tex);
			} else {
				if (notAtlasTexture.id) SIMPLEUI_CORE::UnloadTexture(notAtlasTexture);
				notAtlasTexture.id = 0;
			}

			if (imageIfMemory.data) UnloadImage(imageIfMemory);
			imageIfMemory.data = nullptr;
			imageIfMemory.width = 0;
			imageIfMemory.height = 0;

			cleared = true;
		}
	}

	void Draw() override {
		if (!Visible) return;

		Object2D::Draw();

		takePending();

		Rectangle b = GetRotatedBounds();
		if (b.x + b.width + BorderThickness < 0
			or b.x - BorderThickness > SIMPLEUI_CONTEXT::winWidth
			or b.y + b.height + BorderThickness < 0
			or b.y - BorderThickness > SIMPLEUI_CONTEXT::winHeight) {
			return;
		}

		#ifdef SIMPLEUI_MOBILE
			if (GPUdeadTexturedObjects) {
				tex.id = 0;
				notAtlasTexture.id = 0;
				GPUdeadTexturedObjects = false;
			}
		#endif

		if (UseAtlas != lastA or !notAtlasTexture.id or !notAtlasTexture.id) {
			updImg();
			lastA = UseAtlas;
		}

		if ((UseAtlas ? tex.id : notAtlasTexture.id)) {
			Vector2 s = {sizeOnAtlas.x, sizeOnAtlas.y};
			if (!UseAtlas) {
				s = {(float)notAtlasTexture.width, (float)notAtlasTexture.height};
			}

			Rectangle destRec = { RealPos.x, RealPos.y, RealSize.x, RealSize.y };
			Rectangle srcRec = { 0, 0, s.x, s.y };

			if (Overlay == ImageOverlayFormat::IMAGE_FIT) {
				float imageAspect = (float)s.x / s.y;
				float rectAspect = RealSize.x / RealSize.y;

				if (imageAspect > rectAspect) {
					float scaledHeight = RealSize.x / imageAspect;
					destRec.y += (RealSize.y - scaledHeight) / 2.0f;
					destRec.height = scaledHeight;
				} else {
					float scaledWidth = RealSize.y * imageAspect;
					destRec.x += (RealSize.x - scaledWidth) / 2.0f;
					destRec.width = scaledWidth;
				}
			} else if (Overlay == ImageOverlayFormat::IMAGE_CROP) {
				float imageAspect = (float)s.x / s.y;
				float rectAspect = RealSize.x / RealSize.y;

				if (imageAspect > rectAspect) {
					float cropWidth = s.y * rectAspect;
					srcRec.x = (s.x - cropWidth) / 2.0f;
					srcRec.width = cropWidth;
				} else {
					float cropHeight = s.x / rectAspect;
					srcRec.y = (s.y - cropHeight) / 2.0f;
					srcRec.height = cropHeight;
				}
			}

			srcRec.x = std::floorf(srcRec.x);
			srcRec.y = std::floorf(srcRec.y);
			srcRec.width = std::ceilf(srcRec.width);
			srcRec.height = std::ceilf(srcRec.height);

			destRec.x = std::floorf(destRec.x);
			destRec.y = std::floorf(destRec.y);
			destRec.width = std::ceilf(destRec.width);
			destRec.height = std::ceilf(destRec.height);

			if (UseAtlas) {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(tex, RealPos, RealSize, srcRec, destRec, { OriginOffset.x + Origin.x * RealSize.x, OriginOffset.y + Origin.y * RealSize.y }, RealRotation, { ImageColor.r, ImageColor.g, ImageColor.b, (unsigned char)(ImageColor.a * (1 - ImageTransparency)) }, (RoundImage ? Roundness : 0), ImageGradientIndex, ImageGradientRotation);
			} else {
				SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(notAtlasTexture, RealPos, RealSize, srcRec, destRec, { OriginOffset.x + Origin.x * RealSize.x, OriginOffset.y + Origin.y * RealSize.y }, RealRotation, { ImageColor.r, ImageColor.g, ImageColor.b, (unsigned char)(ImageColor.a * (1 - ImageTransparency)) }, (RoundImage ? Roundness : 0), ImageGradientIndex, ImageGradientRotation);
			}
		} else {
			if (currentPair.empty() or imageIfMemory.data) return;
			SetImage(currentPair);
		}
	}

	void UpdateImageFromMemory(const std::string& type, std::vector<unsigned char> data) {
		if (!loader) createLoader();

		if (loader->decoding.exchange(true)) return;
		if (loader->worker.joinable()) loader->worker.join();

		loader->worker = std::thread([this, type, data = std::move(data), g = ++loader->generation] {
			Image img = SIMPLEUI_CORE::LoadImageFromMemory(type.c_str(), data.data(), (int)data.size());

			if (img.data) {
				std::lock_guard<std::mutex> lk(loader->pendingMutex);
				if (loader->generation != g) {
					SIMPLEUI_CORE::UnloadImage(img);
				} else {
					if (loader->pending.data) SIMPLEUI_CORE::UnloadImage(loader->pending);
					loader->pending = img;
				}
			}

			loader->decoding = false;
		});

		cleared = false;
	}

	ImageLabel* Clone() const override {
		ImageLabel* i = new ImageLabel(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;
		i->loader = nullptr;
		i->notAtlasTexture = Texture{};
		i->cleared = false;

		i->basicCloneOperation(const_cast<ImageLabel*>(this));

		if (imageIfMemory.data) {
			i->imageIfMemory = SIMPLEUI_CORE::ImageCopy(imageIfMemory);
			i->tex.id = 0;
			i->updImg();
		}

		return i;
	}

	static ImageLabel* New(Instance* parent = nullptr) {
		ImageLabel* i = new ImageLabel(parent);
		return i;
	}
};

class TextureLabel : public Object2D {
	constexpr static const char* DefaultName = "TextureLabel";
	constexpr static InstanceType DefaultClass = TEXTURELABEL;

	Image img{};
	bool imageLoadedWhileNotReady = false;
	Texture texture{};
	bool owner = false;

	void SetSize(int w, int h) {
		if (texture.id == 0 or texture.width != w or texture.height != h or !owner) {
			owner = true;
			if (texture.id != 0) SIMPLEUI_CORE::UnloadTexture(texture);

			Image img = SIMPLEUI_CORE::GenImageColor(w, h, SIMPLEUI_CORE::BLANK);
			texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
			SIMPLEUI_CORE::UnloadImage(img);
		}
	}
protected:
	TextureLabel(bool a) : Object2D(a) { Name = DefaultName; Class = DefaultClass; };
	TextureLabel(Instance* p) : Object2D(p) { Name = DefaultName; Class = DefaultClass; }

	TextureLabel() = delete;

	~TextureLabel() override {
		if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);
	}
public:
	Color TextureColor = { 255,255,255,255 };
	bool RoundTexture = false;

	void Draw() override {
		if (Visible) {
			Object2D::Draw();

			#ifdef SIMPLEUI_MOBILE
				if (GPUdeadTexturedObjects) {
					texture.id = 0;

					if (img.data) {
						UpdateData(img.data, img.width, img.height);
					}

					GPUdeadTexturedObjects = false;
				}
			#endif

			if (imageLoadedWhileNotReady) {
				imageLoadedWhileNotReady = false;

				if (img.data != nullptr) {
					if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);

					owner = true;
					texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
					SIMPLEUI_CORE::SetTextureFilter(texture, SIMPLEUI_CORE::FILTER_BILINEAR);
					SIMPLEUI_CORE::UnloadImage(img);
				}
			}

			Rectangle b = GetRotatedBounds();
			if (b.x + b.width + BorderThickness < 0
				or b.x - BorderThickness > SIMPLEUI_CONTEXT::winWidth
				or b.y + b.height + BorderThickness < 0
				or b.y - BorderThickness > SIMPLEUI_CONTEXT::winHeight) {
				return;
			}

			if (texture.id == 0) {
				return;
			}

			SIMPLEUI_GRAPHICS_WRAPS::DrawTexturePro(texture, RealPos, RealSize, { 0,0,(float)texture.width,(float)texture.height }, { RealPos.x, RealPos.y, RealSize.x, RealSize.y }, { Origin.x * RealSize.x + OriginOffset.x, Origin.y * RealSize.y + OriginOffset.y }, RealRotation, TextureColor, {RoundTexture ? Roundness : 0});
		}
	}

	void UpdateWithType(const std::string& type, std::vector<unsigned char>& data) {
		if (!IsWindowReady()) {
			if (imageLoadedWhileNotReady) {
				SIMPLEUI_CORE::UnloadImage(img);
			}
		}

		img = SIMPLEUI_CORE::LoadImageFromMemory(type.c_str(), data.data(), data.size());

		if (img.data == nullptr) return;
		if (texture.id != 0 and owner) SIMPLEUI_CORE::UnloadTexture(texture);

		if (IsWindowReady()) {
			imageLoadedWhileNotReady = false;

			owner = true;
			texture = SIMPLEUI_CORE::LoadTextureFromImage(img);
			SIMPLEUI_CORE::GenTextureMipmaps(texture);
			SIMPLEUI_CORE::SetTextureFilter(texture, SIMPLEUI_CORE::FILTER_BILINEAR);
			SIMPLEUI_CORE::UnloadImage(img);
		} else {
			imageLoadedWhileNotReady = true;
		}
	}

	void UpdateData(std::vector<char>& data, int w, int h) {
		SetSize(w, h);
		SIMPLEUI_CORE::UpdateTexture(texture, data.data());
		owner = true;
	}

	void UpdateData(const void* rgba, int w, int h) {
		SetSize(w, h);
		SIMPLEUI_CORE::UpdateTexture(texture, rgba);
		owner = true;
	}

	TextureLabel* Clone() const override {
		TextureLabel* i = new TextureLabel(*this);
		i->UpdateAllVectorPointers();
		i->posOrSizeChangedResult = true;

		i->basicCloneOperation(const_cast<TextureLabel*>(this));

		i->owner = false;
		i->texture = Texture{};

		return i;
	}

	static TextureLabel* New(Instance* parent = nullptr) {
		TextureLabel* i = new TextureLabel(parent);
		return i;
	}
};

inline void Object2D::PosOrSizeChanged() {
	SIMPLEUI_CONTEXT::sceneDirty = true;
	posOrSizeChangedResult = true;

	Instance* scrollChild = (Parent and Parent->Class == SCROLLFRAME ? this : getAncestorWhichParentIsScrollFrame(this));

	if (scrollChild) {
		static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
	}
}

namespace SIMPLEUI_CONTEXT {
	inline std::vector<std::tuple<Instance*, int, EventType, InstanceCallback, SIMPLEUI_CORE::MouseButton>> EventToAdd;
	inline std::vector<std::tuple<Instance*, int>> EventToRemove;
}

inline int Instance::AddEvent(EventType t, InstanceCallback f, SIMPLEUI_CORE::MouseButton m = MOUSE_NONE) {
	SIMPLEUI_CONTEXT::EventToAdd.push_back({this, currentEventID, t, f, m});
	return currentEventID++;
}

inline void Instance::RemoveEvent(int id) {
	SIMPLEUI_CONTEXT::EventToRemove.push_back({this, id});
}

inline void Instance::SetParent(Instance* ptr) {
	if (ptr == this or ptr == Parent) return;
	if (ptr and (DestroyCalled or ptr->DestroyCalled)) return;
	for (Instance* p = ptr; p; p = p->Parent) {
		if (p == this) return;
	}

	SIMPLEUI_CONTEXT::changedParentThisFrame = true;
	SIMPLEUI_CONTEXT::sceneDirty = true;

	if (Parent and !DontSeekParent) {
		Instance* scrollChild = (Parent->Class == SCROLLFRAME ? this : getAncestorWhichParentIsScrollFrame(this));

		if (scrollChild) {
			static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
		}

		for (int i = 0; i < Parent->Children.size(); i++) {
			if (Parent->Children[i] == this) {
				Parent->Children.erase(Parent->Children.begin() + i);
				break;
			}
		}

		Parent->childsRemovedInFrame.push_back({UniqueID, this});
	}

	Parent.SetDirectly(ptr);

	if (ptr) {
		ptr->Children.push_back(this);
		ptr->childsAddedInFrame.push_back({UniqueID, this});
		ptr->updateChildrenZIndex = true;

		Instance* asc = FindFirstAncestorOfClass(SCROLLFRAME);

		if (asc) {
			static_cast<ScrollFrame*>(asc)->UpdateSectors(this);
		}
	}
}

namespace SIMPLEUI_CONTEXT {
	inline void CollectDeadObjects() {
		for (int i = 0; i < WillDelete.size(); i++) {
			delete WillDelete[i];
		}

		WillDelete.clear();
	}
}

inline void Delete(Instance* ptr) {
	if (!ptr) return;
	if (ptr == GetRoot()) {
		std::cout << YELLOW_ANSI << "Root object has resistance from deleting" << DEFAULT_ANSI << std::endl;
		return;
	}
	if (ptr->DestroyCalled) return;
	ptr->DestroyCalled = true;

	SIMPLEUI_CONTEXT::deletedObjectsByID[ptr->UniqueID] = 1;

	SIMPLEUI_CONTEXT::sceneDirty = true;

	auto it = Animate::ActiveSafeAnimationsLinks.find(ptr);
	if (it != Animate::ActiveSafeAnimationsLinks.end()) {
		while (it->second.size()) {
			Animate::deleteCurrent(it->second[0]);
		}

		Animate::ActiveSafeAnimationsLinks.erase(ptr);
	}

	auto it2 = SIMPLEUI_CONTEXT::SafeActiveSignals.find(ptr);
	if (it2 != SIMPLEUI_CONTEXT::SafeActiveSignals.end()) {
		for (auto sig : it2->second) {
			delete sig;
		}

		SIMPLEUI_CONTEXT::SafeActiveSignals.erase(ptr);
	}

	ptr->SetParent(nullptr);
	ptr->DeleteAllChildren();

	if (ptr == SIMPLEUI_CONTEXT::FocusedTextBox) SIMPLEUI_CONTEXT::FocusedTextBox = nullptr;
	if (ptr == SIMPLEUI_CONTEXT::higherObject) SIMPLEUI_CONTEXT::higherObject = nullptr;

	SIMPLEUI_CONTEXT::WillDelete.push_back(ptr);
}

inline void Instance::DeleteAllChildren() {
	if (!DontSeekParent and Parent) {
		Instance* scrollChild = (this->Parent->Class == SCROLLFRAME ? this : getAncestorWhichParentIsScrollFrame(this));

		if (scrollChild) {
			static_cast<ScrollFrame*>(scrollChild->Parent)->UpdateSectors(scrollChild);
		}
	}

	for (int i = 0; i < Children.size(); i++) {
		Instance* c = Children[i];
		if (!c->DestroyCalled) c->DontSeekParent = true;
		childsRemovedInFrame.push_back({ c->UniqueID, c });
		Delete(c);
	}

	Children.clear();

	if (Class == SCROLLFRAME) {
		for (auto& [c1, layer] : static_cast<ScrollFrame*>(this)->Grid) {
			for (auto& [c2, sec] : layer) {
				delete sec;
			}
		}

		static_cast<ScrollFrame*>(this)->Grid.clear();
		static_cast<ScrollFrame*>(this)->SectorsOnObject.clear();
		static_cast<ScrollFrame*>(this)->Tick.clear();
		static_cast<ScrollFrame*>(this)->isTick.clear();
		static_cast<ScrollFrame*>(this)->sectorsOnView.clear();
		static_cast<ScrollFrame*>(this)->toUpdateSectors.clear();
	}
}

inline Instance::Instance(Instance* p) : Parent(this), UniqueID(SIMPLEUI_CONTEXT::currentUniqueObjectID++) {
	SIMPLEUI_CONTEXT::sceneDirty = true;
	SIMPLEUI_CONTEXT::deletedObjectsByID.push_back(0);

	Parent = p;
}

inline void Object2D::EventHandler() {
	if (events.empty()) return;

	bool mouseOnObject = false;
	bool mouseCalculated = false;
	bool hasStartHold1 = false;
	bool hasStartHold2 = false;
	bool hasStartHold3 = false;

	std::function<void(Instance*)> mouseReleased1;
	std::function<void(Instance*)> mouseReleased2;
	std::function<void(Instance*)> mouseReleased3;

	Instance* higherObject = SIMPLEUI_CONTEXT::higherObject;
	Instance* PreviousHigherObject = SIMPLEUI_CONTEXT::PreviousHigherObject;

	for (const auto& [id, type, func, mouse] : events) {
		switch (type) {
			case TICK: {
				func(this);
				break;
			} case MOUSE_ENTER: {
				bool entered = false;
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
					mouseCalculated = true;
				}

				if (mouseOnObject) {
					bool enterAllowed = EECenterAllowed();

					if (Visible and ((higherObject == this and PreviousHigherObject != this) or enterAllowed)) {
						entered = true;
					}
				}

				if (entered and !MouseEntered) {
					MouseEntered = true;
					func(this);
				}
				break;
			} case MOUSE_LEAVE: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
					mouseCalculated = true;
				}

				bool enterAllowed = EECenterAllowed();

				if (MouseEntered and (!Visible or !mouseOnObject or !enterAllowed)) {
					MouseEntered = false;
					func(this);
				}
				break;
			} case MOUSE_CLICK: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
					mouseCalculated = true;
				}

				if (IsMouseButtonPressed(mouse) and mouseOnObject and higherObject == this) {
					func(this);
				}
				break;
			} case MOUSE_HOLD_START: {
				if (!mouseCalculated) {
					mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
					mouseCalculated = true;
				}

				if (IsMouseButtonPressed(mouse) and mouseOnObject and higherObject == this) {
					if (mouse == MOUSE_LEFT) {
						startedOnObject1 = true;
					} else if (mouse == MOUSE_RIGHT) {
						startedOnObject2 = true;
					} else if (mouse == MOUSE_MIDDLE) {
						startedOnObject3 = true;
					}
					func(this);
				}

				if (mouse == MOUSE_LEFT) {
					hasStartHold1 = true;
				} else if (mouse == MOUSE_RIGHT) {
					hasStartHold2 = true;
				} else if (mouse == MOUSE_MIDDLE) {
					hasStartHold3 = true;
				}

				break;
			} case MOUSE_HOLD_END: {
				if (IsMouseButtonReleased(mouse)) {
					if (mouse == MOUSE_LEFT) {
						mouseReleased1 = func;
					} else if (mouse == MOUSE_RIGHT) {
						mouseReleased2 = func;
					} else if (mouse == MOUSE_MIDDLE) {
						mouseReleased3 = func;
					}
				}
				break;
			} case CHILD_ADDED: {
				for (auto& [id, ptr] : childsAddedInFrame) {
					func(this, (SIMPLEUI_CONTEXT::deletedObjectsByID[id] ? nullptr : ptr));
				}
				
				break;
			} case CHILD_REMOVED: {
				for (auto& [id, ptr] : childsRemovedInFrame) {
					func(this, (SIMPLEUI_CONTEXT::deletedObjectsByID[id] ? nullptr : ptr));
				}
				break;
			} case TEXT_CHANGED: {
				if (Class == TEXTLABEL) {
					if (static_cast<TextLabel*>(this)->Text.isChanged()) {
						func(this);
					}
				} else if (Class == TEXTBOX) {
					if (static_cast<TextBox*>(this)->Text.isChanged()) {
						func(this);
					}
				}
				break;
			}
		}
	}

	if (not hasStartHold1 and IsMouseButtonPressed(MOUSE_LEFT) and higherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject1 = true;
		}
	}

	if (not hasStartHold2 and IsMouseButtonPressed(MOUSE_RIGHT) and higherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject2 = true;
		}
	}

	if (not hasStartHold3 and IsMouseButtonPressed(MOUSE_MIDDLE) and higherObject == this) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) {
			startedOnObject3 = true;
		}
	}

	if (mouseReleased1 and startedOnObject1) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased1(this);
	}
	if (mouseReleased2 and startedOnObject2) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased2(this);
	}
	if (mouseReleased3 and startedOnObject3) {
		if (!mouseCalculated) {
			mouseOnObject = PointInObject(SIMPLEUI_CONTEXT::mousePosition);
			mouseCalculated = true;
		}

		if (mouseOnObject) mouseReleased3(this);
	}

	if (IsMouseButtonReleased(MOUSE_LEFT)) {
		startedOnObject1 = false;
	}
	if (IsMouseButtonReleased(MOUSE_RIGHT)) {
		startedOnObject2 = false;
	}
	if (IsMouseButtonReleased(MOUSE_MIDDLE)) {
		startedOnObject3 = false;
	}
}

inline void DrawFrame(Instance* StartInstance) {
    SIMPLEUI_CONTEXT::sceneDirty = false;

    std::function<void(Instance*)> GPUdeadRec = [&GPUdeadRec](Instance* parent){
        if (Is2DInheritor(parent)) {
            static_cast<Object2D*>(parent)->GPUdeadTexturedObjects = true;
        }
        for (Instance* child : parent->Children) {
            GPUdeadRec(child);
        }
    };

    #ifdef SIMPLEUI_MOBILE
        if (SIMPLEUI_CORE::g.inBackground) {
            if (SIMPLEUI_CORE::g.ownsWindow) SIMPLEUI_CORE::EndDrawing();
            return;
        }

        if (SIMPLEUI_CORE::g.needsGpuReload and SDL_GL_GetCurrentContext()) {
            SIMPLEUI_CORE::g.needsGpuReload = false;
			
            SIMPLEUI_CONTEXT::RectangleRoundnessShader = LoadNewShaderFromMemory(SIMPLEUI_CONTEXT::RectangleRoundnessShaderVertexBytes, SIMPLEUI_CONTEXT::RectangleRoundnessShaderFragmentBytes);
            SIMPLEUI_CONTEXT::CurrentCustomShader = -1;

            while (!SIMPLEUI_CONTEXT::AtlasArray.empty()) {
                delete SIMPLEUI_CONTEXT::AtlasArray[0];
            }

           	RectGPU::Invalidate();
			SIMPLEUI_CONTEXT::UpdateStaticShader = true;

            SIMPLEUI_CONTEXT::AtlasScratch.id = 0;
            SIMPLEUI_CONTEXT::AtlasScratch.texture.id = 0;
            SIMPLEUI_CONTEXT::AtlasScratch.texture.width = 0;
            SIMPLEUI_CONTEXT::AtlasScratch.texture.height = 0;

            for (auto& [id, grad] : SIMPLEUI_CONTEXT::Gradients) {
                grad->tex.id = 0;
                grad->tex.size.x = 0;
                grad->tex.size.y = 0;
                grad->needUpdate = true;
            }

            for (FT_TextManagement::FT_Font& font : FT_TextManagement::Fonts) {
                font.glyphs_.clear();
                font.lineCache.clear();
                font.bigLayouts.clear();
                font.layouts.clear();
            }

			FT_TextManagement::GlyphAtlas = nullptr;

            for (auto& [str, pair] : SIMPLEUI_CONTEXT::loadedImages) {
                pair.second = LoadTextureOnAtlas(pair.first);
            }

            GPUdeadRec(StartInstance);
        }
    #endif

    if (SIMPLEUI_CORE::g.ownsWindow) {
        SIMPLEUI_CORE::BeginDrawing();

        #ifdef SIMPLEUI_MOBILE
            if (SIMPLEUI_CORE::g.needsGpuReload) {
                SIMPLEUI_CORE::EndDrawing();
                return;
            }
        #endif

        SIMPLEUI_CORE::ClearBackground(SIMPLEUI_CONTEXT::WindowColor);
    }

    StartInstance->Update(SIMPLEUI_CONTEXT::windowSizeChanged);
    FlushRectanglesBatch();

    if (SIMPLEUI_CORE::g.ownsWindow) {
        SIMPLEUI_CORE::EndDrawing();
    }
}

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
#include <SUIextension.h>
#endif

namespace SIMPLEUI_DEBUG {
	inline bool fpsVisible = false;
	inline TextLabel* labelFPS = nullptr;
	inline Object2D* background = nullptr;

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
	inline GraphBuilder* msGRAPH = nullptr;
	inline size_t msSEQ = -1;
#endif

	inline void toggleFPS() {
		auto upd = []() {
			if (!labelFPS) return;

			labelFPS->Text = "  " + std::to_string(SIMPLEUI_CONTEXT::accurateFPS) + " FPS  ";
			Color c =
				(SIMPLEUI_CONTEXT::accurateFPS > 200) ? Color{ 153, 255, 204, 255 } :
				(SIMPLEUI_CONTEXT::accurateFPS > 120) ? Color{ 0, 255, 0, 255 } :
				(SIMPLEUI_CONTEXT::accurateFPS > 60) ? Color{ 255, 255, 102, 255 } :
				(SIMPLEUI_CONTEXT::accurateFPS > 30) ? Color{ 255, 178, 102, 255 } :
				(SIMPLEUI_CONTEXT::accurateFPS > 15) ? Color{ 255, 102, 102, 255 } :
				Color{ 255, 0, 0, 255 };
			labelFPS->TextColor = c;
		};

		if (!background) {
			background = Object2D::New(GetRoot());
			background->BackgroundTransparency = 0.3;
			background->BackgroundColor = { 30, 30, 30, 255 };
			background->BorderColor = { 40, 40, 40, 255 };
			background->BorderTransparency = 0.5;
			background->BorderThickness = 2;
			background->Name = "Frametime debug";
			background->Active = false;

			float Y = 0.3;
#ifdef EXCLUDE_SIMPLEUI_EXTENSION
			Y = 0.05;
#endif

			background->Size = { 0.2, Y };
			background->Position = { 0.8, 0 };
			background->PositionOffset = { -3, 3 };
			background->ZIndex = 10000000;
			background->Visible = false;
			background->Roundness = 0.075;
		}

		if (!labelFPS and background) {
			labelFPS = TextLabel::New(background);
			labelFPS->BackgroundTransparency = 0.9;
			labelFPS->BackgroundColor = { 0, 0, 0, 255 };
			labelFPS->TextSize = -1;
			labelFPS->Name = "FPS label";
			labelFPS->Active = false;

			float Y = 0.15;
#ifdef EXCLUDE_SIMPLEUI_EXTENSION
			Y = 1;
#endif

			labelFPS->Size = { 1, Y };
			labelFPS->Roundness = 0.3;

			ChangedSignal<long>::New(SIMPLEUI_CONTEXT::accurateFPS, [upd]() {
				static int last = 0;
				if (last != SIMPLEUI_CONTEXT::accurateFPS or last == 0) {
					upd();
				}
			});
		}

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
		if (!msGRAPH and background) {
			msGRAPH = GraphBuilder::New(background);
			msGRAPH->Size = { 0.9, 0.78 };
			msGRAPH->Position = { 0.05, 0.2 };
			msGRAPH->BackgroundTransparency = 0.9;
			msGRAPH->BackgroundColor = { 0, 0, 0, 255 };
			msGRAPH->Roundness = 0.1;
			msGRAPH->Name = "Frametime graph";
			msGRAPH->IndependentValuesX = true;
			msSEQ = msGRAPH->CreateSequence("s");
			msGRAPH->SetSequenceThickness(msSEQ, 2);
			msGRAPH->SetSequenceColor(msSEQ, {190, 190, 190, 255});
			msGRAPH->MinimalValueToTextFunction([](long double value) {
				char buf[32];
				std::snprintf(buf, sizeof(buf), "%.2Lf", value * 1000);
				std::string s = buf;
				return s + " ms ";
			});
			msGRAPH->MaximalValueToTextFunction([](long double value) { 
				char buf[32];
				std::snprintf(buf, sizeof(buf), "%.2Lf", value * 1000);
				std::string s = buf;
				return s + " ms ";
			});
			msGRAPH->SizeOfLeftInfo = { 0, 0.3 };
			msGRAPH->TextColor = { 190, 190, 190, 255 };

			size_t seq = msGRAPH->CreateSequence("s");
			msGRAPH->SetSequenceThickness(seq, 2);
			msGRAPH->SetSequenceColor(seq, { 170, 0, 0, 255 });
			msGRAPH->AddValueToSequence(seq, 0.017);
			msGRAPH->AddValueToSequence(seq, 0.017);
		}
#endif

		upd();

		if (background) {
			background->Visible = !background->Visible;
			fpsVisible = background->Visible;
		}
	}


	inline std::vector<double> msBuffer;
	inline double msAccum = 0.0;
	inline constexpr double msFlushInterval = 0.1;
	inline constexpr size_t msMaxPoints = 1000;

	inline void updateGraph() {
#ifndef EXCLUDE_SIMPLEUI_EXTENSION
		if (!msGRAPH or !msGRAPH->Visible) {
			msBuffer.clear();
			msAccum = 0.0;
			return;
		}

		msBuffer.push_back(SIMPLEUI_CONTEXT::DeltaTime);
		msAccum += SIMPLEUI_CONTEXT::DeltaTime;

		if (msAccum < msFlushInterval) return;

		size_t current = msGRAPH->GetSequenceValues(msSEQ).size();
		size_t incoming = std::min(msBuffer.size(), msMaxPoints);
		size_t skip = msBuffer.size() - incoming;

		size_t overflow = (current + incoming > msMaxPoints) ? current + incoming - msMaxPoints : 0;
		for (size_t i = 0; i < overflow; i++) {
			msGRAPH->RemoveIndexFromSequence(msSEQ, 0);
		}

		for (size_t i = skip; i < msBuffer.size(); i++) {
			msGRAPH->AddValueToSequence(msSEQ, msBuffer[i]);
		}

		msBuffer.clear();
		msAccum = 0.0;
#endif
	}

	inline void toggleFrameTimeGraph() {
		if (!SIMPLEUI_CONTEXT::ALLOW_DEBUG) return;
#ifndef EXCLUDE_SIMPLEUI_EXTENSION
		toggleFPS();
		if (msGRAPH) {
			msGRAPH->Visible = !msGRAPH->Visible;

			if (labelFPS) {
				labelFPS->Size.y = msGRAPH->Visible ? 0.15 : 1;
			}

			if (background) {
				background->Size.y = msGRAPH->Visible ? 0.3 : 0.05;
			}
		}
		toggleFPS();
#endif
	}

	inline int typeFPS[4]{
		60,
		144,
		-1,
		0
	};
	inline Color DefaultDebugColor = { 153, 204, 255, 255 };
	inline Color typeColor[9] = {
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
	inline int currentColor = 0;

	inline ScrollFrame* console = nullptr;
	inline std::vector<std::string> textQueue;

	inline void print(const std::string& text) {
		if (!console) { textQueue.push_back(text); return; }
		TextLabel* sas = TextLabel::New(console);
		sas->BackgroundTransparency = 1;
		sas->TextColor = typeColor[currentColor]; sas->TextSize = -1;
		sas->FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
		sas->TextAnchor = TextAnchorEnum::W;
		int n = console->Children.size();
		sas->Name = std::to_string(n);
		sas->Text = text;
		sas->Size = Vector2{ 1, 0.05 };
		sas->Position = Vector2{ 0, 0.05f * (n - 1) };
		console->CanvasSize.y += 0.05 - (n > 20 ? 0 : 0.05);
		console->CanvasPosition.y = console->CanvasSize.y - 1;
	}

	inline Object2D* debugMenu = nullptr;
	inline bool Animations = true; // SOON
	inline int currentFPSindex = 3;
	inline bool lowGraphicsMode = false; // SOON

	inline int getCurrentMaxFPS() {
		return typeFPS[currentFPSindex] == 0 ? GetMonitorRefreshRate(GetCurrentMonitor()) : typeFPS[currentFPSindex];
	}

	inline Object2D* treeFrame = nullptr;
	inline Instance* currentInstance = nullptr;

	inline void initDebug() {
		if (debugMenu) return;
		debugMenu = Object2D::New(GetRoot());
		debugMenu->Size = Vector2{ 1,1 };
		debugMenu->BackgroundTransparency = 0.9;
		debugMenu->BackgroundColor = DefaultDebugColor;
		debugMenu->Visible = false;
		debugMenu->ZIndex = 100000;
		debugMenu->Name = "debugMenu";

		TextLabel* lowerName = TextLabel::New(debugMenu);
		lowerName->Name = "debugName";
		lowerName->Text = "(F2) Debug Menu";
		lowerName->BackgroundColor = { 0,0,0,255 };
		lowerName->TextSize = -1;
		lowerName->TextColor = DefaultDebugColor;
		lowerName->Position = Vector2{ 0.03f, 0.9f };
		lowerName->Size = Vector2{ 0.24, 0.1 };
		lowerName->TextAnchor = TextAnchorEnum::SE;
		lowerName->BackgroundTransparency = 1;
		lowerName->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;

		/************************
		*       Settings        *
		************************/

		Object2D* SettingsFrame = Object2D::New(debugMenu);
		SettingsFrame->Size = Vector2{ 0.4, 0.25 };
		SettingsFrame->Position = Vector2{ 0.04, 0.03 };
		SettingsFrame->BackgroundTransparency = 0.2;
		SettingsFrame->BorderColor = DefaultDebugColor;
		SettingsFrame->BackgroundColor = { 0,0,0,255 };
		SettingsFrame->BorderThickness = 3;
		SettingsFrame->Name = "SettingsFrame";

		TextLabel* SettingsName = TextLabel::New(SettingsFrame);
		SettingsName->Name = "SettingsName";
		SettingsName->Text = "Settings";
		SettingsName->TextSize = -1;
		SettingsName->TextColor = DefaultDebugColor;
		SettingsName->Position = Vector2{ 0.5, 0 };
		SettingsName->AnchorPosition = Vector2{ 0.5, 0 };
		SettingsName->Size = Vector2{ 0.8, 0.1 };
		SettingsName->TextAnchor = TextAnchorEnum::CENTER;
		SettingsName->BackgroundTransparency = 1;
		SettingsName->BackgroundColor = { 0,0,0,255 };
		SettingsName->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;

		TextLabel* AnimLabel = TextLabel::New(SettingsFrame);
		AnimLabel->Size = Vector2{ 0.7, 0.2 };
		AnimLabel->BackgroundTransparency = 1;
		AnimLabel->BackgroundColor = { 0,0,0,255 };
		AnimLabel->Position = Vector2{ 0, 0.1 };
		AnimLabel->Text = " Animations";
		AnimLabel->TextAnchor = TextAnchorEnum::W;
		AnimLabel->TextSize = -1;
		AnimLabel->TextColor = DefaultDebugColor;
		AnimLabel->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		AnimLabel->Name = "animLabel";

		TextLabel* AnimButton = TextLabel::New(SettingsFrame);
		AnimButton->Size = Vector2{ 0.19, 0.15 };
		AnimButton->BackgroundColor = Animations ? Color{ 204, 255, 204, 255 } : Color{ 255, 204, 204, 255 };
		AnimButton->Position = Vector2{ 0.8, 0.125 };
		AnimButton->Text = Animations ? " On " : " Off ";
		AnimButton->TextAnchor = TextAnchorEnum::W;
		AnimButton->TextSize = -1;
		AnimButton->TextColor = { 0,0,0,255 };
		AnimButton->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		AnimButton->Name = "animButton";
		AnimButton->Active = true;
		AnimButton->AddEvent(MOUSE_CLICK, [](Instance* t) {Animations = !Animations; }, MOUSE_LEFT);
		AnimButton->Roundness = 0.3;

		TextLabel* LGMlabel = TextLabel::New(SettingsFrame);
		LGMlabel->Size = Vector2{ 0.7, 0.2 };
		LGMlabel->BackgroundTransparency = 1;
		LGMlabel->BackgroundColor = { 0,0,0,255 };
		LGMlabel->Position = Vector2{ 0, 0.3 };
		LGMlabel->Text = " Low Graphics Mode";
		LGMlabel->TextAnchor = TextAnchorEnum::W;
		LGMlabel->TextSize = -1;
		LGMlabel->TextColor = DefaultDebugColor;
		LGMlabel->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		LGMlabel->Name = "LGMlabel";

		TextLabel* LGMbutton = TextLabel::New(SettingsFrame);
		LGMbutton->Size = Vector2{ 0.19, 0.15 };
		LGMbutton->BackgroundColor = lowGraphicsMode ? Color{ 204, 255, 204, 255 } : Color{ 255, 204, 204, 255 };
		LGMbutton->Position = Vector2{ 0.8, 0.325 };
		LGMbutton->Text = lowGraphicsMode ? " On " : " Off ";
		LGMbutton->TextAnchor = TextAnchorEnum::W;
		LGMbutton->TextSize = -1;
		LGMbutton->TextColor = { 0,0,0,255 };
		LGMbutton->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		LGMbutton->Name = "LGMbutton";
		LGMbutton->Active = true;
		LGMbutton->AddEvent(MOUSE_CLICK, [](Instance* t) {lowGraphicsMode = !lowGraphicsMode; }, MOUSE_LEFT);
		LGMbutton->Roundness = 0.3;

		TextLabel* FPSlabel = TextLabel::New(SettingsFrame);
		FPSlabel->Size = Vector2{ 0.65, 0.2 };
		FPSlabel->BackgroundTransparency = 1;
		FPSlabel->BackgroundColor = { 0,0,0,255 };
		FPSlabel->Position = Vector2{ 0, 0.5 };
		FPSlabel->Text = " FPS mode";
		FPSlabel->TextAnchor = TextAnchorEnum::W;
		FPSlabel->TextSize = -1;
		FPSlabel->TextColor = DefaultDebugColor;
		FPSlabel->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		FPSlabel->Name = "FPSlabel";

		Object2D* FPSframe = TextLabel::New(SettingsFrame);
		FPSframe->Size = Vector2{ 0.3, 0.2 };
		FPSframe->BackgroundTransparency = 1;
		FPSframe->BackgroundColor = { 0,0,0,255 };
		FPSframe->Roundness = 0.3;
		FPSframe->Position = Vector2{ 0.7, 0.5 };
		FPSframe->Name = "FPSlabel";

		TextLabel* FPSleft = TextLabel::New(FPSframe);
		FPSleft->Size = Vector2{ 0.25, 0.6 };
		FPSleft->BackgroundTransparency = 1;
		FPSleft->BackgroundColor = { 0,0,0,255 };
		FPSleft->Position = Vector2{ 0.0, 0.2 };
		FPSleft->Text = "<";
		FPSleft->TextAnchor = TextAnchorEnum::CENTER;
		FPSleft->TextSize = -1;
		FPSleft->TextColor = DefaultDebugColor;
		FPSleft->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		FPSleft->Name = "FPSleft";
		FPSleft->Active = true;
		FPSleft->AddEvent(MOUSE_CLICK, [](Instance* t) { currentFPSindex--; currentFPSindex += 4; currentFPSindex = currentFPSindex % 4; }, MOUSE_LEFT);

		TextLabel* FPSquantity = TextLabel::New(FPSframe);
		FPSquantity->Size = Vector2{ 0.5, 1 };
		FPSquantity->BackgroundTransparency = 1;
		FPSquantity->BackgroundColor = { 0,0,0,255 };
		FPSquantity->Position = Vector2{ 0.25, 0 };
		std::ostringstream st; st << " " << typeFPS[currentFPSindex] << " ";
		FPSquantity->Text = currentFPSindex == 2 ? "FULL" : ((currentFPSindex == 3) ? "V-SYNC" : st.str());
		FPSquantity->TextSize = -1;
		FPSquantity->TextColor = DefaultDebugColor;
		FPSquantity->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		FPSquantity->Name = "FPSquantity";

		TextLabel* FPSright = TextLabel::New(FPSframe);
		FPSright->Size = Vector2{ 0.25, 0.6 };
		FPSright->BackgroundTransparency = 1;
		FPSright->BackgroundColor = { 0,0,0,255 };
		FPSright->Position = Vector2{ 0.75, 0.2 };
		FPSright->Text = ">";
		FPSright->TextAnchor = TextAnchorEnum::CENTER;
		FPSright->TextSize = -1;
		FPSright->TextColor = DefaultDebugColor;
		FPSright->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		FPSright->Name = "FPSright";
		FPSright->Active = true;
		FPSright->AddEvent(MOUSE_CLICK, [](Instance* t) { currentFPSindex++; currentFPSindex += 4; currentFPSindex = currentFPSindex % 4; }, MOUSE_LEFT);

		TextLabel* Colorlabel = TextLabel::New(SettingsFrame);
		Colorlabel->Size = Vector2{ 0.65, 0.2 };
		Colorlabel->BackgroundTransparency = 1;
		Colorlabel->BackgroundColor = { 0,0,0,255 };
		Colorlabel->Position = Vector2{ 0, 0.7 };
		Colorlabel->Text = " Menu color";
		Colorlabel->TextAnchor = TextAnchorEnum::W;
		Colorlabel->TextSize = -1;
		Colorlabel->TextColor = DefaultDebugColor;
		Colorlabel->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		Colorlabel->Name = "Colorlabel";

		Object2D* Colorframe = TextLabel::New(SettingsFrame);
		Colorframe->Size = Vector2{ 0.3, 0.2 };
		Colorframe->BackgroundTransparency = 1;
		Colorframe->BackgroundColor = { 0,0,0,255 };
		Colorframe->Roundness = 0.3;
		Colorframe->Position = Vector2{ 0.7, 0.7 };
		Colorframe->Name = "Colorframe";

		TextLabel* Colorleft = TextLabel::New(Colorframe);
		Colorleft->Size = Vector2{ 0.25, 0.6 };
		Colorleft->BackgroundTransparency = 1;
		Colorleft->BackgroundColor = { 0,0,0,255 };
		Colorleft->Position = Vector2{ 0.0, 0.2 };
		Colorleft->Text = "<";
		Colorleft->TextAnchor = TextAnchorEnum::CENTER;
		Colorleft->TextSize = -1;
		Colorleft->TextColor = DefaultDebugColor;
		Colorleft->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		Colorleft->Name = "Colorleft";
		Colorleft->Active = true;
		Colorleft->AddEvent(MOUSE_CLICK, [](Instance* t) { currentColor--; currentColor += 9; currentColor = currentColor % 9; }, MOUSE_LEFT);

		Object2D* ColorBlock = TextLabel::New(Colorframe);
		ColorBlock->Size = Vector2{ 0.5, 0.8 };
		ColorBlock->BackgroundColor = DefaultDebugColor;
		ColorBlock->Position = Vector2{ 0.25, 0.1 };
		ColorBlock->Roundness = 0.3;
		ColorBlock->Name = "ColorBlock";

		TextLabel* Colorright = TextLabel::New(Colorframe);
		Colorright->Size = Vector2{ 0.25, 0.6 };
		Colorright->BackgroundTransparency = 1;
		Colorright->BackgroundColor = { 0,0,0,255 };
		Colorright->Position = Vector2{ 0.75, 0.2 };
		Colorright->Text = ">";
		Colorright->TextAnchor = TextAnchorEnum::CENTER;
		Colorright->TextSize = -1;
		Colorright->TextColor = DefaultDebugColor;
		Colorright->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;
		Colorright->Name = "Colorright";
		Colorright->Active = true;
		Colorright->AddEvent(MOUSE_CLICK, [](Instance* t) { currentColor++; currentColor += 9; currentColor = currentColor % 9; }, MOUSE_LEFT);

		/******************
		*       logs      *
		******************/

		Object2D* LogsFrame = Object2D::New(debugMenu);
		LogsFrame->Size = Vector2{ 0.4, 0.6 };
		LogsFrame->Position = Vector2{ 0.04, 0.3 };
		LogsFrame->BackgroundTransparency = 0.2;
		LogsFrame->BackgroundColor = { 0,0,0,255 };
		LogsFrame->BorderColor = DefaultDebugColor;
		LogsFrame->BorderThickness = 3;
		LogsFrame->Name = "LogsFrame";

		TextLabel* LogsName = TextLabel::New(LogsFrame);
		LogsName->Name = "LogsName";
		LogsName->Text = "Logs";
		LogsName->TextSize = -1;
		LogsName->TextColor = DefaultDebugColor;
		LogsName->Position = Vector2{ 0.5, 0 };
		LogsName->AnchorPosition = Vector2{ 0.5, 0 };
		LogsName->Size = Vector2{ 0.8, 0.055 };
		LogsName->TextAnchor = TextAnchorEnum::CENTER;
		LogsName->BackgroundTransparency = 1;
		LogsName->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;

		console = ScrollFrame::New(LogsFrame);
		console->BackgroundColor = { 0,0,0,255 };
		console->BackgroundTransparency = 0.1;
		console->BorderThickness = 3;
		console->BorderColor = DefaultDebugColor;
		console->Size = Vector2{ 1, 0.93 };
		console->Position = Vector2{ 0, 0.07 };
		console->SliderColor = { 255,255,255,255 };
		console->Name = "consoleLogs";
		console->Active = true;
		print("Debug inited");
		for (int i = 0; i < textQueue.size(); i++) {
			print(textQueue[i]);
		}
		textQueue.clear();

		/********************
		* Objects hierarchy *
		********************/

		treeFrame = Object2D::New(debugMenu);
		treeFrame->Size = Vector2{ 0.49, 0.87 };
		treeFrame->Position = Vector2{ 0.47, 0.03 };
		treeFrame->BackgroundTransparency = 0.2;
		treeFrame->BackgroundColor = { 0,0,0,255 };
		treeFrame->BorderColor = DefaultDebugColor;
		treeFrame->BorderThickness = 3;
		treeFrame->Name = "treeFrame";
		treeFrame->Active = true;

		TextLabel* treeName = TextLabel::New(treeFrame);
		treeName->Name = "treeName";
		treeName->Text = "Objects hierarchy";
		treeName->TextSize = -1;
		treeName->TextColor = DefaultDebugColor;
		treeName->Position = Vector2{ 0.5, 0 };
		treeName->AnchorPosition = Vector2{ 0.5, 0 };
		treeName->Size = Vector2{ 0.8, 0.055 };
		treeName->TextAnchor = TextAnchorEnum::CENTER;
		treeName->BackgroundTransparency = 1;
		treeName->FontFace = SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME;

		Object2D* manageMenu = Object2D::New(treeFrame);
		manageMenu->Name = "manageMenu";
		manageMenu->Position = Vector2{ 0, 0.06 };
		manageMenu->Size = Vector2{ 1, 0.05 };
		manageMenu->BorderThickness = 3;
		manageMenu->BackgroundTransparency = 1;
		manageMenu->BorderColor = DefaultDebugColor;

		ScrollFrame* way = ScrollFrame::New(manageMenu);
		way->Name = "directory";
		way->BackgroundTransparency = 1;
		way->Position = Vector2{ 0, 0 };
		way->Size = Vector2{ 1, 1 };
		way->Direction = 'X';
		way->SliderColor = { 255,255,255,255 };

		ScrollFrame* treeScroll = ScrollFrame::New(treeFrame);
		treeScroll->Name = "treeScroll";
		treeScroll->Position = Vector2{ 0, 0.12 };
		treeScroll->Size = Vector2{ 0.5, 0.88 };
		treeScroll->BackgroundTransparency = 1;
		treeScroll->SliderColor = { 255,255,255,255 };
		treeScroll->ScrollSpeed = 0.2;

		/********************
		*  Events Handler   *
		********************/

		SafeChangedSignal<int>::New(debugMenu, currentColor, [treeScroll, way, manageMenu, treeName, LogsName, LogsFrame, lowerName, Colorright, ColorBlock, Colorleft, Colorlabel, FPSright, FPSquantity, FPSleft, FPSlabel, LGMlabel, AnimLabel, SettingsName, SettingsFrame]() {
			Colorright->TextColor = typeColor[currentColor];
			ColorBlock->BackgroundColor = typeColor[currentColor];
			Colorleft->TextColor = typeColor[currentColor];
			Colorlabel->TextColor = typeColor[currentColor];
			FPSright->TextColor = typeColor[currentColor];
			FPSquantity->TextColor = typeColor[currentColor];
			FPSleft->TextColor = typeColor[currentColor];
			FPSlabel->TextColor = typeColor[currentColor];
			LGMlabel->TextColor = typeColor[currentColor];
			AnimLabel->TextColor = typeColor[currentColor];
			SettingsName->TextColor = typeColor[currentColor];
			SettingsFrame->BorderColor = typeColor[currentColor];
			lowerName->TextColor = typeColor[currentColor];
			debugMenu->BackgroundColor = typeColor[currentColor];
			console->BorderColor = typeColor[currentColor];
			LogsFrame->BorderColor = typeColor[currentColor];
			LogsName->TextColor = typeColor[currentColor];
			treeFrame->BorderColor = typeColor[currentColor];
			treeName->TextColor = typeColor[currentColor];
			manageMenu->BorderColor = typeColor[currentColor];
			for (Instance* obj : console->Children) {
				if (obj->Class == TEXTLABEL) {
					TextLabel* t = static_cast<TextLabel*>(obj);
					if (t) {
						t->TextColor = typeColor[currentColor];
					}
				}
			}
			for (Instance* obj : way->Children) {
				if (obj->Class == TEXTLABEL) {
					TextLabel* t = static_cast<TextLabel*>(obj);
					if (t) {
						t->TextColor = typeColor[currentColor];
					}
				}
			}
			for (Instance* obj : treeScroll->Children) {
				if (obj->Class == TEXTLABEL) {
					TextLabel* t = static_cast<TextLabel*>(obj);
					if (t) {
						t->TextColor = typeColor[currentColor];
					}
				}
			}
		});

		SafeChangedSignal<int>::New(debugMenu, currentFPSindex, [FPSquantity]() { SetTargetFPS(getCurrentMaxFPS()); std::ostringstream s; s << " " << typeFPS[currentFPSindex] << " "; FPSquantity->Text = currentFPSindex == 2 ? "FULL" : ((currentFPSindex == 3) ? "V-SYNC" : s.str()); });
		SafeChangedSignal<bool>::New(debugMenu, Animations, [AnimButton]() { AnimButton->BackgroundColor = Animations ? Color{ 204, 255, 204, 255 } : Color{ 255, 204, 204, 255 }; AnimButton->Text = Animations ? " On " : " Off ";});
		SafeChangedSignal<bool>::New(debugMenu, lowGraphicsMode, [LGMbutton]() { LGMbutton->BackgroundColor = lowGraphicsMode ? Color{ 204, 255, 204, 255 } : Color{ 255, 204, 204, 255 }; LGMbutton->Text = lowGraphicsMode ? " On " : " Off "; });

		SafeChangedSignal<Instance*>::New(debugMenu, currentInstance, [way, treeScroll]() {
			way->DeleteAllChildren();
			treeScroll->DeleteAllChildren();

			if (currentInstance) {
				Instance* obj = currentInstance;
				static std::vector<Instance*> objects;
				objects.clear();
				while (obj != nullptr) {
					objects.push_back(obj);

					obj = obj->Parent;
				}

				for (int i = objects.size() - 1; i >= 0; i--) {
					TextLabel* element = TextLabel::New(way);
					element->Name = objects[i]->Name;
					element->BackgroundTransparency = 1;
					element->TextColor = typeColor[currentColor];
					element->Position = Vector2{ (objects.size() - i - 1) * 0.25f, 0 };
					element->Size = Vector2{ 0.2, 0.9 };
					element->Text = objects[i]->Name;
					element->Active = true;

					if (i != 0) {
						TextLabel* element2 = TextLabel::New(way);
						element2->Name = ">";
						element2->BackgroundTransparency = 1;
						element2->TextColor = typeColor[currentColor];
						element2->Position = Vector2{ (objects.size() - i - 1) * 0.25f + 0.2f , 0 };
						element2->Size = Vector2{ 0.05, 0.9 };
						element2->Text = ">";
					}

					element->AddEvent(MOUSE_CLICK, [i](Instance* t) { currentInstance = objects[i]; }, MOUSE_LEFT);
				}

				way->CanvasSize.x = objects.size() * 0.25 - 0.05;
				way->CanvasPosition.x = way->CanvasSize.x;

				static std::vector<Instance*> objects2;
				objects2.clear();

				bool dec = false;

				for (int i = 0; i < currentInstance->Children.size(); i++) {
					if (currentInstance->Children[i]->Name == "debugMenu") { dec = true; continue; }
					objects2.push_back(currentInstance->Children[i]);
					TextLabel* element = TextLabel::New(treeScroll);
					element->Name = currentInstance->Children[i]->Name;
					element->BackgroundTransparency = 1;
					element->TextColor = typeColor[currentColor];
					element->Position = { 0, (i - dec) * 0.05f };
					element->Size = { 1, 0.05 };
					std::ostringstream pupupupu; pupupupu << " > " << currentInstance->Children[i]->Name;
					element->Text = pupupupu.str();
					element->Active = true;
					element->TextAnchor = TextAnchorEnum::W;
					element->AddEvent(MOUSE_CLICK, [i, dec](Instance* t) { currentInstance = objects2[i - dec]; }, MOUSE_LEFT);
				}

				treeScroll->CanvasSize.y = (currentInstance->Children.size() - dec) * 0.05;
				treeScroll->CanvasPosition.y = 0;
			}
		});
		currentInstance = GetRoot();
	}

	inline void toggleDebug() {
		if (!debugMenu) {
			initDebug();
		}

		debugMenu->Visible = !debugMenu->Visible;
	}
};

inline void UpdateHigher(Instance* StartInstance) {
	Object2D* best = nullptr;
	int maxDepth = -1;

	std::function<bool(Instance*, int)> getTop = [&getTop, &best, &maxDepth](Instance* parent, int localDepth) -> bool {
		bool foundInThisBranch = false;

		if (parent->Class == SCROLLFRAME and static_cast<ScrollFrame*>(parent)->ClipDescendants) {
			ScrollFrame* scroll = static_cast<ScrollFrame*>(parent);

			for (auto sector : scroll->sectorsOnView) {
				Vector2 mousePosOnScroll = { 
					SIMPLEUI_CONTEXT::mousePosition.x - scroll->RealPos.x + scroll->CanvasPosition.x * scroll->RealSize.x + scroll->CanvasPositionOffset.x, 
					SIMPLEUI_CONTEXT::mousePosition.y - scroll->RealPos.y + scroll->CanvasPosition.y * scroll->RealSize.y + scroll->CanvasPositionOffset.y 
				};
				if (!(sector->X * SCROLLFRAME_GRID_SIZE <= mousePosOnScroll.x and (sector->X + 1) * SCROLLFRAME_GRID_SIZE > mousePosOnScroll.x and
					sector->Y * SCROLLFRAME_GRID_SIZE <= mousePosOnScroll.y and (sector->Y + 1) * SCROLLFRAME_GRID_SIZE > mousePosOnScroll.y)) {
					continue;
				}

				for (auto& [id, child] : sector->Objects) {
					if (child == parent) continue;
					int nextDepth = localDepth;
					bool isTarget = false;

					if (SIMPLEUI_CONTEXT::deletedObjectsByID[id]) continue;

					if (!Is2DInheritor(child)) {
						if (getTop(child, nextDepth)) {
							foundInThisBranch = true;
						}

						if (foundInThisBranch) {
							return true;
						}
					} else {
						auto obj = static_cast<Object2D*>(child);

						if (!obj->Visible) continue;
						nextDepth = localDepth + 1;
						if (obj->Active and obj->PointInObject(SIMPLEUI_CONTEXT::mousePosition)) {
							isTarget = true;
						}

						if (getTop(child, nextDepth)) {
							foundInThisBranch = true;
						}

						if (isTarget) {
							if (nextDepth > maxDepth or (nextDepth == maxDepth and (!best or obj->ZIndex > best->ZIndex))) {
								best = obj;
								maxDepth = nextDepth;
								foundInThisBranch = true;
							}
						}

						if (foundInThisBranch) {
							return true;
						}
					}
				}
			}
		} else {
			if (Is2DInheritor(parent)) {
				Object2D* o = static_cast<Object2D*>(parent);
				if (o->ClipDescendants and !o->PointInObject(SIMPLEUI_CONTEXT::mousePosition)) return false;
			}

			for (auto it = parent->Children.rbegin(); it != parent->Children.rend(); it++) {
				Instance* child = *it;

				int nextDepth = localDepth;
				bool isTarget = false;

				if (!Is2DInheritor(child)) {
					if (getTop(child, nextDepth)) {
						foundInThisBranch = true;
					}

					if (foundInThisBranch) {
						return true;
					}
				} else {
					auto obj = static_cast<Object2D*>(child);

					if (!obj->Visible) continue;
					nextDepth = localDepth + 1;
					if (obj->Active and obj->PointInObject(SIMPLEUI_CONTEXT::mousePosition)) {
						isTarget = true;
					}

					if (getTop(child, nextDepth)) {
						foundInThisBranch = true;
					}

					if (isTarget) {
						if (nextDepth > maxDepth or (nextDepth == maxDepth and (!best or obj->ZIndex > best->ZIndex))) {
							best = obj;
							maxDepth = nextDepth;
							foundInThisBranch = true;
						}
					}

					if (foundInThisBranch) {
						return true;
					}
				}
			}
		}

		return foundInThisBranch;
	};

	getTop(StartInstance, 0);
	SIMPLEUI_CONTEXT::PreviousHigherObject = SIMPLEUI_CONTEXT::higherObject;
	SIMPLEUI_CONTEXT::higherObject = best;
}

struct WindowData {
	int width = 1280;
	int height = 720;
	int FramerateCap = 0; // 0 - VSYNCED to current monitor
};

inline void SetWindowIcon(const std::string& name) {
	if (IsWindowReady()) {
		auto it1 = SIMPLEUI_CONTEXT::loadedImages.find(name);
		if (it1 != SIMPLEUI_CONTEXT::loadedImages.end()) {
			SIMPLEUI_CORE::SetWindowIcon(it1->second.first);
		}
	}
}

inline bool SUI_InitNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = FLAG_WINDOW_RESIZABLE) {
	if (!StartInstance) {
		std::cout << RED_ANSI << "start() requires root object and creating scene from root (use GetRoot())" << DEFAULT_ANSI << std::endl;
		return false;
	}

	SetConfigFlags(flags);

	SIMPLEUI_CONTEXT::winWidth = windowData.width;
	SIMPLEUI_CONTEXT::winHeight = windowData.height;

	InitWindow(windowData.width, windowData.height, name);

	if (!IsWindowReady()) {
		std::cout << RED_ANSI << "InitWindow failed" << DEFAULT_ANSI << std::endl;
		return false;
	}

	if (SIMPLEUI_CONTEXT::windowMinimalSize.x != 0 and SIMPLEUI_CONTEXT::windowMinimalSize.y != 0) {
		SetWindowMinSize(SIMPLEUI_CONTEXT::windowMinimalSize.x, SIMPLEUI_CONTEXT::windowMinimalSize.y);
	}

	int targetFPS = windowData.FramerateCap;

	if (targetFPS <= 0) {
		int mon = GetCurrentMonitor();
		targetFPS = GetMonitorRefreshRate(mon);
	}

	SetTargetFPS(targetFPS);

	if (iconName and *iconName) {
		Image z = SIMPLEUI_CORE::LoadImage(iconName);
		if (z.data) {
			SIMPLEUI_CORE::SetWindowIcon(z);
			SIMPLEUI_CORE::UnloadImage(z);
		}
	} 

	return true;
}

inline void SUI_LoadPendings() {
	CreateFont(SIMPLEUI_CONTEXT::BASIC_FONT_NAME, "Fonts/InterRegular.ttf", 60); // Basic Font 1
	CreateFont(SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME, "Fonts/RobotoMono.ttf", 35); // Basic Font 2

	if (FT_TextManagement::FontsIndexes.find(SIMPLEUI_CONTEXT::BASIC_FONT_NAME) == FT_TextManagement::FontsIndexes.end()) {
		SIMPLEUI_THROW("default font not found, expected Fonts/InterRegular.ttf beside the executable");
	}

	if (FT_TextManagement::FontsIndexes.find(SIMPLEUI_CONTEXT::DEBUG_MENU_FONT_NAME) == FT_TextManagement::FontsIndexes.end()) {
		SIMPLEUI_THROW("default font not found, expected Fonts/RobotoMono.ttf beside the executable");
	}

	SIMPLEUI_CONTEXT::RectangleRoundnessShader = LoadNewShaderFromMemory(SIMPLEUI_CONTEXT::RectangleRoundnessShaderVertexBytes, SIMPLEUI_CONTEXT::RectangleRoundnessShaderFragmentBytes); // Basic shader

	for (auto& tup : SIMPLEUI_CONTEXT::queuedFonts) {
		CreateFont(std::get<0>(tup), std::get<1>(tup), std::get<2>(tup));
	}
	SIMPLEUI_CONTEXT::queuedFonts.clear();
	
	for (auto& tup : SIMPLEUI_CONTEXT::queuedFontsV) {
		CreateFont(std::get<0>(tup), std::get<1>(tup), std::get<2>(tup));
	}
	SIMPLEUI_CONTEXT::queuedFontsV.clear();

	for (auto& pair : SIMPLEUI_CONTEXT::pendingImages) {
		AtlasTexture tex = LoadTextureOnAtlas(pair.second);
		SIMPLEUI_CONTEXT::loadedImages.insert({ pair.first, {pair.second, tex} });
	}
	SIMPLEUI_CONTEXT::pendingImages.clear();
}

inline void SUI_RenderFrame(Instance* StartInstance) {
	if (SIMPLEUI_CONTEXT::changeWindowSizeB) {
		SetWindowSize(SIMPLEUI_CONTEXT::changeWindowSize.x, SIMPLEUI_CONTEXT::changeWindowSize.y);
		SIMPLEUI_CONTEXT::changeWindowSizeB = false;
	}

	static Vector2 previousMousePosition = {};
	SIMPLEUI_CONTEXT::mousePosition = SIMPLEUI_CORE::GetMousePosition();
	SIMPLEUI_CONTEXT::mouseOnWindow = SIMPLEUI_CORE::IsCursorOnWindow();

	static Vector2 previousWinSize = { -1, -1 };
	SIMPLEUI_CONTEXT::winWidth = SIMPLEUI_CORE::GetWindowWidth(); SIMPLEUI_CONTEXT::winHeight = SIMPLEUI_CORE::GetWindowHeight();

	if (IsWindowReady()) {
		if (previousWinSize.x != SIMPLEUI_CONTEXT::winWidth or previousWinSize.y != SIMPLEUI_CONTEXT::winHeight) {
			SIMPLEUI_CONTEXT::windowSizeChanged = true;
			previousWinSize = { (float)SIMPLEUI_CONTEXT::winWidth, (float)SIMPLEUI_CONTEXT::winHeight };
		}
	}

	SIMPLEUI_CONTEXT::UpdateSignals();
	SIMPLEUI_CONTEXT::DeltaTime = SIMPLEUI_CORE::GetFrameTime();
	Animate::UpdateAnimations(SIMPLEUI_CONTEXT::DeltaTime);
	Tasks::UpdateTasks(SIMPLEUI_CONTEXT::DeltaTime);

	static double acc = 0;
	static int frames = 0;
	acc += SIMPLEUI_CONTEXT::DeltaTime;
	frames++;
	if (acc >= 0.1) {
		SIMPLEUI_CONTEXT::accurateFPS = (long)(frames / acc + 0.5);
		acc = 0;
		frames = 0;
	}

	if ((previousMousePosition.x != SIMPLEUI_CONTEXT::mousePosition.x or previousMousePosition.y != SIMPLEUI_CONTEXT::mousePosition.y or SIMPLEUI_CONTEXT::sceneDirty)) {
		previousMousePosition = SIMPLEUI_CONTEXT::mousePosition;
		UpdateHigher(StartInstance);
	}

	if (IsKeyPressed(KEY_F1) and SIMPLEUI_CONTEXT::ALLOW_FPS) { SIMPLEUI_DEBUG::toggleFPS(); }
	if (IsKeyPressed(KEY_F2) and SIMPLEUI_CONTEXT::ALLOW_DEBUG) { SIMPLEUI_DEBUG::toggleDebug(); }
	if (IsKeyPressed(KEY_F3) and SIMPLEUI_CONTEXT::ALLOW_FPS) { std::cout << BLUE_ANSI << SIMPLEUI_CONTEXT::accurateFPS << DEFAULT_ANSI << std::endl; }
	if (IsKeyPressed(KEY_F4) and SIMPLEUI_CONTEXT::ALLOW_FPS) { SIMPLEUI_DEBUG::toggleFrameTimeGraph(); }

	SIMPLEUI_CONTEXT::framesSinceStart += 1;

	DrawFrame(StartInstance);

	SIMPLEUI_CONTEXT::clips.clear();

	if (SIMPLEUI_DEBUG::fpsVisible) {
		SIMPLEUI_DEBUG::updateGraph();
	}

	for (TextLabel* t : SIMPLEUI_CONTEXT::TextLabelsToUpdateTexture) {
		t->updateTexture();
	}
	SIMPLEUI_CONTEXT::TextLabelsToUpdateTexture.clear();

	for (auto& [ptr, id, t, f, m] : SIMPLEUI_CONTEXT::EventToAdd) {
		ptr->events.push_back({ id, t, f, m });

		if (t == EventType::TICK) {
			Instance* asc = ptr->FindFirstAncestorOfClass(SCROLLFRAME);

			if (asc) {
				static_cast<ScrollFrame*>(asc)->UpdateObjectTickState(ptr);
			}
		}
	}
	SIMPLEUI_CONTEXT::EventToAdd.clear();

	for (auto& [ptr, id] : SIMPLEUI_CONTEXT::EventToRemove) {
		if (id >= 0 and id <= ptr->currentEventID) {
			int z = 0;
			for (auto& [i, t, __, ___] : ptr->events) {
				if (i == id) {
					ptr->events.erase(ptr->events.begin() + z);

					if (t == EventType::TICK) {
						Instance* asc = ptr->FindFirstAncestorOfClass(SCROLLFRAME);

						if (asc) {
							static_cast<ScrollFrame*>(asc)->UpdateObjectTickState(ptr);
						}
					}

					break;
				}

				z++;
			}
		}
	}
	SIMPLEUI_CONTEXT::EventToRemove.clear();

	for (IChangedSignal* s : SIMPLEUI_CONTEXT::SignalsToDelete) {
		SafeChangedSignal<int>* sig = dynamic_cast<SafeChangedSignal<int>*>(s);

		if (sig) {
			auto it = SIMPLEUI_CONTEXT::SafeActiveSignals.find(sig->LinkedTo);
			if (it != SIMPLEUI_CONTEXT::SafeActiveSignals.end()) {
				for (int i = 0; i < it->second.size(); i++) {
					if (it->second[i] == s) {
						it->second.erase(it->second.begin()+i);
						
						if (it->second.empty()) {
							SIMPLEUI_CONTEXT::SafeActiveSignals.erase(it);
						}
						
						break;
					}
				}
			}
		}

		auto z = find(SIMPLEUI_CONTEXT::ActiveSignals.begin(), SIMPLEUI_CONTEXT::ActiveSignals.end(), s);
		if (z != SIMPLEUI_CONTEXT::ActiveSignals.end()) SIMPLEUI_CONTEXT::ActiveSignals.erase(z);
		delete s;
	}
	SIMPLEUI_CONTEXT::SignalsToDelete.clear();

	SIMPLEUI_CONTEXT::CollectDeadObjects();

	SIMPLEUI_CONTEXT::windowSizeChanged = false;
}

inline void SUI_CleanUp() {
	if (GetRoot()) {
		GetRoot()->DeleteAllChildren();
	}

	SIMPLEUI_CONTEXT::CollectDeadObjects();

	for (auto& pair : SIMPLEUI_CONTEXT::loadedImages) {
		SIMPLEUI_CORE::UnloadImage(pair.second.first);
		UnloadTextureFromAtlas(pair.second.second);
	}
	SIMPLEUI_CONTEXT::loadedImages.clear();

	while (!SIMPLEUI_CONTEXT::AtlasArray.empty()) {
		delete SIMPLEUI_CONTEXT::AtlasArray[0];
	}
	if (SIMPLEUI_CONTEXT::AtlasScratch.id) {
		SIMPLEUI_CORE::UnloadRenderTexture(SIMPLEUI_CONTEXT::AtlasScratch);
	}

	for (auto& [id, grad] : SIMPLEUI_CONTEXT::Gradients) {
		delete grad;
	}
	SIMPLEUI_CONTEXT::Gradients.clear();

	FT_TextManagement::Fonts.clear();
	FT_TextManagement::GlyphAtlas = nullptr;

	if (glIsProgram(SIMPLEUI_CONTEXT::RectangleRoundnessShader)) UnloadShader(SIMPLEUI_CONTEXT::RectangleRoundnessShader);

	SIMPLEUI_CONTEXT::deletedObjectsByID.clear();
	SIMPLEUI_CONTEXT::deletedObjectsByID.push_back(0);
	SIMPLEUI_CONTEXT::AtlasTextureId = 1;
	SIMPLEUI_CONTEXT::currentUniqueObjectID = 1;
	SIMPLEUI_CONTEXT::framesSinceStart = 0;
	SIMPLEUI_CONTEXT::UpdateStaticShader = true;

	SIMPLEUI_DEBUG::fpsVisible = false;
	SIMPLEUI_DEBUG::labelFPS = nullptr;
	SIMPLEUI_DEBUG::background = nullptr;
	#ifndef EXCLUDE_SIMPLEUI_EXTENSION
		SIMPLEUI_DEBUG::msGRAPH = nullptr;
		SIMPLEUI_DEBUG::msSEQ = -1;
	#endif

	SIMPLEUI_DEBUG::msBuffer.clear();
	SIMPLEUI_DEBUG::textQueue.clear();
	SIMPLEUI_DEBUG::console = nullptr;
	SIMPLEUI_DEBUG::debugMenu = nullptr;
	SIMPLEUI_DEBUG::treeFrame = nullptr;
	SIMPLEUI_DEBUG::currentInstance = nullptr;

	#ifdef GLES30
		if (RectGPU::clipTex) {
			if (glIsTexture(RectGPU::clipTex)) glDeleteTextures(1, &RectGPU::clipTex);
   			RectGPU::clipTex = 0;
		}
	#endif
}

inline void StartNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = FLAG_WINDOW_RESIZABLE) {
	SetConsoleUTF8();

	bool inited = SUI_InitNewWindow(StartInstance, windowData, name, iconName, flags);

	if (!inited) {
		return;
	}

	SUI_LoadPendings();

	while (SIMPLEUI_CONTEXT::programRunning and !WindowShouldClose()) {
		SUI_RenderFrame(StartInstance);
	}

	SUI_CleanUp();

	CloseWindow();
}

inline void StartInCurrentWindow(Instance* StartInstance = nullptr) {
	SetConsoleUTF8();

	if (!IsWindowReady()) {
		std::cout << RED_ANSI << "Window not inited. Start declined" << DEFAULT_ANSI << std::endl;
		return;
	}

	SUI_LoadPendings();

	while (SIMPLEUI_CONTEXT::programRunning and !WindowShouldClose()) {
		SUI_RenderFrame(StartInstance);
	}

	SUI_CleanUp();
}

inline bool SUI_InitEmbedded(SDL_Window* hostWindow = nullptr, int width = 0, int height = 0, GLADloadfunc glLoader = nullptr) {
	SIMPLEUI_CORE::Context& ctx = SIMPLEUI_CORE::g;

	if (ctx.windowReady) {
		return true;
	}

	ctx.window = hostWindow;
	ctx.glContext = nullptr;
	ctx.ownsWindow = false;

	if (!glCreateProgram) {
		GLADloadfunc loader = glLoader ? glLoader : (GLADloadfunc)SDL_GL_GetProcAddress;
		if (!SUI_GLAD_LOAD(loader)) {
			std::fprintf(stderr, "SUI_GLAD_LOAD failed\n");
			return false;
		}
	}

	if (hostWindow and (width <= 0 or height <= 0)) {
		SDL_GetWindowSize(hostWindow, &width, &height);
	}

	SIMPLEUI_CORE::GLStateBackup backup = SIMPLEUI_CORE::SaveGLState();

	if (!SIMPLEUI_CORE::InitCore(width, height)) {
		SIMPLEUI_CORE::RestoreGLState(backup);
		SIMPLEUI_CORE::DestroyGLResources();
		ctx.window = nullptr;
		return false;
	}

	SIMPLEUI_CORE::CoreResize(width, height);
	SIMPLEUI_CORE::RestoreGLState(backup);

	if (hostWindow) {
		ctx.cursorOnWindow = (SDL_GetWindowFlags(hostWindow) & SDL_WINDOW_MOUSE_FOCUS) != 0;
	}

	ctx.lastFrameTimeNS = SDL_GetTicksNS();
	ctx.frameTime = 0.0f;
	ctx.shouldClose = false;
	ctx.windowReady = true;

	SUI_LoadPendings();

	return true;
}

inline void SUI_ShutdownEmbedded() {
	SIMPLEUI_CORE::Context& ctx = SIMPLEUI_CORE::g;

	SUI_CleanUp();
	SIMPLEUI_CORE::DestroyGLResources();

	if (ctx.activeCursor) {
		SDL_DestroyCursor(ctx.activeCursor);
		ctx.activeCursor = nullptr;
	}

	ctx.window = nullptr;
	ctx.windowReady = false;
}