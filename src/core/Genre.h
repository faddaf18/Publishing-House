#pragma once
#include <iosfwd>
#include <memory>
#include <string>

// Жанр из справочника жанров
class Genre {
    int id_ = 0;
    std::string name_;
public:
    Genre() = default;
    Genre(int id, std::string name) : id_(id), name_(std::move(name)) {}

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }
    void setName(const std::string& name) { name_ = name; }   // проверку делает PublishingHouse

    bool operator==(const Genre& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Genre& g);
    friend std::istream& operator>>(std::istream& is, Genre& g);
};

using GenrePtr = std::shared_ptr<Genre>;
