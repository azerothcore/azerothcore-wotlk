/*
 * Originally written by Rochet2 - Copyright (C) 2018+ AzerothCore <www.azerothcore.org>
 */

#ifndef _DATA_MAP_H_
#define _DATA_MAP_H_

#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>

class DataMap
{
public:
    /**
     * Base class that you should inherit in your script.
     * Inheriting classes can be stored to DataMap
     */
    class Base
    {
    public:
        virtual ~Base() = default;
    };

    /**
     * Returns a pointer to object of requested type stored with given key or nullptr
     */
    template<class T> T* Get(std::string const& k) const
    {
        static_assert(std::is_base_of<Base, T>::value, "T must derive from Base");
        if (!_container)
            return nullptr;

        auto it = _container->find(k);
        if (it != _container->end())
            return dynamic_cast<T*>(it->second.get());

        return nullptr;
    }

    /**
     * Returns a pointer to object of requested type stored with given key
     * or default constructs one and returns that one
     */
    template<class T, typename std::enable_if<std::is_default_constructible<T>::value, int>::type = 0>
    T* GetDefault(std::string const& k)
    {
        static_assert(std::is_base_of<Base, T>::value, "T must derive from Base");
        if (T* v = Get<T>(k))
            return v;

        auto ptr = std::make_unique<T>();
        T* v = ptr.get();
        EnsureContainer()[k] = std::move(ptr);
        return v;
    }

    /**
     * Stores a new object that inherits the Base class with the given key
     */
    void Set(std::string const& k, Base* v) { EnsureContainer()[k] = std::unique_ptr<Base>(v); }

    /**
     * Removes objects with given key and returns true if one was removed, false otherwise
     */
    bool Erase(std::string const& k)
    {
        if (!_container)
            return false;

        auto it = _container->find(k);
        if (it == _container->end())
            return false;

        // Destroy the value only after the map entry (and empty map) are updated so a re-entrant
        // ~Base() calling Erase() on the same DataMap cannot invalidate the active map.
        std::unique_ptr<Base> removed = std::move(it->second);
        _container->erase(it);
        if (_container->empty())
            _container.reset();

        return true;
    }

private:
    using ContainerMap = std::unordered_map<std::string, std::unique_ptr<Base>>;

    ContainerMap& EnsureContainer()
    {
        if (!_container)
            _container = std::make_unique<ContainerMap>();

        return *_container;
    }

    std::unique_ptr<ContainerMap> _container;
};

#endif
