#include <math.h>

// 自分で手作業で作る Float2 構造体
struct Float2 {
    float x;
    float y;

    // コンストラクタ（初期化）
    Float2() : x(0.0f), y(0.0f) {}
    Float2(float _x, float _y) : x(_x), y(_y) {}

    // ベクトルの足し算
    Float2 operator+(const Float2& other) const {
        return Float2(x + other.x, y + other.y);
    }

    // ベクトルの引き算
    Float2 operator-(const Float2& other) const {
        return Float2(x - other.x, y - other.y);
    }

    // 2点間の距離を求める関数（ピタゴラスの定理）
    float Distance(const Float2& other) const {
        float dx = x - other.x;
        float dy = y - other.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // ベクトルの長さ（原点からの距離）を求める
    float Length() const {
        return sqrtf(x * x + y * y);
    }

    // 正規化（長さを1にする。移動方向の計算などに使う）
    Float2 Normalize() const {
        float len = Length();
        if (len > 0.0f) {
            return Float2(x / len, y / len);
        }
        return Float2(0.0f, 0.0f);
    }
};