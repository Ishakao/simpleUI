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
// All files splitted to .h + .cpp																				//
//																												//
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////


/*

Use these two cmake options to manage project behaviour:
-DGLES30=ON/OFF - swap between new 4.6 OpenGL and GL ES 3.0 for mobiles or Mac OS
-DEXCLUDE_SIMPLEUI_EXTENSION=ON/OFF - exclude extension with additional classes [check SUIextension.* files]


*/


//////////////////////////////////////////////////////////////
//															//
// TODO list												//
//															//
// Realize basic layout system								//
// Padding system											//
// Context state to contain unlimited quantity of windows	//
// Text Alignment											//
// Additional keybinds for TextBox (like Ctrl+A)			//
// Safe object handlers 									//
// SDL_WaitEvent for static windows					        //
// Fast interface creating system (like fluent-interface)   //
// IME for TextBox									    	//
// Complete documentation about library (pdf + website)		//
//															//
//////////////////////////////////////////////////////////////

#pragma once

#include <cstdarg>
#include <cstring>
#include <SUIcore.h>

#if defined(_WIN32)
	#ifndef NOMINMAX
		#define NOMINMAX
	#endif
	#define WIN32_LEAN_AND_MEAN
	#define NOGDI
	#define NOUSER
	#include <windows.h>
#endif

using enum SIMPLEUI_CORE::ConfigFlags;
using enum SIMPLEUI_CORE::KeyboardKey;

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

#define SIMPLEUI_THROW(x) SIMPLEUI_THROW_WITH_INFO(x, __LINE__, __FILE__)

class TextLabel;
class Instance;
class Object2D;
class TextBox;
class ImageLabel;
class ScrollFrame;
class TextureLabel;
class LineEx;
class Atlas;

void FlushRectanglesBatch();
void updateObject2DVector(Object2D*);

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
	DROPBOX,
	PROGRESSBAR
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

struct TexturedTextLabelData {
	SIMPLEUI_CORE::Vector2 RealPos{};
	SIMPLEUI_CORE::Vector2 RealSize{};
	SIMPLEUI_CORE::Vector2 Origin{};
	float Rotation{};
	float Roundness{};
};

enum ImageOverlayFormat {
	IMAGE_STRETCH = 0, // STRETCH ON FULL SIZE
	IMAGE_FIT, // FIT WITH ASPECT SAVING
	IMAGE_CROP, // CUT EXCESS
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

#define MOUSE_NONE SIMPLEUI_CORE::MOUSE_NONE
#define MOUSE_LEFT SIMPLEUI_CORE::MOUSE_BUTTON_LEFT
#define MOUSE_RIGHT SIMPLEUI_CORE::MOUSE_BUTTON_RIGHT
#define MOUSE_MIDDLE SIMPLEUI_CORE::MOUSE_BUTTON_MIDDLE

using MouseButtonType = SIMPLEUI_CORE::MouseButton;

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
	SpecialVector2(const SIMPLEUI_CORE::Vector2& other) : x(other.x), y(other.y) {}
	SpecialVector2(const SpecialVector2& other) : x(other.x.n), y(other.y.n) {}

	operator SIMPLEUI_CORE::Vector2() const {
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
	friend void Delete(Instance*);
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
	inline SIMPLEUI_CORE::Vector2 changeWindowSize = { 0,0 };
	inline bool changeWindowSizeB = false;
	inline bool windowSizeChanged = false;
	inline long accurateFPS = 0;
	inline bool programRunning = true;
	inline SIMPLEUI_CORE::Vector2 mousePosition;
	inline bool mouseOnWindow;
	inline constexpr const char* BASIC_FONT_NAME = "InterRegular";
	inline constexpr const char* DEBUG_MENU_FONT_NAME = "RobotoMono";
	inline std::unordered_map<int, SIMPLEUI_CORE::Shader> Shaders;
	inline bool UpdateStaticShader = true;
	inline int ShadersCur = 0;
	inline long long currentUniqueObjectID = 0;
	inline bool sceneDirty = false; // true in frame where any object hierarchy, size or position changed
	inline bool changedParentThisFrame = false;
	
	inline SIMPLEUI_CORE::Vector2 windowMinimalSize = { 0,0 };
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
	inline std::unordered_map<std::string, std::pair<SIMPLEUI_CORE::Image, AtlasTexture>> loadedImages;
	inline std::unordered_map<std::string, SIMPLEUI_CORE::Image> pendingImages;

	inline size_t framesSinceStart = 0;

	inline TextBox* FocusedTextBox = nullptr;
	inline Object2D* PreviousHigherObject = nullptr;
	inline Object2D* higherObject = nullptr;

	inline std::vector<uint8_t> deletedObjectsByID;

	inline std::vector<Atlas*> AtlasArray;
	inline size_t AtlasTextureId = 1;
	inline SIMPLEUI_CORE::RenderTexture AtlasScratch{};
	inline unsigned int CurrentBatchTexture = 0;

	inline std::vector<TextLabel*> TextLabelsToUpdateTexture;

	inline SIMPLEUI_CORE::Color WindowColor = { 255,255,255,255 };

	inline std::vector<std::tuple<std::string, std::string, int>> queuedFonts;
	inline std::vector<std::tuple<std::string, std::vector<std::string>, int>> queuedFontsV;

	inline std::vector<IChangedSignal*> ActiveSignals;
	inline std::unordered_map<Instance*, std::vector<IChangedSignal*>> SafeActiveSignals;

	inline std::vector<Instance*> WillDelete;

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

	inline constexpr int MAX_CLIP_STACK_SIZE = 16384;
	inline bool clipping = true;
	inline std::vector<int> clipStack;
	inline std::vector<ClipDesc> clips;

	void PushClip(const ClipData& c);
	void PopClip();
	void UpdateSignals();

	void SetWindowSize(int newW, int newH);
	void SetWindowPosition(int newX, int newY);
	void SetMinimalWindowSize(int newX, int newY);
	void ChangeWindowColor(SIMPLEUI_CORE::Color c);

	inline int GradientsCurrentID = 0;
	inline GLuint CurrentBatchGradientAtlas = 0;
	inline std::unordered_map<int, GradientData*> Gradients;
}

void DrawRoundRectBatch(const RoundRectData&);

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
};

class Atlas {
	struct AtlasImpl;

	SIMPLEUI_CORE::RenderTexture tex;
	std::vector<AtlasTexture> textures;
	AtlasImpl* impl = nullptr;
	int padding;
	bool pleaseGenerateMipmaps = false;
public:
	bool loaded = false;

	SIMPLEUI_CORE::Texture texture();
	SIMPLEUI_CORE::RenderTexture renderTexture();
	SIMPLEUI_CORE::Rectangle source(const AtlasTexture& t) const;
	void remove(AtlasTexture& t);
	void copyFrom(const AtlasTexture& t, const SIMPLEUI_CORE::Texture& src);
	void update(AtlasTexture& t, const SIMPLEUI_CORE::Image& img);
	AtlasTexture add(SIMPLEUI_CORE::Image img);
	AtlasTexture reserve(int w, int h);
	void write(const AtlasTexture& t, const unsigned char* rgba);
	SIMPLEUI_CORE::Rectangle rawSource(const AtlasTexture& t) const;
	AtlasTexture add(int width, int height);
	Atlas(int size = DEFAULT_ATLAS_SIZE, int pad = 4);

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

	inline Atlas* GlyphAtlas = nullptr;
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
		std::unordered_map<uint64_t, LineLayout> lineCache;
		std::unordered_map<uint64_t, Layout> bigLayouts;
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

	inline std::vector<FT_Font> Fonts;
	inline std::unordered_map<std::string, int> FontsIndexes;

	bool CreateFont(const std::string& name, const std::vector<std::string>& paths, int size = 64);
	void UnloadFonts();
	const LineLayout& GetLine(FT_Font& font, std::string_view sv);
	const Layout& GetLayout(FT_Font& font, const char* text);
	SIMPLEUI_CORE::Vector2 MeasureTextEx(FT_Font& font, const char* text, float size, int spacing);

	void DrawTextEx(FT_Font& font, const char* text, SIMPLEUI_CORE::Vector2 pos, 
		float fontSize, int spacing, SIMPLEUI_CORE::Color tint, 
		std::vector<SIMPLEUI_CORE::Color>* c=nullptr, TexturedTextLabelData* textlabeldata=nullptr);
}

namespace SIMPLEUI_GRAPHICS_WRAPS {
	void DrawTextEx(FT_TextManagement::FT_Font& font, const char* text, 
		SIMPLEUI_CORE::Vector2 pos, float fontSize, int spacing, SIMPLEUI_CORE::Color tint, 
		std::vector<SIMPLEUI_CORE::Color>* c=nullptr, TexturedTextLabelData* data=nullptr
	);
}

void AddFontToQueue(const char* name, std::string path, int size);
void CreateFont(const std::string& name, const std::string& path, int size=64);
void CreateFont(const std::string& name, const std::vector<std::string>& paths, int size=64);
AtlasTexture LoadTextureOnAtlas(const SIMPLEUI_CORE::Image& image, int sizeOfAtlas = DEFAULT_ATLAS_SIZE);
AtlasTexture LoadRenderTextureOnAtlas(int width, int height, int sizeOfAtlas = DEFAULT_ATLAS_SIZE);
void UnloadTextureFromAtlas(AtlasTexture& t);
void LoadImage(const std::string& name, const std::string& path);
void UnloadImage(const std::string& name);
std::pair<SIMPLEUI_CORE::Image, AtlasTexture> getImage(const std::string& name);
int LoadNewShaderFromMemory(const char* vs, const char* fs);
SIMPLEUI_CORE::Shader GetShader(int id);
void UnloadShader(int id);
FT_TextManagement::FT_Font& getFont(int index);
int getFontIndex(const std::string& name);

class GradientData {
	friend int CreateGradient(
		const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&, 
		const std::vector<std::pair<float, float>>&
	);
	friend void DrawFrame(Instance*);
	friend void ChangeGradientColors(int, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>&);
	friend void ChangeGradientTransparencies(int, const std::vector<std::pair<float, float>>&);
	friend void DestroyGradient(int);
	friend void SUI_CleanUp();

	AtlasTexture tex{};
	std::vector<std::pair<float, SIMPLEUI_CORE::Color>> colors = {{0, {255,255,255,255}}, {1, {255,255,255,255}}};
	std::vector<std::pair<float, float>> transparencies = {{0, 0}, {1, 0}};
	bool needUpdate = true;

	GradientData() = delete;
	GradientData(const GradientData& other) = delete;
	GradientData(GradientData&& other) = delete;
	~GradientData();
	GradientData(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC);
	GradientData(const std::vector<std::pair<float, float>>& keysT);
	GradientData(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC, const std::vector<std::pair<float, float>>& keysT);

	static SIMPLEUI_CORE::Color lerpColor(const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& k, float t);
	static float lerpAlpha(const std::vector<std::pair<float, float>>& k, float t);
	std::vector<SIMPLEUI_CORE::Color> buildPixels() const;
	void updateTexture();
public:
	const AtlasTexture& texture();
};

void ChangeGradientColors(int id, const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC);
void ChangeGradientTransparencies(int id, const std::vector<std::pair<float, float>>& keysT);

int CreateGradient(
	const std::vector<std::pair<float, SIMPLEUI_CORE::Color>>& keysC={{0, {255,255,255,255}}, {1, {255,255,255,255}}}, 
	const std::vector<std::pair<float, float>>& keysT={{0, 0}, {1, 0}}
);

void DestroyGradient(int id);
SIMPLEUI_CORE::Color mulColor(SIMPLEUI_CORE::Color other, float t);
float FloatLerp(float a, float b, float t);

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
	class Task;
	inline std::vector<Task*> ActiveTasks;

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

namespace SIMPLEUI_CONTEXT {
	inline std::vector<IChangedSignal*> SignalsToDelete;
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

	float getTime(Function f, Ease e, float t);

	class Animation;
	inline std::unordered_map<void*, Animation*> ActiveAnimations;

	class SafeAnimation;
	inline std::unordered_map<void*, SafeAnimation*> ActiveSafeAnimations;
	inline std::unordered_map<Instance*, std::vector<void*>> ActiveSafeAnimationsLinks;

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
	void DeleteCurrent(void* ptr);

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
				std::cout << RED_ANSI << "Animate, unacceptable types" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			DeleteCurrent((void*)ptr);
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
				std::cout << YELLOW_ANSI << "Animate, SafeAnimation requires Instance" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			if (!is_castable_v<Y, T>) {
				std::cout << RED_ANSI << "Animate, unacceptable types" << DEFAULT_ANSI << std::endl;
				return nullptr;
			}

			DeleteCurrent((void*)ptr);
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

	void UpdateAnimations(float t);
};

SIMPLEUI_CORE::Vector2 getTextOffset(TextAnchorEnum anchor);
SIMPLEUI_CORE::Vector3 getTextCFrame(const char* text, FT_TextManagement::FT_Font& font, 
	SIMPLEUI_CORE::Rectangle rec, TextAnchorEnum anchor, int maxTextSize, int Spacing);

Instance* getAncestorWhichParentIsScrollFrame(Instance* ptr);
void Delete(Instance* ptr);
void UpdateChildren(Instance*);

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

	void operator()(Instance* a, Instance* b=nullptr) const;
};

namespace SIMPLEUI_CONTEXT {
	inline std::vector<std::tuple<Instance*, int, EventType, InstanceCallback, SIMPLEUI_CORE::MouseButton>> EventToAdd;
	inline std::vector<std::tuple<Instance*, int>> EventToRemove;
}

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

	virtual void SameUpdate();
	virtual void basicCloneOperation(Instance* copyfrom);
	Instance(bool a);
	Instance(Instance* p);
	Instance() = delete;
	virtual ~Instance() {}
public:
	int AddEvent(EventType t, InstanceCallback f, SIMPLEUI_CORE::MouseButton m=MOUSE_NONE);
	void RemoveEvent(int id);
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
Instance* getAncestorWhichParentIsScrollFrame(Instance* ptr);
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
	SIMPLEUI_CORE::Vector2 Value = { 0,0 };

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
	SIMPLEUI_CORE::Color Value = { 255,255,255,255 };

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

SIMPLEUI_CORE::Vector2 getCanvasRealPos(Object2D*);
SIMPLEUI_CORE::Vector2 getObject2DRS(Instance*);
SIMPLEUI_CORE::Vector2 getObject2DRP(Instance*);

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
}

void DrawRoundRectBatch(const RoundRectData& r);
void FlushRectanglesBatch();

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
	void updateRealObject2Dsize();
	void updateRealObject2Dposition();

	bool EECenterAllowed();

	void EventHandler() override;
	void PosOrSizeChanged();
	void updateAncestorWhichParentIsScroll();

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

	int BackgroundShape = 0; // 0 default builtin shape. change it to use your shapes (describe custom shape in SIMPLEUI_CONTEXT::RectangleRoundnessShaderFragmentBytes on ~450 line in simpleUI.h)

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
				SIMPLEUI_CORE::Vector2 CanvasPosition = getCanvasRealPos(obj);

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

	void sortSector(ScrollSector* s);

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
	static void accumulateBounds(Instance* obj, float px, float py, float pw, float ph, float& minX, float& minY, float& maxX, float& maxY);
	bool getSectorRect(Instance* generalObj, std::array<int, 4>& out) const;
	void addObjToSector(Instance* obj, int x, int y);
private:
	SIMPLEUI_CORE::Vector2 lastFullSize{};
	SIMPLEUI_CORE::Vector2 lastCanvasFullPosition{};
	SIMPLEUI_CORE::Vector2 lastCanvasPos{};
	bool lastVisible = false;
	bool sectorsDirty = false;

	void checkAndUpdateCurrentSectors(bool force = false);
	std::vector<std::pair<long, Instance*>> toUpdateSectors;
	void secUpd(Instance* child);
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
	bool queued = false;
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
	SUI_Text FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
	float TextTransparency = 0.0f;
	TextAnchorEnum TextAnchor = TextAnchorEnum::CENTER;
	SIMPLEUI_CORE::Color TextColor = { 0,0,0,255 };
	int TextSize = -1;
	int Spacing = SIMPLEUI_CONTEXT::defaultSpacing;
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
	SUI_Text FontFace = SIMPLEUI_CONTEXT::BASIC_FONT_NAME;
	SUI_Text PlaceholderText = "PlaceholderText";
	SIMPLEUI_CORE::Color PlaceholderTextColor = { 150, 150, 150, 255 };
	SIMPLEUI_CORE::Color TextColor = { 0,0,0,255 };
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
	void inputHandler();
	void Update(bool posOrSizeChanged) override;
	size_t size();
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
	inline bool fpsVisible = false;
	inline TextLabel* labelFPS = nullptr;
	inline Object2D* background = nullptr;

#ifndef EXCLUDE_SIMPLEUI_EXTENSION
	inline GraphBuilder* msGRAPH = nullptr;
	inline size_t msSEQ = -1;
#endif

	inline std::vector<double> msBuffer;
	inline double msAccum = 0.0;
	inline constexpr double msFlushInterval = 0.1;
	inline constexpr size_t msMaxPoints = 1000;

	void toggleFPS();
	void updateGraph();
	void toggleFrameTimeGraph();
	void print(const std::string& text);
	int getCurrentMaxFPS();
	void initDebug();
	void toggleDebug();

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
	inline int currentColor = 0;

	inline ScrollFrame* console = nullptr;
	inline std::vector<std::string> textQueue;

	inline Object2D* debugMenu = nullptr;
	inline bool Animations = true; // SOON
	inline int currentFPSindex = 3;
	inline bool lowGraphicsMode = false; // SOON
	inline Object2D* treeFrame = nullptr;
	inline Instance* currentInstance = nullptr;
};

void UpdateHigher(Instance* StartInstance);

struct WindowData {
	int width = 1280;
	int height = 720;
	int FramerateCap = 0; // 0 - VSYNCED to current monitor
};

void SetWindowIcon(const std::string& name);
bool SUI_InitNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = FLAG_WINDOW_RESIZABLE);
void SUI_LoadPendings();
void SUI_RenderFrame(Instance* StartInstance);
void SUI_CleanUp();
void StartNewWindow(Instance* StartInstance = nullptr, WindowData windowData = {1280, 720, 0}, const char* name = "simpleUI window", const char* iconName = "", unsigned int flags = FLAG_WINDOW_RESIZABLE);
void StartInCurrentWindow(Instance* StartInstance = nullptr);
bool SUI_InitEmbedded(SDL_Window* hostWindow = nullptr, int width = 0, int height = 0, GLADloadfunc glLoader = nullptr);
void SUI_ShutdownEmbedded();
void SetConsoleUTF8();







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
    SIMPLEUI_CONTEXT::ActiveSignals.push_back(this);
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
    auto it = SIMPLEUI_CONTEXT::SafeActiveSignals.find(linked);
    if (it != SIMPLEUI_CONTEXT::SafeActiveSignals.end()) {
        it->second.push_back(this);
    } else {
        SIMPLEUI_CONTEXT::SafeActiveSignals.insert({linked, {this}});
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
    SIMPLEUI_CONTEXT::ActiveSignals.push_back(this);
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