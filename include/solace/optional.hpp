/*
*  Copyright 2016 Ivan Ryabov
*
*  Licensed under the Apache License, Version 2.0 (the "License");
*  you may not use this file except in compliance with the License.
*  You may obtain a copy of the License at
*
*      http://www.apache.org/licenses/LICENSE-2.0
*
*  Unless required by applicable law or agreed to in writing, software
*  distributed under the License is distributed on an "AS IS" BASIS,
*  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
*  See the License for the specific language governing permissions and
*  limitations under the License.
*/
/*******************************************************************************
 * libSolace: Primitive type to represent optional value
 *	@file		solace/optional.hpp
 ******************************************************************************/
#pragma once
#ifndef SOLACE_OPTIONAL_HPP
#define SOLACE_OPTIONAL_HPP

#include "solace/types.hpp"
#include "solace/traits/callable.hpp"     // type-traits: isCallable<>
#include "solace/utils.hpp"
#include "solace/assert.hpp"


#include <memory>  // std::addressof


namespace Solace {

struct InPlace {
    explicit InPlace() = default;
};

inline constexpr InPlace in_place{};

/**
 * A type to represent empty option of any type.
 */
struct None {
    // Used for constructing nullopt.
    enum class _Construct { _Token };

    // Must be constexpr for nullopt_t to be literal.
    explicit constexpr None(_Construct) { }
};


/// Tag to disengage optional objects.
inline constexpr None none { None::_Construct::_Token };


// Forward declaration for type-trait
template<typename T>
class Optional;

/// Optional type-trait
template <typename MaybeOptional>
struct is_optional : std::false_type {
    using std::false_type::value;
};

template <typename T>
struct is_optional<Optional<T>> : std::true_type {
    using std::true_type::value;

    using value_type = T;
};



namespace detail {

/// Type an Optional<T> stores its value as: references are stored as std::reference_wrapper.
template <typename T>
using OptionalStored = std::conditional_t<std::is_reference_v<T>,
										  std::reference_wrapper<std::decay_t<T>>,
										  std::remove_cv_t<T>>;


/// Storage of an optional value: the value, if any, and whether there is one.
/// It is trivially destructible when V is.
template <typename V, bool = std::is_trivially_destructible_v<V>>
struct OptionalStorage {
	constexpr OptionalStorage() noexcept
		: _empty{}
	{}

	template <typename... Args>
	constexpr explicit OptionalStorage(InPlace, Args&&... args) noexcept(std::is_nothrow_constructible_v<V, Args...>)
		: _engaged{true}
		, _payload{fwd<Args>(args)...}
	{}

	template <typename... Args>
	void construct(Args&&... args) noexcept(std::is_nothrow_constructible_v<V, Args...>) {
		ctor(_payload, fwd<Args>(args)...);
		_engaged = true;
	}

	constexpr void destroy() noexcept {
		_engaged = false;
	}

	struct Empty_type {};

	bool _engaged{false};
	union {
		Empty_type	_empty;
		V			_payload;
	};
};


template <typename V>
struct OptionalStorage<V, false> {
	constexpr OptionalStorage() noexcept
		: _empty{}
	{}

	template <typename... Args>
	constexpr explicit OptionalStorage(InPlace, Args&&... args) noexcept(std::is_nothrow_constructible_v<V, Args...>)
		: _engaged{true}
		, _payload{fwd<Args>(args)...}
	{}

	~OptionalStorage() noexcept(std::is_nothrow_destructible_v<V>) {
		destroy();
	}

	// Copies and moves are implemented by OptionalBase
	OptionalStorage(OptionalStorage const&) = delete;
	OptionalStorage& operator= (OptionalStorage const&) = delete;

	template <typename... Args>
	void construct(Args&&... args) noexcept(std::is_nothrow_constructible_v<V, Args...>) {
		ctor(_payload, fwd<Args>(args)...);
		_engaged = true;
	}

	void destroy() noexcept(std::is_nothrow_destructible_v<V>) {
		if (_engaged) {
			_engaged = false;
			dtor(_payload);
		}
	}

	struct Empty_type {};

	bool _engaged{false};
	union {
		Empty_type	_empty;
		V			_payload;
	};
};


/// Copy and move of an optional value.
/// They are the trivial, defaulted ones when V is trivially copyable, so Optional<V> is trivially copyable too.
template <typename V,
		  bool = std::is_trivially_copy_constructible_v<V>
			  && std::is_trivially_move_constructible_v<V>
			  && std::is_trivially_copy_assignable_v<V>
			  && std::is_trivially_move_assignable_v<V>
			  && std::is_trivially_destructible_v<V>>
struct OptionalBase : OptionalStorage<V> {
	using OptionalStorage<V>::OptionalStorage;
};


template <typename V>
struct OptionalBase<V, false> : OptionalStorage<V> {
	using OptionalStorage<V>::OptionalStorage;

	constexpr OptionalBase() noexcept = default;

	OptionalBase(OptionalBase const& rhs) noexcept(std::is_nothrow_copy_constructible_v<V>)
		: OptionalStorage<V>{}
	{
		if (rhs._engaged) {
			this->construct(rhs._payload);
		}
	}

	OptionalBase(OptionalBase&& rhs) noexcept(std::is_nothrow_move_constructible_v<V>)
		: OptionalStorage<V>{}
	{
		if (rhs._engaged) {
			this->construct(mv(rhs._payload));
		}
	}

	OptionalBase& operator= (OptionalBase const& rhs)
		noexcept(std::is_nothrow_copy_constructible_v<V> && std::is_nothrow_copy_assignable_v<V>)
	{
		if (!rhs._engaged) {
			this->destroy();
		} else if (this->_engaged) {
			this->_payload = rhs._payload;
		} else {
			this->construct(rhs._payload);
		}

		return *this;
	}

	OptionalBase& operator= (OptionalBase&& rhs) noexcept {
		using std::swap;

		if (this->_engaged && rhs._engaged) {
			swap(this->_payload, rhs._payload);
		} else if (rhs._engaged) {
			this->construct(mv(rhs._payload));
			rhs.destroy();
		} else if (this->_engaged) {
			rhs.construct(mv(this->_payload));
			this->destroy();
		}

		return *this;
	}
};


/// Empty base that deletes the copy (and move) operations of an Optional<V> that V does not support.
template <bool Copyable, bool Movable>
struct EnableCopyMove {};

template <>
struct EnableCopyMove<false, true> {
	constexpr EnableCopyMove() noexcept = default;
	EnableCopyMove(EnableCopyMove const&) = delete;
	constexpr EnableCopyMove(EnableCopyMove&&) noexcept = default;
	EnableCopyMove& operator= (EnableCopyMove const&) = delete;
	EnableCopyMove& operator= (EnableCopyMove&&) noexcept = default;
};

template <>
struct EnableCopyMove<false, false> {
	constexpr EnableCopyMove() noexcept = default;
	EnableCopyMove(EnableCopyMove const&) = delete;
	EnableCopyMove(EnableCopyMove&&) = delete;
	EnableCopyMove& operator= (EnableCopyMove const&) = delete;
	EnableCopyMove& operator= (EnableCopyMove&&) = delete;
};


template <typename V>
using OptionalEnableCopyMove = EnableCopyMove<std::is_copy_constructible_v<V> && std::is_copy_assignable_v<V>,
											  std::is_move_constructible_v<V>>;

}  // namespace detail


/** Optional monad
 * One can think of optional as a list that contains at most 1 item but can be empty as well.
 * This concept allows for a better expression of situation when value might not be present.
 * That it why using Optional should be preferred to returning null.
 *
 * Optional is a monad that represent a optionality of value returned by a function.
    Parameterized type: Optional<T>
    unit: Optional.of()
    bind: Optional.flatMap()
 */
template<typename T>
class Optional
	: private detail::OptionalBase<detail::OptionalStored<T>>
	, private detail::OptionalEnableCopyMove<detail::OptionalStored<T>>
{
protected:
	using StoredValue_type = detail::OptionalStored<T>;

private:
	using Base = detail::OptionalBase<StoredValue_type>;

	template <typename U>
	using Bare = std::remove_cv_t<std::remove_reference_t<U>>;

	/// A value of type U converts to a T: U is not an optional of this type or a tag.
	template <typename U>
	static constexpr bool IsValueOf = !std::is_same_v<Bare<U>, Optional<T>>
			&& !std::is_same_v<Bare<U>, None>
			&& !std::is_same_v<Bare<U>, InPlace>
			&& std::is_constructible_v<StoredValue_type, U&&>;

public:
    using value_type = T;

public:

    /**
     * Construct an new empty optional value.
     * Copy and move constructors, assignments and the destructor are implicit:
     * Optional<T> is copyable when T is, and trivially copyable when T is.
     */
    constexpr Optional() noexcept = default;

    constexpr Optional(None) noexcept
	{}

	/// Construct an optional holding a copy of the value of an optional of another type.
	template<typename D,
			 typename = std::enable_if_t<!std::is_same_v<D, T> && std::is_constructible_v<StoredValue_type, D const&>>>
	Optional(Optional<D> const& other) noexcept(std::is_nothrow_constructible_v<StoredValue_type, D const&>) {
		if (other.isSome()) {
			this->construct(other._payload);
		}
	}

	/// Construct an optional holding the moved value of an optional of another type.
	template<typename D,
			 typename = std::enable_if_t<!std::is_same_v<D, T> && std::is_constructible_v<StoredValue_type, D&&>>>
	Optional(Optional<D>&& other) noexcept(std::is_nothrow_constructible_v<StoredValue_type, D&&>) {
		if (other.isSome()) {
			this->construct(mv(other._payload));
		}
    }

	/// Construct an optional holding the given value.
	template<typename CanBeT,
			 typename = std::enable_if_t<IsValueOf<CanBeT>>>
	constexpr Optional(CanBeT&& value) noexcept(std::is_nothrow_constructible_v<StoredValue_type, CanBeT&&>)
		: Base{in_place, fwd<CanBeT>(value)}
	{}

    /**
     * Construct an non-empty optional in place.
     */
    template<typename ...ARGS>
    constexpr explicit Optional(InPlace, ARGS&&... args)
		noexcept(std::is_nothrow_constructible_v<StoredValue_type, ARGS&&...>)
		: Base{in_place, fwd<ARGS>(args)...}
    {}


    Optional<T>& swap(Optional<T>& rhs) noexcept {
        using std::swap;

		auto const rhsSome = rhs.isSome();
        if (isSome()) {  // This has something inside:
			if (rhsSome) {
				swap(rhs._payload, _payload);
            } else {
				rhs.construct(mv(_payload));
				destroy();
			}
        } else {  // We got nothing:
			if (rhsSome) {
				construct(mv(rhs._payload));
				rhs.destroy();
			}
			// Note: this.isNone() and rhs.isNone - no-op
        }

        return (*this);
    }


    Optional<T>& operator= (None) noexcept {
        destroy();

        return *this;
    }


    Optional<T>& operator= (T&& rhs) noexcept(std::is_nothrow_move_constructible<T>::value) {
        destroy();
		construct(mv(rhs));

        return *this;
    }

    constexpr explicit operator bool() const noexcept {
      return isSome();
    }

    constexpr bool isSome() const noexcept { return _engaged; }

    constexpr bool isNone() const noexcept { return !_engaged; }

    T& operator* () noexcept { return get(); }
    T const& operator* () const noexcept { return get(); }

    T const& get() const {
        if (isNone()) {
			raiseInvalidStateError("Optional<>::get");
        }

        return _payload;
    }

    T& get() {
        if (isNone()) {
			raiseInvalidStateError("Optional<>::get");
        }

        return _payload;
    }


    T&& move() {
        if (isNone()) {
			raiseInvalidStateError("Optional<>::move");
        }

		return mv(_payload);
    }

    T const& orElse(T const& t) const noexcept {
        if (isNone()) {
            return t;
        }

        return _payload;
    }

	template <typename F,
			  typename U = typename std::invoke_result<F, T&>::type>
	Optional<U>	map(F&& f) {
        return (isSome())
				? Optional<U>{f(_payload)}
                : none;
    }

    template <typename F,
			  typename U = typename std::invoke_result<F, T>::type>
	Optional<U>	map(F&& f) const {
        return (isSome())
				? Optional<U>{f(_payload)}
                : none;
    }


    template <typename F,
			  typename U = typename std::invoke_result<F, T>::type>
	std::enable_if_t<is_optional<U>::value && (isCallable<F, T>::value || isCallable<F, T const&>::value),
    U >
	flatMap(F&& f) const& {
        return (isSome())
                ? f(_payload)
                : none;
    }


    template <typename F,
			  typename U = typename std::invoke_result<F, T&&>::type>
    std::enable_if_t<is_optional<U>::value && (isCallable<F, T&&>::value || isCallable<F, T>::value),
    U >
    flatMap(F&& f) && {
        return (isSome())
				? f(mv(_payload))
                : none;
    }

	 template <typename F,
			   typename U = typename std::invoke_result<F, T&&>::type>
	 std::enable_if_t<is_optional<U>::value && (isCallable<F, T&&>::value || isCallable<F, T>::value),
	 U >
	 flatMap(F&& f) & {
		 return (isSome())
				 ? f(mv(_payload))
				 : none;
	 }

    template <typename F>
	Optional<T> const& filter(F&& predicate) const {
		return (isSome() && predicate(_payload))
				? *this
				: _kEmptyInstance;
    }

private:
	using Base::construct;
	using Base::destroy;
	using Base::_engaged;
	using Base::_payload;

	static Optional<T> _kEmptyInstance;

    template <class>
    friend class Optional;
};


template <typename T>
inline Optional<T> Optional<T>::_kEmptyInstance{};

constexpr bool operator== (None, None) noexcept { return true; }
constexpr bool operator!= (None, None) noexcept { return false; }

template<typename T>
bool operator== (Optional<T> const& a, None) noexcept { return a.isNone(); }

template<typename T>
bool operator== (None, Optional<T> const& a) noexcept { return a.isNone(); }

template<typename T>
bool operator!= (Optional<T> const& a, None) noexcept { return a.isSome(); }

template<typename T>
bool operator!= (None, Optional<T> const& a) noexcept { return a.isSome(); }

template<typename T>
bool operator== (Optional<T> const& a, Optional<T> const& b) noexcept {
    if (&a == &b) {
        return true;
    }

	return (a.isSome() && b.isSome())
			? (a.get() == b.get())
			: (a.isNone() && b.isNone());
}

template<typename T>
bool operator!= (Optional<T> const& a, Optional<T> const& b) {
    if (&a == &b) {
        return false;
    }

	return (a.isSome() && b.isSome())
			? (*a != *b)
			: !(a.isNone() && b.isNone());
}


template<typename T>
bool operator== (Optional<T> const& a, T const& value) { return a.isSome() && (*a == value); }

template<typename T>
bool operator== (T const& value, Optional<T> const& a) { return a.isSome() && (*a == value); }

template<typename T>
bool operator!= (Optional<T> const& a, T const& value) { return a.isNone() || (*a != value); }

template<typename T>
bool operator!= (T const& value, Optional<T> const& a) { return a.isNone() || (*a != value); }


template<typename T>
T operator|| (Optional<T>& maybeValue, T& value) { return maybeValue.orElse(value); }

template<typename T>
const T operator|| (Optional<T> const& maybeValue, T const& value) { return maybeValue.orElse(value); }


template<typename T>
void swap(Optional<T>& lhs, Optional<T>& rhs) noexcept {
    lhs.swap(rhs);
}


}  // namespace Solace
#endif  // SOLACE_OPTIONAL_HPP
