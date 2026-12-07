/**
 * @file Event.hpp
 * @brief Zero-allocation base Event hierarchy and type-safe EventDispatcher.
 *
 * Defines KanVerse::Core::Events::EventType, EventCategory, Event, and
 * EventDispatcher for stack-allocated transient event routing across engine
 * layers without dynamic heap allocations.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <concepts>
#include <cstdint>
#include <string>

namespace KanVerse::Core::Events {

/**
 * @enum EventType
 * @brief Concrete runtime type identifier for every engine event.
 */
enum class EventType : std::uint8_t {
  None = 0,
  WindowClose,
  WindowResize,
  WindowFocus,
  WindowLostFocus,
  WindowMoved,
  KeyPressed,
  KeyReleased,
  KeyTyped,
  MouseButtonPressed,
  MouseButtonReleased,
  MouseMoved,
  MouseScrolled
};

/**
 * @enum EventCategory
 * @brief Bitmask categories enabling fast event filtering across layers.
 */
enum EventCategory : int {
  None        = 0,
  Application = 1 << 0,
  Input       = 1 << 1,
  Keyboard    = 1 << 2,
  Mouse       = 1 << 3,
  MouseButton = 1 << 4
};

/// Generates static and virtual EventType boilerplate for derived Event classes.
#define KV_EVENT_CLASS_TYPE(type)                                                \
  [[nodiscard]] static constexpr EventType get_static_type() noexcept {          \
    return EventType::type;                                                      \
  }                                                                              \
  [[nodiscard]] EventType get_event_type() const noexcept override {             \
    return get_static_type();                                                    \
  }                                                                              \
  [[nodiscard]] const char* get_name() const noexcept override {                 \
    return #type;                                                                \
  }

/// Generates category bitmask getter boilerplate for derived Event classes.
#define KV_EVENT_CLASS_CATEGORY(category)                                        \
  [[nodiscard]] int get_category_flags() const noexcept override {               \
    return static_cast<int>(category);                                           \
  }

/// Alias matching standard engine macro naming.
#define EVENT_CLASS_TYPE(type) KV_EVENT_CLASS_TYPE(type)
/// Alias matching standard engine macro naming.
#define EVENT_CLASS_CATEGORY(category) KV_EVENT_CLASS_CATEGORY(category)

/**
 * @class Event
 * @brief Abstract base class for stack-allocated transient engine events.
 */
class Event {
public:
  /**
   * @brief Virtual destructor for safe polymorphic event handling.
   */
  virtual ~Event() = default;

  /// Consumed flag; set to true by layers/overlays to stop further propagation.
  bool handled{false};

  /**
   * @brief Returns the runtime EventType of this event instance.
   *
   * @return Concrete EventType enumerator.
   */
  [[nodiscard]] virtual EventType get_event_type() const noexcept = 0;

  /**
   * @brief Returns the static debug name of this event type.
   *
   * @return Null-terminated static string literal.
   */
  [[nodiscard]] virtual const char* get_name() const noexcept = 0;

  /**
   * @brief Returns the bitwise OR of EventCategory flags for this event.
   *
   * @return Category bitmask integer.
   */
  [[nodiscard]] virtual int get_category_flags() const noexcept = 0;

  /**
   * @brief Formats the event into a human-readable diagnostic string.
   *
   * @return String representation (defaults to get_name()).
   */
  [[nodiscard]] virtual std::string to_string() const {
    return get_name();
  }

  /**
   * @brief Checks whether this event belongs to the specified EventCategory.
   *
   * @param category Category flag to test.
   * @return true if the category bit is set, false otherwise.
   */
  [[nodiscard]] inline bool is_in_category(EventCategory category) const noexcept {
    return (get_category_flags() & static_cast<int>(category)) != 0;
  }
};

/**
 * @class EventDispatcher
 * @brief Zero-allocation type-safe event router matching Event::get_event_type().
 */
class EventDispatcher final {
public:
  /**
   * @brief Constructs a dispatcher bound to a stack-allocated Event reference.
   *
   * @param event Transient event to route.
   */
  explicit EventDispatcher(Event& event) noexcept
    : m_event(event) {}

  /**
   * @brief Dispatches the bound event to `func` if its runtime type matches `T`.
   *
   * @tparam T Concrete Event subclass to match.
   * @tparam F Callable taking `T&` and returning a value convertible to `bool`.
   * @param func Handler invoked when `m_event.get_event_type() == T::get_static_type()`.
   * @return true if the event matched `T` and `func` was invoked, false otherwise.
   */
  template <typename T, typename F>
    requires std::derived_from<T, Event> && requires(const F& f, T& e) {
      { f(e) } -> std::convertible_to<bool>;
    }
  bool dispatch(const F& func) noexcept(noexcept(func(static_cast<T&>(m_event)))) {
    if (m_event.get_event_type() == T::get_static_type()) {
      m_event.handled |= static_cast<bool>(func(static_cast<T&>(m_event)));
      return true;
    }
    return false;
  }

private:
  /// Non-owning reference to the transient event being dispatched.
  Event& m_event;
};

} // namespace KanVerse::Core::Events
