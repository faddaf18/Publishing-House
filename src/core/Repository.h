#pragma once
                                                                                 
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>
#include <vector>
#include "Exceptions.h"

template <typename T>
class Repository {
    std::vector<std::shared_ptr<T>> items_;
public:
    using Ptr = std::shared_ptr<T>;
    using const_iterator = typename std::vector<Ptr>::const_iterator;

    void add(Ptr item) {
        if (!item) throw InvalidInputException("объект");
        for (const auto& it : items_)
            if (it->getId() == item->getId()) throw InvalidInputException("id (дубликат)");
        items_.push_back(std::move(item));
    }

    void removeById(int id) {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const Ptr& p) { return p->getId() == id; });
        if (it == items_.end()) throw ObjectNotFoundException(id);
        items_.erase(it);
    }

                                                                       
    void replaceById(int id, Ptr item) {
        if (!item || item->getId() != id) throw InvalidInputException("объект");
        auto it = std::find_if(items_.begin(), items_.end(), [id](const Ptr& p) { return p->getId() == id; });
        if (it == items_.end()) throw ObjectNotFoundException(id);
        *it = std::move(item);
    }

    Ptr findById(int id) const {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const Ptr& p) { return p->getId() == id; });
        if (it == items_.end()) throw ObjectNotFoundException(id);
        return *it;
    }

    template <typename Pred>
    std::vector<Ptr> findIf(Pred pred) const {
        std::vector<Ptr> result;
        for (const auto& item : items_) {
            if (pred(*item)) result.push_back(item);
        }
        return result;
    }

                                      
    template <typename Cmp>
    void sortBy(Cmp cmp) { std::stable_sort(items_.begin(), items_.end(), cmp); }

    int nextId() const {
        int maxId = 0;
        for (const auto& it : items_) maxId = std::max(maxId, it->getId());
        return maxId + 1;
    }

    bool containsId(int id) const {
        return std::any_of(items_.begin(), items_.end(), [id](const Ptr& item) { return item->getId() == id; });
    }

    std::size_t size() const { return items_.size(); }
    void clear() { items_.clear(); }

    const_iterator begin() const { return items_.begin(); }
    const_iterator end() const { return items_.end(); }
    const std::vector<Ptr>& getAll() const { return items_; }
};
