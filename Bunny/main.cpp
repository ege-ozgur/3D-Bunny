#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <vector>
#include "GamesEngineeringBase.h"
#include "GEMLoader.h"

using namespace std;

class Vec3 {
public:
    float x, y, z;
    Vec3() :x(0), y(0), z(0) {}
    Vec3(float a, float b, float c) :x(a), y(b), z(c) {}

    Vec3 operator+(const Vec3& v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator-(const Vec3& v) const { return Vec3(x - v.x, y - v.y, z - v.z); }

    float Dot(const Vec3& v) const { return x * v.x + y * v.y + z * v.z; }

    Vec3 Cross(const Vec3& v) const {
        return Vec3(
            y * v.z - z * v.y,
            z * v.x - x * v.z,
            x * v.y - y * v.x
        );
    }

    Vec3 normalize() const {
        float len = sqrt(x * x + y * y + z * z);
        return (len == 0) ? *this : Vec3(x / len, y / len, z / len);
    }
};

class Vec4 {
public:
    float x, y, z, w;
    Vec4() :x(0), y(0), z(0), w(1) {}
    Vec4(float a, float b, float c, float d = 1.0f) :x(a), y(b), z(c), w(d) {}
    Vec4(Vec3 v) :x(v.x), y(v.y), z(v.z), w(1) {}

    void divideByW() {
        if (fabs(w) > 1e-5f) {
            float invW = 1.0f / w;
            x *= invW;
            y *= invW;
            z *= invW;
            w = 1.0f;
        }
    }
};

class Matrix {
public:
    float m[16];

    Matrix() { memset(m, 0, sizeof(float) * 16); }

    Vec4 mul(const Vec4& v) const {
        return Vec4(
            v.x * m[0] + v.y * m[4] + v.z * m[8] + v.w * m[12],
            v.x * m[1] + v.y * m[5] + v.z * m[9] + v.w * m[13],
            v.x * m[2] + v.y * m[6] + v.z * m[10] + v.w * m[14],
            v.x * m[3] + v.y * m[7] + v.z * m[11] + v.w * m[15]
        );
    }

    Matrix operator*(const Matrix& B) const {
        Matrix R;
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 4; c++) {
                R.m[r * 4 + c] =
                    m[r * 4 + 0] * B.m[0 * 4 + c] +
                    m[r * 4 + 1] * B.m[1 * 4 + c] +
                    m[r * 4 + 2] * B.m[2 * 4 + c] +
                    m[r * 4 + 3] * B.m[3 * 4 + c];
            }
        }
        return R;
    }

    static Matrix projection(float fov, float aspect, float nearP, float farP) {
        Matrix M;
        float t = tanf(fov / 2.0f);
        float yScale = 1.0f / t;
        float xScale = yScale / aspect;

        M.m[0] = xScale;
        M.m[5] = yScale;
        M.m[10] = farP / (farP - nearP);
        M.m[11] = 1.0f;
        M.m[14] = -(farP * nearP) / (farP - nearP);
        M.m[15] = 0.0f;
        return M;
    }

    static Matrix lookAt(Vec3 eye, Vec3 center, Vec3 up) {
        Vec3 f = (center - eye).normalize();
        Vec3 s = up.Cross(f).normalize();
        Vec3 u = f.Cross(s);

        Matrix R;
        R.m[0] = s.x; R.m[1] = u.x; R.m[2] = f.x; R.m[3] = 0.0f;
        R.m[4] = s.y; R.m[5] = u.y; R.m[6] = f.y; R.m[7] = 0.0f;
        R.m[8] = s.z; R.m[9] = u.z; R.m[10] = f.z; R.m[11] = 0.0f;
        R.m[12] = 0.0f; R.m[13] = 0.0f; R.m[14] = 0.0f; R.m[15] = 1.0f;

        Matrix T;
        T.m[0] = 1.0f; T.m[5] = 1.0f; T.m[10] = 1.0f; T.m[15] = 1.0f;
        T.m[12] = -eye.x;
        T.m[13] = -eye.y;
        T.m[14] = -eye.z;

        return T * R;
    }
};

float edge(const Vec4& a, const Vec4& b, const Vec4& c) {
    return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

Vec3 transformToScreen(const Vec4& v, int w, int h) {
    float sx = (v.x * 0.5f + 0.5f) * w;
    float sy = (1.0f - (v.y * 0.5f + 0.5f)) * h;
    return Vec3(sx, sy, v.z);
}

int main() {
    GamesEngineeringBase::Window canvas;
    int width = 1024;
    int height = 768;
    canvas.create(width, height, "White Bunny Close-up");

    vector<GEMLoader::GEMMesh> meshes;
    GEMLoader::GEMModelLoader loader;
    loader.load("Resources Lecture 2/bunny.gem", meshes);

    vector<Vec3> positions;
    for (auto& mesh : meshes) {
        for (int idx : mesh.indices) {
            auto& v = mesh.verticesStatic[idx];
            positions.push_back(Vec3(v.position.x, v.position.y, v.position.z));
        }
    }

    float fov = 60.0f * 3.14159f / 180.0f;
    Matrix proj = Matrix::projection(fov, (float)width / height, 0.1f, 100.0f);
    vector<float> zbuffer(width * height);

    float time = 0.0f;

    float radius = 0.8f;

    while (true) {
        time += 0.02f;

        Vec3 eye(
            radius * cosf(time),
            0.3f,
            radius * sinf(time)
        );

        Vec3 center(0.0f, 0.2f, 0.0f);
        Vec3 up(0.0f, 1.0f, 0.0f);

        Matrix view = Matrix::lookAt(eye, center, up);
        Matrix vp = view * proj;

        fill(zbuffer.begin(), zbuffer.end(), 1e9f);
        canvas.clear();

        for (int t = 0; t < (int)positions.size(); t += 3) {

            Vec3 p_world0 = positions[t + 0];
            Vec3 p_world1 = positions[t + 1];
            Vec3 p_world2 = positions[t + 2];

            Vec3 edgeA = p_world1 - p_world0;
            Vec3 edgeB = p_world2 - p_world0;
            Vec3 faceNormal = edgeA.Cross(edgeB).normalize();

            Vec4 v0 = vp.mul(Vec4(p_world0));
            Vec4 v1 = vp.mul(Vec4(p_world1));
            Vec4 v2 = vp.mul(Vec4(p_world2));

            if (v0.w < 0.1f || v1.w < 0.1f || v2.w < 0.1f) continue;

            v0.divideByW();
            v1.divideByW();
            v2.divideByW();

            Vec3 p0 = transformToScreen(v0, width, height);
            Vec3 p1 = transformToScreen(v1, width, height);
            Vec3 p2 = transformToScreen(v2, width, height);

            float area = edge(Vec4(p0), Vec4(p1), Vec4(p2));
            if (area <= 0) continue;

            float minX = max(0.0f, min(p0.x, min(p1.x, p2.x)));
            float maxX = min((float)width - 1, max(p0.x, max(p1.x, p2.x)));
            float minY = max(0.0f, min(p0.y, min(p1.y, p2.y)));
            float maxY = min((float)height - 1, max(p0.y, max(p1.y, p2.y)));

            Vec3 viewDir = (center - eye).normalize();
            Vec3 lightDir = (viewDir * -1.0f).normalize();

            float diff = max(0.3f, faceNormal.Dot(lightDir));

            int colorR = (int)min(255.0f, 255.0f * diff);
            int colorG = (int)min(255.0f, 255.0f * diff);
            int colorB = (int)min(255.0f, 255.0f * diff);

            for (int y = (int)minY; y <= (int)maxY; y++) {
                for (int x = (int)minX; x <= (int)maxX; x++) {
                    Vec4 P((float)x + 0.5f, (float)y + 0.5f, 0.0f, 1.0f);

                    float w0 = edge(Vec4(p1), Vec4(p2), P);
                    float w1 = edge(Vec4(p2), Vec4(p0), P);
                    float w2 = edge(Vec4(p0), Vec4(p1), P);

                    if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                        float alpha = w0 / area;
                        float beta = w1 / area;
                        float gamma = w2 / area;

                        float z = p0.z * alpha + p1.z * beta + p2.z * gamma;

                        int idx = y * width + x;
                        if (z < zbuffer[idx]) {
                            zbuffer[idx] = z;
                            canvas.draw(x, y, colorR, colorG, colorB);
                        }
                    }
                }
            }
        }

        canvas.present();
    }

    return 0;
}
