#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <span>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <vector>

#include "ecs/entity.hpp"
#include "ecs/sparse_set.hpp"

namespace ecs {

namespace detail {

inline std::size_t next_type_id() noexcept {
    static std::size_t counter = 0;
    return counter++;
}

}  // namespace detail

// Each instantiation of this function template is a separate function
// with its own static variable, so every component type gets its own id
// the first time it is asked for. No RTTI or string keys needed.
template <typename T>
std::size_t type_id() noexcept {
    static const std::size_t id = detail::next_type_id();
    return id;
}

// A component is any plain value type the pool can store and move.
template <typename T>
concept Component = std::is_object_v<T> && !std::is_const_v<T> && std::is_move_constructible_v<T> &&
                    std::is_move_assignable_v<T> && std::is_destructible_v<T>;

template <Component... Ts>
class View;

// The registry owns every entity and every component pool.
class Registry {
public:
    Registry() = default;
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;
    Registry(Registry&&) noexcept = default;
    Registry& operator=(Registry&&) noexcept = default;
    ~Registry() = default;

    [[nodiscard]] Entity create() {
        if (!free_.empty()) {
            const std::uint32_t index = free_.back();
            free_.pop_back();
            ++alive_count_;
            return Entity{index, generations_[index]};
        }
        const auto index = static_cast<std::uint32_t>(generations_.size());
        generations_.push_back(0);
        ++alive_count_;
        return Entity{index, 0};
    }

    // Removes every component of the entity and retires its handle.
    bool destroy(Entity entity) {
        if (!alive(entity)) {
            return false;
        }
        for (const auto& pool : pools_) {
            if (pool) {
                pool->remove(entity);
            }
        }
        ++generations_[entity.index];
        free_.push_back(entity.index);
        --alive_count_;
        return true;
    }

    [[nodiscard]] bool alive(Entity entity) const noexcept {
        return entity.index < generations_.size() && generations_[entity.index] == entity.generation;
    }

    [[nodiscard]] std::size_t alive_count() const noexcept { return alive_count_; }

    template <Component T, typename... Args>
    T& emplace(Entity entity, Args&&... args) {
        require_alive(entity);
        return pool<T>().emplace(entity, std::forward<Args>(args)...);
    }

    template <Component T>
    bool remove(Entity entity) {
        return alive(entity) && pool<T>().remove(entity);
    }

    template <Component T>
    [[nodiscard]] bool has(Entity entity) const noexcept {
        const auto* p = find_pool<T>();
        return p != nullptr && p->contains(entity);
    }

    template <Component T>
    [[nodiscard]] T& get(Entity entity) {
        require_alive(entity);
        return pool<T>().get(entity);
    }

    template <Component T>
    [[nodiscard]] T* try_get(Entity entity) noexcept {
        auto* p = find_pool<T>();
        return p != nullptr ? p->try_get(entity) : nullptr;
    }

    template <Component T>
    [[nodiscard]] const T* try_get(Entity entity) const noexcept {
        const auto* p = find_pool<T>();
        return p != nullptr ? p->try_get(entity) : nullptr;
    }

    // Returns the pool for T, creating it the first time.
    template <Component T>
    SparseSet<T>& pool() {
        const std::size_t id = type_id<T>();
        if (id >= pools_.size()) {
            pools_.resize(id + 1);
        }
        if (!pools_[id]) {
            pools_[id] = std::make_unique<SparseSet<T>>();
        }
        return static_cast<SparseSet<T>&>(*pools_[id]);
    }

    template <Component... Ts>
    [[nodiscard]] View<Ts...> view() {
        static_assert(sizeof...(Ts) > 0, "a view needs at least one component type");
        return View<Ts...>(pool<Ts>()...);
    }

private:
    void require_alive(Entity entity) const {
        if (!alive(entity)) {
            throw std::invalid_argument("entity is not alive");
        }
    }

    template <Component T>
    SparseSet<T>* find_pool() noexcept {
        const std::size_t id = type_id<T>();
        return id < pools_.size() ? static_cast<SparseSet<T>*>(pools_[id].get()) : nullptr;
    }

    template <Component T>
    const SparseSet<T>* find_pool() const noexcept {
        const std::size_t id = type_id<T>();
        return id < pools_.size() ? static_cast<const SparseSet<T>*>(pools_[id].get()) : nullptr;
    }

    std::vector<std::uint32_t> generations_;
    std::vector<std::uint32_t> free_;
    std::vector<std::unique_ptr<PoolBase>> pools_;
    std::size_t alive_count_ = 0;
};

// A view walks the entities that have every component in Ts. It drives
// the loop from the smallest pool and checks membership in the others.
// Do not add or remove these components while iterating; collect the
// entities first and change them after the loop.
// begin() and end() make it work in a range-for loop and with the
// std::ranges algorithms. To use std::views adaptors, wrap it in a
// std::ranges::subrange, which is a view over the same iterators.
template <Component... Ts>
class View {
public:
    using pools_type = std::tuple<SparseSet<Ts>*...>;
    using value_type = std::tuple<Entity, Ts&...>;

    class iterator {
    public:
        using iterator_concept = std::forward_iterator_tag;
        using value_type = View::value_type;
        using difference_type = std::ptrdiff_t;

        iterator() = default;
        iterator(const View* view, std::size_t pos) : view_(view), pos_(pos) { skip_missing(); }

        value_type operator*() const {
            const Entity entity = view_->driver_[pos_];
            return value_type{entity, std::get<SparseSet<Ts>*>(view_->pools_)->get_unchecked(entity)...};
        }

        iterator& operator++() {
            ++pos_;
            skip_missing();
            return *this;
        }

        iterator operator++(int) {
            iterator copy = *this;
            ++*this;
            return copy;
        }

        friend bool operator==(const iterator& a, const iterator& b) noexcept { return a.pos_ == b.pos_; }

    private:
        void skip_missing() {
            while (pos_ < view_->driver_.size() && !view_->has_all(view_->driver_[pos_])) {
                ++pos_;
            }
        }

        const View* view_ = nullptr;
        std::size_t pos_ = 0;
    };

    explicit View(SparseSet<Ts>&... pools) : pools_(&pools...), driver_(smallest(pools...)) {}

    [[nodiscard]] iterator begin() const { return iterator(this, 0); }
    [[nodiscard]] iterator end() const { return iterator(this, driver_.size()); }

    // Calls f(entity, components&...) for every match. The lambda is a
    // template argument, so the compiler can inline it into the loop.
    template <typename F>
    void each(F&& f) const {
        for (auto&& tuple : *this) {
            std::apply(f, tuple);
        }
    }

    [[nodiscard]] std::size_t size_hint() const noexcept { return driver_.size(); }

private:
    [[nodiscard]] bool has_all(Entity entity) const noexcept {
        return (std::get<SparseSet<Ts>*>(pools_)->contains(entity) && ...);
    }

    static std::span<const Entity> smallest(const SparseSet<Ts>&... pools) {
        std::span<const Entity> best;
        bool first = true;
        // A fold over the comma operator runs the lambda once per pool.
        (
            [&](std::span<const Entity> candidate) {
                if (first || candidate.size() < best.size()) {
                    best = candidate;
                    first = false;
                }
            }(pools.entities()),
            ...);
        return best;
    }

    pools_type pools_{};
    std::span<const Entity> driver_;
};

}  // namespace ecs
