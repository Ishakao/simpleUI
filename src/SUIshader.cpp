#include <SUIshader.h>

/////////////////////////////////////////////////////
//              Shader file for simpleUI
//
// Check rectangleRoundnessShaderFragmentBytes below and check main(), 
// there is "int shape" var and you can add your else branch with custom shader code. 
// This file contains 2 versions of shaders: 4.6 and GL ES 3.0, therefore
// you must change required version of shader.
//
// After creating custom shape you must set BackgroundShape of 2D object to
// number of your shape
/////////////////////////////////////////////////////


namespace SIMPLEUI_SHADER {

#ifdef GLES30
    #define SUI_GLSL_HEADER "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n"
#else
    #define SUI_GLSL_HEADER "#version 460 core\n"
#endif

#ifdef GLES30
    inline const char* rectangleRoundnessShaderVertexBytes = SUI_GLSL_HEADER R"(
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

    inline const char* rectangleRoundnessShaderFragmentBytes = SUI_GLSL_HEADER R"(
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
    inline const char* rectangleRoundnessShaderVertexBytes = SUI_GLSL_HEADER R"(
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

    inline const char* rectangleRoundnessShaderFragmentBytes = SUI_GLSL_HEADER R"(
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

const char* GetFrag() {
    return rectangleRoundnessShaderFragmentBytes;
}

const char* GetVert() {
    return rectangleRoundnessShaderVertexBytes;
}

}