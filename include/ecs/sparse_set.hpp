#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "ecs/entity.hpp"

namespace ecs {

// The part of a component pool that does not depend on the component
// type. The registry stores pools of many types behind this interface.
class PoolBase {
public:
    PoolBase() = default;
    PoolBase(const PoolBase&) = delete;
    PoolBase& operator=(const PoolBase&) = delete;
    virtual ~PoolBase() = default;

    [[nodiscard]] virtual bool contains(Entity entity) const noexcept = 0;
    virtual bool remove(Entity entity) = 0;
    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual std::span<const Entity> entities() const noexcept = 0;
};

// A sparse set maps entity indices to positions in two packed arrays.
//
//   sparse_  [ -, 2, -, 0, 1 ]     indexed by entity.index
//   dense_   [ e3, e4, e1 ]        which entity owns each component
//   data_    [ c3, c4, c1 ]        the components, contiguous in memory
//
// Lookup, insertion and removal are O(1). Iterating data_ walks
// contiguous memory, which is what makes an ECS fast.
template <typename T>
class SparseSet final : public PoolBase {
public:
    using value_type = T;

    // Adds a component, or replaces the one the entity already has.
    // May reallocate data_, which invalidates references to other
    // components in this pool.
    template <typename... Args>
    T& emplace(Entity entity, Args&&... args) {
        if (contains(entity)) {
            T& slot = data_[sparse_[entity.index]];
            slot = make(std::forward<Args>(args)...);
            return slot;
        }
        if (entity.index >= sparse_.size()) {
            sparse_.resize(static_cast<std::size_t>(entity.index) + 1, npos);
        }
        if constexpr (std::is_constructible_v<T, Args...>) {
            data_.emplace_back(std::forward<Args>(args)...);
        } else {
            data_.push_back(make(std::forward<Args>(args)...));
        }
        dense_.push_back(entity);
        sparse_[entity.index] = static_cast<std::uint32_t>(dense_.size() - 1);
        return data_.back();
    }

    [[nodiscard]] bool contains(Entity entity) const noexcept override {
        if (entity.index >= sparse_.size()) {
            return false;
        }
        const std::uint32_t pos = sparse_[entity.index];
        return pos != npos && dense_[pos] == entity;
    }

    // Swap-and-pop: move the last component into the hole so the arrays
    // stay packed. Order is not preserved.
    bool remove(Entity entity) override {
        if (!contains(entity)) {
            return false;
        }
        const std::uint32_t pos = sparse_[entity.index];
        const std::size_t last = dense_.size() - 1;
        if (pos != last) {
            data_[pos] = std::move(data_[last]);
            dense_[pos] = dense_[last];
            sparse_[dense_[pos].index] = pos;
        }
        data_.pop_back();
        dense_.pop_back();
        sparse_[entity.index] = npos;
        return true;
    }

    [[nodiscard]] T& get(Entity entity) {
        if (!contains(entity)) {
            throw std::out_of_range("entity has no component of this type");
        }
        return data_[sparse_[entity.index]];
    }

    [[nodiscard]] const T& get(Entity entity) const {
        if (!contains(entity)) {
            throw std::out_of_range("entity has no component of this type");
        }
        return data_[sparse_[entity.index]];
    }

    // Unchecked access for hot loops that already called contains().
    [[nodiscard]] T& get_unchecked(Entity entity) noexcept {
        assert(contains(entity));
        return data_[sparse_[entity.index]];
    }

    [[nodiscard]] T* try_get(Entity entity) noexcept {
        return contains(entity) ? &data_[sparse_[entity.index]] : nullptr;
    }

    [[nodiscard]] const T* try_get(Entity entity) const noexcept {
        return contains(entity) ? &data_[sparse_[entity.index]] : nullptr;
    }

    [[nodiscard]] std::size_t size() const noexcept override { return dense_.size(); }
    [[nodiscard]] bool empty() const noexcept { return dense_.empty(); }

    [[nodiscard]] std::span<const Entity> entities() const noexcept override { return dense_; }
    [[nodiscard]] std::span<T> components() noexcept { return data_; }
    [[nodiscard]] std::span<const T> components() const noexcept { return data_; }

private:
    // Builds a T from arguments: a constructor call when T has one that
    // fits, otherwise brace (aggregate) initialization for plain structs
    // such as `struct Position { Vec2 value; };`.
    template <typename... Args>
    static T make(Args&&... args) {
        if constexpr (std::is_constructible_v<T, Args...>) {
            return T(std::forward<Args>(args)...);
        } else {
            return T{std::forward<Args>(args)...};
        }
    }

    static constexpr std::uint32_t npos = std::numeric_limits<std::uint32_t>::max();

    std::vector<std::uint32_t> sparse_;
    std::vector<Entity> dense_;
    std::vector<T> data_;
};

}  // namespace ecs
