// | -------------------------------
#pragma once
// | -------------------------------
#include "glm/ext/vector_float2.hpp"
// | -------------------------------
#include "nlohmann/json_fwd.hpp"
// | -------------------------------
#include <cmath>
#include <string>
// | -------------------------------

namespace ENG
{
  /**
   * @brief 2D vector of floats.
   *
   * Vector2 stores an { x, y } pair and provides the basic arithmetic,
   * comparison and utility operations used across the engine for positions,
   * sizes, directions and velocities.
   *
   * It can be serialized to and from JSON (nlohmann::json) as
   * `{ "x": ..., "y": ... }`, and it converts implicitly to glm::vec2.
   *
   * @note Comparisons use exact floating-point equality (no epsilon).
   */
  class Vector2
  {
    public:
      /**
       * @brief Default constructor: { 0, 0 }.
       */
      Vector2() = default;
      /**
       * @brief Creates a vector with the same value in both components.
       *
       * @param[in] value Value assigned to both x and y.
       */
      explicit Vector2(float value)
        : x(value), y(value) {}
      /**
       * @brief Creates a vector from two components.
       *
       * @param[in] x Value of the x component.
       * @param[in] y Value of the y component.
       */
      Vector2(float x, float y)
        : x(x), y(y) {}
      /**
       * @brief Sets both components to the same value.
       *
       * @param[in] value Value assigned to both x and y.
       */
      void SetVector(float value)
      {
        this->x = value;
        this->y = value;
      }
      /**
       * @brief Sets both components.
       *
       * @param[in] x New value of the x component.
       * @param[in] y New value of the y component.
       */
      void SetVector(float x, float y)
      {
        this->x = x;
        this->y = y;
      }
      /**
       * @brief Normalizes this vector in place.
       *
       * After the call the vector has a length of 1 and keeps its direction.
       * A zero-length vector is left unchanged.
       */
      Vector2 Normalize()
      {
        float length = Length();
        if(length != 0.0f)
        {
          this->x /= length;
          this->y /= length;
        }
        return *this;
      }
      /**
       * @brief Returns the length (magnitude) of ~this vector.
       *
       * @warning Despite being a member function, it does not use this
       *          vector: it computes the length of @p ~this only, not the
       *          distance between this vector and @p ~this.
       *
       * @return The length of @p ~this, that is sqrt(~this.x^2 + ~thisy^2).
       */
      float Length() const
      {
        return std::sqrt(this->x*this->x + this->y*this->y);
      }
      /**
       * @brief Implicit conversion to glm::vec2.
       *
       * @return A glm::vec2 with the same x and y values.
       */
      operator glm::vec2() const
      {
        return glm::vec2{x, y};
      }
      /**
       * @brief Copy assignment.
       *
       * @param[in] vec Vector to copy from.
       * @return Reference to this vector.
       */
      Vector2& operator=(const Vector2& vec) = default;
      /// @name Arithmetic operators (Vector2 with Vector2)
      /// @{
      /**
       * @brief Component-wise multiplication.
       *
       * @param[in] v1 Right-hand operand.
       * @return { x * v1.x, y * v1.y }.
       */
      Vector2 operator*(const Vector2& v1) const
      {
        return {this->x*v1.x,this->y*v1.y};
      }
      /**
       * @brief Component-wise addition.
       *
       * @param[in] v1 Right-hand operand.
       * @return { x + v1.x, y + v1.y }.
       */
      Vector2 operator+(const Vector2& v1) const
      {
        return {this->x+v1.x,this->y+v1.y};
      }
      /**
       * @brief Component-wise subtraction.
       *
       * @param[in] v1 Right-hand operand.
       * @return { x - v1.x, y - v1.y }.
       */
      Vector2 operator-(const Vector2& v1) const
      {
        return {x-v1.x , y-v1.y};
      }
      /// @}

      /// @name Arithmetic operators (Vector2 with scalar)
      /// @{
      /**
       * @brief Divides both components by a scalar.
       *
       * @warning Instead of producing infinities or NaN, this operator
       *          returns { 0, 0 } when @p value is 0.
       *
       * @param[in] value Divisor.
       * @return { x / value, y / value }, or { 0, 0 } if @p value is 0.
       */
      Vector2 operator/(float value) const
      {
        if(value == 0.0f)
          return {0.0f, 0.0f};

        return {this->x/value, this->y/value};
      }
      /**
       * @brief Multiplies both components by a scalar.
       *
       * @param[in] value Scalar factor.
       * @return { x * value, y * value }.
       */
      Vector2 operator*(float value) const
      {
        return {this->x*value, this->y*value};
      }
      /**
       * @brief Multiplies both components by a scalar, with the scalar on the left.
       *
       * Same as `v * value`, so `t * (dest - init)` can be written as in the
       * usual math notation.
       *
       * @param[in] value Scalar factor.
       * @param[in] v     Vector to scale.
       * @return { v.x * value, v.y * value }.
       */
      friend Vector2 operator*(float value, const Vector2& v)
      {
        return v * value;
      }
      /**
       * @brief Adds a scalar to both components.
       *
       * @param[in] value Scalar to add.
       * @return { x + value, y + value }.
       */
      Vector2 operator+(float value) const
      {
        return {this->x+value, this->y+value};
      }
      /**
       * @brief Subtracts a scalar from both components.
       *
       * @param[in] value Scalar to subtract.
       * @return { x - value, y - value }.
       */
      Vector2 operator-(float value) const
      {
        return {this->x-value, this->y-value};
      }
      /// @}

      /// @name Comparison operators
      /// @{
      /**
       * @brief Equality comparison.
       *
       * @param[in] v Vector to compare with.
       * @return true if both x and y are exactly equal.
       */
      bool operator==(const Vector2& v) const
      {
        return (this->x == v.x && this->y == v.y);
      }
      /**
       * @brief Inequality comparison.
       *
       * @param[in] v Vector to compare with.
       * @return true if either x or y differs from v.
       */
      bool operator!=(const Vector2& v) const
      {
        return !(*this == v);
      }
      /**
       * @brief Lexicographic "less than": compares x first, then y.
       *
       * It is a strict weak ordering, so Vector2 can be used as a key in
       * std::map / std::set and sorted with std::sort. It does NOT mean
       * "both components are smaller": (1, 5) < (2, 0) is true.
       * The other relational operators follow the same order.
       *
       * @param[in] v Vector to compare with.
       * @return true if x < v.x, or x == v.x and y < v.y.
       */
      bool operator<(const Vector2& v) const
      {
        return this->x < v.x || (this->x == v.x && this->y < v.y);
      }
      /**
       * @brief Lexicographic "less than or equal".
       *
       * @param[in] v Vector to compare with.
       * @return true if this vector is not after @p v.
       * @see operator<() for the ordering.
       */
      bool operator<=(const Vector2& v) const
      {
        return !(v < *this);
      }
      /**
       * @brief Lexicographic "greater than".
       *
       * @param[in] v Vector to compare with.
       * @return true if @p v comes before this vector.
       * @see operator<() for the ordering.
       */
      bool operator>(const Vector2& v) const
      {
        return v < *this;
      }
      /**
       * @brief Lexicographic "greater than or equal".
       *
       * @param[in] v Vector to compare with.
       * @return true if this vector is not before @p v.
       * @see operator<() for the ordering.
       */
      bool operator>=(const Vector2& v) const
      {
        return !(*this < v);
      }
      /// @}

      /// @name Compound assignment operators
      /// @{
      /**
       * @brief Adds a scalar to both components of this vector.
       *
       * @param[in] inc Scalar to add.
       * @return Reference to this vector.
       */
      Vector2& operator+=(float inc)
      {
        this->x += inc;
        this->y += inc;
        return *this;
      }
      /**
       * @brief Adds another vector to this vector, component by component.
       *
       * @param[in] v Vector to add.
       * @return Reference to this vector.
       */
      Vector2& operator+=(const Vector2& v)
      {
        this->x += v.x;
        this->y += v.y;
        return *this;
      }
      /**
       * @brief Subtracts a scalar from both components of this vector.
       *
       * @param[in] dec Scalar to subtract.
       * @return Reference to this vector.
       */
      Vector2& operator-=(float dec)
      {
        this->x -= dec;
        this->y -= dec;
        return *this;
      }
      /**
       * @brief Multiplies this vector component-wise by another vector.
       *
       * @param[in] v Vector to multiply by.
       * @return Reference to this vector.
       */
      Vector2& operator*=(const Vector2& v)
      {
        this->x *= v.x;
        this->y *= v.y;
        return *this;
      }

      Vector2& operator*=(float value)
      {
        this->x *= value;
        this->y *= value;
        return *this;
      }
      /**
       * @brief Divides this vector component-wise by another vector.
       *
       * @param[in] v Vector to divide by.
       * @return Reference to this vector.
       */
      Vector2& operator/=(const Vector2& v)
      {
        if (v.x != 0.0f)
          this->x /= v.x;
        if (v.y != 0.0f)
          this->y /= v.y;
        return *this;
      }
      /**
       * @brief Subtracts another vector from this vector, component by component.
       *
       * @param[in] v Vector to subtract.
       * @return Reference to this vector.
       */
      Vector2& operator-=(const Vector2& v)
      {
        this->x -= v.x;
        this->y -= v.y;
        return *this;
      }
      /// @}
      
      std::string ToString(void) const
      {
        return std::to_string(this->x) + " " + std::to_string(this->y);
      }
    public:
      /// @brief Horizontal component.
      float x = 0.0f;
      /// @brief Vertical component.
      float y = 0.0f;
  };

  /**
   * @brief Writes a Vector2 to JSON as `{ "x": ..., "y": ... }`.
   *
   * Found by nlohmann::json through ADL: enables `nlohmann::json j = vec;`.
   * Defined in Vector2.cpp so this header only needs json_fwd.hpp.
   */
  void to_json(nlohmann::json& j, const Vector2& v);

  /**
   * @brief Reads a Vector2 from JSON. Both keys `x` and `y` are required.
   *
   * Enables `vec = j.get<Vector2>();`. Throws nlohmann::json::out_of_range
   * if a key is missing.
   */
  void from_json(const nlohmann::json& j, Vector2& v);
}
