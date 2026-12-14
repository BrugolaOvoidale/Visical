#pragma once
#include <memory>
#include <message_bus/MessageDispatcherProxy.hpp>


/**
 * @brief Thread-safe container for exchanging data between threads.
 *
 * It derives from MessageDispatcherProxy, and it will publish a MSG_OBJECT_CHANGED
 * message at each SharedObject::set() call.
 */
template <typename T>
class SharedObject : public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs the container with an initial object.
     * @param geometry The object to be stored.
     */
    explicit SharedObject(T object);

    ~SharedObject() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Atomically retrieves the object.
     *
     * This operation is non-blocking. The returned pointer ensures
     * the data remains valid for the caller even if set() is called by another
     * thread immediately after.
     *
     * @return The current object.
     */
    T get() const;

    /**
     * @brief Atomically replaces the object a new one.
     */
    void set(T object);

private:
    struct Object;

    // The actual shared thing
    std::shared_ptr<Object> obj_;
};

#include "SharedObject.inl"