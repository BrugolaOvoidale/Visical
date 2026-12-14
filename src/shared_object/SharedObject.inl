#include "SharedObject.hpp"
#include "SharedObjectMessages.hpp"


template <typename T>
struct SharedObject<T>::Object
{
    explicit Object(T obj) : current(std::make_shared<T>(std::move(obj))) {}
    std::atomic<std::shared_ptr<T>> current;
};


///////////////////////////////////////////////////////////////////////


template <typename T>
SharedObject<T>::SharedObject(T object)
    : obj_(std::make_shared<SharedObject<T>::Object>(std::move(object)))
{
}

///////////////////////////////////////////////////////////////////////

template <typename T>
T SharedObject<T>::get() const
{
    std::shared_ptr<Object> obj = obj_;

    if (!obj)
        bool a = false;

    std::shared_ptr<T> current = obj->current.load();

    if (!current)
        bool b = false;

    return *current;

    //return *obj_->current.load();
}

template <typename T>
void SharedObject<T>::set(T object)
{
    obj_->current.store(std::make_shared<T>(std::move(object)));

    publish(MessageBody(MSG_OBJECT_CHANGED));
}