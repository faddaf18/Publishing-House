#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>

                             
class Genre {
    int id_ = 0;
    std::string name_;
public:
    Genre() = default;
    Genre(int id, std::string name) : id_(id), name_(std::move(name)) {}

    int getId() const { return id_; }
    const std::string& getName() const { return name_; }
    void setName(std::string_view name) { name_.assign(name); }                                     

    friend bool operator==(const Genre& left, const Genre& right) { return left.id_ == right.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Genre& g) { return Genre::writeRecord(os, g); }
    friend std::istream& operator>>(std::istream& is, Genre& g) { return Genre::readRecord(is, g); }

private:
    static std::ostream& writeRecord(std::ostream& os, const Genre& g);
    static std::istream& readRecord(std::istream& is, Genre& g);
};

using GenrePtr = std::shared_ptr<Genre>;
